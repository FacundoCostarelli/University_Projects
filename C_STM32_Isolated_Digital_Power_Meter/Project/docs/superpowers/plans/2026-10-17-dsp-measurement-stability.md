# DSP Measurement Stability Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Estabilizar la estimación de frecuencia, el cálculo de potencia/factor de potencia ($\cos\varphi$) y el THD en el firmware STM32 ante señales periódicas con ruido de cuantización y muestreo no coherente.

**Architecture:** Se incorpora histéresis adaptativa ($15\%$ del RMS AC), sin hold-off fijo, en `frequency_estimate()`; truncamiento al número entero de períodos completos (`signal_coherent_sample_count()`) para DC, RMS AC, $P/S/FP/N$ y $Q_1/D$; piso mínimo de RMS por canal en `power_calculate()`; y tolerancia de frontera H09. El radio armónico de $\pm 2$ bins se acepta solo si pasa el barrido espectral de la spec.

**Tech Stack:** C11, CMSIS-DSP (`arm_math.h`), GCC (pruebas de host en Linux/WSL via `tools/build_firmware.py --test`), STM32CubeIDE CLI (`tools/build_firmware.py --build`).

**Spec:** `docs/superpowers/specs/2026-10-17-dsp-measurement-stability-design.md`

## Global Constraints

- Código en inglés, comentarios y bloques Doxygen (`/*! @brief ... */`) en español.
- Estilo C de la cátedra: llaves en su propia línea (Allman), `snake_case` para funciones/variables, `UPPER_CASE` para macros, `PascalCase` para tipos, punteros `float *p`, variables declaradas al inicio del bloque, sin números mágicos, funciones de menos de 40 líneas.
- La capa de aplicación (`main.c`, `signal_processor.c`) no debe invocar funciones `arm_*` directamente si corresponden a primitivas de `signal_tools.c`.
- Preservar compatibilidad con todos los tests existentes en `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c` (incluyendo el vector corto `crossings[]` de 5 muestras a $1000\,\text{Hz}$).

## Review Focus

- Vector corto `crossings[] = {-1.0f, 1.0f, -1.0f, 1.0f, -1.0f}` a `sample_rate_hz = 1000.0f` debe conservar la estimación de Nyquist de 500 Hz. No usar hold-off fijo. Añadir pruebas con fase inicial a ambos lados de cero.
- Señal con un único ciclo completo en la ventana (menos de 2 ciclos enteros): `signal_coherent_sample_count()` debe devolver `sample_count` intacto cuando $K < 2$. No exigir estimación de frecuencia: el estimador por cruces necesita dos cruces ascendentes.
- Señal de amplitud nula o sub-milivolt en un solo canal (`I_rms < 1.0e-3f`, `V_rms = 0.353f`): `power_calculate()` debe anular `active_power`, `apparent_power`, `power_factor` y `nonactive_power` a `0.0f`.
- Señales en las fronteras exactas de $30.0\,\text{Hz}$ y $100.0\,\text{Hz}$ con tercer armónico al $10\%$: verificar THD válida, `fundamental_valid` y THD dentro de $0.10 \pm 0.005$.
- Señal de corriente con RMS apenas superior al piso no activa el guardia estricto `<`; verificar resultados finitos.
- Armónico $h=1$ cerca del bin $30 \times 2048 / 10000 \approx 6$: cualquiera sea el radio seleccionado por el barrido, `first_bin` nunca debe ser menor que `1U` (para no incluir el bin DC `0`).
- Barrido de fase/frecuencia y armónicos conocidos compara radios 1 y 2; aceptar radio 2 solo si cumple tolerancias THD explícitas y no solapa armónicos.

---

### Task 1: Histéresis adaptativa y ventana coherente en `signal_tools`

**Files:**
- Modify: `firmware/stm32-f446re-power-meter/Core/Inc/signal_tools.h:103-137`
- Modify: `firmware/stm32-f446re-power-meter/Core/Src/signal_tools.c:8-15,176-292,627-654`
- Test: `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`

