# Figuras y gráficos del paper

Esta carpeta aloja las imágenes, diagramas y gráficos referenciados desde
`../power_meter_paper.tex`.

## Funcionamiento automático en LaTeX / Overleaf

En `power_meter_paper.tex` cada figura utiliza la macro
`\espaciofigura[ancho]{nombre_base}{altura}{TIPO}{Descripción}`:

- Si existe `figures/<nombre_base>.pdf`, `figures/<nombre_base>.png` o
  `figures/<nombre_base>.jpg` (en ese orden de prioridad), LaTeX inserta el
  archivo real automáticamente.
- Si todavía no se subió ningún archivo con ese nombre base, `pdfLaTeX`
  compila sin errores dibujando un recuadro reservado con el tamaño, el nombre
  de archivo esperado y el contenido requerido.

En Overleaf basta con crear la carpeta `figures/` junto a `main.tex` (copia de
`power_meter_paper.tex`) y subir cada archivo respetando exactamente el
**nombre base** de la tabla inferior.

## Inventario de espacios reservados

| ID | Nombre base (`figures/...`) | Ancho IEEE | Formato sugerido | Contenido y origen de datos | Estado |
|---|---|---|---|---|---|
| Fig. 1 | `fig01_arquitectura_general` | 2 col. (`\textwidth`) | Vectorial `.pdf` | Diagrama de bloques completo: red/generador (4 esc. act. $\le 100\,\text{V}$, $30\text{--}100\,\text{Hz}$), AFE R01 *as-built* (`R15` DNP + `SCT013-100`), Dual ADC + `TIM2`/`TIM5` + DMA en STM32F446RE, DSP + registro v2, ILI9341 + pulsador `PB8`/`PB9`, UART2 DMA y visor PyQt6 (osciloscopio + IEEE 1459). | **Generado** (`fig01_arquitectura_general.pdf` vía `python tools/generate_paper_figures.py`) |
| Fig. 2 | `fig02_afe_r01_esquema_pcb` | 2 col. (`\textwidth`, `0.74\textwidth`) | `.jpg` (foto PCB) | Fotografía cenital recortada de la cara superior de la PCB AFE R01 montada (`GND1`, `J18`, doble IL300, operacionales, presets `R8`/`R10`, entrada `J19`, salida `J15` y fuentes aisladas). *No usa fotos ni esquemas de R00.* | **Lista** (`fig02_afe_r01_esquema_pcb.jpg`, recortada desde `docs/hardware/fotos/`) |
| Fig. 3 | `fig03_pipeline_firmware` | 1 col. (`\columnwidth`) | Vectorial `.pdf` | Diagrama de flujo y tiempo real: `TIM2_TRGO` (10 kHz), `ADC_CDR` → `DMA2_Stream0` (pri. muy alta) + `TIM5` (1 MHz) → cola de 3 bloques → `process_adc_block` → doble buffer UART (`DMA1_Stream6`) y SPI1 TFT (`DMA2_Stream3`, pri. baja). | **Generado** (`fig03_pipeline_firmware.pdf` vía `python tools/generate_paper_figures.py`) |
| Fig. 4 | `fig04_interfaz_tft_visor` | 2 col. (`\textwidth`) | Compuesto `.png` (300 dpi) | Panel compuesto de dos filas: (a)–(c) fotografías reales de las páginas 1, 2 y 3 del display ILI9341 en el ensayo de bomba de vacío (Etapa B, 03/12/2026); (d) captura real de `uart_adc_viewer` v2 sobre la telemetría de la corrida sostenida de 30 min (01/12/2026). | **Lista** (`fig04_interfaz_tft_visor.png`, compuesta en 300 dpi) |
| Fig. 5 | `fig05_simultaneidad_dual_adc` | 1 col. (`\columnwidth`) | Vectorial `.pdf` (matplotlib) | Gráfico de la verificación Etapa 1 (50 Hz directo a `PA0`/`PA1`): formas de onda superpuestas `CH0` vs. `CH1` y residuo muestra a muestra en cuentas LSB ($\Delta\phi = +0{,}0005^\circ$, $\Delta t = +29\,\text{ns}$, $r = 0{,}999997$). Datos en `software/captures/`. | **Generado** (`fig05_simultaneidad_dual_adc.pdf` vía `python tools/generate_paper_figures.py`) |
| Fig. 6 | `fig06_tiempos_ejecucion_cpu` | 1 col. (`\columnwidth`) | Vectorial `.pdf` (matplotlib) | Gráfico comparativo de tiempos de `process_adc_block` medidos por `DWT->CYCCNT` (Release `-Os`, 84 MHz): bloques intermedios sin FIR ($1{,}57\,\text{ms}$) y con FIR ($1{,}69\text{--}3{,}42\,\text{ms}$), cierre 50 Hz sin FIR ($11{,}87\,\text{ms}$, margen $0{,}93\,\text{ms}$ sobre $12{,}80\,\text{ms}$) y cierre medido con FIR activo en 30 min ($14{,}15\text{--}14{,}49\,\text{ms}$, $0$ overruns). | **Generado** (`fig06_tiempos_ejecucion_cpu.pdf` vía `python tools/generate_paper_figures.py`) |
| Fig. 7 | `fig07_calibracion_tension_residuales` | 1 col. (`\columnwidth`) | Vectorial `.pdf` (matplotlib) | Gráfico doble log-log $V_{\text{ref}}$ vs. $V_{\text{captura}}$ nominal y residuales relativos [%] frente a bandas $\pm 0{,}50\,\%$ para las 4 escalas activas hasta 100 V (`R15` sin montar) del ensayo del 30/11/2026 contra `UT61E` (0,1 y 1 V) y `Fluke 435-II` (10 y 100 V; `100 V`: máx. $|e|=0{,}24\,\%$, $R^2=0{,}999995$). | **Generado** (`fig07_calibracion_tension_residuales.pdf` vía `python tools/generate_paper_figures.py`) |
| Fig. 8 | `fig08_calibracion_corriente_residuales` | 1 col. (`\columnwidth`) | Vectorial `.pdf` (matplotlib) | Gráfico doble de transferencia $I_{\text{ref}}$ vs. $V_{\text{pin,ac}}$ en `PA1` ($m=7{,}829\,\text{A/V}$, $R^2=0{,}99961$, máx. $|r|=0{,}087\,\text{A}$, tope $\approx 8{,}6\,\text{A}$) y residuales relativos [%] con banda $\pm 1{,}00\,\%$ y envolvente de cuantización del Fluke 435-II ($\pm 0{,}05\,\text{A}$, $N_F=1$) para `SCT013-100` ($\times 13{,}5$, $0{,}5\text{--}8\,\text{A}$). | **Generado** (`fig08_calibracion_corriente_residuales.pdf` vía `python tools/generate_paper_figures.py`) |
| Fig. 9 | `fig09_compensacion_fase_fluke` | 1 col. (`\columnwidth`) | Vectorial `.pdf` (matplotlib) | Gráfico doble desde la hoja `Potencia` (Etapa B, 03/12/2026): (a) error normalizado $|E_n(P)|$ y $|E_n(\mathrm{FP})|$ frente al criterio $|E_n| \le 1$; (b) desvío $e_{\mathrm{FP}}$ con barras $\pm U_{\mathrm{comb}}$ en `100 V` compensado ($-42{,}29\,\mu\text{s}$) frente a `10 V` sin compensar. | **Generado** (`fig09_compensacion_fase_fluke.pdf` vía `python tools/generate_paper_figures.py`) |

