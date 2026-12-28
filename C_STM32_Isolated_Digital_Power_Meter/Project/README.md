# Vatímetro digital monofásico de precisión con aislamiento galvánico

[English](README_ENG.md) | **Español**

> **Nota de publicación (26/12/2026):** copia del proyecto publicada en University_Projects con autorización del Grupo 5. La licencia no cambia: leer el proyecto es libre, y reutilizarlo requiere permiso del grupo. No se incluyen los PDF de terceros, los videos que ya están en YouTube ni los archivos de configuración del repositorio original. Los enlaces a `github.com/ebelmonteutn/power-meter` (issues, pull requests y avisos de seguridad) llevan al repositorio privado del grupo: solo los abre el equipo.

Proyecto de **Medidas Electrónicas I (R4053), Grupo 5**, Departamento de Ingeniería Electrónica, **Universidad Tecnológica Nacional — Facultad Regional Buenos Aires (UTN FRBA)**, vinculado al laboratorio de energía undimotriz.

- **Fecha de entrega:** 30 de noviembre de 2026
- **Alcance comprometido:** Monofásico (un canal de tensión y un canal de corriente sincrónicos). *(La ampliación a trifásico queda como línea de desarrollo futura para 2027).*
- **Instrumento patrón de referencia:** Fluke 435-II
- **Manual de usuario:** [docs/manuals/manual_usuario_vatimetro.pdf](docs/manuals/manual_usuario_vatimetro.pdf) *(operación, seguridad, escalas y visor en PC)*
- **Release de entrega (visor Windows/Linux):** v1.0.0 *(ejecutables autocontenidos, `LICENSE`, `THIRD_PARTY_NOTICES.md` y `SHA256SUMS`; está en el repositorio privado del grupo. En esta copia, el visor se ejecuta con Python, ver 4.4)*

## Licencia y uso

Por ahora, este es un **proyecto educativo privado**. Los contenidos propios
se pueden usar únicamente por integrantes del equipo, docentes y colaboradores
autorizados con fines educativos y de evaluación. No se autoriza su
redistribución, publicación, uso comercial ni incorporación en otros proyectos
sin permiso escrito. Consulte el archivo [LICENSE](LICENSE) para conocer los
detalles y las excepciones aplicables a componentes de terceros, así como
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) para el inventario de licencias
y avisos de terceros.

La aplicación de escritorio del visor UART (`software/uart_adc_viewer/`) se
distribuye de forma independiente bajo **GNU GPL-3.0** (véase
[software/uart_adc_viewer/LICENSE](software/uart_adc_viewer/LICENSE)) por su
integración con `PyQt6`. El firmware STM32, los diseños de hardware y la
documentación del repositorio se mantienen bajo [LICENSE](LICENSE).

Para colaborar en el proyecto, reportar fallos o consultar el historial de
versiones, revisá [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md)
y [CHANGELOG.md](CHANGELOG.md).

---

## 1. Descripción general

El proyecto consiste en un **analizador de potencia y calidad de energía monofásico de bajo costo y alta precisión**, dotado de aislamiento galvánico reforzado en el acondicionamiento analógico, adquisición síncrona mediante microcontrolador ARM Cortex-M4F, cálculo de parámetros según la norma **IEEE Std 1459-2010**, visualización local en panel TFT y telemetría digital de alta velocidad hacia una estación de monitoreo en PC.

