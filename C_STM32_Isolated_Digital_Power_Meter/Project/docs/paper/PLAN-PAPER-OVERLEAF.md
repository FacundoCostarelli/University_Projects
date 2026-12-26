# Plan de trabajo del paper en Overleaf

## Estado actual (finalizado al 11/12/2026)

El repositorio contiene el manuscrito IEEE **finalizado** en
[`power_meter_paper.tex`](power_meter_paper.tex) (sin marcadores `\pendiente`
ni recuadros vacíos). La plantilla IEEEtran original se conserva en
[`template/bare_jrnl.tex`](template/bare_jrnl.tex) y las referencias descargadas
están organizadas en [`docs/papers`](../papers/README.md).

El texto refleja el estado completo del proyecto al 11/12/2026 y cumple las
convenciones editoriales IEEE (`248/250` palabras en resumen, palabras clave en
orden alfabético y `25/25` citas en orden secuencial exacto), con su PDF final
compilado archivado en [`power_meter_paper.pdf`](power_meter_paper.pdf) (`16`
páginas, `%PDF-1.5`, `31/31` fuentes embebidas, `0` Type 3, `0` referencias
rotas): arquitectura AFE
R01 *as-built*, adquisición Dual ADC a 10 kS/s con HSE 84 MHz y continuidad
`TIM5`/`MSG_STATUS`, motor DSP IEEE Std 1459-2010 con pasabajos de $150\,\text{Hz}$
y umbrales relativos, calibración del 30/11/2026 (`2026-11-30-r01.json`,
`0,1`--`100 V`, `SCT013-100` en `7,829 A/V` y fase Etapa A $-42{,}29\,\mu\text{s}$),
corrida sostenida de 30 min del 01/12/2026 (`1800,11 s`, `0` pérdidas/overruns,
tiempos `DWT->CYCCNT` medidos con FIR activo `14,15–14,49 ms`), **Etapa B del
03/12/2026 frente al Fluke 435-II** (`|E_n(P)| \le 0{,}06`,
`|E_n(\mathrm{FP})| \le 0{,}39` en `100 V` y verificación contrastiva en `10 V`
sin compensar sobre carga capacitiva), **campaña operativa de campo en el
generador undimotriz** del 10/12/2026, presupuesto GUM ($k=2$: $1{,}12\,\%$ V
en `100 V`; propia $1{,}44\,\%$ I y $1{,}8\text{--}2{,}4\,\%$ P, o $3{,}24\,\%$
y $3{,}4\text{--}3{,}8\,\%$ con $N_F=10$; $\pm 0{,}52^\circ$ fase,
$\pm 0{,}006\text{--}0{,}009$ FP, $\pm 0{,}01\,\text{Hz}$), costo del prototipo
y BOM de reposición RoHS 3 (`USD 132,37–133,89`, `USD 245,46` de materiales
por equipo), tabla comparativa con el estado del arte (Tabla VII) y encuadre
normativo/ODS (Sección IX).

Todas las **9 figuras** (`fig01`--`fig09`) y **7 tablas** (Tablas I--VII) están
generadas y completas. Se mantienen explícitamente delimitados como alcances no
acreditados o trabajo futuro post-entrega el ensayo inductivo a $\mathrm{FP}
\approx 0{,}5$, la optimización $O(1)$ del FIR, el barrido en frecuencia de
`U11A`, el ensayo dieléctrico/certificación IEC y el escalado trifásico.

## Flujo recomendado en Overleaf y compilación local

Para compilar localmente en cualquier PC con `pdflatex` (`MiKTeX`, `TeX Live` o
`TinyTeX`), o auditar citas, llaves y límite de resumen sin LaTeX instalado:

```bash
python tools/build_paper.py --check
python tools/build_paper.py --figures
```

En Overleaf:

1. Crear o abrir el proyecto en Overleaf usando `Blank Project`.
2. Subir `power_meter_paper.tex` como archivo principal (renombrado a `main.tex`
   o configurado como `Main document` desde el menú del proyecto).
