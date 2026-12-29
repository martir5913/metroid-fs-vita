<p align="center">
  <img src="docs/images/logo.jpg" alt="Metroid Fusion Recomp logo" width="80%">
</p>

<h1 align="center">metroid-fs-recomp (PS Vita Port)</h1>

<p align="center">
  <b>Metroid Fusion corriendo de forma nativa en PlayStation Vita a 60 FPS constantes.</b><br>
  Sin emulador ni BIOS: el código C de la descompilación compilado nativamente para ARMv7 con soporte <b>Widescreen 16:9</b>, menú de ajustes integrado e íconos dinámicos de PS Vita.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-PS%20Vita%20%7C%20Android%20%7C%20PC-blue" alt="Platforms">
  <img src="https://img.shields.io/badge/region-EU%20(ES%2FEN%2FFR%2FDE%2FIT)%20%7C%20US-green" alt="Regions">
  <img src="https://img.shields.io/badge/built%20with-C%20%2B%20VitaSDK%20%2B%20libvita2d-orange" alt="VitaSDK">
  <img src="https://img.shields.io/badge/license-MIT%20%2F%20GPL--3.0-lightgrey" alt="License">
</p>

---

## ✨ ¿Qué es este proyecto?

Este repositorio es un **fork para PlayStation Vita** de [**kalasyan/metroid-fs-recomp**](https://github.com/kalasyan/metroid-fs-recomp), basado en la descompilación de *Metroid Fusion* (GBA) [**metroidret/mf**](https://github.com/metroidret/mf).

El código del juego se compila de forma nativa a ARMv7 para el hardware de la PS Vita mediante **VitaSDK**. **No incluye ningún archivo ni dato propietario de Nintendo**: los gráficos, música, textos y mapas se cargan en tiempo de ejecución desde **tu propia copia original de la ROM**.

---

## 🎮 Características del port de PS Vita

- ⚡ **60 FPS constantes en hardware real:** Renderizado de la PPU por software (*VirtuaPPU*) paralelizado en los **3 núcleos Cortex-A9** de la PS Vita (`CPU 0/1/2`), compilado con optimizaciones `-O3 -mcpu=cortex-a9 -mfpu=neon` y sin sobrecarga de TLS emulado.
- 🖥️ **Widescreen nativo 16:9 (`284×160`):** Aprovecha la pantalla completa `960×544` de la PS Vita con soporte adicional para `16:10` (`256×160`) y `3:2 Original` (`240×160`). Los menús, mapas y cinemáticas se mantienen centrados correctamente.
- 🎨 **Video acelerado por GPU (`libvita2d`):** Texturas `ABGR8888` con doble buffer, VSync, filtro seleccionable (**Suave Linear** / **Nítido Point**) y opción de **Escala entera (3x)**.
- 🔊 **Audio 48 kHz estéreo limpio (`sceAudioOut`):** Motor de sonido original traducido a C con hilo de audio dedicado en CPU 2 y doble buffer DMA sin cortes ni distorsión.
- ⚙️ **Menú de Ajustes integrado (`START + SELECT`):** Pausa el juego y permite configurar pantalla, filtro, escala entera, esquema de botones, íconos y HUD de FPS en tiempo real, guardando automáticamente las preferencias en `ux0:data/metroid_fusion/vita_config.ini`.
- 🎯 **Íconos de botones de PS Vita (`×`, `□`, `○`) dinámicos:** Reemplaza en memoria (sin modificar la ROM) los íconos de `(A)` y `(B)` en textos y tutoriales por glifos pixel-art de PS Vita acordes al esquema de botones elegido (con opción de volver a los íconos originales de GBA).
- 💾 **Guardado nativo SRAM automático:** Persiste automáticamente las partidas (guardar, copiar y borrar slots) en `ux0:data/metroid_fusion/mf_eu.sav` (o `mf_us.sav`).
- 🌍 **Regiones EU y US:** La compilación europea mantiene los **5 idiomas originales** (Español, Inglés, Francés, Alemán e Italiano).

---

## ⚖️ Aviso legal y requisitos de la ROM

> **IMPORTANTE:** Este repositorio, sus binarios y sus *releases* (`.vpk`) **NO contienen ninguna ROM ni datos con derechos de autor de Nintendo**.
> Para jugar debes utilizar **una copia legalmente obtenida / volcada (dump) de tu propio cartucho original de *Metroid Fusion* (GBA)**.

Cada compilación valida la integridad de la ROM al iniciar mediante su hash **SHA-1**:

| Región | Archivo requerido en la Vita | SHA-1 esperado |
|---|---|---|
| **EU** *(Recomendada — incluye Español)* | `ux0:data/metroid_fusion/mf_eu.gba` | `cc46d54b70c1ee38c856ee6e58ec712136763389` |
| **US** | `ux0:data/metroid_fusion/mf_us.gba` | `ca33f4348c2c05dd330d37b97e2c5a69531dfe87` |

*(Si el archivo falta o el SHA-1 no coincide, el juego mostrará un aviso en pantalla indicando la ruta exacta y el hash esperado).*

---

## 🚀 Instalación en PlayStation Vita

### Requisitos previos en tu consola
- PlayStation Vita con **HENkaku / Enso**.
- **VitaShell** instalado (para instalar el `.vpk` y copiar tu ROM por FTP o USB).

### Pasos de instalación
1. Descarga `metroid_fusion_eu.vpk` (o compílalo desde el código fuente siguiendo la sección de abajo).
2. Copia el archivo `.vpk` a tu PS Vita e instálalo desde **VitaShell**.
3. Crea la carpeta `ux0:data/metroid_fusion/` (también se crea automáticamente la primera vez que abres la burbuja).
4. Copia tu volcado original de la ROM renombrado exactamente a:
   - **Versión Europea:** `ux0:data/metroid_fusion/mf_eu.gba`
   - **Versión Americana:** `ux0:data/metroid_fusion/mf_us.gba`
5. Abre la burbuja **Metroid Fusion** desde LiveArea y disfruta.

### Rutas de archivos en `ux0:`
- **ROM:** `ux0:data/metroid_fusion/mf_eu.gba` *(o `mf_us.gba`)*
- **Partidas guardadas (SRAM 64 KB):** `ux0:data/metroid_fusion/mf_eu.sav` *(o `mf_us.sav`)*
- **Ajustes del port:** `ux0:data/metroid_fusion/vita_config.ini`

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

### Menú y atajos rápidos
| Combinación | Función |
|---|---|
| **`START + SELECT`** | Abrir / cerrar el **Menú de Ajustes** |
| **`SELECT + L`** | Cambiar relación de aspecto (`16:9` → `16:10` → `3:2`) |
| **`SELECT + R`** | Alternar filtro de video (`Suave Linear` ↔ `Nítido Point`) |
| **`SELECT + △`** | Alternar esquema de botones e íconos (`PS` ↔ `GBA`) |
| **`SELECT + Abajo`** | Mostrar / ocultar HUD de FPS |

---

## 🔨 Compilar desde el código fuente (PS Vita)

### Requisitos
- Linux o **WSL2** (Debian / Ubuntu)
- [**VitaSDK**](https://vitasdk.org/) instalado y en el `PATH` (`$VITASDK`)
- Librerías de VitaSDK instaladas vía `vdpm`:
  ```bash
  vdpm install libvita2d libpng libjpeg-turbo freetype zlib
  ```
- `cmake`, `make` y `python3`

### Compilar el `.vpk`
No necesitas la ROM para compilar el binario ni el `.vpk`:

```bash
# Versión Europea (EU — Español, Inglés, Francés, Alemán, Italiano)
cmake -B build_vita_eu \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DMF_REGION=eu \
  -DMF_HOST=vita

cmake --build build_vita_eu -j"$(nproc)"
```

El instalador generado quedará en `build_vita_eu/metroid_fusion_eu.vpk` (y el ejecutable en `build_vita_eu/eboot.bin`).
Para compilar la versión americana, cambia `-DMF_REGION=eu` por `-DMF_REGION=us`.

*(Para compilar las versiones originales de PC o Android, consulta el soporte de `MF_HOST=sdl` en `CMakeLists.txt` y el repositorio upstream).*

---

## 🙏 Créditos y licencias

Este port de PS Vita existe gracias al trabajo sobresaliente de los autores originales:

- **Port base (`metroid-fs-recomp` / `metroid-zm-recomp`):** [**kalasyan**](https://github.com/kalasyan/metroid-fs-recomp) — capa de portabilidad nativa en C, traducción del ensamblador pendiente (`port/decomp/`), motor de audio en C, soporte *widescreen* y arquitectura del port. Licencia **GPL-3.0** ([port/LICENSE](port/LICENSE)).
- **Descompilación original de Metroid Fusion:** [**metroidret/mf**](https://github.com/metroidret/mf) ([Discord](https://discord.gg/2MGB9Xbr9y)) — Licencia **MIT** ([LICENSE](LICENSE)).
- **PPU por software (*VirtuaPPU*):** [**Project Picori**](https://github.com/999sian/tmc) / Mathéo Vignaud — Licencia **GPL-3.0**.
- **Toolchain y librerías de PS Vita:** [**VitaSDK**](https://vitasdk.org/) y [**libvita2d**](https://github.com/xerpi/libvita2d) (xerpi).

*Metroid Fusion* es una marca registrada de Nintendo. *PlayStation Vita* es una marca registrada de Sony Interactive Entertainment. Este proyecto no está afiliado a Nintendo ni a Sony y no distribuye ningún contenido con derechos de autor.