```
       +-----------------------------------------------------------------------------------------+
       |                                      SEÑALES DE ENTRADA                                 |
       |  Tensión: 4 escalas activas hasta 100 Vp (R15 s/montar) | I: SCT013-100 (×13,5, ≤8 Arms)|
       +------------------------------------+------------------------------------+---------------+
                                            |                                    |
                                            v                                    v
       +-----------------------------------------------------------------------------------------+
       |                         FRONT-END ANALÓGICO AISLADO (AFE R01)                           |
       |  Canal V: Divisor (100k/1M/10M) + Doble IL300-D + OP77FP + MCP6002 (LPF Activo)         |
       |  Canal I: Pinza SCT013-100 + Carga + MCP6002 (Filtro Activo)                            |
       |  Alimentación: PHiNK URA2415YMD-10WR3 (±15 V aislados) + LM7805 + AMS1117-3.3           |
       +------------------------------------+------------------------------------+---------------+
                                            | (PA0 / A0)                         | (PA1 / A1)
                                            +------------------+                 |
                                                               |                 |
                                                               v                 v
+------------------------------------------------------------------------------------------------+
|                         SISTEMA EMBEBIDO: NUCLEO-F446RE (STM32F446RE @ 84 MHz)                 |
|                                                                                                |
|  * Base de tiempo: HSE Bypass (8 MHz ST-LINK MCO, SYSCLK = 84 MHz exactos, respaldo HSI)       |
|  * Adquisición síncrona: Dual ADC (ADC1 + ADC2 en ADC_DUALMODE_REGSIMULT) a 10 kS/s por canal  |
|    disparado por TIM2_TRGO (skew medido Delta t = +29 ns) y marcas TIM5 a 1 MHz                |
|  * Transferencia: DMA2 Stream 0 circular (32 bits desde ADC_CDR) + Cola de 3 bloques           |
|  * Procesamiento DSP (CMSIS-DSP + signal_tools + calibración R01 v2 + FIR fase 100V):          |
|    - Vrms, Irms (total y AC), Vdc, Idc, f (LPF 150 Hz + regularidad 5% + histéresis, #41)      |
|    - Potencias IEEE Std 1459-2010: P, S, Q1, N, D, FP, FP1 (cos phi1) en ventana coherente     |
|    - Calidad de energía: THD_V/I (hasta h40), FC, h2--h15 (RFFT Hann 2048) y umbrales rel.     |
|                                                                                                |
|       +------------------------------------+       +------------------------------------+      |
|       |     INTERFAZ LOCAL (SPI1 + DMA)    |       |      TELEMETRÍA SERIE (USART2 TX)  |      |
|       |  Display TFT ILI9341 (240x320)     |       |  DMA1 Stream 6 a 921 600 baud, 8N1 |      |
|       |  3 páginas (V/I, Pot., THD/h2-h15) |       |  Tramas COBS + CRC-16 v2:          |      |
|       |  Pulsador NA/NC PB8/PB9            |       |  * MSG_SAMPLES / MSG_STATUS (1 Hz) |      |
|       |  Indicadores: ADQ, CAL, SAT, CLP, PM|      |  * MSG_POWER_MEASUREMENTS (5 Hz)   |      |
|       +------------------------------------+       +-----------------+------------------+      |
+----------------------------------------------------------------------|-------------------------+
                                                                       |
                                                                       v (USB / VCP)
+------------------------------------------------------------------------------------------------+
|                           ESTACIÓN DE CONTROL EN PC (uart_adc_viewer)                          |
|  * Aplicación gráfica en Python (PyQt6 / Qt) bajo GNU GPL-3.0                                  |
|  * Osciloscopio multicanal en tiempo real y analizador de espectro armónico (FFT)              |
|  * Tarjetas IEEE 1459 (P, S, Q1, N, D, FP), autoescala V/mV A/mA, alerta >=30 Vrms y alarmas   |
|  * 136 pruebas automatizadas del visor (+ 102 de herramientas/smoke en --pc-test)              |
+------------------------------------------------------------------------------------------------+
```

---

## 2. Estado del proyecto (al 13 de diciembre de 2026)