3. Compilar con `pdfLaTeX`, compatible con `IEEEtran[journal]` y con los
   paquetes estándar utilizados (`babel`, `amsmath`, `amssymb`, `graphicx`,
   `array`, `tabularx`, `booktabs`, `xcolor`, `cite`, `url`).
4. Crear una carpeta `figures/` junto a `main.tex` y subir cada figura o
   gráfico usando **exactamente los nombres base** definidos en
   [`figures/README.md`](figures/README.md) (`.pdf`, `.png` o `.jpg`). La
   macro `\espaciofigura` reemplaza automáticamente cada recuadro reservado al
   detectar el archivo.
5. Subir solamente los PDFs de referencia necesarios para consulta; no es
   necesario incorporarlos al proyecto LaTeX para compilar.
6. Activar el historial de versiones de Overleaf y asociar cada avance
   importante con un comentario o etiqueta.
7. Antes de cerrar la versión final, buscar todas las ocurrencias de
   `\pendiente` y `\espaciofigura` sin archivo en `figures/`, y descargar el
   ZIP completo junto con el PDF final para archivarlo en el repositorio.

## Orden de edición

### 1. Metadatos y alcance

- Confirmar título, autores, afiliaciones y docente.
- Mantener el alcance como medidor monofásico de tensión y corriente.
- Indicar que R01 es el diseño fabricado y montado.
- Describir R02 solamente como revisión eléctricamente equivalente con
  nomenclatura alternativa.

### 2. Referencias

- Completar autores, publicación, año, volumen, páginas y DOI de las fuentes
  que aún figuren sólo con enlace en
  [`docs/references/ieee-power-meter-references.md`](../references/ieee-power-meter-references.md).
- Mantener todas las entradas de `thebibliography` efectivamente citadas en el
  texto.
- Usar IEEE 1459 para las definiciones de potencia y factor de potencia.
- Usar IEC 61000-4-7 para el alcance y límites del estimador de armónicos.
- Usar JCGM 100 y NIST TN 1297 para el presupuesto de incertidumbre.
- Usar las notas del IL300 para justificar el aislamiento y la realimentación
  óptica.

### 3. Figuras y tablas

Los 9 activos gráficos enlazados desde `power_meter_paper.tex` están todos
completos e inventariados en [`figures/README.md`](figures/README.md):

- `fig01_arquitectura_general`: diagrama de bloques general del sistema — **generada** en [`figures/fig01_arquitectura_general.pdf`](figures/fig01_arquitectura_general.pdf) (`python tools/generate_paper_figures.py`);
- `fig02_afe_r01_esquema_pcb`: fotografía cenital de la placa R01 montada — **lista** en [`figures/fig02_afe_r01_esquema_pcb.jpg`](figures/fig02_afe_r01_esquema_pcb.jpg) (con esquemático vectorial de apoyo en `figures/material_apoyo/r01_esquematico_kicad.pdf`);
- `fig03_pipeline_firmware`: flujo de tiempo real ADC/DMA/TIM5/DSP/TFT/UART — **generada** en [`figures/fig03_pipeline_firmware.pdf`](figures/fig03_pipeline_firmware.pdf) (`python tools/generate_paper_figures.py`);
- `fig04_interfaz_tft_visor`: compuesto 300 dpi con páginas 1--3 reales del ILI9341 (03/12/2026) y captura real de `uart_adc_viewer` (01/12/2026) — **lista** en [`figures/fig04_interfaz_tft_visor.png`](figures/fig04_interfaz_tft_visor.png);
- `fig05_simultaneidad_dual_adc`: formas de onda y residuo de la Etapa 1 Dual ADC ($\Delta t = +29\,\text{ns}$) — **generada** en [`figures/fig05_simultaneidad_dual_adc.pdf`](figures/fig05_simultaneidad_dual_adc.pdf) (`python tools/generate_paper_figures.py`);
- `fig06_tiempos_ejecucion_cpu`: perfil de ejecución `DWT->CYCCNT` sin FIR y con FIR activo en 30 min ($14{,}15\text{--}14{,}49\,\text{ms}$, $0$ overruns) — **generada** en [`figures/fig06_tiempos_ejecucion_cpu.pdf`](figures/fig06_tiempos_ejecucion_cpu.pdf) (`python tools/generate_paper_figures.py`);
- `fig07_calibracion_tension_residuales`: ajuste log-log y residuales del canal de tensión (0,1–100 V, 30/11/2026) — **generada** en [`figures/fig07_calibracion_tension_residuales.pdf`](figures/fig07_calibracion_tension_residuales.pdf) (`python tools/generate_paper_figures.py`);
- `fig08_calibracion_corriente_residuales`: ajuste y residuales del canal de corriente (`SCT013-100`, $\times 13{,}5$, 0,5–8 A) — **generada** en [`figures/fig08_calibracion_corriente_residuales.pdf`](figures/fig08_calibracion_corriente_residuales.pdf) (`python tools/generate_paper_figures.py`);
- `fig09_compensacion_fase_fluke`: contraste Etapa B (03/12/2026) frente al Fluke 435-II ($|E_n(P)|$, $|E_n(\mathrm{FP})|$ y desvío $e_{\mathrm{FP}}$ en `100 V` compensado vs. `10 V` sin compensar) — **generada** en [`figures/fig09_compensacion_fase_fluke.pdf`](figures/fig09_compensacion_fase_fluke.pdf) (`python tools/generate_paper_figures.py`).

