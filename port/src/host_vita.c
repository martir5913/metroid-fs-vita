// SPDX-License-Identifier: GPL-3.0-or-later
// metroid-fs-recomp — PlayStation Vita frontend (libvita2d + sceAudioOut + sceCtrl).
#include "port.h"
#include "port_assets.h"

#include <psp2/audioout.h>
#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/sysmodule.h>
#include <vita2d.h>

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned int _newlib_heap_size_user = 64 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;

#define VITA_SCREEN_W 960
#define VITA_SCREEN_H 544

#define DATA_DIR "ux0:data/metroid_fusion"
#define CONFIG_PATH DATA_DIR "/vita_config.ini"

// Aspect ratio modes
enum {
    ASPECT_16_9 = 0,  // 284x160 widescreen
    ASPECT_16_10 = 1, // 256x160 widescreen
    ASPECT_3_2 = 2,   // 240x160 original GBA
    ASPECT_COUNT = 3
};

static int AspectWidth(int mode)
{
    switch (mode) {
    case ASPECT_16_9:
        return 284;
    case ASPECT_16_10:
        return 256;
    default:
        return GBA_SCREEN_WIDTH;
    }
}

static const char* AspectLabel(int mode)
{
    switch (mode) {
    case ASPECT_16_9:
        return "16:9 Widescreen";
    case ASPECT_16_10:
        return "16:10 Medio";
    default:
        return "3:2 Original";
    }
}

// Lock-free SPSC stereo ring buffer (48 kHz, 16-bit interleaved stereo)
#define AUDIO_GRAIN 512
#define AUDIO_RING_FRAMES 16384
#define AUDIO_RING_MASK (AUDIO_RING_FRAMES - 1)
#define AUDIO_TARGET_BUFFERED 2560 // ~53 ms target headroom
#define AUDIO_MAX_BUFFERED 4096    // ~85 ms hard cap

static int16_t sAudioRing[AUDIO_RING_FRAMES * 2];
static volatile uint32_t sAudioRead;
static volatile uint32_t sAudioWrite;
static volatile uint32_t sAudioUnderruns;
static volatile int sAudioRunning;
static volatile int sAudioPaused;
static int sAudioPort = -1;
static SceUID sAudioThread = -1;

static vita2d_texture* sTex[2];
static int sTexIdx;
static int sLastDrawnTexIdx;
static int sLastFrameW = GBA_SCREEN_WIDTH;
static int sLastFrameH = GBA_SCREEN_HEIGHT;
static vita2d_pgf* sFont;

// Persistent user settings
static int sAspectMode = ASPECT_16_9;
static bool sLinearFilter = true;
static bool sIntegerScale = false;
static bool sNintendoLayout = false; // false: Cross=A, Square=B; true: Circle=A, Cross=B
static bool sVitaIcons = true;       // replace in-game (A)/(B) text prompts with PS Vita icons
static bool sShowPerfHud = false;

// In-game font tile sheet (loaded from ROM into RAM by Port_LoadRom).
// (A) is charId 0x0308 (top +0x06100, bot +0x06500); (B) is charId 0x030A (top +0x06140, bot +0x06540).
extern uint8_t sCharactersGfx[];

#define GLYPH_A_TOP_OFF 0x06100u
#define GLYPH_A_BOT_OFF 0x06500u
#define GLYPH_B_TOP_OFF 0x06140u
#define GLYPH_B_BOT_OFF 0x06540u

static uint8_t sOrigATop[64], sOrigABot[64];
static uint8_t sOrigBTop[64], sOrigBBot[64];
static bool sOrigGlyphsSaved;