## Convenciones visuales IEEE recomendadas

- **Ancho exacto de diseño:** en `IEEEtran[journal]`, 1 columna mide `8,89 cm` (`3,5 in`) y 2 columnas miden `18,19 cm` (`7,16 in`). Generar los `.pdf` directamente a esos anchos evita escalados que achiquen las etiquetas.
- **Tipografía:** fuente sans-serif (Helvetica / DejaVu Sans / Arial) con tamaño efectivo $\ge 8\text{ pt}$ tras insertar en la columna.
- **Unidades y ejes:** rotular siempre magnitud y unidad entre corchetes o paréntesis en español (por ejemplo, `Tiempo [ms]`, `Error relativo [%]`, `Corriente eficaz [A]`), con coma decimal o punto consistente en todo el paper.
- **Trazabilidad:** ninguna figura debe utilizar mediciones de `R00` ni del ensayo preliminar con `CH1` saturado como si representaran la calibración final de `R01`.

## Material de apoyo copiado en `material_apoyo/`

Copias ordenadas (con nombres compatibles con Overleaf) del material visual
vigente del repositorio, disponibles para consultar, rotular o incorporar como
figuras complementarias:

| Archivo en `figures/material_apoyo/` | Origen en el repositorio | Contenido |
|---|---|---|
| `r01_esquematico_kicad.pdf` | `hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.pdf` | Esquemático vectorial de 4 páginas de AFE R01 |
| `r01_pcb_superior_original.jpg` | `docs/hardware/fotos/2026-10-08_r01_pcb_superior.jpeg` | Foto cenital sin recorte de la PCB R01 (cara superior) |
| `r01_pcb_inferior.jpg` | `docs/hardware/fotos/2026-10-08_r01_pcb_inferior.jpeg` | Foto cenital de la PCB R01 (cara inferior) |
| `banco_afe_osciloscopio.jpg` | `docs/hardware/fotos/2026-10-08_banco_afe_osciloscopio.jpeg` | Montaje en laboratorio: R01 + generador + osciloscopio |
| `banco_afe_cableado_detalle.jpg` | `docs/hardware/fotos/2026-10-08_banco_afe_cableado_detalle.jpeg` | Detalle de puntas y cableado de prueba sobre R01 |
| `banco_osciloscopio_50hz.jpg` | `docs/hardware/fotos/2026-10-08_banco_osciloscopio_50hz.jpeg` | Captura en osciloscopio Owon a 50 Hz (entrada vs. salida aislada) |
| `banco_generador_twintex.jpg` | `docs/hardware/fotos/2026-10-08_banco_generador_twintex.jpeg` | Generador DDS Twintex TFG-3205E del banco |
| `banco_variac_carga.jpg` | `docs/hardware/fotos/2026-10-15_banco_variac_carga.jpeg` | Variac toroidal y reóstato de carga del ensayo |
| `banco_osciloscopio_tension_red.jpg` | `docs/hardware/fotos/2026-10-15_banco_osciloscopio_tension_red.jpeg` | Osciloscopio Owon con señales de ensayo |
| `banco_afe_prueba_carga.jpg` | `docs/hardware/fotos/2026-10-15_banco_afe_prueba_carga.jpeg` | Ensayo en mesa de R01 conectado a carga |
| `banco_osciloscopio_200hz.jpg` | `docs/hardware/fotos/2026-10-08_banco_osciloscopio_200hz.jpeg` | Osciloscopio Owon en prueba de frecuencia (~200 Hz) |

> **Exclusión deliberada:** las capturas antiguas de `software/uart_adc_viewer/screenshots/` (del 02/09/2026, con 1 solo canal y tarjetas marcadas «Pendiente de integración») no se copiaron porque no reflejan el visor v2 actual.