Tablas incorporadas (Tablas I--VII):

- Tablas I--IV: parámetros implementados, escalas del divisor de tensión, verificación reproducible en placa/host (incluyendo corrida de 30 min y tiempos CPU medidos) y coeficientes/métricas de calibración lineal V/I del 30/11/2026;
- Tablas V--VII: contraste de potencia y factor de potencia Etapa B (03/12/2026) contra Fluke 435-II (Tabla V), presupuesto de incertidumbre GUM con verificación en Etapa B (Tabla VI) y comparación técnica con el estado del arte (Tabla VII).

Cada figura debe tener una fuente o aclaración de elaboración propia. No usar
una figura histórica de R00 como si correspondiera a R01.

### 4. Metodología experimental

La sección de metodología en `power_meter_paper.tex` sigue los protocolos de
[`docs/calibration/`](../calibration/protocolo-calibracion-canal-tension.md).
Al cerrar los ensayos, confirmar y completar en el texto los datos reales de
ejecución:

- **Patrones por escala:** multímetro digital de banco True-RMS de $6\frac{1}{2}$ dígitos y generador senoidal para las escalas bajas de tensión (`0,1 V` = $70{,}7\,\text{mV}_{\text{rms}}$ y `1 V` = $0{,}707\,\text{V}_{\text{rms}}$), dado que el Fluke 435-II especifica su medición de tensión RMS entre 1 V y 1000 V; analizador Fluke 435-II para `10 V`, `100 V`, `220 Vrms`, corriente y potencia;
- **Configuración del Fluke 435-II:** número de serie, certificado de calibración vigente (si existe), sonda de corriente empleada (cuya incertidumbre debe sumarse a los $\pm 0{,}5\,\% \pm 5$ cuentas del canal de corriente) y selección explícita del método de cálculo **`Classic` (IEEE 1459)** en lugar del modo por defecto `Unified`;
- fuente de tensión, transformador separador, variac y cargas utilizadas (resistiva, inductiva $\mathrm{FP}\approx 0{,}8$ y $0{,}5$, capacitiva para signo de $Q_1$ y no lineal);
- condición efectiva de `U11A` (ganancia $\times 13{,}5$ vs. $\times 1$) tras M1 y reposo de `PA0` con `R7` = 5,6 k$\Omega$ tras M2;
- configuración exacta de espiras en la pinza `SCT013-100`, temperatura ambiente y repeticiones;
- criterio de descarte de muestras inválidas y ventanas con `ADC_DISCONTINUITY`.