static const uint8_t sGlyphCROSSTop[64] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x33, 0x00, 0x30, 0x33, 0x11, 0x00, 0x33, 0x11, 0x22,
    0x30, 0x13, 0x22, 0x22, 0x30, 0x21, 0x33, 0x22, 0x33, 0x11, 0x32, 0x23, 0x13, 0x11, 0x11, 0x33,
    0x00, 0x00, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00, 0x31, 0x33, 0x00, 0x00, 0x12, 0x31, 0x03, 0x00,
    0x22, 0x12, 0x33, 0x00, 0x32, 0x23, 0x31, 0x00, 0x33, 0x12, 0x31, 0x03, 0x23, 0x11, 0x11, 0x03
};
static const uint8_t sGlyphCROSSBot[64] = {
    0x13, 0x11, 0x11, 0x33, 0x13, 0x11, 0x31, 0x23, 0x33, 0x11, 0x33, 0x12, 0x30, 0x11, 0x33, 0x12,
    0x30, 0x13, 0x21, 0x11, 0x00, 0x33, 0x11, 0x11, 0x00, 0x30, 0x33, 0x11, 0x00, 0x00, 0x30, 0x33,
    0x23, 0x11, 0x11, 0x03, 0x33, 0x12, 0x11, 0x03, 0x32, 0x23, 0x31, 0x03, 0x31, 0x23, 0x31, 0x00,
    0x11, 0x12, 0x33, 0x00, 0x11, 0x31, 0x03, 0x00, 0x31, 0x33, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00
};
static const uint8_t sGlyphSQUARETop[64] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x33, 0x00, 0x30, 0x33, 0x11, 0x00, 0x33, 0x11, 0x22,
    0x30, 0x13, 0x22, 0x22, 0x30, 0x21, 0x33, 0x33, 0x33, 0x11, 0x23, 0x22, 0x13, 0x11, 0x23, 0x11,
    0x00, 0x00, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00, 0x31, 0x33, 0x00, 0x00, 0x12, 0x31, 0x03, 0x00,
    0x22, 0x12, 0x33, 0x00, 0x33, 0x23, 0x31, 0x00, 0x22, 0x23, 0x31, 0x03, 0x11, 0x23, 0x11, 0x03
};
static const uint8_t sGlyphSQUAREBot[64] = {
    0x13, 0x11, 0x23, 0x11, 0x13, 0x11, 0x23, 0x11, 0x33, 0x11, 0x23, 0x11, 0x30, 0x11, 0x33, 0x33,
    0x30, 0x13, 0x21, 0x22, 0x00, 0x33, 0x11, 0x11, 0x00, 0x30, 0x33, 0x11, 0x00, 0x00, 0x30, 0x33,
    0x11, 0x23, 0x11, 0x03, 0x11, 0x23, 0x11, 0x03, 0x11, 0x23, 0x31, 0x03, 0x33, 0x23, 0x31, 0x00,
    0x22, 0x12, 0x33, 0x00, 0x11, 0x31, 0x03, 0x00, 0x31, 0x33, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00
};
static const uint8_t sGlyphCIRCLETop[64] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x33, 0x00, 0x30, 0x33, 0x11, 0x00, 0x33, 0x11, 0x22,
    0x30, 0x13, 0x22, 0x22, 0x30, 0x21, 0x12, 0x33, 0x33, 0x11, 0x31, 0x23, 0x13, 0x11, 0x33, 0x12,
    0x00, 0x00, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00, 0x31, 0x33, 0x00, 0x00, 0x12, 0x31, 0x03, 0x00,
    0x22, 0x12, 0x33, 0x00, 0x23, 0x22, 0x31, 0x00, 0x33, 0x12, 0x31, 0x03, 0x31, 0x23, 0x11, 0x03
};
static const uint8_t sGlyphCIRCLEBot[64] = {
    0x13, 0x11, 0x23, 0x11, 0x13, 0x11, 0x33, 0x12, 0x33, 0x11, 0x31, 0x23, 0x30, 0x11, 0x21, 0x33,
    0x30, 0x13, 0x11, 0x22, 0x00, 0x33, 0x11, 0x11, 0x00, 0x30, 0x33, 0x11, 0x00, 0x00, 0x30, 0x33,
    0x11, 0x23, 0x11, 0x03, 0x31, 0x23, 0x11, 0x03, 0x33, 0x12, 0x31, 0x03, 0x23, 0x11, 0x31, 0x00,
    0x12, 0x11, 0x33, 0x00, 0x11, 0x31, 0x03, 0x00, 0x31, 0x33, 0x00, 0x00, 0x33, 0x00, 0x00, 0x00
};

static void ApplyButtonIcons(void)
{
    if (!sOrigGlyphsSaved)
        return;

    const uint8_t* aTop = sOrigATop;
    const uint8_t* aBot = sOrigABot;
    const uint8_t* bTop = sOrigBTop;
    const uint8_t* bBot = sOrigBBot;

    if (sVitaIcons) {
        if (sNintendoLayout) {
            // GBA layout on Vita: O = A, X = B
            aTop = sGlyphCIRCLETop;
            aBot = sGlyphCIRCLEBot;
            bTop = sGlyphCROSSTop;
            bBot = sGlyphCROSSBot;
        } else {
            // PS layout on Vita: X = A, [] = B
            aTop = sGlyphCROSSTop;
            aBot = sGlyphCROSSBot;
            bTop = sGlyphSQUARETop;
            bBot = sGlyphSQUAREBot;
        }
    }

    memcpy(sCharactersGfx + GLYPH_A_TOP_OFF, aTop, 64);
    memcpy(sCharactersGfx + GLYPH_A_BOT_OFF, aBot, 64);
    memcpy(sCharactersGfx + GLYPH_B_TOP_OFF, bTop, 64);
    memcpy(sCharactersGfx + GLYPH_B_BOT_OFF, bBot, 64);
}

static uint32_t sPrevButtons;
static bool sSelectComboUsed;
static bool sMenuRequested;
static bool sWaitRelease;

static char sRomPath[256];
static char sSavePath[256];
static char sToast[96];
static uint64_t sToastUntilUs;

// Live FPS stats (in-memory only, no SD card writes)
static uint64_t sLastFrameUs;
static uint64_t sPerfWindowStartUs;
static uint32_t sPerfFrames;
static uint64_t sPerfSumUs;
static float sHudFps;
static float sHudAvgMs;
static uint32_t sHudUnderruns;

static void ShowToast(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(sToast, sizeof(sToast), fmt, ap);
    va_end(ap);
    sToastUntilUs = sceKernelGetProcessTimeWide() + 2200000ULL;
}