| Subsistema / Módulo | Estado actual | Evidencia técnica y validación | Próximos pasos |
|---|---|---|---|
| **Hardware AFE R01** | **Montado y relevado (*as-built*).** PCB fabricada por JLCPCB con `R1`–`R3` en `100 kΩ`/`1 MΩ`/`10 MΩ` (1/11, 1/111, 1/1111), **`R15` sin montar** (4 escalas activas hasta 100 Vp), `R9 = 8,2 kΩ`, `R8`/`R10` Bourns 3296W (`5 kΩ`), `IL300-D`, `OP77FP`, `MCP6002`, `U11A ×13,5` y fuentes PHiNK `URA2415YMD-10WR3`. | Proyecto KiCad 10 con 0 errores ERC ([Esquema R01](hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.pdf), [BOM](hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.xlsx)). Calibración física en banco del 30/11 sobre placa *as-built* ([estado R01](docs/status/2026-11-30-calibracion-r01.md)); diagnóstico §10 de ruido HF en [19/11](docs/status/2026-11-19-ensayos-laboratorio.md). | Opcional / post-entrega: filtro RC (`1 kΩ`/`10 nF C0G`) en `A0`/`A1`, `R9` (~`12 kΩ`), ajuste `R10`/`R8`, eventual rework `U11A` (>8 A) y foto de etiqueta `SCT013-100`. |
| **Adquisición Dual ADC** | **Completada y validada con AFE R01.** Captura síncrona `ADC1`+`ADC2` (`ADC_DUALMODE_REGSIMULT`) a 10 kS/s vía `TIM2_TRGO`, `DMA2_Stream0` en prioridad muy alta (PR #28) y continuidad temporal `TIM5`/`measurement_window`/`MSG_STATUS` (PR #29, cierra #12). | Etapa 1 en placa ($\Delta t = +29\,\text{ns}$, $r = 0{,}999997$), corte `TIM2` (B8) y **corrida sostenida de 30 min con AFE R01 + TFT + visor** (0 tramas inválidas/saltos/overruns en `140 622` bloques, [informe #14](docs/status/2026-12-01-validacion-adquisicion-sostenida-issue-14.md)). | Habilitar interrupción `OVR` del ADC (#30). |
| **Procesamiento DSP** | **Completado y calibrado en `main`.** IEEE 1459 ($P, S, Q_1, N, D, \text{FP}, \text{FP}_1$), RMS, frecuencia con LPF 150 Hz + regularidad 5 % + umbrales relativos (#41, PR #59), THD hasta h40, h2–h15, registro de calibración R01 v2 ([`2026-11-30-r01.json`](docs/calibration/datos/2026-11-30-r01.json)) y FIR de retardo fraccionario (`−42,29 µs` en `100V`). | **16 suites C de host** aprobadas. En `1800 s` con FIR activo en Release: bloques intermedios `1,69–3,42 ms`, cierre `14,15–14,49 ms` absorbido sin overruns por la cola ([informe #14](docs/status/2026-12-01-validacion-adquisicion-sostenida-issue-14.md)). | Optimizar FIR fraccionario a $O(1)$ por debajo de `12,8 ms` (#40). |
| **Base de tiempo** | **Completada.** **HSE Bypass** (8 MHz ST-LINK MCO, `SYSCLK = 84 MHz` exactos) con respaldo automático a HSI y bandera `CLOCK_HSI_FALLBACK`. | Medida en placa durante 30 min con AFE y TFT activos: $9999{,}65 \pm 0{,}00\,\text{Hz}$ ($-35{,}3\,\text{ppm}$, dentro de `±100 ppm`). | Mantener trazabilidad para el presupuesto de incertidumbre. |
| **Display TFT (ILI9341)** | **Completado y validado con AFE R01.** 3 páginas (incluyendo página 3 de armónicos h2–h15/`FP1`/`FC`, PR #32), indicador de rango/sobre-rango y pulsador externo NA/NC en `PB8`/`PB9` (PR #35/#37, cierra #33). `SAT` muestra guiones (sin detector analógico). | Pruebas C de host (`test_tft_layout.c`, `test_medidas_fmt.c`, `test_medidas_adaptador.c`, `test_page_button.c`), ensayos B1–B13 ([19/11 y 28/11](docs/status/2026-11-19-ensayos-laboratorio.md)) y validación sostenida de 30 min con AFE R01 (#14). | — |
| **Build Firmware STM32** | **Completado.** Compilación oficial automatizada en Windows vía STM32CubeIDE CLI (`Debug` y `Release`, 0 errores / 0 warnings) y receta ARM en Linux/WSL. | [tools/build_firmware.py](tools/build_firmware.py) con verificación estricta de `Debug` y `Release` en CI + pruebas unitarias en [test_build_firmware.py](tools/tests/test_build_firmware.py). | Mantener compilación limpia en cada commit (grabar siempre `Release`). |
| **Software de PC** | **Completado.** Visor `uart_adc_viewer` (PyQt6, GNU GPL-3.0) con soporte v2, autoescala coherente V/mV y A/mA (PR #39), advertencia `≥30 Vrms` (PR #56, #43), `--self-test`, releases empaquetadas y `THIRD_PARTY_NOTICES.md`. | **136 pruebas del visor** + **102 pruebas** de smoke/registro/herramientas en `--pc-test` aprobadas, y validación en vivo de 30 min en `COM10` (#14). | Exportación de mediciones (#38) y soporte de `MSG_QUALITY` (#42). |
| **Selector físico de rango** | **Completado.** `range_selector` en `D2, D4--D7` con antirrebote de 30 ms, `RANGE_UNSTABLE` y conmutación automática en visor (PR #5). | Verificado en placa NUCLEO-F446RE ([informe](docs/status/2026-10-19-verificacion-selector-rango.md)) y detallado en [rangos de medición](docs/specs/rangos-de-medicion.md). | Conectar llave rotativa definitiva al conector `J18` (4 escalas activas). |
| **Calibración y Paper** | **Paper, informe final y manuales cerrados (13/12/2026); calibración V/I y Etapas A/B cerradas con cargas disponibles.** Calibración en banco del 30/11 en tensión (`0,1`–`100 V`), corriente (`100A_1V` hasta `8 A`) y fase Etapa A (`100V`), Etapa B del 03/12 cerrada con las cargas disponibles (`\|E_n(P)\| ≤ 0,06`, `\|E_n(FP)\| ≤ 0,39` en `100 V`), campaña de ensayos de campo en generador undimotriz del 10/12 ([guía undimotriz](docs/testing/2026-12-10-guia-campo-generador-undimotriz-campus.md)), manuscrito IEEE cerrado con `fig01`–`fig09` y 7 tablas en [`power_meter_paper.pdf`](docs/paper/power_meter_paper.pdf) (16 págs.), [Informe Final](docs/reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) (144 págs.) y [manuales v1.0](docs/manuals/README.md). | [estado 30/11](docs/status/2026-11-30-calibracion-r01.md), [planilla única](docs/calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx), [revisión GUM](docs/calibration/revision-incertidumbre-primera-entrega.md), [`power_meter_paper.pdf`](docs/paper/power_meter_paper.pdf), [Informe Final](docs/reports/Informe_Final_Proyecto_ME1_G5_2026.pdf), [Manual de usuario](docs/manuals/manual_usuario_vatimetro.pdf). | Ensayo inductivo pendiente a `FP ≈ 0,5` con $N_F$ multiplicado y barrido en frecuencia de `U11A` (#10, #15). |

---

## 3. Conexiones y mapa de pines (NUCLEO-F446RE)

| Señal / Función | Pin STM32 | Conector Arduino / Morpho | Periférico / Modo | Descripción |
|---|---|---|---|---|
| **Tensión (V)** | `PA0` | `A0` | `ADC1_IN0` | Entrada analógica del AFE (0 a 3,3 V, canal primario) |
| **Corriente (I)** | `PA1` | `A1` | `ADC2_IN1` | Entrada analógica del AFE (0 a 3,3 V, muestreo simultáneo con ADC1) |
| **Telemetría UART TX** | `PA2` | VCP ST-LINK | `USART2_TX` (DMA1_Stream6) | Streaming binario COBS/CRC a 921 600 baud |
| **TFT SCK** | `PA5` | `D13` | `SPI1_SCK` | Reloj SPI display (42 MHz) *(invalida uso de LED LD2)* |
| **TFT MISO** | `PA6` | `D12` | `SPI1_MISO` | Lectura SPI display |
| **TFT MOSI** | `PA7` | `D11` | `SPI1_MOSI` | Datos SPI display |
| **TFT CS** | `PB6` | `D10` | `GPIO_Output` | Chip Select del panel ILI9341 (activo bajo) |
| **TFT DC** | `PC7` | `D9` | `GPIO_Output` | Selección Datos / Comandos del panel |
| **TFT RST** | `PA9` | `D8` | `GPIO_Output` | Reset por hardware del display |
| **Pulsador, contacto NA** | `PB8` | `D15` | `GPIO_Input` (Pull-up) | Cambio de página del display TFT, por sondeo (issue #33). Común del pulsador a `GND` (CN5 pin 7) |
| **Pulsador, contacto NC** | `PB9` | `D14` | `GPIO_Input` (Pull-up) | Detecta rebotes y fallas del cable del pulsador. `PC13` (`B1`) queda sin uso |
| **Rango Tensión: 0.1 V** | `PA10` | `D2` | `GPIO_Input` (Pull-up) | Selector físico de rango (posición 1) |
| **Rango Tensión: 1 V** | `PB5` | `D4` | `GPIO_Input` (Pull-up) | Selector físico de rango (posición 2) |
| **Rango Tensión: 10 V** | `PB4` | `D5` | `GPIO_Input` (Pull-up) | Selector físico de rango (posición 3, por defecto) |
| **Rango Tensión: 100 V** | `PB10` | `D6` | `GPIO_Input` (Pull-up) | Selector físico de rango (posición 4) |
| **Rango Tensión: 220 V** | `PA8` | `D7` | `GPIO_Input` (Pull-up) | Selector físico de rango (posición 5) |

> [!NOTE]
> La línea `D3` (`PB3`) se conserva deliberadamente libre para mantener disponible la traza `SWO` de depuración SWD.
> Para consultar los fondos de escala **pico, pico a pico y RMS** (nominales y calibrados R01 *as-built*), umbrales de sobre-rango y el rango de corriente (`100A_1V`), ver [rangos de medición](docs/specs/rangos-de-medicion.md).

---

## 4. Guía de inicio rápido (Quick Start)

> Para la puesta en marcha física del instrumento, reglas de seguridad, selección de escalas, uso del TFT y operación del visor en PC, consultar el [Manual de usuario (PDF)](docs/manuals/manual_usuario_vatimetro.pdf).

### 4.1. Herramienta unificada de compilación y prueba (`tools/build_firmware.py`)

El proyecto dispone de un script multiplataforma que detecta automáticamente el entorno (Windows, Linux nativo o WSL) y las herramientas instaladas:

```bash
# Consultar herramientas y entorno detectado
python tools/build_firmware.py --info

# Compilar firmware STM32 (Debug y Release)
python tools/build_firmware.py --build

# Ejecutar todas las pruebas unitarias C en host
python tools/build_firmware.py --test

# Ejecutar todas las pruebas Python (visor, smoke test, flags y herramientas)
python tools/build_firmware.py --pc-test

# Auditar o compilar localmente el paper y los manuales LaTeX
python tools/build_paper.py --check
python tools/build_paper.py --figures

# Grabar binario en la placa NUCLEO-F446RE conectada
python tools/build_firmware.py --flash
```

### 4.2. Compilación del firmware STM32

#### Opción A: STM32CubeIDE CLI en Windows (Entorno oficial)
Compilación headless automatizada que reproduce fielmente el entorno del IDE:
```powershell
& "D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\stm32cubeidec.exe" `
  --launcher.suppressErrors -nosplash `
  -data "$env:TEMP\cube_ws" `
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild `
  -import "D:\Proyectos\power-meter\firmware\stm32-f446re-power-meter" `
  -build all
```
*Genera `Debug/stm32-f446re-power-meter.elf` y `Release/stm32-f446re-power-meter.elf` con 0 errores y 0 advertencias.*

#### Opción B: Linux nativo / WSL con GCC ARM
```bash
# Compilación cruzada independiente
python3 docs/audits/evidence/2026-09-05/build_arm.py

# O bien mediante Make
make -C firmware/stm32-f446re-power-meter/Debug all -j4
```

### 4.3. Pruebas unitarias de algoritmos y host (C)

Las rutinas matemáticas, de procesamiento DSP, calibración, ventana continua, adaptación y formato de pantalla se compilan y validan en el host con GCC mediante **16 suites C** ejecutadas por `python tools/build_firmware.py --test`:

```bash
# En Linux / WSL o Windows con GCC host:
python tools/build_firmware.py --test
```
*Entre las suites verificadas se incluyen:*
1. `test_signal_tools.c`: Cálculos de RMS, potencia activa, aparente, $Q_1$, $N$, $D$, factor de potencia, cruces por cero con histéresis, THD armónico y umbral de sobre-rango del selector de tensión.
2. `test_calibration_record.c` y `test_calibration_table.c`: Serialización, CRC-32, límites de plausibilidad y selección por rango.
3. `test_measurement_window.c` y `test_adc_continuity.c`: Ventana continua, propagación de `gap_before` y recorte por muestra.
4. `test_medidas_adaptador.c`, `test_medidas_fmt.c`, `test_tft_layout.c` y `test_page_button.c`: Adaptador TFT, formateador en punto fijo, presupuesto de píxeles del ILI9341 y pulsador NA/NC (`PB8`/`PB9`, issue #33).

### 4.4. Software de PC y suite de pruebas Python

La release **v1.0.0** (Windows/Linux), que permite usar el visor sin instalar Python, está en el repositorio privado del grupo y no se incluye en esta copia.

Para ejecutar el visor en tiempo real y correr las pruebas Python:

```bash
# 1. Instalar dependencias requeridas
pip install -r software/uart_adc_viewer/requirements.txt

# 2. Ejecutar la suite completa (136 pruebas del visor + 102 de herramientas/smoke)
python tools/build_firmware.py --pc-test

# O solo el visor con pytest:
# En Windows PowerShell:
$env:PYTHONPATH="software/uart_adc_viewer"; python -m pytest software/uart_adc_viewer -v

# En Linux / bash:
PYTHONPATH=software/uart_adc_viewer python3 -m pytest software/uart_adc_viewer -v

# 3. Lanzar la aplicación gráfica de monitoreo (o verificar arranque headless con --self-test)
python software/uart_adc_viewer/app.py
```

### 4.5. Verificación física con NUCLEO-F446RE (`smoke test`)

Con la placa conectada por USB (ST-LINK):

```powershell
python firmware/stm32-f446re-power-meter/tests/board_smoke_test.py COM6 --seconds 5.0
```
El script verifica la recepción continua de tramas binarias `MSG_SAMPLES` y `MSG_POWER_MEASUREMENTS` v2 a 921 600 baud, comprobando integridad de CRC, secuencias sin pérdidas y ausencia de banderas de discontinuidad de adquisición (`MEAS_FLAG_ADC_DISCONTINUITY == 0`).

---

## 5. Marco normativo y definiciones de potencia (IEEE Std 1459-2010)

El firmware y el software de PC adoptan las definiciones de potencia bajo condiciones no senoidales de **IEEE Std 1459-2010**, incorporando $D$ como magnitud derivada bajo potencia armónica activa despreciable ($P_H \approx 0$):

- **Tensión y corriente RMS:**
  $$V_{\text{RMS}} = \sqrt{V_{\text{DC}}^2 + V_{\text{AC}}^2}, \quad I_{\text{RMS}} = \sqrt{I_{\text{DC}}^2 + I_{\text{AC}}^2}$$
- **Potencia activa ($P$):**
  $$P = \frac{1}{N_{\text{coh}}} \sum_{k=0}^{N_{\text{coh}}-1} v[k] \cdot i[k] \quad \text{[W]}$$
- **Potencia aparente ($S$):**
  $$S = V_{\text{RMS}} \cdot I_{\text{RMS}} \quad \text{[VA]}$$
- **Potencia reactiva fundamental ($Q_1$):**
  $$Q_1 = V_1 \cdot I_1 \cdot \sin(\theta_1 - \delta_1) \quad \text{[var]}$$
- **Potencia no activa ($N$) y de distorsión ($D$):**
  $$N = \sqrt{S^2 - P^2} \quad \text{[VA]}, \quad D = \sqrt{S^2 - P^2 - Q_1^2} \quad \text{[VA]}$$
- **Factor de potencia total ($\text{FP}$):** Incluye el efecto conjunto del desfase fundamental y de la distorsión armónica:
  $$\text{FP} = \frac{P}{S}$$
- **Factor de potencia de desplazamiento ($\text{FP}_1$, página 3 del TFT):** Evalúa únicamente la componente fundamental ($50\,\text{Hz}$), ignorando armónicos; en pantalla se indica además carácter `ind` ($Q_1 > 0$) o `cap` ($Q_1 < 0$) cuando la fase está calibrada:
  $$\text{FP}_1 = \frac{P_1}{S_1} = \cos(\theta_1 - \delta_1)$$
- **Distorsión armónica total ($\text{THD}$) y factor de cresta ($\text{FC}$):** $\text{THD}$ evaluada hasta el armónico 40 ($h f_1 < 5\,\text{kHz}$) mediante RFFT de 2048 puntos con ventana de Hann (*zero-padding* desde 2000 muestras e integración en $\pm 2$ bins, sin PLL), utilizada como indicador diagnóstico no certificado bajo IEC 61000-4-7; factor de cresta por canal como $\text{FC} = X_{\text{pico,AC}} / X_{\text{RMS,AC}}$.

> [!NOTE]
> **Encuadre normativo:** el instrumento sigue un perfil funcional de monitoreo y diagnóstico, **sin acreditar conformidad ni certificación** bajo **IEC 61000-4-7** (RFFT fija de 2048 puntos con Hann sin remuestreo/PLL y ancho de banda analógico limitado por el Sallen-Key con $f_c \approx 4{,}95\,\text{kHz}$), **IEC 61000-4-30** Clase A ni Clase S (sin sincronismo UTC/GPS, agregaciones de 3 s/10 min/2 h ni *flagging*, e incertidumbre GUM vigente en tensión de $1{,}12\,\%$ a $k=2$), ni ensayo dieléctrico **IEC 61010-1** sobre los módulos aislados `PHiNK`.

Para más detalle matemático y el análisis comparativo completo (incluyendo cumplimiento ambiental/regulatorio RoHS 3 / EN IEC 63000, REACH, Res. 16/2025 SIC y barreras UL/VDE/IEC respaldado en la BOM de reposición de [`purchasing/bom-cotizacion/`](purchasing/bom-cotizacion/README.md)), consultar [docs/references/definiciones_potencias_IEEE1459.md](docs/references/definiciones_potencias_IEEE1459.md) y [docs/references/2026-12-11-encuadre-normativo.md](docs/references/2026-12-11-encuadre-normativo.md). En términos de impacto técnico y sostenibilidad, el desarrollo se alinea principalmente con los **ODS 7, 9, 12 y 4** de la Agenda 2030 (apoyo a generación undimotriz, instrumentación abierta de bajo costo, arquitectura modular RoHS 3 sin baterías y formación en metrología); ver [docs/references/2026-12-11-ods-agenda-2030.md](docs/references/2026-12-11-ods-agenda-2030.md).

---

## 6. Estructura del repositorio

```text
power-meter/
├── docs/                               # Documentación de ingeniería, auditorías y normas
│   ├── audits/                         # Auditorías técnicas, conciliaciones y scripts de evidencia
│   ├── calibration/                    # Protocolos, revisión GUM y planillas Fluke 435-II
│   ├── datasheets/                     # Hojas de datos de componentes, instrumentos patrón y referencias comerciales
│   ├── hardware/                       # Guías de cableado e interfaces físicas
│   ├── manuals/                        # Manuales LaTeX/PDF (usuario, comercial y reservado interno)
│   ├── paper/                          # Plan, figuras, fuentes LaTeX y PDF final del paper académico (IEEEtran)
│   ├── papers/                         # Bibliografía local (académica, biblioteca undimotriz, normas y appnotes)
│   ├── references/                     # Definiciones de potencia (IEEE 1459), encuadre normativo y bibliografía
│   ├── reports/                        # Informes académicos (anteproyecto, 1.ª entrega v1/v2 e informe final)
│   ├── specs/                          # Especificaciones técnicas de calibración y THD
│   ├── status/                         # Informes de estado de avance fechados
│   ├── superpowers/                    # Especificaciones ADR y planes paso a paso (SDD)
│   └── testing/                        # Guías de ensayo y evidencia multimedia de banco
├── firmware/
│   ├── stm32-f446re-power-meter/                # Proyecto oficial STM32CubeIDE (STM32F446RE)
│   │   ├── Core/                       # Fuentes C (adquisición, DSP, TFT, telemetría)
│   │   ├── Drivers/                    # STM32 HAL y copia congelada de CMSIS-DSP
│   │   └── tests/                      # 16 suites de pruebas unitarias C y smoke tests en placa
│   └── host/                           # Arnés host Linux/WSL enlazado directo contra Core/ y CMSIS-DSP
├── hardware/
│   ├── enclosure/                      # Modelos STL del gabinete PETG impreso en 3D
│   └── IL300_Isolated_AFE/             # Proyectos KiCad 10 del AFE aislado
│       ├── R01/                        # Revisión R01 enviada a fabricar (Esquema, PCB, BOM, ERC)
│       └── R02/                        # Revisión R02 (Equivalente con nombres estandarizados)
├── purchasing/                         # Registro de compras (resumen-compras.md) y BOM cotizable RoHS 3
│   └── bom-cotizacion/                 # BOM CSV/XLSX R01 as-built y cotizaciones DigiKey y Mouser
├── scripts/
│   ├── bom/                            # Generador de BOM cotizable RoHS 3 (generar_bom_cotizacion.py)
│   └── calibracion/                    # Generador y verificador de planilla Fluke 435-II
├── software/
│   └── uart_adc_viewer/                # Visor de telemetría y calidad de energía (Python / PyQt6)
│       ├── adc_viewer/                 # Módulos de adquisición, protocolo, UI y procesamiento
│       └── tests/                      # Suite de 136 pruebas en pytest
└── tools/                              # Scripts de build, calibración, figuras, BOM y paper
```

---

## 7. Próximos pasos (post-defensa — firmware congelado para la defensa)

1. **Etapa B de fase y contraste metrológico pendiente (#10, #15):** con la Etapa B del 03/12 ya cerrada sobre las cargas disponibles (`|E_n(P)| ≤ 0,06`, `|E_n(FP)| ≤ 0,39` en `100 V`), completar el ensayo inductivo a $\text{FP} \approx 0{,}5$ frente al `Fluke 435-II` (con $N_F$ multiplicado según disponibilidad de laboratorio) y el barrido en frecuencia de la AFE/`U11A`.
2. **Optimización de firmware y visor:** reemplazar la rama entera del filtro FIR fraccionario por un desplazamiento $O(1)$ en búfer circular para bajar el cierre de ventana por debajo de `12,8 ms` (#40), habilitar la interrupción `OVR` del ADC (#30) y sumar exportación / `MSG_QUALITY` en el visor (#38, #42).
3. **Mejoras analógicas opcionales:** evaluar la instalación del filtro RC *anti-aliasing* (`1 kΩ` / `10 nF C0G`) en `PA0`/`PA1`, cambio de `R9` a $\approx 12\,\text{k}\Omega$ con reajuste de `R10`/`R8`, eventual retrabajo de `U11A` para $> 8\,\text{A}_{\text{rms}}$ y archivar la fotografía legible de la pinza `SCT013-100`.
4. **Evolución de plataforma (post-entrega):** escalar la arquitectura a **trifásica** para el laboratorio de energía undimotriz, **reemplazar la pinza de corriente** `SCT013-100` por un sensor de efecto Hall / pinza AC-DC (medición en continua y $> 8\,\text{A}_{\text{rms}}$), incorporar **batería recargable** portátil (`9–36 Vdc`) y evolucionar hacia AFE R02 (`220 Vrms` CAT II/III con `RECOM REC10K`, `R15`, fusible HRC y gabinete UL 94 V-0). Ver [`docs/paper/power_meter_paper.pdf`](docs/paper/power_meter_paper.pdf).

---

## 8. Equipo de trabajo y cátedra

### Estudiantes (Grupo 5):
- **Enzo Nicolás Belmonte**
- **Facundo Lautaro Costarelli**
- **Francisco Javier Germaniez**
- **Diego Nicolás González**

### Cátedra de Medidas Electrónicas I (R4053) — UTN FRBA:
- **Profesor Titular:** Ing. Federico Javier Pérez Gunella
- **Jefe de Trabajos Prácticos (JTP):** Ing. Miguel Rodolfo Hammer

### Vinculación institucional y agradecimientos:
- **Electrónica de Potencia y Laboratorio de Energía Undimotriz (UTN FRBA):** Ing. Oscar Pugliese (docente e investigador, integrante del equipo de energía undimotriz), por su disposición, intercambio técnico y proyección del desarrollo hacia las necesidades de medición del banco experimental undimotriz.
- **Máquinas Eléctricas y UTNLAT (Laboratorio de Investigaciones y Ensayos en Altas Tensiones — convenio UTN FRA / Inducor Ingeniería S.A.):** Esp. Ing. Jorge Alberto Matricali, por facilitar el osciloscopio digital de canales aislados (`OWON HDS1022M-I`) empleado en los ensayos del frente analógico.
