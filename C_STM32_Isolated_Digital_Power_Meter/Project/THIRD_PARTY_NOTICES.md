# Avisos de terceros

Este repositorio incluye o depende de software, documentación y modelos técnicos de terceros.
El repositorio general (firmware, diseños de hardware y documentación) se rige por [`LICENSE`](LICENSE),
mientras que el visor de escritorio (`software/uart_adc_viewer/`) se licencia de forma
independiente bajo **GNU GPL-3.0** ([`software/uart_adc_viewer/LICENSE`](software/uart_adc_viewer/LICENSE)). Este documento no
reemplaza ni modifica las condiciones de las licencias de terceros.

## Componentes incluidos en el firmware

### Arm CMSIS y CMSIS-DSP

Los componentes CMSIS incluidos en el proyecto se distribuyen bajo **Apache License 2.0**
y conservan en sus encabezados los avisos de copyright y `SPDX-License-Identifier: Apache-2.0`:

- **CMSIS Core** (`firmware/stm32-f446re-power-meter/Drivers/CMSIS/Include/`): Arm Limited y/o
  sus afiliadas. Texto de licencia en
  [`firmware/stm32-f446re-power-meter/Drivers/CMSIS/LICENSE.txt`](firmware/stm32-f446re-power-meter/Drivers/CMSIS/LICENSE.txt).
  Fuente: https://github.com/ARM-software/CMSIS_5
- **CMSIS-DSP v1.17.1** (`firmware/stm32-f446re-power-meter/Drivers/CMSIS/DSP/`): Arm Limited
  y/o sus afiliadas ([`VERSION.txt`](firmware/stm32-f446re-power-meter/Drivers/CMSIS/DSP/VERSION.txt) y [`LICENSE`](firmware/stm32-f446re-power-meter/Drivers/CMSIS/DSP/LICENSE)).
  Fuente: https://github.com/ARM-software/CMSIS-DSP
- **Subconjunto RFFT CMSIS-DSP V1.9.0** (`firmware/stm32-f446re-power-meter/Core/Src/cmsis_rfft/`):
  9 archivos fuente `.c` copiados para la transformada real (`SPDX-License-Identifier: Apache-2.0`).

*(Nota: los archivos de dispositivo bajo `Drivers/CMSIS/Device/ST/STM32F4xx/` corresponden a
STMicroelectronics y se detallan en la sección siguiente.)*

### STM32F4 HAL y soporte de dispositivo (STMicroelectronics)

Los controladores HAL y archivos de arranque/dispositivo pertenecen a STMicroelectronics y
conservan sus avisos originales de licencia dentro del paquete:

- **STM32F4xx HAL Driver** (`firmware/stm32-f446re-power-meter/Drivers/STM32F4xx_HAL_Driver/`):
  **BSD-3-Clause** cuando se utiliza fuera del paquete completo ([`LICENSE.txt`](firmware/stm32-f446re-power-meter/Drivers/STM32F4xx_HAL_Driver/LICENSE.txt)).
- **Soporte de dispositivo STM32F4xx**
  (`firmware/stm32-f446re-power-meter/Drivers/CMSIS/Device/ST/STM32F4xx/`): **Apache-2.0**
  ([`LICENSE.txt`](firmware/stm32-f446re-power-meter/Drivers/CMSIS/Device/ST/STM32F4xx/LICENSE.txt)).
- **Fuente:** https://www.st.com/en/embedded-software/stm32cubef4.html

Para cualquier distribución, verificar el paquete STM32CubeF4 utilizado y la versión exacta de
sus componentes.

### Controlador ILI9341 (display TFT)

Los siguientes 6 archivos bajo `firmware/stm32-f446re-power-meter/Core/` proceden del driver HAL de `ardnew` (`Author: andrew`, `Created on: Nov 28, 2019` en sus encabezados), distribuido bajo **MIT License** (`Copyright (c) 2020 ardnew`):

- `Core/Inc/ili9341.h`, `Core/Inc/ili9341_font.h`, `Core/Inc/ili9341_gfx.h`
- `Core/Src/ili9341.c`, `Core/Src/ili9341_font.c`, `Core/Src/ili9341_gfx.c`