static void ApplyTextureFilter(void)
{
    SceGxmTextureFilter f = sLinearFilter ? SCE_GXM_TEXTURE_FILTER_LINEAR : SCE_GXM_TEXTURE_FILTER_POINT;
    for (int i = 0; i < 2; i++) {
        if (sTex[i])
            vita2d_texture_set_filters(sTex[i], f, f);
    }
}

static void ApplyVideoSettings(void)
{
    Port_WideSetWidth(AspectWidth(sAspectMode));
    ApplyTextureFilter();
}

static void SaveConfig(void)
{
    char buf[256];
    int n = snprintf(buf, sizeof(buf),
                     "aspect=%d\n"
                     "linear=%d\n"
                     "integer_scale=%d\n"
                     "nintendo_layout=%d\n"
                     "vita_icons=%d\n"
                     "show_fps=%d\n",
                     sAspectMode, sLinearFilter ? 1 : 0, sIntegerScale ? 1 : 0,
                     sNintendoLayout ? 1 : 0, sVitaIcons ? 1 : 0, sShowPerfHud ? 1 : 0);
    if (n <= 0)
        return;
    SceUID fd = sceIoOpen(CONFIG_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (fd >= 0) {
        sceIoWrite(fd, buf, (SceSize)n);
        sceIoClose(fd);
    }
}

static void LoadConfig(void)
{
    char buf[256];
    SceUID fd = sceIoOpen(CONFIG_PATH, SCE_O_RDONLY, 0);
    if (fd < 0)
        return;
    int n = sceIoRead(fd, buf, sizeof(buf) - 1);
    sceIoClose(fd);
    if (n <= 0)
        return;
    buf[n] = '\0';

    char* line = buf;
    while (*line) {
        char* nl = strchr(line, '\n');
        if (nl)
            *nl = '\0';
        int val = 0;
        if (sscanf(line, "aspect=%d", &val) == 1 && val >= 0 && val < ASPECT_COUNT)
            sAspectMode = val;
        else if (sscanf(line, "linear=%d", &val) == 1)
            sLinearFilter = (val != 0);
        else if (sscanf(line, "integer_scale=%d", &val) == 1)
            sIntegerScale = (val != 0);
        else if (sscanf(line, "nintendo_layout=%d", &val) == 1)
            sNintendoLayout = (val != 0);
        else if (sscanf(line, "vita_icons=%d", &val) == 1)
            sVitaIcons = (val != 0);
        else if (sscanf(line, "show_fps=%d", &val) == 1)
            sShowPerfHud = (val != 0);
        if (!nl)
            break;
        line = nl + 1;
    }
}

static int AudioThreadMain(SceSize args, void* argp)
{
    static int16_t __attribute__((aligned(64))) outBuf[2][AUDIO_GRAIN * 2];
    int bufIdx = 0;
    int16_t lastL = 0, lastR = 0;
    (void)args;
    (void)argp;

    while (sAudioRunning) {
        int16_t* dst = outBuf[bufIdx];

        if (sAudioPaused) {
            for (int i = 0; i < AUDIO_GRAIN; i++) {
                lastL = (int16_t)((int)lastL * 15 / 16);
                lastR = (int16_t)((int)lastR * 15 / 16);
                dst[i * 2 + 0] = lastL;
                dst[i * 2 + 1] = lastR;
            }
        } else {
            uint32_t r = sAudioRead;
            uint32_t w = sAudioWrite;
            __sync_synchronize();
            uint32_t avail = w - r;

            if (avail >= AUDIO_GRAIN) {
                for (int i = 0; i < AUDIO_GRAIN; i++) {
                    uint32_t idx = (r + (uint32_t)i) & AUDIO_RING_MASK;
                    lastL = sAudioRing[idx * 2 + 0];
                    lastR = sAudioRing[idx * 2 + 1];
                    dst[i * 2 + 0] = lastL;
                    dst[i * 2 + 1] = lastR;
                }
                __sync_synchronize();
                sAudioRead = r + AUDIO_GRAIN;
            } else {
                sAudioUnderruns++;
                uint32_t copy = avail;
                for (uint32_t i = 0; i < copy; i++) {
                    uint32_t idx = (r + i) & AUDIO_RING_MASK;
                    lastL = sAudioRing[idx * 2 + 0];
                    lastR = sAudioRing[idx * 2 + 1];
                    dst[i * 2 + 0] = lastL;
                    dst[i * 2 + 1] = lastR;
                }
                for (uint32_t i = copy; i < AUDIO_GRAIN; i++) {
                    lastL = (int16_t)((int)lastL * 15 / 16);
                    lastR = (int16_t)((int)lastR * 15 / 16);
                    dst[i * 2 + 0] = lastL;
                    dst[i * 2 + 1] = lastR;
                }
                __sync_synchronize();
                sAudioRead = r + copy;
            }
        }

        if (sAudioPort >= 0) {
            sceAudioOutOutput(sAudioPort, dst);
            bufIdx ^= 1;
        } else {
            sceKernelDelayThread(10000);
        }
    }
    return 0;
}

static void BuildPaths(void)
{
    char reg[16];
    const char* src = Port_RomRegionName();
    size_t i = 0;
    for (; src[i] && i + 1 < sizeof(reg); i++)
        reg[i] = (char)tolower((unsigned char)src[i]);
    reg[i] = '\0';

    snprintf(sRomPath, sizeof(sRomPath), "%s/mf_%s.gba", DATA_DIR, reg);
    snprintf(sSavePath, sizeof(sSavePath), "%s/mf_%s.sav", DATA_DIR, reg);
}

bool Port_HostInit(const PortHostConfig* cfg)
{
    (void)cfg;

    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir(DATA_DIR, 0777);
    BuildPaths();
    LoadConfig();

    sceSysmoduleLoadModule(SCE_SYSMODULE_PGF);
    vita2d_init();
    vita2d_set_clear_color(RGBA8(0, 0, 0, 255));
    vita2d_set_vblank_wait(1);

    sFont = vita2d_load_default_pgf();
    for (int i = 0; i < 2; i++) {
        sTex[i] = vita2d_create_empty_texture_format(
            PORT_MAX_SCREEN_WIDTH, GBA_SCREEN_HEIGHT, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR);
        if (!sTex[i])
            return false;
    }
    ApplyVideoSettings();

    sAudioPort = sceAudioOutOpenPort(
        SCE_AUDIO_OUT_PORT_TYPE_MAIN, AUDIO_GRAIN, PORT_AUDIO_RATE, SCE_AUDIO_OUT_MODE_STEREO);
    if (sAudioPort >= 0) {
        int vol[2] = { SCE_AUDIO_VOLUME_0DB, SCE_AUDIO_VOLUME_0DB };
        sceAudioOutSetVolume(sAudioPort, SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH, vol);
        sAudioRead = 0;
        sAudioWrite = 0;
        sAudioUnderruns = 0;
        sAudioPaused = 0;
        sAudioRunning = 1;
        sAudioThread = sceKernelCreateThread("mf_audio", AudioThreadMain, 0x40, 0x10000, 0, 0x40000, NULL);
        if (sAudioThread < 0)
            sAudioThread = sceKernelCreateThread("mf_audio", AudioThreadMain, 0x40, 0x10000, 0, 0, NULL);
        if (sAudioThread >= 0)
            sceKernelStartThread(sAudioThread, 0, NULL);
    }

    sLastFrameUs = sceKernelGetProcessTimeWide();
    sPerfWindowStartUs = sLastFrameUs;
    ShowToast("START + SELECT: Menu de ajustes");
    return true;
}

void Port_HostShutdown(void)
{
    if (sAudioRunning) {
        sAudioRunning = 0;
        if (sAudioThread >= 0) {
            sceKernelWaitThreadEnd(sAudioThread, NULL, NULL);
            sceKernelDeleteThread(sAudioThread);
            sAudioThread = -1;
        }
    }
    if (sAudioPort >= 0) {
        sceAudioOutReleasePort(sAudioPort);
        sAudioPort = -1;
    }

    vita2d_wait_rendering_done();
    for (int i = 0; i < 2; i++) {
        if (sTex[i]) {
            vita2d_free_texture(sTex[i]);
            sTex[i] = NULL;
        }
    }
    if (sFont) {
        vita2d_free_pgf(sFont);
        sFont = NULL;
    }
    vita2d_fini();
}

static void DrawGameFrame(vita2d_texture* tex, int width, int height)
{
    float sx = (float)VITA_SCREEN_W / (float)width;
    float sy = (float)VITA_SCREEN_H / (float)height;
    float scale = sx < sy ? sx : sy;
    if (sIntegerScale && scale >= 1.0f)
        scale = floorf(scale);
    float dw = (float)width * scale;
    float dh = (float)height * scale;
    float dx = floorf(((float)VITA_SCREEN_W - dw) * 0.5f);
    float dy = floorf(((float)VITA_SCREEN_H - dh) * 0.5f);

    vita2d_draw_texture_part_scale(tex, dx, dy, 0.0f, 0.0f, (float)width, (float)height, scale, scale);
}

static void RunSettingsMenu(void)
{
    enum {
        ITEM_RESUME = 0,
        ITEM_ASPECT,
        ITEM_FILTER,
        ITEM_INTEGER,
        ITEM_LAYOUT,
        ITEM_ICONS,
        ITEM_FPS,
        ITEM_EXIT,
        ITEM_COUNT
    };

    int sel = 0;
    SceCtrlData pad;
    uint32_t prev = 0xFFFFFFFFu;
    bool changed = false;

    sAudioPaused = 1;
    __sync_synchronize();

    // Wait until START+SELECT are released before reading menu navigation
    for (;;) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if ((pad.buttons & (SCE_CTRL_START | SCE_CTRL_SELECT)) == 0)
            break;
        vita2d_start_drawing();
        vita2d_clear_screen();
        if (sTex[sLastDrawnTexIdx])
            DrawGameFrame(sTex[sLastDrawnTexIdx], sLastFrameW, sLastFrameH);
        vita2d_draw_rectangle(0, 0, VITA_SCREEN_W, VITA_SCREEN_H, RGBA8(6, 12, 22, 185));
        vita2d_end_drawing();
        vita2d_swap_buffers();
    }
    prev = pad.buttons;
    int prevStickY = 0;
    int prevStickX = 0;

    for (;;) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        uint32_t b = pad.buttons;
        uint32_t pressed = b & ~prev;
        prev = b;

        int stickY = (pad.ly < 64) ? -1 : (pad.ly > 192) ? 1 : 0;
        int stickX = (pad.lx < 64) ? -1 : (pad.lx > 192) ? 1 : 0;
        bool stickUp = (stickY == -1 && prevStickY != -1);
        bool stickDown = (stickY == 1 && prevStickY != 1);
        bool stickLeft = (stickX == -1 && prevStickX != -1);
        bool stickRight = (stickX == 1 && prevStickX != 1);
        prevStickY = stickY;
        prevStickX = stickX;

        if ((pressed & SCE_CTRL_UP) || stickUp)
            sel = (sel + ITEM_COUNT - 1) % ITEM_COUNT;
        if ((pressed & SCE_CTRL_DOWN) || stickDown)
            sel = (sel + 1) % ITEM_COUNT;

        // Close with Circle or START+SELECT
        if ((pressed & SCE_CTRL_CIRCLE) ||
            ((b & (SCE_CTRL_START | SCE_CTRL_SELECT)) == (SCE_CTRL_START | SCE_CTRL_SELECT) &&
             (pressed & (SCE_CTRL_START | SCE_CTRL_SELECT)))) {
            break;
        }

        int dir = 0;
        if ((pressed & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS)) || stickRight)
            dir = 1;
        else if ((pressed & SCE_CTRL_LEFT) || stickLeft)
            dir = -1;

        if (dir != 0) {
            if (sel == ITEM_RESUME && (pressed & SCE_CTRL_CROSS)) {
                break;
            } else if (sel == ITEM_ASPECT) {
                sAspectMode = (sAspectMode + ASPECT_COUNT + dir) % ASPECT_COUNT;
                ApplyVideoSettings();
                changed = true;
            } else if (sel == ITEM_FILTER) {
                sLinearFilter = !sLinearFilter;
                ApplyVideoSettings();
                changed = true;
            } else if (sel == ITEM_INTEGER) {
                sIntegerScale = !sIntegerScale;
                changed = true;
            } else if (sel == ITEM_LAYOUT) {
                sNintendoLayout = !sNintendoLayout;
                ApplyButtonIcons();
                changed = true;
            } else if (sel == ITEM_ICONS) {
                sVitaIcons = !sVitaIcons;
                ApplyButtonIcons();
                changed = true;
            } else if (sel == ITEM_FPS) {
                sShowPerfHud = !sShowPerfHud;
                changed = true;
            } else if (sel == ITEM_EXIT && (pressed & SCE_CTRL_CROSS)) {
                if (changed)
                    SaveConfig();
                Port_FlushSave();
                Port_RequestQuit();
                break;
            }
        }

        // Render dimmed frozen frame + cyber-blue Metroid menu panel
        vita2d_start_drawing();
        vita2d_clear_screen();
        if (sTex[sLastDrawnTexIdx])
            DrawGameFrame(sTex[sLastDrawnTexIdx], sLastFrameW, sLastFrameH);
        vita2d_draw_rectangle(0, 0, VITA_SCREEN_W, VITA_SCREEN_H, RGBA8(6, 12, 22, 190));

        const float px = 140.0f, py = 46.0f, pw = 680.0f, ph = 452.0f;
        // Panel border & background
        vita2d_draw_rectangle(px - 2.0f, py - 2.0f, pw + 4.0f, ph + 4.0f, RGBA8(50, 175, 240, 220));
        vita2d_draw_rectangle(px, py, pw, ph, RGBA8(10, 20, 36, 245));
        vita2d_draw_rectangle(px, py, pw, 54.0f, RGBA8(18, 42, 74, 255));

        if (sFont) {
            vita2d_pgf_draw_textf(sFont, (int)px + 24, (int)py + 35, RGBA8(120, 225, 255, 255), 1.15f,
                                  "Metroid Fusion (%s)  -  Ajustes", Port_RomRegionName());

            const char* labels[ITEM_COUNT] = {
                "Reanudar juego",
                "Pantalla / Aspecto",
                "Filtro de video",
                "Escala entera (Pixel)",
                "Esquema de botones",
                "Iconos de botones",
                "Mostrar HUD de FPS",
                "Guardar y salir del juego",
            };
            const char* values[ITEM_COUNT] = {
                "",
                AspectLabel(sAspectMode),
                sLinearFilter ? "Suave (Linear)" : "Nitido (Point)",
                sIntegerScale ? "Activado (3x)" : "Pantalla completa",
                sNintendoLayout ? "GBA (O=A / X=B)" : "PS (X=A / []=B)",
                sVitaIcons ? "PS Vita" : "GBA Original",
                sShowPerfHud ? "Activado" : "Oculto",
                "",
            };

            for (int i = 0; i < ITEM_COUNT; i++) {
                float ry = py + 86.0f + (float)i * 41.0f;
                bool active = (i == sel);
                if (active) {
                    vita2d_draw_rectangle(px + 14.0f, ry - 25.0f, pw - 28.0f, 34.0f, RGBA8(35, 110, 175, 220));
                }
                unsigned int colLabel = active ? RGBA8(255, 255, 255, 255) : RGBA8(205, 220, 235, 255);
                unsigned int colVal = active ? RGBA8(255, 235, 130, 255) : RGBA8(120, 205, 245, 255);
                if (i == ITEM_EXIT)
                    colLabel = active ? RGBA8(255, 180, 180, 255) : RGBA8(235, 120, 120, 255);

                vita2d_pgf_draw_text(sFont, (int)px + 30, (int)ry, colLabel, 0.95f, labels[i]);
                if (values[i][0]) {
                    char vbuf[64];
                    snprintf(vbuf, sizeof(vbuf), active ? "< %s >" : "%s", values[i]);
                    int vw = vita2d_pgf_text_width(sFont, 0.92f, vbuf);
                    vita2d_pgf_draw_text(sFont, (int)(px + pw - 30.0f) - vw, (int)ry, colVal, 0.92f, vbuf);
                }
            }

            vita2d_draw_rectangle(px, py + ph - 40.0f, pw, 40.0f, RGBA8(14, 28, 50, 255));
            vita2d_pgf_draw_text(sFont, (int)px + 24, (int)(py + ph - 14.0f), RGBA8(165, 195, 220, 255), 0.80f,
                                 "[Arriba/Abajo] Navegar   [Izq/Der/X] Cambiar   [O] Volver");
        }

        vita2d_end_drawing();
        vita2d_swap_buffers();
    }

    if (changed)
        SaveConfig();

    // Reset ring buffer & timing so audio/FPS resume cleanly without stutter
    sAudioRead = sAudioWrite;
    sAudioPaused = 0;
    __sync_synchronize();
    sLastFrameUs = sceKernelGetProcessTimeWide();
    sPerfWindowStartUs = sLastFrameUs;
    sPerfFrames = 0;
    sPerfSumUs = 0;
    sWaitRelease = true;
}