### 5. Resultados incorporados al 11/12/2026 y fronteras de alcance

**Ya incorporados en el manuscrito:**
- escalas activas de tensión (`0,1 V`–`100 V`) frente a `UT-61E` y `Fluke 435-II`: $R^2 \ge 0{,}99993$, no linealidad $\le 0{,}25\,\%\text{FS}$, máx. $|e_{\text{adj}}| = 0{,}24\,\%$ en `100 V` (Tabla IV y Fig. 7);
- canal de corriente (`SCT013-100`, $\times 13{,}5$, $N_V=N_F=1$, $0{,}5\text{--}8\,\text{A}$): $m = 7{,}829\,\text{A/V}$, $R^2 = 0{,}99961$, residual $\le 0{,}087\,\text{A}$, ruido en vacío $0{,}071\,\text{A}$, tope $\approx 8{,}6\,\text{A}_{\text{rms}}$ (Tabla IV y Fig. 8);
- desfase angular Etapa A en `100 V` ($\mathrm{FP}\approx 1$, 5 capturas): $\overline{\Delta t} = -42{,}290\,\mu\text{s}$, $\sigma = 1{,}215\,\mu\text{s}$, $u_A = 0{,}543\,\mu\text{s}$ (Sección VIII-B);
- contraste Etapa B del 03/12/2026 frente al Fluke 435-II (`N_V = N_F = 1`, amoladora en vacío, bomba de vacío Dixter 2809 y capacitor $1500\,\mu\text{F}$): $|E_n(P)| \le 0{,}06$ y $|E_n(\mathrm{FP})| \le 0{,}39$ en `100 V`, con verificación contrastiva en `10 V` sin compensar ($e_{\mathrm{FP}} = -0{,}021\text{ a }-0{,}040$, $|E_n| = 1{,}08\text{--}2{,}07$, Tabla V y Fig. 9);
- campaña operativa de campo en el generador undimotriz del 10/12/2026 (vacío hasta $69{,}8\,\text{V}_{\text{rms}}$ y lámparas en paralelo);
- repetibilidad Tipo A medida en V (`0,016 %`), I (`0,012 %`) y verificación GUM en Etapa B incorporadas en Tabla VI;
- adquisición sostenida de 30 min con AFE R01 + TFT + visor (`01/12/2026`): `1800,11 s` en `COM10` (`140 622` bloques, `9 000` ventanas, `0` pérdidas/overruns, $f_s = 9999{,}65 \pm 0{,}00\,\text{Hz}$ [`-35,3 ppm`]), tiempos `DWT->CYCCNT` medidos con FIR activo (`14,15–14,49 ms`, Fig. 6), costo real/BOM RoHS 3 (`USD 132,37–133,89`), Tabla VII comparativa y encuadre normativo/ODS.

**Fronteras de alcance y líneas futuras post-entrega:**
- ensayo inductivo a $\mathrm{FP}\approx 0{,}5$ con $N_F$ multiplicado y barrido en frecuencia ($50\,\text{Hz}\text{--}2{,}5\,\text{kHz}$) de la AFE y `U11A`;
- optimización $O(1)$ de la rama de tensión del FIR, mejoras analógicas opcionales (filtro RC, `R9`, `U11A`), evolución R02 a $220\,\text{V}_{\text{rms}}$ CAT II/III con ensayo dieléctrico y escalado trifásico.

### 6. Cierre editorial y compilación en Overleaf