El texto completo y aviso de copyright originales de la licencia MIT se conservan en [`firmware/stm32-f446re-power-meter/Core/LICENSE-ILI9341-MIT.txt`](firmware/stm32-f446re-power-meter/Core/LICENSE-ILI9341-MIT.txt) y deben mantenerse en cualquier redistribución de estos archivos.

**Repositorios de referencia consultados (TFT ILI9341):**

- **[R1] Danmuse — `TD2_FRBA`** (https://github.com/Danmuse/TD2_FRBA): driver de cátedra (`STM32F103` + Arduino) consultado como referencia para la integración del display TFT (sin licencia explícita declarada en el repositorio; utilizado únicamente como referencia de consulta, sin incorporar código fuente de este repositorio).
- **[R2] ardnew — `ILI9341-STM32-HAL`** (https://github.com/ardnew/ILI9341-STM32-HAL): driver HAL puro con soporte `STM32F4` (**MIT License**, `Copyright (c) 2020 ardnew`, copia en [`LICENSE-ILI9341-MIT.txt`](firmware/stm32-f446re-power-meter/Core/LICENSE-ILI9341-MIT.txt)), base de los 6 archivos integrados en `Core/`.

## Dependencias de la aplicación Python

El visor `uart_adc_viewer` declara sus dependencias directas en
`software/uart_adc_viewer/requirements.in`, con versiones fijadas por hash en
`software/uart_adc_viewer/requirements.txt`:

| Componente | Requisito declarado | Licencia | Fuente |
|---|---|---|---|
| PyQt6 (`PyQt6`, `PyQt6-Qt6`, `PyQt6-sip`) | `PyQt6>=6.7,<7` | `PyQt6`: GPL-3.0 / comercial Riverbank; `PyQt6-Qt6`: LGPL-3.0 / GPL-3.0 (binarios Qt 6, sin campo SPDX automático en el wheel); `PyQt6-sip`: BSD-2-Clause / licencia SIP | https://riverbankcomputing.com/software/pyqt/intro |
| pyqtgraph | `pyqtgraph>=0.13.7,<0.15` | MIT | https://github.com/pyqtgraph/pyqtgraph |
| pyserial | `pyserial>=3.5,<4` | BSD-3-Clause | https://github.com/pyserial/pyserial |
| NumPy | `numpy>=1.26,<3` | BSD-3-Clause | https://github.com/numpy/numpy |

Además:

- `software/uart_adc_viewer/requirements.txt` fija la dependencia transitiva `colorama==0.4.6`
  (**BSD-3-Clause**, requerida por `pyqtgraph`).
- Los scripts de generación de figuras (`tools/generate_paper_figures.py`) utilizan
  **Matplotlib** (PSF/BSD, https://matplotlib.org/) si se incluyen o distribuyen como parte de
  una entrega; los generadores de planillas de calibración y campo (`scripts/calibracion/`)
  utilizan **openpyxl** (MIT, https://openpyxl.readthedocs.io/).

## Documentación, plantillas y modelos de hardware de terceros

- **Plantilla LaTeX IEEEtran** (`docs/paper/template/bare_jrnl.tex`): Michael Shell / IEEEtran,
  distribuida bajo **LaTeX Project Public License (LPPL) v1.3** ([latex-project.org](https://www.latex-project.org/lppl/)).
- **Hojas de datos y notas de aplicación** (`docs/datasheets/`, `docs/references/`): pertenecen
  a sus respectivos fabricantes y titulares de derechos (Arm, STMicroelectronics, Vishay, Analog
  Devices, Microchip, YHDC, Mornsun, Hi-Link, RECOM, Diodes Inc., Littelfuse, Texas Instruments,
  OWON, Fluke, etc.).
- **Modelos y símbolos de hardware de terceros:** modelo SPICE `IL300.lib` en
  `hardware/analog-front-end/simulations/` y librería de símbolo/huella
  `REC10K-2415DAW_H2.kicad_sym` / `CONV_REC10K-2415DAW_H2.kicad_mod` (Recom Power) en
  `hardware/IL300_Isolated_AFE/R01/` y `R02/`.

## Herramientas de desarrollo, pruebas y empaquetado

El proyecto utiliza STM32CubeIDE, GNU ARM Embedded Toolchain, KiCad, Python y los paquetes de
pruebas y empaquetado declarados en:

- `software/uart_adc_viewer/requirements-ci.in` / `requirements-ci.txt`: `pytest` (MIT) y sus
  dependencias transitivas fijadas `iniconfig` (MIT), `pluggy` (MIT), `packaging`
  (Apache-2.0 / BSD-2-Clause) y `pygments` (BSD-2-Clause).
- `software/uart_adc_viewer/requirements-build.in` / `requirements-build.txt`: `pyinstaller`
  (GPL-2.0-or-later con excepción de bootloader), `pefile` (MIT), `setuptools` (MIT) y las
  dependencias transitivas fijadas `altgraph` (MIT / MIT-0), `pywin32-ctypes` (BSD-3-Clause),
  `packaging` (Apache-2.0 / BSD-2-Clause) y `pyinstaller-hooks-contrib`
  (Apache-2.0 / GPL-2.0-or-later; incluye hooks con encabezados `GPL-2.0-only` ejecutados en
  tiempo de empaquetado, por lo que al distribuir binarios debe verificarse que no se
  incorporen *runtime hooks* incompatibles).

La instantánea del SBOM exportada desde GitHub Dependency Graph (SPDX 2.3, 11/12/2026) se
conserva en `docs/audits/evidence/2026-12-11/sbom-github-spdx.json`.

Estos componentes conservan sus propias licencias independientemente de la licencia del proyecto.

## Skills de agentes (`.agents/skills/`)

El directorio `.agents/skills/` y el registro `skills-lock.json` versionan **25 skills** usadas únicamente como guías de flujo de trabajo en el desarrollo del repositorio (no se compilan en el firmware STM32 ni se empaquetan en los ejecutables del visor `uart_adc_viewer`):

- **Skill propia (`stm32-build-and-test`):** cubierta por [`LICENSE`](LICENSE) en la raíz del repositorio.
- **9 skills de `anthropics/knowledge-work-plugins` (`architecture`, `audit-support`, `brief`, `data-visualization`, `design-system`, `documentation`, `knowledge-synthesis`, `research-synthesis`, `scientific-problem-selection`):** distribuidas bajo **Apache License 2.0** ([LICENSE en GitHub](https://github.com/anthropics/knowledge-work-plugins/blob/main/LICENSE), sin archivo `NOTICE` adicional). El texto completo de la licencia se conserva en `.agents/skills/LICENSE-APACHE-2.0.txt` (y en `.agents/skills/scientific-problem-selection/LICENSE.txt`).
- **15 skills de `obra/superpowers` (`brainstorming`, `diagnosing-superpowers`, `dispatching-parallel-agents`, `executing-plans`, `finishing-a-development-branch`, `receiving-code-review`, `requesting-code-review`, `subagent-driven-development`, `systematic-debugging`, `test-driven-development`, `using-git-worktrees`, `using-superpowers`, `verification-before-completion`, `writing-plans`, `writing-skills`):** distribuidas bajo **MIT License**, `Copyright (c) 2025 Jesse Vincent` ([LICENSE en GitHub](https://github.com/obra/superpowers/blob/main/LICENSE)). El texto completo y aviso de copyright se conservan en `.agents/skills/LICENSE-MIT-SUPERPOWERS.txt`.

## Redistribución y compatibilidad de licencias

Una distribución debe incluir este archivo junto con los textos de licencia o avisos completos
de los componentes de terceros efectivamente incluidos. La presencia de un componente en este
documento no otorga permisos de uso; cada componente continúa sujeto a su propio copyright y
licencia.

**Licencia del visor y compatibilidad con PyQt6 (GPL-3.0):** la aplicación de escritorio en
`software/uart_adc_viewer/` adopta **GNU GPL-3.0** ([`software/uart_adc_viewer/LICENSE`](software/uart_adc_viewer/LICENSE)) para
ser plenamente compatible con `PyQt6`. Toda distribución binaria del visor (por ejemplo
empaquetada con `PyInstaller`) debe acompañarse de [`software/uart_adc_viewer/LICENSE`](software/uart_adc_viewer/LICENSE), este
archivo `THIRD_PARTY_NOTICES.md` y acceso al código fuente correspondiente del visor bajo
GPL-3.0. El firmware STM32 y los diseños de hardware permanecen como obras independientes bajo
[`LICENSE`](LICENSE) en la raíz del repositorio (comunicación exclusiva mediante tramas por puerto serie
UART).