static bool ShowRomErrorScreen(const char* detail)
{
    SceCtrlData pad;
    uint32_t prev = 0xFFFFFFFFu;

    for (;;) {
        vita2d_start_drawing();
        vita2d_clear_screen();
        if (sFont) {
            vita2d_pgf_draw_textf(sFont, 48, 80, RGBA8(80, 210, 255, 255), 1.35f,
                                  "Metroid Fusion Recomp (%s) - PS Vita", Port_RomRegionName());
            vita2d_pgf_draw_textf(sFont, 48, 150, RGBA8(255, 110, 110, 255), 1.05f,
                                  "Error de ROM: %s", detail ? detail : "Archivo no encontrado");
            vita2d_pgf_draw_textf(sFont, 48, 220, RGBA8(240, 240, 240, 255), 1.0f,
                                  "Coloca tu ROM %s en:", Port_RomRegionName());
            vita2d_pgf_draw_textf(sFont, 48, 258, RGBA8(255, 230, 120, 255), 1.05f,
                                  "  %s", sRomPath);
            vita2d_pgf_draw_textf(sFont, 48, 325, RGBA8(190, 190, 190, 255), 0.9f,
                                  "SHA-1 esperado: %s", Port_RomExpectedSha1());
            vita2d_pgf_draw_text(sFont, 48, 430, RGBA8(140, 255, 160, 255), 1.0f,
                                 "[X] Reintentar     [O] Salir");
        }
        vita2d_end_drawing();
        vita2d_swap_buffers();

        sceCtrlPeekBufferPositive(0, &pad, 1);
        uint32_t pressed = pad.buttons & ~prev;
        prev = pad.buttons;
        if (pressed & SCE_CTRL_CROSS)
            return true;
        if (pressed & SCE_CTRL_CIRCLE)
            return false;
    }
}

