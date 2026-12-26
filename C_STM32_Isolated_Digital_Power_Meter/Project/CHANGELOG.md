# Registro de cambios (Changelog)

Todos los cambios relevantes del proyecto y de las releases del visor de escritorio se documentan en este archivo.
El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y [Versionado Semántico](https://semver.org/lang/es/).

## [Unreleased]

## [1.0.0] - 2026-12-13

### Agregado
- Calibración física R01 del 30/11/2026: registro v2 compilado en tensión (`0,1`, `1`, `10` y `100 V`), corriente (`100A_1V`, hasta `8 A`) y fase Etapa A (`100V`, `-42,29 µs`), con tolerancia de tensión ampliada a `±40 %` e informes en `docs/calibration/` (`PR #58`).
- Validación de adquisición sostenida de 30 minutos (`1800,11 s`) en `COM10` con AFE R01 *as-built*, pinza `SCT-013-100`, panel TFT `ILI9341` y visor PC (`#14`, `0` pérdidas/overruns en `140 622` bloques, `fs = 9999,65 ± 0,00 Hz`, informe en `docs/status/2026-12-01-validacion-adquisicion-sostenida-issue-14.md`).
- Cierre de calibración Etapa B (03/12/2026) frente al `Fluke 435-II` con las cargas disponibles (`|E_n(P)| ≤ 0,06`, `|E_n(FP)| ≤ 0,39` en `100 V`), consolidado en `docs/calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx` y `docs/status/2026-11-30-calibracion-r01.md`.
- Campaña de ensayos de campo en el generador undimotriz a escala (10/12/2026): guía de campo (`docs/testing/2026-12-10-guia-campo-generador-undimotriz-campus.md`), planilla imprimible (`scripts/calibracion/generar_planilla_undimotriz.py`), 52 archivos multimedia únicos en `docs/testing/evidencia-banco/` y los 24 enlaces de YouTube del Anexo D indexados en `docs/testing/evidencia-banco/README.md`.
- Guía de consulta rápida de rangos de tensión y corriente (`docs/specs/rangos-de-medicion.md`, escalas nominales y calibradas R01 en pico/pico a pico/RMS, sobre-rango al 95 %, corriente `100A_1V` y umbrales `#41`).
- Cierre del manuscrito IEEE (`docs/paper/power_meter_paper.tex` y `docs/paper/power_meter_paper.pdf`, `#16`, 16 págs., `fig01`–`fig09` vectoriales generadas por `tools/generate_paper_figures.py`, 7 tablas y 25 citas verificadas).
- Informe Final académico (`docs/reports/Informe_Final_Proyecto_ME1_G5_2026.pdf`, 144 págs., junto con su fuente editable `.docx`) y los tres manuales definitivos v1.0 en LaTeX y PDF (`docs/manuals/`).
- Encuadre normativo y cumplimiento ambiental/regulatorio (`docs/references/2026-12-11-encuadre-normativo.md`), alineación con los ODS de la Agenda 2030 (`docs/references/2026-12-11-ods-agenda-2030.md`), certificados de cumplimiento de fabricantes (`docs/references/compliance/`), BOM cotizable RoHS 3 (`38/38` ítems en `purchasing/bom-cotizacion/`) y snapshot SPDX 2.3 en `docs/audits/evidence/2026-12-11/sbom-github-spdx.json`.
- Copia textual original de la licencia MIT del controlador ILI9341 (`firmware/stm32-f446re-power-meter/Core/LICENSE-ILI9341-MIT.txt`) y enlaces directos en `THIRD_PARTY_NOTICES.md` junto con los repositorios de referencia consultados (`Danmuse/TD2_FRBA` y `ardnew/ILI9341-STM32-HAL`).

### Cambiado
- Reconvertido `firmware/host/` en arnés de simulación en host Linux/WSL enlazado directamente contra `firmware/stm32-f446re-power-meter/Core/` y CMSIS-DSP (`#60`), eliminando copias duplicadas y stubs obsoletos.
- Actualización de `README.md`, `AGENTS.md`, `docs/README.md` y `docs/manuals/README.md` al cierre de entrega (13/12/2026), enlazando directamente el manual de usuario desde la portada y el inicio rápido del repositorio.
- Normalización de las 5 hojas de datos de referencia comercial **Yokogawa WT300E / WT310E / CT1000** en `docs/datasheets/`.
- Actualización de la línea de soporte vigente del visor en `SECURITY.md` a `v1.x`.

### Corregido
- Estabilidad DSP ante ruido y señales débiles (`#41`, PR `#59`): pasabajos continuo Butterworth de 2.º orden a `150 Hz` para cruces por cero de frecuencia, rechazo de irregularidad `> 5 %` entre intervalos y umbrales relativos al fondo de escala con histéresis (`2 % / 2,5 %` FS para `f`/`FC`/`FP1`/`Q1`/`D`; `10 % / 12,5 %` FS para `THD`/barras).
- Corrección de delimitadores LaTeX (`\[...\]` → `$$...$$`, `\(...\)` → `$...$` y `\operatorname` → `\mathrm`) en `docs/references/definiciones_potencias_IEEE1459.md` para renderizado en GitHub.

## [0.1.10] - 2026-11-30

### Agregado
- Advertencia visual auxiliar de tensión RMS AC `>= 30 V` en el visor de PC (`#43`, PR `#56`); no es un detector de seguridad y permanece oculta cuando la lectura no es utilizable.
- Revisión de la incertidumbre de la primera entrega contra la AFE R01 y presupuesto GUM por canal (`docs/calibration/revision-incertidumbre-primera-entrega.md`), y planilla de calibración contra el Fluke 435-II con `u_A`, `u_B`, `k` por Welch-Satterthwaite y `E_n`, generada y verificada por `scripts/calibracion/`.
- Consolidación de archivos de gobernanza y comunidad (`CONTRIBUTING.md`, `CHANGELOG.md`, plantilla de PR y plantillas de issues, PR `#47`) y licencias MIT / Apache-2.0 de skills en `THIRD_PARTY_NOTICES.md` (PR `#48`).
- Registro de los ensayos del laboratorio del 19/11/2026 y repetición aprobada de B10 del 28/11/2026 (`docs/status/2026-11-19-ensayos-laboratorio.md`, PR `#19` / `#49`), con hoja de pruebas pendientes (`docs/testing/2026-11-28-hoja-pruebas-pendientes.md`) y scripts en `docs/audits/evidence/2026-11-19/`.

## [0.1.9] - 2026-11-26

### Cambiado
- Validación automática del empaquetado `PyInstaller` en Pull Requests que modifican el visor o el workflow de release.
- Generación de `SHA256SUMS` desde la carpeta plana de artefactos para permitir verificación directa con `sha256sum -c SHA256SUMS`.
- Actualización de GitHub Actions a versiones compatibles con Node 24 fijadas por commit SHA, incorporación de `timeout-minutes` y matriz Windows/Linux para pruebas Python.

### Agregado
- Modo `--self-test` en el visor de escritorio para verificar arranque headless y carga real de `LICENSE` y `THIRD_PARTY_NOTICES.md` dentro de los binarios generados.

## [0.1.8] - 2026-11-26

### Cambiado
- Adopción de **GNU GPL-3.0** (`software/uart_adc_viewer/LICENSE`) exclusivamente para el visor de escritorio por compatibilidad con `PyQt6`, manteniendo [`LICENSE`](LICENSE) para firmware, hardware y documentación.
- Renderizado de `LICENSE` y `THIRD_PARTY_NOTICES.md` en Markdown con tema claro mediante `QTextBrowser` en `LicenseDialog`.

### Agregado
- Encabezados GNU GPL-3.0 en los 21 archivos `.py` de `software/uart_adc_viewer/` y datos de contacto institucional en la interfaz y documentación del visor.

## [0.1.7] - 2026-11-26

### Corregido
- Corrección de las rutas relativas de `--add-data` respecto a `--specpath` y del orden de `actions/checkout` en el job `publish` de `desktop-release.yml` (reemplaza a la etiqueta fallida `v0.1.6`).

## [0.1.6] - 2026-11-26

*(Tag previo cuyo workflow de release falló por ruta relativa de `--add-data`; superado por `v0.1.7`.)*

### Agregado
- [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) y diálogo modal `Licencia y avisos` en el visor de escritorio (PR #44).
- Reordenamiento de manuales (`docs/manuals/`), gabinete 3D (`hardware/enclosure/`), evidencia de banco (`docs/testing/evidencia-banco/`) y actualización del manuscrito IEEE (`docs/paper/power_meter_paper.tex`).

## [0.1.5] - 2026-11-22

### Seguridad
- Actualización de `pytest` a `9.0.3` (CVE-2025-71176).

### Agregado
- Integración de informes históricos, presentaciones, notas de aplicación, fotografías de montaje y resumen anonimizado de compras (`purchasing/resumen-compras.md`).
- Ajuste de tarjetas y ejes del visor en `V`/`mV` y `A`/`mA` (#13) y soporte del pulsador externo en `PB8`/`PB9` (#33).

## [0.1.4] - 2026-11-11

### Agregado
- Continuidad temporal con `TIM5`, `measurement_window`, `MSG_STATUS` y perfilado permanente de CPU (PR #29).
- Ajuste de prioridades de interrupción DMA/ADC (PR #28) y build limpio 0 errores / 0 warnings en Debug y Release (PR #27).

## [0.1.3] - 2026-11-04

### Corregido
- Subida atómica de artefactos en el workflow de releases.

## [0.1.2] - 2026-11-04

### Corregido
- Bloqueo por hash de la dependencia `pywin32-ctypes` para empaquetado en Windows.

## [0.1.1] - 2026-11-03

### Cambiado
- Corrección de instalación cruzada de dependencias de build en Windows y retención de artefactos SARIF en CodeQL.

## [0.1.0] - 2026-11-03

### Agregado
- Primer flujo automatizado de empaquetado y publicación de ejecutables de escritorio (`power-meter-uart-viewer`) para Linux y Windows junto con checks de CI para firmware y Python.