**Interfaces:**
- Consumes: `rms_calculate()`, `signal_calculate_dc_offset()`, `signal_remove_dc_offset()`
- Produces:
  - `uint32_t signal_coherent_sample_count(uint32_t sample_count, float sample_rate_hz, float frequency_hz);`
  - `float frequency_estimate(const float *signal, uint32_t sample_count, float sample_rate_hz);` (con histéresis adaptativa `0.15f * signal_rms` y piso `1.0e-3f`)
  - `void power_calculate(PowerMeasurement *measurement, const float *voltage, const float *current, uint32_t sample_count);` (con piso `POWER_MIN_CHANNEL_RMS = 1.0e-3f`)

- [ ] **Step 1: Write the failing tests in `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`**

Agregar pruebas en `main()` de `test_signal_tools.c` para:
1. `frequency_estimate()` sobre una senoidal de $50\,\text{Hz}$ ($N=2000$, $f_s=10000\,\text{Hz}$, amplitud $0.5\,\text{V}$) con una perturbación de rebote cerca de cero (`signal[200] = -0.002f`, `signal[201] = +0.003f`, `signal[202] = -0.001f`, `signal[203] = +0.015f`) verificando `nearly_equal(frequency_estimate(synthetic, SYNTHETIC_COUNT, 10000.0f), 50.0f, 0.05f)`.
2. `signal_coherent_sample_count(2000U, 10000.0f, 50.25f) == 1990U` y `signal_coherent_sample_count(2000U, 10000.0f, 0.0f) == 2000U`.
3. `power_calculate(&power, quiet_voltage, noisy_idle_current, 4U)` donde `quiet_voltage = {0.5f, -0.5f, 0.5f, -0.5f}` y `noisy_idle_current = {0.0004f, -0.0004f, 0.0004f, -0.0004f}`, verificando las cuatro salidas de potencia en cero; agregar caso apenas superior a `1.0e-3f`.
4. `frequency_estimate()` con al menos dos períodos y fases iniciales a ambos lados del cruce, incluyendo `crossings[]` a Nyquist, debe estimar frecuencia sin requerir una excursión negativa previa dentro de la ventana.

- [ ] **Step 2: Run host unit tests to verify failure**

Run: `python tools/build_firmware.py --test`
Expected: FAIL (error de compilación por `signal_coherent_sample_count` no declarada).

- [ ] **Step 3: Implement `signal_coherent_sample_count`, hysteresis in `frequency_estimate`, coherent RMS in `adc_rms_accumulator_update`, and minimum RMS guard in `power_calculate`**

En `firmware/stm32-f446re-power-meter/Core/Inc/signal_tools.h`:
- Declarar `uint32_t signal_coherent_sample_count(uint32_t sample_count, float sample_rate_hz, float frequency_hz);` con bloque Doxygen en español.

En `firmware/stm32-f446re-power-meter/Core/Src/signal_tools.c`:
- Definir constantes:
  - `#define FREQUENCY_MIN_RMS 1.0e-3f`
  - `#define FREQUENCY_HYSTERESIS_RATIO 0.15f`
  - `#define POWER_MIN_CHANNEL_RMS 1.0e-3f`
  - `#define COHERENT_MIN_CYCLES 2.0f`
- Implementar `signal_coherent_sample_count()`: si `sample_count < 2U`, `sample_rate_hz <= 0.0f`, `!isfinite(frequency_hz)`, `frequency_hz <= 0.0f` o `frequency_hz >= (sample_rate_hz * 0.5f)`, retorna `sample_count`. Calcula `cycles = floorf(((float)sample_count * frequency_hz) / sample_rate_hz)`. Si `cycles < COHERENT_MIN_CYCLES`, retorna `sample_count`. Devuelve `(uint32_t)lroundf((cycles * sample_rate_hz) / frequency_hz)` acotado a `[2U, sample_count]`.
- Actualizar `frequency_estimate()`: validar entradas finitas y frecuencia de muestreo positiva; calcular RMS y aplicar `FREQUENCY_MIN_RMS`. Usar histéresis adaptativa sin hold-off fijo. Inicializar el detector armado si la primera muestra ya está en el lado negativo; tras cada cruce, rearmar solo al alcanzar `-hysteresis`. Aceptar resultado finito en `(0, sample_rate_hz / 2]`.
- En `adc_rms_accumulator_update()`: preservar `rms_volts` de ventana completa; guardar media preliminar y quitarla solo para estimar frecuencia; obtener `coherent_count`, calcular la media residual del prefijo y reportar `dc_volts = media_preliminar + media_residual`; centrar el prefijo y calcular allí `ac_rms_volts`. Si no hay frecuencia válida, conservar cálculo histórico sobre ventana completa.
- En `power_calculate()`: si `voltage_rms < POWER_MIN_CHANNEL_RMS || current_rms < POWER_MIN_CHANNEL_RMS`, anular `active_power`, `apparent_power`, `power_factor` y `nonactive_power` a `0.0f`.