static uint8_t* ReadFileAlloc(const char* path, size_t* outSize)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len <= 0) {
        fclose(f);
        return NULL;
    }
    uint8_t* buf = (uint8_t*)malloc((size_t)len);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    *outSize = (size_t)len;
    return buf;
}

uint8_t* Port_HostLoadRom(size_t* size, const char* error)
{
    if (error) {
        if (!ShowRomErrorScreen(error))
            return NULL;
    }

    for (;;) {
        const char* candidates[2] = {
            sRomPath,
            DATA_DIR "/rom.gba",
        };
        for (int i = 0; i < 2; i++) {
            uint8_t* rom = ReadFileAlloc(candidates[i], size);
            if (rom)
                return rom;
        }
        if (!ShowRomErrorScreen("No se encontro la ROM en ux0:data/metroid_fusion/"))
            return NULL;
    }
}

void Port_HostRomAccepted(const uint8_t* rom, size_t size)
{
    (void)rom;
    (void)size;
    memcpy(sOrigATop, sCharactersGfx + GLYPH_A_TOP_OFF, 64);
    memcpy(sOrigABot, sCharactersGfx + GLYPH_A_BOT_OFF, 64);
    memcpy(sOrigBTop, sCharactersGfx + GLYPH_B_TOP_OFF, 64);
    memcpy(sOrigBBot, sCharactersGfx + GLYPH_B_BOT_OFF, 64);
    sOrigGlyphsSaved = true;
    ApplyButtonIcons();
}

