<p align="center">
  <img src="docs/images/logo.jpg" alt="Metroid Fusion PS Vita Port" width="80%">
</p>

<h1 align="center">metroid-fs-vita</h1>

<p align="center">
  <b>Port nativo de <i>Metroid Fusion</i> para PlayStation Vita a 60 FPS constantes.</b><br>
  Sin emulador ni BIOS: compilado nativamente en C para ARMv7 con soporte <b>Widescreen 16:9</b>, menú de ajustes integrado e íconos dinámicos de PS Vita.
</p>

<p align="center">
  <a href="https://github.com/martir5913/metroid-fs-vita/releases/latest"><img src="https://img.shields.io/badge/PS%20Vita-Download%20VPK-blue" alt="Download VPK"></a>
  <img src="https://img.shields.io/badge/region-EU%20(ES%2FEN%2FFR%2FDE%2FIT)%20%7C%20US-green" alt="Regions">
  <img src="https://img.shields.io/badge/built%20with-C%20%2B%20VitaSDK%20%2B%20libvita2d-orange" alt="VitaSDK">
  <img src="https://img.shields.io/badge/license-MIT%20%2F%20GPL--3.0-lightgrey" alt="License">
</p>

---

## ✨ Acerca de este port

**metroid-fs-vita** lleva *Metroid Fusion* (GBA) de forma nativa a **PlayStation Vita**, tomando como base el trabajo de recompilación nativa de [**kalasyan/metroid-fs-recomp**](https://github.com/kalasyan/metroid-fs-recomp) y la descompilación [**metroidret/mf**](https://github.com/metroidret/mf).

El motor completo del juego se compila directamente a código nativo ARMv7 con **VitaSDK**, aprovechando los múltiples núcleos y la GPU de la consola. **Este repositorio no incluye ningún archivo ni dato propietario de Nintendo**: los gráficos, audio, textos y mapas se leen en tiempo de ejecución desde **tu propia copia original de la ROM**.

---

## 🎮 Características en PlayStation Vita

- ⚡ **60 FPS constantes en hardware real:** Renderizado PPU por software (*VirtuaPPU*) paralelizado en los **3 núcleos Cortex-A9** (`CPU 0/1/2`), compilado con `-O3 -mcpu=cortex-a9 -mfpu=neon` y sin sobrecarga de TLS emulado.
- 🖥️ **Widescreen nativo 16:9 (`284×160`):** Aprovecha toda la pantalla `960×544` de la PS Vita, con modos adicionales `16:10` (`256×160`) y `3:2 Original` (`240×160`). Los menús, mapas y cinemáticas se mantienen centrados correctamente.
- 🎨 **Video acelerado por GPU (`libvita2d`):** Texturas `ABGR8888` con doble buffer, VSync, filtro seleccionable (**Suave Linear** / **Nítido Point**) y opción de **Escala entera (3x)**.
- 🔊 **Audio 48 kHz estéreo limpio (`sceAudioOut`):** Motor de sonido original traducido a C corriendo en un hilo dedicado con doble buffer DMA sin cortes ni distorsión.
- ⚙️ **Menú de Ajustes integrado (`START + SELECT`):** Pausa el juego y permite configurar relación de aspecto, filtro, escala entera, esquema de botones, íconos y HUD de FPS en tiempo real, guardando tus preferencias en `ux0:data/metroid_fusion/vita_config.ini`.
- 🎯 **Íconos de botones de PS Vita (`×`, `□`, `○`) dinámicos:** Reemplaza en memoria (sin modificar tu ROM) los íconos de `(A)` y `(B)` en los diálogos y tutoriales por glifos pixel-art de PS Vita acordes al esquema de botones elegido (con opción de volver a los íconos originales de GBA).
- 💾 **Guardado nativo SRAM automático:** Guarda, copia y borra partidas automáticamente en `ux0:data/metroid_fusion/mf_eu.sav` (o `mf_us.sav`).
- 🌍 **Soporte EU y US:** La versión europea conserva los **5 idiomas originales** (Español, Inglés, Francés, Alemán e Italiano).

---

## ⚖️ Aviso legal y gestión de la ROM

> **IMPORTANTE:** Este proyecto, su código fuente y sus *releases* (`.vpk`) **NO contienen ninguna ROM ni material con derechos de autor de Nintendo**.
> Para jugar debes utilizar **una copia legalmente obtenida / volcada (*dump*) de tu propio cartucho original de *Metroid Fusion* (GBA)**.

Cada compilación valida la ROM al arrancar mediante su hash **SHA-1**:

| Región | Ruta requerida en tu PS Vita | SHA-1 esperado |
|---|---|---|
| **EU** *(Recomendada — incluye Español)* | `ux0:data/metroid_fusion/mf_eu.gba` | `cc46d54b70c1ee38c856ee6e58ec712136763389` |
| **US** | `ux0:data/metroid_fusion/mf_us.gba` | `ca33f4348c2c05dd330d37b97e2c5a69531dfe87` |

*(Si la ROM falta o el SHA-1 no coincide, la aplicación mostrará un aviso en pantalla indicando la ruta exacta y el hash requerido).*

---

## 🚀 Instalación en PlayStation Vita

### Requisitos previos
- PlayStation Vita con **HENkaku / Enso**.
- **VitaShell** para instalar el `.vpk` y transferir tu ROM (por FTP o USB).

### Pasos
1. Descarga `metroid_fusion_eu.vpk` desde [**Releases**](https://github.com/martir5913/metroid-fs-vita/releases/latest) (o compílalo siguiendo la guía de abajo).
2. Transfiere el `.vpk` a tu PS Vita e instálalo desde **VitaShell**.
3. Crea la carpeta `ux0:data/metroid_fusion/` *(también se crea automáticamente la primera vez que abres la burbuja)*.
4. Copia el volcado de tu copia original renombrado a:
   - **Versión Europea:** `ux0:data/metroid_fusion/mf_eu.gba`
   - **Versión Americana:** `ux0:data/metroid_fusion/mf_us.gba`
5. Abre la burbuja **Metroid Fusion** desde LiveArea.

### Archivos generados en `ux0:`
- **ROM del usuario:** `ux0:data/metroid_fusion/mf_eu.gba` *(o `mf_us.gba`)*
- **Partidas guardadas (SRAM 64 KB):** `ux0:data/metroid_fusion/mf_eu.sav` *(o `mf_us.sav`)*
- **Configuración del port:** `ux0:data/metroid_fusion/vita_config.ini`

---

## 🕹️ Controles y atajos

### En juego
| Acción (GBA) | Esquema PS *(por defecto)* | Esquema GBA *(opcional en Ajustes)* |
|---|---|---|
| **Dirección** | Cruceta o Stick izquierdo | Cruceta o Stick izquierdo |
| **A (Saltar / Aceptar)** | `×` (o `○`) | `○` |
| **B (Disparar / Cancelar)** | `□` | `×` (o `□`) |
| **L (Apuntar en diagonal)** | `L` | `L` |
| **R (Misiles / Bombas de energía)** | `R` | `R` |
| **Start (Mapa / Pausa)** | `START` | `START` |
| **Select** | `SELECT` | `SELECT` |

### Menú de ajustes y atajos rápidos
| Combinación | Función |
|---|---|
| **`START + SELECT`** | Abrir / cerrar el **Menú de Ajustes** |
| **`SELECT + L`** | Cambiar relación de aspecto (`16:9` → `16:10` → `3:2`) |
| **`SELECT + R`** | Alternar filtro de video (`Suave Linear` ↔ `Nítido Point`) |
| **`SELECT + △`** | Alternar esquema de botones e íconos (`PS` ↔ `GBA`) |
| **`SELECT + Abajo`** | Mostrar / ocultar HUD de FPS |

---

## 🔨 Compilar desde el código fuente

### Requisitos (Linux / WSL2)
- [**VitaSDK**](https://vitasdk.org/) configurado en `$VITASDK` y `$PATH`
- Dependencias vía `vdpm`:
  ```bash
  vdpm install libvita2d libpng libjpeg-turbo freetype zlib
  ```
- `cmake`, `make` y `python3`

### Compilar el `.vpk` para PS Vita
No necesitas la ROM para compilar:

```bash
# Compilación Europea (EU — Español, Inglés, Francés, Alemán, Italiano)
cmake -B build_vita_eu \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DMF_REGION=eu \
  -DMF_HOST=vita

cmake --build build_vita_eu -j"$(nproc)"
```

El instalador se genera en `build_vita_eu/metroid_fusion_eu.vpk` (y el binario en `build_vita_eu/eboot.bin`).
Para la versión americana usa `-DMF_REGION=us`.

*(El soporte original de PC y Android de `kalasyan/metroid-fs-recomp` se mantiene intacto en el repositorio mediante `-DMF_HOST=sdl` o `-DMF_HOST=headless`).*

---

## 🙏 Créditos y licencias

- **Proyecto base y capa de recompilación (`metroid-fs-recomp` / `metroid-zm-recomp`):** [**kalasyan**](https://github.com/kalasyan/metroid-fs-recomp) — Licencia **GPL-3.0** ([port/LICENSE](port/LICENSE)).
- **Descompilación original de Metroid Fusion:** [**metroidret/mf**](https://github.com/metroidret/mf) ([Discord](https://discord.gg/2MGB9Xbr9y)) — Licencia **MIT** ([LICENSE](LICENSE)).
- **PPU por software (*VirtuaPPU*):** [**Project Picori**](https://github.com/999sian/tmc) / Mathéo Vignaud — Licencia **GPL-3.0**.
- **Toolchain y gráficos de PS Vita:** [**VitaSDK**](https://vitasdk.org/) y [**libvita2d**](https://github.com/xerpi/libvita2d) (xerpi).

*Metroid Fusion* es una marca registrada de Nintendo. *PlayStation Vita* es una marca registrada de Sony Interactive Entertainment. Este proyecto no está afiliado a Nintendo ni a Sony y no distribuye datos de juegos con derechos de autor.