- [ ] **Step 4: Run host unit tests to verify they pass**

Run: `python tools/build_firmware.py --test`
Expected: PASS (`test_signal_tools: PASS`, `test_calibration_record: PASS`).

---

### Task 2: Ventana coherente de potencia, integración armónica y frontera H09 en `signal_processor`

**Files:**
- Modify: `firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c:8-20,60-120,159-217`
- Test: `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`

**Interfaces:**
- Consumes: `signal_coherent_sample_count()`, `frequency_estimate()`, `power_calculate()`
- Produces: `signal_processor_process_interleaved()`, `signal_processor_take_power_quality()` estables ante desvío de reloj y en las fronteras de $30\,\text{Hz}$ y $100\,\text{Hz}$.

- [ ] **Step 1: Write the failing tests in `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`**

Agregar pruebas en `test_signal_tools.c` para:
1. **Frontera H09 ($30.0\,\text{Hz}$ con $10\%$ de 3er armónico)** a través de `signal_processor_process_interleaved()`: verificar `power_quality.voltage_thd_valid == true` y `nearly_equal(power_quality.voltage_thd, 0.10f, 0.005f)`.
2. **Onda no coherente ($50.25\,\text{Hz}$)** en al menos diez fases: verificar prefijo coherente y estabilidad de RMS AC, $P/S/FP$, $Q_1/D$ con tolerancias explícitas. Medir THD aparte sobre la ventana completa y fijar tolerancia mediante barrido reproducible.
3. **Barrido armónico:** frecuencias y fases variadas con amplitudes conocidas; comparar radios 1 y 2, error THD y solapamiento. No promover radio 2 si no cumple tolerancias.

- [ ] **Step 2: Run host unit tests to verify failure**

Run: `python tools/build_firmware.py --test`
Expected: FAIL en al menos una regresión reproducible de fase del estimador, coherencia de métricas, fronteras 30/100 Hz, guardia RMS o barrido armónico; no asumir anticipadamente cuál falla.

- [ ] **Step 3: Update `signal_processor.c` with validated harmonic radius, `SIGNAL_FUNDAMENTAL_TOLERANCE_HZ = 0.05f`, and coherent sample count for DC/power**

En `firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c`:
- Definir `#define SIGNAL_FUNDAMENTAL_TOLERANCE_HZ 0.05f`. Seleccionar el radio armónico según el resultado del barrido; mantener radio 1 si no se demuestra que radio 2 cumple.
- En `calculate_harmonics_rfft()`: comparar radios 1 y 2 con el barrido especificado. Garantizar `first_bin >= 1U` y límites seguros; usar radio 2 solo si la comparación pasa.
- En `calculate_power_quality()`:
  - Aceptar `fundamental_hz` dentro de `[SIGNAL_FUNDAMENTAL_MIN_HZ - SIGNAL_FUNDAMENTAL_TOLERANCE_HZ, SIGNAL_FUNDAMENTAL_MAX_HZ + SIGNAL_FUNDAMENTAL_TOLERANCE_HZ]`.
  - Calcular `coherent_count` para frecuencia válida dentro del rango con tolerancia H09.
  - Calcular medias sobre el prefijo coherente, removerlas de las ventanas completas para consumidores espectrales y llamar a `power_calculate(..., coherent_count)`.
  - Pasar `coherent_count` a `calculate_fundamental_power()` y la estimación fasorial para que $Q_1/D$ compartan prefijo. THD conserva la ventana completa.
  - Si frecuencia no es válida, usar ventana completa y conservar comportamiento previo.

- [ ] **Step 4: Run host unit tests and STM32 ARM build to verify**

Run: `python tools/build_firmware.py --test` y `python tools/build_firmware.py --build`
Expected: PASS en todas las pruebas unitarias de host y compilación ARM Debug/Release con `0 errors, 0 warnings`.