void Port_HostLoadSave(uint8_t* data, size_t size)
{
    SceUID fd = sceIoOpen(sSavePath, SCE_O_RDONLY, 0);
    if (fd < 0)
        return;
    (void)sceIoRead(fd, data, (SceSize)size);
    sceIoClose(fd);
}

void Port_HostWriteSave(const uint8_t* data, size_t size)
{
    SceUID fd = sceIoOpen(sSavePath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (fd < 0) {
        ShowToast("Error al guardar partida");
        return;
    }
    int written = sceIoWrite(fd, data, (SceSize)size);
    sceIoClose(fd);
    if (written == (int)size) {
        if (Port_FrameCount() > 120)
            ShowToast("Partida guardada");
    } else {
        ShowToast("Error de escritura al guardar");
    }
}

static void UpdatePerfStats(void)
{
    uint64_t now = sceKernelGetProcessTimeWide();
    uint64_t dt = now - sLastFrameUs;
    sLastFrameUs = now;

    // Detect resume from PS Vita sleep mode / LiveArea suspend (>0.5s gap):
    // re-apply clocks and reset audio ring / FPS window cleanly.
    if (dt > 500000ULL) {
        scePowerSetArmClockFrequency(444);
        scePowerSetBusClockFrequency(222);
        scePowerSetGpuClockFrequency(222);
        scePowerSetGpuXbarClockFrequency(166);
        sAudioRead = sAudioWrite;
        __sync_synchronize();
        sPerfWindowStartUs = now;
        sPerfFrames = 0;
        sPerfSumUs = 0;
        return;
    }

    sPerfFrames++;
    sPerfSumUs += dt;

    uint64_t windowUs = now - sPerfWindowStartUs;
    if (windowUs >= 1000000ULL) {
        sHudFps = (float)sPerfFrames * 1000000.0f / (float)windowUs;
        sHudAvgMs = (float)sPerfSumUs / (float)sPerfFrames / 1000.0f;
        sHudUnderruns = sAudioUnderruns;
        sPerfWindowStartUs = now;
        sPerfFrames = 0;
        sPerfSumUs = 0;
    }
}

bool Port_HostPresent(const uint32_t* abgr, int width, int height)
{
    UpdatePerfStats();

    sLastDrawnTexIdx = sTexIdx;
    sLastFrameW = width;
    sLastFrameH = height;
    vita2d_texture* tex = sTex[sTexIdx];
    sTexIdx ^= 1;

    uint8_t* dst = (uint8_t*)vita2d_texture_get_datap(tex);
    const unsigned int stride = vita2d_texture_get_stride(tex);
    const size_t rowBytes = (size_t)width * sizeof(uint32_t);
    for (int y = 0; y < height; y++)
        memcpy(dst + (size_t)y * stride, abgr + (size_t)y * width, rowBytes);

    vita2d_start_drawing();
    vita2d_clear_screen();
    DrawGameFrame(tex, width, height);

    if (sFont && sShowPerfHud) {
        char hud[64];
        snprintf(hud, sizeof(hud), "%.1f FPS (%.1fms) | ur:%u",
                 sHudFps, sHudAvgMs, (unsigned)sHudUnderruns);
        int hw = vita2d_pgf_text_width(sFont, 0.72f, hud);
        vita2d_draw_rectangle(8.0f, 6.0f, (float)(hw + 16), 22.0f, RGBA8(0, 0, 0, 160));
        unsigned int col = (sHudFps >= 58.0f) ? RGBA8(130, 255, 150, 255) : RGBA8(255, 190, 90, 255);
        vita2d_pgf_draw_text(sFont, 16, 22, col, 0.72f, hud);
    }

    if (sFont && sToast[0] && sceKernelGetProcessTimeWide() < sToastUntilUs) {
        int tw = vita2d_pgf_text_width(sFont, 0.85f, sToast);
        vita2d_draw_rectangle(16.0f, (float)(VITA_SCREEN_H - 42), (float)(tw + 24), 30.0f, RGBA8(0, 0, 0, 180));
        vita2d_pgf_draw_text(sFont, 28, VITA_SCREEN_H - 20, RGBA8(240, 245, 255, 255), 0.85f, sToast);
    }

    vita2d_end_drawing();
    vita2d_swap_buffers();

    if (sMenuRequested) {
        sMenuRequested = false;
        RunSettingsMenu();
    }
    return !Port_QuitRequested();
}

uint16_t Port_HostPollKeys(void)
{
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(0, &pad, 1);

    const uint32_t b = pad.buttons;
    const uint32_t pressed = b & ~sPrevButtons;
    sPrevButtons = b;

    if (sWaitRelease) {
        if ((b & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_SQUARE | SCE_CTRL_TRIANGLE |
                  SCE_CTRL_START | SCE_CTRL_SELECT)) == 0)
            sWaitRelease = false;
        return 0;
    }

    // Open Settings Menu: START + SELECT
    if ((b & (SCE_CTRL_START | SCE_CTRL_SELECT)) == (SCE_CTRL_START | SCE_CTRL_SELECT) &&
        (pressed & (SCE_CTRL_START | SCE_CTRL_SELECT))) {
        sSelectComboUsed = true;
        sMenuRequested = true;
        return 0;
    }

    // Quick hotkeys while holding SELECT
    if (b & SCE_CTRL_SELECT) {
        if (pressed & SCE_CTRL_LTRIGGER) {
            sSelectComboUsed = true;
            sAspectMode = (sAspectMode + 1) % ASPECT_COUNT;
            ApplyVideoSettings();
            SaveConfig();
            ShowToast("Pantalla: %s", AspectLabel(sAspectMode));
        } else if (pressed & SCE_CTRL_RTRIGGER) {
            sSelectComboUsed = true;
            sLinearFilter = !sLinearFilter;
            ApplyVideoSettings();
            SaveConfig();
            ShowToast(sLinearFilter ? "Filtro: Suave (Linear)" : "Filtro: Nitido (Point)");
        } else if (pressed & SCE_CTRL_TRIANGLE) {
            sSelectComboUsed = true;
            sNintendoLayout = !sNintendoLayout;
            ApplyButtonIcons();
            SaveConfig();
            ShowToast(sNintendoLayout ? "Botones: O=A / X=B" : "Botones: X=A / []=B");
        } else if (pressed & SCE_CTRL_DOWN) {
            sSelectComboUsed = true;
            sShowPerfHud = !sShowPerfHud;
            SaveConfig();
            ShowToast(sShowPerfHud ? "HUD FPS: Activado" : "HUD FPS: Oculto");
        }
    } else {
        sSelectComboUsed = false;
    }

    uint16_t keys = 0;

    // D-Pad + Left Analog Stick
    if ((b & SCE_CTRL_UP) || pad.ly < 88)
        keys |= PORT_KEY_UP;
    if ((b & SCE_CTRL_DOWN) || pad.ly > 168)
        keys |= PORT_KEY_DOWN;
    if ((b & SCE_CTRL_LEFT) || pad.lx < 88)
        keys |= PORT_KEY_LEFT;
    if ((b & SCE_CTRL_RIGHT) || pad.lx > 168)
        keys |= PORT_KEY_RIGHT;

    // Face buttons
    if (sNintendoLayout) {
        if (b & SCE_CTRL_CIRCLE)
            keys |= PORT_KEY_A;
        if (b & (SCE_CTRL_CROSS | SCE_CTRL_SQUARE))
            keys |= PORT_KEY_B;
    } else {
        if (b & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE))
            keys |= PORT_KEY_A;
        if (b & SCE_CTRL_SQUARE)
            keys |= PORT_KEY_B;
    }

    // Shoulders & Start/Select
    if (!sSelectComboUsed) {
        if (b & SCE_CTRL_LTRIGGER)
            keys |= PORT_KEY_L;
        if (b & SCE_CTRL_RTRIGGER)
            keys |= PORT_KEY_R;
        if (b & SCE_CTRL_SELECT)
            keys |= PORT_KEY_SELECT;
    }
    if (b & SCE_CTRL_START)
        keys |= PORT_KEY_START;

    return keys;
}

