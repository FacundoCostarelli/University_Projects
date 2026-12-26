# Guía de Tareas Pendientes para Francisco — 17 de octubre de 2026

- **Responsable asignado:** Francisco (Secciones 1 y 3 históricas) / Enzo (Sección 2 asumida el 18/10/2026)
- **Estado base del repositorio:** `main` al 18/10/2026 tras el merge del PR #3 (`e18dd3e`, display TFT integrado).
- **Binario cargado en la NUCLEO-F446RE:** `Debug/stm32-f446re-power-meter.elf` y `Release` compilados con 0 errores y 0 warnings (Dual ADC + Display TFT SPI1/DMA2).

> [!NOTE] Actualización de estado y asignaciones — 19 de octubre de 2026
> 1. **Sección 3 (Integración Display TFT y Hallazgos):** **COMPLETADA**. Driver integrado por Francisco (PR #3) y hallazgos técnicos resueltos por Enzo el 19/10/2026 (commit `6047e5d`: reloj migrado a HSE Bypass 8 MHz, código blindado frente a CubeMX, detector SAT y banderas de rango). Verificada en placa NUCLEO-F446RE sin pérdidas ni *overruns* de ADC (`board_smoke_test.py`).
> 2. **Sección 2.1 (Estabilización Metrológica DSP):** **COMPLETADA** por Enzo en el PR #4 (`289b7cf`). Histéresis adaptativa 15%, ventana coherente y tolerancia H09 integradas con 100% de pruebas de host aprobadas.
> 3. **Sección 2.2 (Selector Físico de Rango):** **COMPLETADA** por Enzo en el PR #5 (`08e7c79`). Lectura GPIO con pull-up en D2..D7, actualización dinámica de ganancia en `SignalProcessor`, telemetría v2 y auto-conmutación en visor de PC, verificado en hardware NUCLEO-F446RE (conmutación a 100 V con jumper probada y documentada en `docs/status/2026-10-19-verificacion-selector-rango.md`).
> 4. **Sección 1 (Ensayos en Banco):** Pendiente de ejecución física con instrumental de laboratorio (fuente DC y generador de funciones).

---

## 1. Validación en Banco del Modo Dual ADC (`ADC1` + `ADC2`)

El cambio a modo Dual Regular Simultáneo ya fue implementado, compilado sin advertencias (`Debug` y `Release`), flasheado en la `NUCLEO-F446RE` y verificado a nivel de transporte serie con `board_smoke_test.py` (`235 MSG_SAMPLES` y `16 MSG_POWER_MEASUREMENTS` en $3\,\text{s}$, `0` saltos de secuencia).

Falta completar y registrar las **tres pruebas metrológicas de aceptación en placa** definidas en la [Especificación de Diseño §5.3](../superpowers/specs/2026-10-17-dual-adc-simultaneous-sampling-design.md) y el [Plan de Implementación](../superpowers/plans/2026-10-17-dual-adc-simultaneous-sampling.md):

### 1.1. Verificación de identidad de canales y orden de halfwords (`[V, I]`) con DC conocido
- **Objetivo:** Demostrar que la palabra de 32 bits transferida por `DMA2_Stream0` desde `ADC_CDR` (`(ADC2_DR << 16) | ADC1_DR`) ubica efectivamente a `PA0` (`ADC1`) en la mitad baja (`samples[2*k]`, canal de tensión) y a `PA1` (`ADC2`) en la mitad alta (`samples[2*k + 1]`, canal de corriente), sin inversión de canales ni desplazamiento de índice.
- **Procedimiento:**
  1. Aplicar dos tensiones DC distintas, estables y conocidas dentro de $[0\,\text{V}, 3.3\,\text{V}]$ a `PA0` y `PA1` (por ejemplo: $V_{\text{PA0}} = 2.50\,\text{V} \approx 3102\text{ cuentas}$ y $V_{\text{PA1}} = 1.00\,\text{V} \approx 1241\text{ cuentas}$), medidas con multímetro.
  2. Ejecutar `python firmware/stm32-f446re-power-meter/tests/board_smoke_test.py COM6 --seconds 5.0` (o inspeccionar `dma_buffer_words` por depurador SWD).
  3. Intercambiar los niveles DC entre `PA0` y `PA1` y repetir la captura.
  4. **Criterio de aceptación:** `V/CH0` sigue exclusivamente a `PA0`, `I/CH1` sigue exclusivamente a `PA1`, y cada bloque contiene exactamente `128` pares (`256` valores `uint16_t`).

### 1.2. Caracterización del skew efectivo entre aperturas de `ADC1` y `ADC2`
- **Objetivo:** Medir experimentalmente el desfase temporal residual ($\Delta t$) entre las aperturas de los dos circuitos *Sample & Hold* (`ADC1` y `ADC2`) bajo disparo simultáneo `TIM2_TRGO`. *(Nota: observar $\text{FP} \approx 1$ o $Q_1 \approx 0$ no basta como prueba de simultaneidad).*
- **Procedimiento:**
  1. Conectar la **misma salida del generador de funciones** simultáneamente a `PA0` y `PA1` (cable corto bifurcado de igual longitud): señal senoidal de $50\,\text{Hz}$ (y repetir a $500\,\text{Hz}$ o $1\,\text{kHz}$ para mayor sensibilidad de fase), amplitud $2\,\text{Vpp}$ con offset DC de $+1.65\,\text{V}$.
  2. Capturar tramas crudas `MSG_SAMPLES` por UART (`COM6`, $921\,600\text{ bps}$).
  3. Estimar la diferencia de fase $\Delta\varphi = \varphi_{\text{CH1}} - \varphi_{\text{CH0}}$ sobre los vectores crudos `[V0..V127]` e `[I0..I127]` (mediante ajuste por cuadrados mínimos de tres parámetros o DFT coherente en la frecuencia inyectada) y convertir a tiempo:
     $$\Delta t = \frac{\Delta\varphi}{2\pi f}$$
  4. **Registro:** Documentar el método utilizado, la media y desviación estándar de $\Delta t$ en múltiples ventanas y su incertidumbre asociada.

### 1.3. Ejecución de pruebas unitarias C en host (Linux / WSL)
- En una terminal con `gcc` disponible (Linux nativo o WSL), correr:
  ```bash
  python3 tools/build_firmware.py --test
  ```
  para dejar asentada la ejecución de `test_signal_tools.c` y `test_calibration_record.c` tras el commit `bbb8243`.

---

## 2. Planes de Implementación Listos para Ejecutar (SDD)

Los siguientes dos desarrollos ya cuentan con su **Especificación de Diseño** y su **Plan de Implementación** revisados y commiteados en el repositorio, listos para ejecutarse mediante `subagent-driven-development` o `executing-plans`:

### 2.1. Estabilización Metrológica de Frecuencia, Potencia, FP y THD (DSP STM32)
- **Especificación:** [`docs/superpowers/specs/2026-10-17-dsp-measurement-stability-design.md`](../superpowers/specs/2026-10-17-dsp-measurement-stability-design.md)
- **Plan paso a paso:** [`docs/superpowers/plans/2026-10-17-dsp-measurement-stability.md`](../superpowers/plans/2026-10-17-dsp-measurement-stability.md)
- **Qué resuelve:**
  1. Histéresis adaptativa ($15\%$ de $\text{RMS}$) en `frequency_estimate()` (`signal_tools.c`) para evitar cruces por cero falsos por ruido de cuantización o *ringing* en ondas cuadradas.
  2. Ventana coherente de número entero de períodos (`signal_coherent_sample_count()`) para el cálculo de DC, RMS AC y potencias ($P, S, \text{FP}, N, Q_1, D$) frente a la tolerancia de $\pm 1\%$ del reloj `HSI`.
  3. Piso mínimo de señal (`1 mV` / `1 mA`) en `power_calculate()` y margen de tolerancia de $\pm 0.05\,\text{Hz}$ en las fronteras de $30\,\text{Hz}$ y $100\,\text{Hz}$ (cierre del hallazgo H09).
  4. Evaluación experimental del radio de integración de bins ($\pm 1$ vs $\pm 2\text{ bins}$) en `calculate_harmonics_rfft()`.

### 2.2. Selector Físico de Rango de Tensión en Pines `D2, D4, D5, D6, D7`
- **Especificación y Guía de Cableado:** [`docs/superpowers/specs/2026-10-17-physical-range-selector-design.md`](../superpowers/specs/2026-10-17-physical-range-selector-design.md)
- **Plan paso a paso:** [`docs/superpowers/plans/2026-10-17-physical-range-selector.md`](../superpowers/plans/2026-10-17-physical-range-selector.md)
- **Qué resuelve:**
  1. Creación de `range_selector.h/.c` con lectura *active-low* (`GPIO_PULLUP`) de las 5 posiciones de la llave selectora (`0,1 V` en `D2/PA10`, `1 V` en `D4/PB5`, `10 V` en `D5/PB4`, `100 V` en `D6/PB10`, `220 Vrms` en `D7/PA8`, dejando libre `D3/PB3/SWO`).
  2. Antirrebote de $30\,\text{ms}$, tolerancia *break-before-make* de $100\,\text{ms}$ con respaldo lógico en la escala de `10 V`, e invalidación de mediciones (`MEAS_FLAG_INVALID`) mientras no exista una posición única estable.
  3. Actualización dinámica de ganancia/offset en `signal_processor_set_channel_calibration()` reiniciando la ventana acumulada.
  4. Codificación de `voltage_range_id` en los bits `8..10` de `measurement_flags` (`MSG_POWER_MEASUREMENTS` v2) y sincronización automática del selector de rango en `software/uart_adc_viewer`.

---

## 3. Integración del Display TFT (ILI9341) [COMPLETADA EN MAIN — 18/10/2026]

> **Estado:** Implementada y validada en el PR #3 (`feat/pantalla-tft`, commit `e18dd3e`), fusionada a `main`.
> Documentación asociada:
> - Cableado físico: [`docs/hardware/tft-ili9341-cableado.md`](../hardware/tft-ili9341-cableado.md)
> - Plan ejecutado: [`docs/superpowers/plans/2026-10-18-integracion-tft-ili9341.md`](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md)
> - Hallazgos y tareas para Enzo: [`docs/status/2026-10-18-pendientes-enzo-integracion-tft.md`](2026-10-18-pendientes-enzo-integracion-tft.md)

### Requerimientos cumplidos en la implementación:

1. **Puntos de integración (`display_adapter.c`):**
   - `bool display_platform_init(void)`: Inicializar el periférico SPI/GPIO del ILI9341 y dibujar la plantilla estática de la pantalla.
   - `bool display_platform_present(const DisplayMeasurementSnapshot *snapshot)`: Actualizar en pantalla las magnitudes de `snapshot->measurement` ($V_{\text{RMS}}$, $I_{\text{RMS}}$, $V_{\text{AC}}$, $I_{\text{AC}}$, $V_{\text{DC}}$, $I_{\text{DC}}$, $f$, $P$, $S$, $\text{FP}$, $\text{THD}_V$, $\text{THD}_I$, $Q_1$, $N$, $D$ y estado de `flags` / rango activo).
2. **Restricciones de tiempo real y no bloqueo (Crítico para evitar overrun de ADC/UART):**
   - `display_platform_present()` se ejecuta en el lazo `while (1)` de `main.c`. **No debe bloquear el CPU por más de un bloque ADC ($12.8\,\text{ms}$)** (o máximo $\sim 25\,\text{ms}$ considerando la profundidad `ADC_ACQUISITION_BLOCK_QUEUE_DEPTH = 3`), ya que si el lazo principal se demora más de $38.4\,\text{ms}$ sin drenar bloques se producirá `adc_acquisition_overrun_count++` (`MEAS_FLAG_ADC_DISCONTINUITY`).
   - Si el refresco del TFT por SPI o DMA está ocupado o se divide en máquinas de estado por línea/campo, `display_platform_present()` debe retornar `false` para que `display_adapter_poll()` vuelva a intentarlo en la siguiente iteración sin perder muestras de ADC.
3. **Verificación de coexistencia de pines:**
   - Confirmar que los pines SPI/CS/DC/RST del TFT no colisionen con:
     - `PA0` (`ADC1_IN0`) y `PA1` (`ADC2_IN1`).
     - `PA2` / `PA3` (`USART2` ST-LINK VCP).
     - `PA10 (D2)`, `PB5 (D4)`, `PB4 (D5)`, `PB10 (D6)` y `PA8 (D7)` (reservados para la llave selectora física de rango de tensión según [`2026-10-17-physical-range-selector-design.md`](../superpowers/specs/2026-10-17-physical-range-selector-design.md)).
4. **Criterio de aceptación en placa:**
   - Con el TFT activo y refrescando mediciones en vivo, ejecutar `python firmware/stm32-f446re-power-meter/tests/board_smoke_test.py COM6 --seconds 10.0` y verificar **`0` saltos de secuencia**, **`0` overruns de ADC** (`MEAS_FLAG_ADC_DISCONTINUITY == 0`) y tasa nominal de `MSG_SAMPLES` ($\sim 78.1\text{ bloques/s}$).
