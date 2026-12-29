<p align="center">
  <img src="port/vita/bg.png" alt="Metroid Fusion PS Vita" width="80%">
</p>

<h1 align="center">metroid-fs-vita</h1>

<p align="center">
  <b>Native <i>Metroid Fusion</i> port for PlayStation Vita running at a locked 60 FPS.</b><br>
  No emulator and no BIOS required: the decompiled C codebase compiled natively for ARMv7 with <b>16:9 widescreen</b>, an in-game settings menu, and dynamic PS Vita button prompts.
</p>

<p align="center">
  <a href="https://github.com/martir5913/metroid-fs-vita/releases/latest"><img src="https://img.shields.io/badge/PS%20Vita-Download%20VPK-blue" alt="Download VPK"></a>
  <img src="https://img.shields.io/badge/region-EU%20(EN%2FFR%2FDE%2FES%2FIT)%20%7C%20US-green" alt="Regions">
  <img src="https://img.shields.io/badge/built%20with-C%20%2B%20VitaSDK%20%2B%20libvita2d-orange" alt="VitaSDK">
  <img src="https://img.shields.io/badge/license-MIT%20%2F%20GPL--3.0-lightgrey" alt="License">
</p>

---

## Overview

**metroid-fs-vita** is a native **PlayStation Vita** port of *Metroid Fusion* (GBA), built on top of [**kalasyan/metroid-fs-recomp**](https://github.com/kalasyan/metroid-fs-recomp) and the [**metroidret/mf**](https://github.com/metroidret/mf) decompilation.

The game logic, audio engine, and software PPU are compiled natively to ARMv7 using **VitaSDK**, taking advantage of the PS Vita's multi-core CPU and GPU. **This repository contains no copyrighted Nintendo assets or game data**: graphics, audio, text, and maps are loaded at runtime from **your own original ROM dump**.

---

## Features

- **Locked 60 FPS on real hardware:** Parallelized software PPU (*VirtuaPPU*) rendering across all **3 Cortex-A9 user cores** (`CPU 0/1/2`), compiled with `-O3 -mcpu=cortex-a9 -mfpu=neon` and zero emulated TLS overhead.
- **Native 16:9 widescreen (`284x160`):** Fills the PS Vita's `960x544` display, with additional `16:10` (`256x160`) and original `3:2` (`240x160`) aspect modes. Menus, maps, and cutscenes stay properly centered.
- **GPU-accelerated presentation (`libvita2d`):** Double-buffered `ABGR8888` textures with VSync, selectable **Linear (Smooth)** or **Point (Sharp)** filtering, and optional **3x Integer Scaling**.
- **Clean 48 kHz stereo audio (`sceAudioOut`):** Original sound engine translated to C running on a dedicated audio thread with double-buffered DMA.
- **Built-in Settings Menu (`START + SELECT`):** Pauses gameplay cleanly to configure aspect ratio, video filter, integer scaling, button layout, button prompt icons, and FPS HUD, automatically saved to `ux0:data/metroid_fusion/vita_config.ini`.
- **Dynamic PS Vita button prompts (`Cross`, `Square`, `Circle`):** Patches the in-game `(A)` and `(B)` text glyphs in RAM (without modifying your ROM) to match your selected PS Vita button layout, with an option to switch back to the original GBA icons.
- **Automatic native SRAM saving:** Automatically persists saves (saving, copying, and deleting slots) to `ux0:data/metroid_fusion/mf_eu.sav` (or `mf_us.sav`).
- **EU and US builds:** The European build preserves all five original languages (English, French, German, Spanish, and Italian).

---

## Legal Notice & ROM Requirements

> **IMPORTANT:** This repository, its source code, and its releases (`.vpk`) **do NOT include any ROM or copyrighted Nintendo game data**.
> You must provide **a legally obtained dump of your own original *Metroid Fusion* (GBA) cartridge**.

Each build verifies the ROM at startup using its **SHA-1** checksum:

| Region | Required path on PS Vita | Expected SHA-1 |
|---|---|---|
| **EU** *(Recommended — 5 languages)* | `ux0:data/metroid_fusion/mf_eu.gba` | `cc46d54b70c1ee38c856ee6e58ec712136763389` |
| **US** | `ux0:data/metroid_fusion/mf_us.gba` | `ca33f4348c2c05dd330d37b97e2c5a69531dfe87` |

If the file is missing or its SHA-1 does not match, an on-screen prompt will display the expected path and checksum.

---

## Installation (PS Vita)

### Prerequisites
- A PlayStation Vita running **HENkaku / Enso**.
- **VitaShell** (for installing the `.vpk` and transferring your ROM over FTP or USB).

### Steps
1. Download `MetroidFusion-Vita-v1.0.0-EU.vpk` *(or `MetroidFusion-Vita-v1.0.0-US.vpk`)* from [**Releases**](https://github.com/martir5913/metroid-fs-vita/releases/latest) (or build it from source below).
2. Transfer the `.vpk` to your PS Vita and install it via **VitaShell**.
3. Create the folder `ux0:data/metroid_fusion/` *(it is also created automatically on first launch)*.
4. Copy your legally dumped ROM to:
   - **EU build:** `ux0:data/metroid_fusion/mf_eu.gba`
   - **US build:** `ux0:data/metroid_fusion/mf_us.gba`
5. Launch **Metroid Fusion** from the LiveArea.

### Storage Paths (`ux0:`)
- **ROM:** `ux0:data/metroid_fusion/mf_eu.gba` *(or `mf_us.gba`)*
- **Save file (64 KB SRAM):** `ux0:data/metroid_fusion/mf_eu.sav` *(or `mf_us.sav`)*
- **Settings:** `ux0:data/metroid_fusion/vita_config.ini`

---

## Controls & Shortcuts

### Gameplay
| GBA Action | PS Layout *(default)* | GBA Layout *(optional in Settings)* |
|---|---|---|
| **Movement** | D-Pad or Left Analog Stick | D-Pad or Left Analog Stick |
| **A (Jump / Confirm)** | `Cross` (or `Circle`) | `Circle` |
| **B (Shoot / Cancel)** | `Square` | `Cross` (or `Square`) |
| **L (Aim diagonally)** | `L` | `L` |
| **R (Missiles / Power Bombs)** | `R` | `R` |
| **Start (Map / Pause)** | `START` | `START` |
| **Select** | `SELECT` | `SELECT` |

### Settings Menu & Quick Hotkeys
| Shortcut | Action |
|---|---|
| **`START + SELECT`** | Open / close the **Settings Menu** |
| **`SELECT + L`** | Cycle aspect ratio (`16:9` -> `16:10` -> `3:2`) |
| **`SELECT + R`** | Toggle video filter (`Linear` / `Point`) |
| **`SELECT + Triangle`** | Toggle button layout & prompt icons (`PS` / `GBA`) |
| **`SELECT + Down`** | Toggle FPS HUD |

---

## Building from Source

### Requirements (Linux / WSL2)
- [**VitaSDK**](https://vitasdk.org/) installed with `$VITASDK` and `$VITASDK/bin` in your `PATH`
- Required VitaSDK packages via `vdpm`:
  ```bash
  vdpm install libvita2d libpng libjpeg-turbo freetype zlib
  ```
- `cmake`, `make`, and `python3`

### Build the PS Vita `.vpk`
No ROM is needed to build:

```bash
# European build (EU — EN/FR/DE/ES/IT)
cmake -B build_vita_eu \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DMF_REGION=eu \
  -DMF_HOST=vita

cmake --build build_vita_eu -j"$(nproc)"
```

The packaged installer is written to `build_vita_eu/MetroidFusion-Vita-v1.0.0-EU.vpk` (and the executable to `build_vita_eu/eboot.bin`).
To build the US version, pass `-DMF_REGION=us`.

Upstream PC and Android targets from `kalasyan/metroid-fs-recomp` remain intact via `-DMF_HOST=sdl` or `-DMF_HOST=headless`.

---

## Credits & Licenses

- **Upstream native recompilation & port layer (`metroid-fs-recomp` / `metroid-zm-recomp`):** [**kalasyan**](https://github.com/kalasyan/metroid-fs-recomp) — **GPL-3.0** ([port/LICENSE](port/LICENSE)).
- **Metroid Fusion decompilation:** [**metroidret/mf**](https://github.com/metroidret/mf) ([Discord](https://discord.gg/2MGB9Xbr9y)) — **MIT** ([LICENSE](LICENSE)).
- **Software PPU (*VirtuaPPU*):** [**Project Picori**](https://github.com/999sian/tmc) / Mathéo Vignaud — **GPL-3.0**.
- **PS Vita toolchain & 2D graphics library:** [**VitaSDK**](https://vitasdk.org/) and [**libvita2d**](https://github.com/xerpi/libvita2d) (xerpi).

*Metroid Fusion* is a trademark of Nintendo. *PlayStation Vita* is a trademark of Sony Interactive Entertainment. This project is not affiliated with Nintendo or Sony and does not distribute any copyrighted game data.