void Port_HostQueueAudio(const int16_t* samples, int frames)
{
    if (!sAudioRunning || sAudioPaused || frames <= 0)
        return;

    uint32_t r = sAudioRead;
    uint32_t w = sAudioWrite;
    __sync_synchronize();
    uint32_t buffered = w - r;

    int outFrames = frames;
    if (buffered > AUDIO_MAX_BUFFERED)
        outFrames = frames - 16;
    else if (buffered > AUDIO_TARGET_BUFFERED)
        outFrames = frames - 4;
    if (outFrames <= 0)
        return;

    uint32_t freeSpace = AUDIO_RING_FRAMES - buffered;
    uint32_t toWrite = (uint32_t)outFrames < freeSpace ? (uint32_t)outFrames : freeSpace;
    for (uint32_t i = 0; i < toWrite; i++) {
        uint32_t srcIdx = (toWrite == (uint32_t)frames) ? i : (i * (uint32_t)frames) / toWrite;
        uint32_t idx = (w + i) & AUDIO_RING_MASK;
        sAudioRing[idx * 2 + 0] = samples[srcIdx * 2 + 0];
        sAudioRing[idx * 2 + 1] = samples[srcIdx * 2 + 1];
    }
    __sync_synchronize();
    sAudioWrite = w + toWrite;
}

void Port_HostWaitFrame(void)
{
}

void Port_HostRumble(float low, float high, float pulse, int pulseMs)
{
    (void)low;
    (void)high;
    (void)pulse;
    (void)pulseMs;
}

void Port_HostFrameBoundary(void)
{
}

int main(int argc, char** argv)
{
    int rc = Port_Main(argc, argv);
    sceKernelExitProcess(rc);
    return rc;
}