- El manuscrito `power_meter_paper.tex` ya no contiene marcadores `\pendiente` ni recuadros vacíos (las 9 figuras están completas en `figures/`), y su PDF definitivo compilado en Overleaf quedó archivado en [`power_meter_paper.pdf`](power_meter_paper.pdf) cumpliendo los criterios técnicos base de IEEE PDF eXpress (`%PDF-1.5`, `0` Type 3, `0` fuentes sin embeber, sin cifrado). Para validaciones oficiales en revista/congreso, pasar la verificación en el portal IEEE PDF eXpress (#16).

## Extensión del manuscrito y estrategia según destino

El borrador actual en `IEEEtran[journal]` presenta una extensión aproximada de
**10 páginas** (~4.700 palabras de prosa sin contar resumen, tablas, figuras ni
referencias; **9 figuras** —3 `figure*` de doble columna y 6 de una columna— y
**6 tablas** —3 `table*` y 3 de una columna—), más bloques transitorios de
borrador en la Sección IX (239 palabras) y notas `\pendiente`.

| Destino | Límite habitual | Estado y criterio vigente |
|---|---|---|
| **Entrega Medidas Electrónicas I (30/11/2026)** | Sin límite estricto (~10 pág. adecuado) | **Óptimo tal como está.** Conservar la trazabilidad completa para la defensa. |
| **IEEE TIM** (*Trans. Instrum. Meas.*) | 8–12 páginas | Dentro del rango normal de un *full paper* experimental. |
| **IEEE Latin America Transactions** | **8 páginas** máx. | Excede ~2 páginas; se reduce sin perder rigor al cerrar los ensayos. |
| **CASE / RPIC / Argencon** (`conference`) | **6 páginas** máx. | Requiere una versión condensada específica (~3.000 palabras, 5–6 figuras y 3–4 tablas). |

### Criterio de trabajo

- **No recortar antes de la entrega del 30/11:** mantener la estructura de ~10 páginas hasta cargar los resultados experimentales de banco (M1/M2, capturas de `fig04`, calibración en tensión/corriente y contraste con Fluke 435-II).

### Hoja de ruta posterior para bajar a 8 páginas (sin perder rigor técnico)

1. **Retirar texto transitorio al cerrar el banco (−0,6 a −0,8 pág.):** eliminar la Sección IX (*Limitaciones conocidas y trabajo pendiente*) y los avisos provisionales *as-built*, sintetizando las líneas futuras en un párrafo breve dentro de Conclusiones.
2. **Unificar calibración V e I (−0,4 a −0,5 pág.):** fusionar `fig07` (tensión) y `fig08` (corriente) en una única `figure*` con subpaneles `(a)` y `(b)` lado a lado.
3. **Ajustar altura de `fig02` (−0,3 a −0,4 pág.):** reducir la fotografía del AFE R01 a una columna (`\columnwidth`) o `0.55\textwidth`.
4. **Compactar Tabla I y prosa en ~10 % (−0,5 pág.):** evitar duplicar en la Tabla I valores ya detallados en las Secciones IV–VI y sintetizar la redacción en esas secciones.

## Ampliaciones futuras: Tabla comparativa (*Benchmarking*) y Póster técnico

### 1. Tabla comparativa con el estado del arte (*Benchmarking*)

Una vez cerrados los ensayos de banco frente al Fluke 435-II y conciliado el costo *as-built* de la BOM, se prevé incorporar una tabla comparativa frente a las referencias de la Introducción (`OpenZmeter` [4], `Sánchez-Sutil et al.` [5], `Bustos et al.` [6], `Chatterjee y Dalapati` [10] y eventuales prototipos 2023–2026) orientada a revisiones en *Elektron* o *IEEE Latin America Transactions*:

| Criterio / Métrica | Datos de este trabajo (AFE R01) | Valor frente al revisor |
|---|---|---|
| **Arquitectura MCU / DSP** | STM32F446RE (Cortex-M4F, 84 MHz, HSE Bypass) | Cómputo embebido en tiempo real sin necesidad de SoC/Linux (a diferencia de soluciones con Raspberry Pi). |
| **Aislamiento de tensión** | Óptico lineal diferencial (doble IL300 + 2× URA2415YMD) | Diferenciador frente a transformadores de tensión voluminosos o divisores resistivos no aislados. |
| **Muestreo y simultaneidad** | Dual ADC 12 bits simultáneo, $10\,\text{kS/s}$/canal, $\Delta t = +29\,\text{ns}$ | Métrica experimental fuerte frente a prototipos con muestreo multiplexado o sin caracterización de *skew*. |
| **Estabilidad temporal** | $9999{,}85 \pm 0{,}03\,\text{Hz}$ ($-15{,}1\,\text{ppm}$) + detección de huecos `TIM5` | Demuestra determinismo temporal y trazabilidad de ventana continua. |
| **Marco teórico de potencia** | IEEE Std 1459-2010 ($P, S, Q_1, N, \mathrm{FP}_1$), $D$ derivada, $\mathrm{THD}$, $I_{h2\dots 15}$ | Distingue al instrumento de medidores básicos limitados a $P$, $S$ o potencia reactiva de Budeanu. |
| **Compensación de fase** | Retardo fraccionario FIR 63 taps ($\le 0{,}00007^\circ$ numérico) | Justifica la exactitud de potencia activa bajo cargas inductivas ($\mathrm{FP} = 0{,}5$). |
| **Alcance / Normativa** | Monofásico, ADC interno 12 bits, indicador armónico (no conforme IEC 61000-4-7) | Transparenta compromisos de diseño (*trade-off* costo/complejidad vs. prestaciones). |
| **Exactitud / Error máx.** | Tensión `100 V`: $\le 0{,}24\,\%$; I (`4–8 A`): $\le 1{,}15\,\%$ (`0,087 A` máx.); P en Etapa B *pendiente* | Acredita linealidad V/I frente a Fluke y UT-61E; resta cierre de potencia Etapa B. |
| **Incertidumbre (GUM)** | Presupuesto JCGM 100 ($k=2$) con Tipo A medido V/I (`0,016 %` / `0,012 %`) y covarianza $V_{\text{REF}}$ | Diferenciador metrológico frente a artículos de bajo costo que omiten $U_{95\%}$. |
| **Verificación reproducible** | 16 suites C en host + 238 pruebas PC (136 visor + 102 herramientas) + CRC-32 en calibración | Acredita ingeniería de software reproducible y mantenibilidad. |
| **Costo estimado de BOM** | *Pendiente BOM as-built completa* (USD) | Sustenta cuantitativamente la propuesta de bajo costo frente a un analizador comercial. |

#### Reglas metodológicas para completar la tabla

1. **No ocultar limitaciones propias:** mantener explícita la fila de *Alcance / Normativa* (monofásico, 12 bits, sin conformidad IEC 61000-4-7) al comparar contra plataformas como OpenZmeter (ADC externo y soporte trifásico/normativo).
2. **Cruzar únicamente contra datos verificados de cada artículo:** no colocar `"N/A"` sin verificar el texto completo de cada fuente original.
   - **PDFs académicos ya archivados en `docs/papers/academic/`:** texto completo disponible para `OpenZmeter` (`Viciana-2018-OpenZmeter-low-cost-energy-smart-meter.pdf`), `Sánchez-Sutil et al.` (`Oliveira-2019-open-source-low-cost-PV-smart-meter.pdf`) y `Bustos et al.` (`Bustos-2019-medicion-potencia-inalambrico-trifasica-UTN-FRLP-CITTIE.pdf`), además de la biblioteca de 19 documentos en `docs/papers/academic/undimotriz/` (con las tres fuentes citadas de contexto UTN FRBA / CYTED: `[7]`–`[9]`). Para `[3]` (Mujumdar y Joshi 2010) y `[10]` (Chatterjee y Dalapati 2020) sólo figuran metadatos/resumen verificados por DOI en [`ieee-power-meter-references.md`](../references/ieee-power-meter-references.md); descargar sus PDFs de IEEE Xplore antes de volcarlos a la tabla.
   - **Insumos de costo en [`purchasing/resumen-compras.md`](../../purchasing/resumen-compras.md):** existen comprobantes documentados por **$ 143.404,01 ARS** (~USD 95 al TC 1.510:1 registrado en factura) para `OP77FP`, `IL300-DEFG`, `MCP6002-I/P`, `LM2596S`, pasivos SMD y presets `3296W502`. Para declarar el costo unitario *as-built* del prototipo en USD resta sumar la fabricación de la PCB (JLCPCB), `NUCLEO-F446RE`, pinza `SCT013-100`, display `ILI9341` y los dos módulos `URA2415YMD-10WR3` (prorrateando por unidad montada).

### 2. Póster académico y de exposición

En paralelo al cierre del artículo se prevé confeccionar un póster técnico (formato A0/A1 vertical para defensa y exposición departamental) reutilizando directamente los activos vectoriales y fotográficos de [`figures/`](figures/README.md):

- **Encabezado:** título, autores (Grupo 5, Medidas Electrónicas I — R4053), afiliación UTN FRBA y resumen visual del objetivo.
- **Bloque 1 — Arquitectura y Hardware AFE R01:** diagrama general [`fig01_arquitectura_general.pdf`](figures/fig01_arquitectura_general.pdf) y fotografía cenital [`fig02_afe_r01_esquema_pcb.jpg`](figures/fig02_afe_r01_esquema_pcb.jpg) destacando la barrera galvánica (`GND1`/`GND2`, doble IL300 y doble fuente aislada).
- **Bloque 2 — Tiempo real y Procesamiento DSP (IEEE 1459):** pipeline [`fig03_pipeline_firmware.pdf`](figures/fig03_pipeline_firmware.pdf), presupuesto de CPU [`fig06_tiempos_ejecucion_cpu.pdf`](figures/fig06_tiempos_ejecucion_cpu.pdf) e interfaz local/PC (`fig04`).
- **Bloque 3 — Resultados experimentales y Benchmarking:** simultaneidad Dual ADC [`fig05_simultaneidad_dual_adc.pdf`](figures/fig05_simultaneidad_dual_adc.pdf) ($\Delta t = +29\,\text{ns}$), curvas de calibración y contraste frente al Fluke 435-II (`fig07`–`fig09`), presupuesto de incertidumbre GUM y la tabla comparativa con el estado del arte.

## Control de consistencia y política antiplagio IEEE

Conforme a la guía oficial de derechos y plagio de IEEE
(<https://www.ieee.org/publications/rights/plagiarism>, *IEEE PSPB Operations
Manual* §8.2.1.B y §8.2.4.F), donde el plagio se define como *el uso de ideas,
procesos, resultados o palabras previas de terceros sin reconocer
explícitamente al autor y fuente original* (evaluado en cinco niveles de
severidad, desde copia literal sin cita hasta parafraseo impropio o citas sin
delimitación), el manuscrito cumple y debe mantener las siguientes garantías:

1. **Redacción y paráfrasis original (Niveles 1–5 de IEEE):**
   - El texto del artículo está redactado íntegramente en español técnico propio a partir de la implementación real del repositorio; no contiene párrafos ni oraciones copiadas o traducidas literalmente de normas, hojas de datos ni artículos externos.
   - Si en futuras ediciones se incorpora una cita textual literal (incluso breve) de una norma o artículo, debe colocarse obligatoriamente entre comillas (```...''`) con su `\cite{...}` inmediata para no incurrir en plagio de Nivel 5.
2. **Atribución explícita en el punto de uso:**
   - Toda definición normativa (IEEE Std 1459-2010 `[1]`, IEC 61000-4-7 `[2]`, JCGM 100:2008 `[24]`, NIST TN 1297 `[25]`), antecedente académico de medición (`Mujumdar y Joshi` `[3]`, `OpenZmeter` `[4]`, `Sánchez-Sutil et al.` `[5]`, `Bustos et al.` `[6]`, `Chatterjee y Dalapati` `[10]`), contexto del laboratorio undimotriz UTN FRBA / CYTED (`Pelissero et al. (2020)` `[7]`, `Pelissero et al. (2019)` `[8]`, `Red REMAR CYTED (2024)` `[9]`), nota de aplicación (`Vishay AN50` `[14]`, `Analog Devices MT-001` `[21]`) y hoja de datos o manual de componentes/patrones (`[11]`–`[13]`, `[15]`–`[20]`, `[22]`–`[23]`) se cita en el párrafo exacto donde se utiliza el concepto o especificación.
   - En la Sección VI se explicita que las primitivas base del controlador ILI9341 se adaptaron a STM32F446RE HAL sobre una capa propia de redibujado por etapas.
3. **Originalidad de figuras, fotografías y gráficos (prevención de Nivel 3):**
   - **Prohibido copiar o redibujar diagramas de hojas de datos o de otros papers** (p. ej., figuras de Vishay AN50, RM0390 o diagramas de OpenZmeter) sin permiso escrito del titular de copyright y línea formal de atribución.
   - Las figuras `fig01`, `fig03`, `fig05` y `fig06` son gráficos vectoriales de **elaboración propia** generados de forma reproducible con [`tools/generate_paper_figures.py`](../../tools/generate_paper_figures.py) sobre la arquitectura y mediciones del grupo; `fig02` es una fotografía original de la placa AFE R01 fabricada; y `fig04`, `fig07`, `fig08` y `fig09` se completarán exclusivamente con capturas y mediciones propias en banco.
4. **Auto-plagio, publicación duplicada y evolución de entregas (*Evolutionary Exception*, PSPB §8.2.1.B.9):**
   - Los informes internos de cátedra (`1era_Entrega_Proyecto_ME1_G5_2026.pdf` y `Documentacion_Preliminar_PCB_R01.docx`) son entregas académicas no publicadas; sin embargo, si parte del trabajo se publica primero en actas de congreso (*CASE* / *RPIC* / *Argencon*) o servidor de *preprints* y luego se amplía para revista (*IEEE Latin America Transactions* / *Elektron*), es obligatorio **declarar y citar la versión previa** en la carta de envío y en la Introducción, aportando contenido experimental sustancialmente nuevo.
   - No enviar simultáneamente el mismo manuscrito a dos congresos o revistas.

### Lista de control antes de enviar una versión

- no afirmar conformidad IEC ni Clase 0.5 sin ensayo normativo;
- no presentar ERC/DRC como validación física;
- no presentar la BOM del esquemático como BOM *as-built*;
- no trasladar resultados de R00, del prototipo TFT sin AFE o de R02 a R01 sin evidencia;
- sincronizar números, unidades, tablas y conclusiones con los datos medidos;
- revisar que toda cita del texto exista en la bibliografía, que ninguna figura provenga de terceros sin permiso y que no queden `\pendiente` ni recuadros sin imagen;
- **IEEE PDF eXpress:** antes de enviar a congreso o revista IEEE, auditar el `.pdf` compilado final (Overleaf) confirmando `%PDF-1.4+`, `0` fuentes Type 3, `0` fuentes sin embeber, sin cifrado ni enlaces interactivos (las figuras vectoriales de `tools/generate_paper_figures.py` ya usan `pdf.fonttype = 42`), retirar el encabezado `\markboth{Borrador de trabajo...}` y pasar la validación oficial del portal IEEE PDF eXpress;
- **PDF/A (solo repositorio institucional):** no es requerido para cátedra, IEEE PDF eXpress ni los manuales de `docs/manuals/` (ya auditados con `0` Type 3 y `0` fuentes sin embeber); si posteriormente se deposita en RIA-UTN, generar una copia separada en `PDF/A-2b`;
- descargar el PDF final desde Overleaf y archivarlo junto con la versión correspondiente del código fuente.

## Archivos de referencia del repositorio

- [Manuscrito LaTeX](power_meter_paper.tex)
- [PDF compilado final (16 páginas)](power_meter_paper.pdf)
- [Catálogo de figuras](figures/README.md)
- [Plantilla IEEEtran original](template/bare_jrnl.tex)
- [Referencias bibliográficas](../references/ieee-power-meter-references.md)
- [Bibliografía descargada](../papers/README.md)
- [Estado del proyecto (05/09)](../status/2026-09-05-estado-proyecto.md)
- [Auditoría integral](../audits/2026-09-05-revision-integral-monofasica.md)
