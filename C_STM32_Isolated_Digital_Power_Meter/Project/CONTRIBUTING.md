# Guía de contribución

¡Gracias por colaborar con el proyecto **Power Meter** (Medidas Electrónicas I — R4053, Grupo 5, UTN FRBA)! Esta guía ordena el flujo de trabajo para integrantes del equipo, docentes y colaboradores de la etapa de transferencia hacia el laboratorio de energía undimotriz.

## 1. Alcance y esquema de licencias

Antes de enviar código o documentación, tené presente la separación vigente de licencias:

- **Firmware STM32, hardware KiCad, gabinete 3D y documentación:** cubiertos por [`LICENSE`](LICENSE) (licencia educativa privada).
- **Visor de escritorio (`software/uart_adc_viewer/`):** licenciado de forma independiente bajo **GNU GPL-3.0** ([`software/uart_adc_viewer/LICENSE`](software/uart_adc_viewer/LICENSE)). Todo archivo `.py` nuevo bajo `software/uart_adc_viewer/` debe incluir el encabezado de copyright y aviso corto de GNU GPL-3.0.
- **Terceros:** los avisos y licencias de bibliotecas externas se documentan en [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

## 2. Preparación del entorno

### Firmware STM32 (host C, build ARM y placa)
- **Windows (oficial):** STM32CubeIDE (CLI headless `stm32cubeidec.exe`) + Python 3.12+.
- **Linux / WSL:** `gcc`, `gcc-arm-none-eabi`, `libnewlib-arm-none-eabi` y Python 3.12+.
- Consultá el estado de herramientas detectadas con:

```bash
python tools/build_firmware.py --info
```

### Visor de escritorio (`software/uart_adc_viewer/`)
Instalá siempre desde los archivos bloqueados por hash:

```bash
cd software/uart_adc_viewer
python -m venv .venv
# Windows: .venv\Scripts\activate
# Linux/macOS: source .venv/bin/activate
python -m pip install --require-hashes -r requirements.txt
python -m pip install --require-hashes -r requirements-ci.txt
```

## 3. Verificación obligatoria antes de abrir una PR

Según los archivos que modifiques, corré localmente las validaciones correspondientes:

```bash
# Pruebas unitarias en C (DSP, ventanas, calibración, formato y pantalla)
python tools/build_firmware.py --test

# Compilación del firmware ARM (0 errores, 0 warnings)
python tools/build_firmware.py --build

# Suite completa de Python (visor, protocolo, herramientas de calibración y build)
python tools/build_firmware.py --pc-test

# Autochequeo headless del visor y carga de LICENSE / THIRD_PARTY_NOTICES.md
QT_QPA_PLATFORM=offscreen python software/uart_adc_viewer/app.py --self-test
```

## 4. Convenciones técnicas y de estilo

- **Código C (firmware):**
  - Código e identificadores en inglés; comentarios y docstrings Doxygen (`/*! @brief ... */`) en español.
  - Estilo Allman (llaves en línea nueva), `snake_case` para funciones/variables/archivos, `UPPER_CASE` para macros y enums, `PascalCase` para `typedef`/structs, puntero junto a la variable (`int *p`), sin variables globales ni asignación dinámica.
  - Arquitectura estricta: `aplicación → APIs de medición → wrappers DSP → CMSIS-DSP`.
  - Todo bit nuevo en `flags` debe registrarse en `MEAS_FLAG_DEFINED_MASK` y `MEDIDAS_FLAGS_REGISTRADAS`.
- **Hardware KiCad:**
  - `hardware/IL300_Isolated_AFE/R01/` y `R02/` son proyectos independientes; no mezclar hojas, PCB ni tablas de librerías.
  - Regenerar BOM en PDF con `python tools/generate_bom_pdf.py`.
- **Documentación:**
  - Redactada en español. Distinguir siempre entre propuestas, implementación en código y mediciones verificadas en placa o banco.
  - Si agregás o movés documentos en `docs/`, actualizá los índices en [`docs/README.md`](docs/README.md).

## 5. Ramas, commits y privacidad

- **Ramas:** trabajá desde `main` usando prefijos `feat/`, `fix/`, `docs/` o `ci/` y abrí una Pull Request por cambio acotado.
- **Commits:** formato Conventional Commits (`feat(dsp): ...`, `fix(viewer): ...`, `docs(paper): ...`, `ci(release): ...`).
- **Privacidad y datos sensibles (obligatorio):**
  - Nunca subas facturas con datos personales, contraseñas, tokens ni datos de particulares a commits versionados. Los comprobantes locales van exclusivamente en `purchasing/invoices/` (ignorado por `.gitignore`) y su resumen anonimizado en [`purchasing/resumen-compras.md`](purchasing/resumen-compras.md).
  - Para reportar vulnerabilidades de seguridad seguí [`SECURITY.md`](SECURITY.md) sin abrir issues públicos.
