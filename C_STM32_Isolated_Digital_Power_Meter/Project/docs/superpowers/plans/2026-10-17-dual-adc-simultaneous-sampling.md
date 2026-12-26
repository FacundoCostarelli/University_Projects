# Dual ADC Simultaneous Sampling Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Migrar la adquisición de tensión (`PA0`) y corriente (`PA1`) desde modo *Scan* secuencial en `ADC1` a modo Dual Regular Simultáneo (`ADC1` maestro + `ADC2` esclavo) con transferencia DMA de 32 bits (`ADC_DMAACCESSMODE_2`) disparada por `TIM2_TRGO` a 10 kHz.

**Architecture:** `ADC1` convierte `ADC_CHANNEL_0` (`PA0`) disparado por `TIM2_TRGO` y el modo dual regular simultáneo proporciona el mismo evento de trigger a `ADC2`, configurado en `ADC_CHANNEL_1` (`PA1`). `DMA2_Stream0` lee pares de 32 bits (`(ADC2_DR << 16) | ADC1_DR`) desde `ADC_CDR` hacia un doble buffer `uint32_t` alineado, exponiendo a las capas superiores el arreglo intercalado de `uint16_t` `[V0, I0, V1, I1, ...]`. El skew analógico entre aperturas se mide en placa; no se asume cero.

**Tech Stack:** C (STM32F4xx HAL `stm32f4xx_hal_adc.h` / `stm32f4xx_hal_adc_ex.h`, STM32CubeIDE CLI).

**Spec:** `docs/superpowers/specs/2026-10-17-dual-adc-simultaneous-sampling-design.md`

## Global Constraints

- Code in English, comments and Doxygen `/*! @brief ... */` blocks in Spanish.
- Allman brace style, `snake_case` functions/variables, `UPPER_CASE` macros, `int *p` pointer style.
- Header guards: `ADC_ACQUISITION_H_` (preserving existing header guard in `adc_acquisition.h`).
- Variables declared at top of function, no mixed initialization, functions under 40 lines.
- Compiles with `0 errors, 0 warnings` in both `Debug` and `Release` configurations via `python tools/build_firmware.py --build`.

## Review Focus

- **Desalineación de buffer DMA en transferencias de 32 bits:** `dma_buffer_words` se declara como `uint32_t[ADC_ACQUISITION_DMA_WORD_LENGTH]` para garantizar alineación de 4 bytes exigida por `DMA_PDATAALIGN_WORD` / `DMA_MDATAALIGN_WORD`.
- **Longitud de transferencia en `HAL_ADCEx_MultiModeStart_DMA`:** Debe ser `ADC_ACQUISITION_DMA_WORD_LENGTH` (`256` transferencias de 32 bits = `512` muestras `uint16_t`), no `512`, para evitar desbordamiento de buffer por un factor de 2.
- **Orden de arranque Maestro/Esclavo:** `HAL_ADC_Start(&hadc2)` debe ejecutarse antes de `HAL_ADCEx_MultiModeStart_DMA(&hadc1, ...)` y antes de habilitar `TIM2->CR1 |= TIM_CR1_CEN`.
- **Fallos de arranque:** Comprobar el retorno de `HAL_ADC_Start(&hadc2)`; no iniciar maestro ni timer si falla. Ante un fallo de DMA maestro, detener ADC2 y limpiar también el estado/transferencia DMA del maestro si quedó inicializado. TIM2 sólo se habilita después de que ambos arranques terminan en `HAL_OK`.
- **Validación funcional:** El smoke test verifica transporte, no identidad de canales, orden de halfwords ni skew analógico. La aceptación de placa requiere inspeccionar/capturar el buffer DMA con entradas distinguibles y medir skew con una señal coherente.

---

### Task 1: Actualizar MSP (`ADC1` + `ADC2` y DMA de 32 bits) e implementar Modo Dual Simultáneo en `adc_acquisition`

**Files:**
- Modify: `firmware/stm32-f446re-power-meter/Core/Inc/adc_acquisition.h:1-43`
- Modify: `firmware/stm32-f446re-power-meter/Core/Src/stm32f4xx_hal_msp.c:90-164`
- Modify: `firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c:1-213`

**Interfaces:**
- Produces:
  - `extern ADC_HandleTypeDef hadc2;` in `adc_acquisition.h`
  - `#define ADC_ACQUISITION_DMA_WORD_LENGTH (ADC_ACQUISITION_SAMPLES_PER_CHANNEL * 2U)` in `adc_acquisition.h`
  - `HAL_StatusTypeDef adc_acquisition_init(void)` in `adc_acquisition.c`
  - `HAL_StatusTypeDef adc_acquisition_start(void)` in `adc_acquisition.c`

- [x] **Step 1: Actualizar `firmware/stm32-f446re-power-meter/Core/Inc/adc_acquisition.h`**

Definir `ADC_ACQUISITION_DMA_WORD_LENGTH` (`(ADC_ACQUISITION_SAMPLES_PER_CHANNEL * 2U)`), declarar `extern ADC_HandleTypeDef hadc2;` y documentar las funciones públicas con bloques Doxygen en español.

- [x] **Step 2: Actualizar `HAL_ADC_MspInit` y `HAL_ADC_MspDeInit` en `firmware/stm32-f446re-power-meter/Core/Src/stm32f4xx_hal_msp.c`**

En `HAL_ADC_MspInit`:
- Para `ADC1`: habilitar `__HAL_RCC_ADC1_CLK_ENABLE()` y `__HAL_RCC_ADC2_CLK_ENABLE()`, mantener `PA0 | PA1` analógicos, y cambiar `hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD` y `hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_WORD`.
- Para `ADC2`: habilitar `__HAL_RCC_ADC2_CLK_ENABLE()`.

En `HAL_ADC_MspDeInit`:
- Para `ADC2`: deshabilitar `__HAL_RCC_ADC2_CLK_DISABLE()`.

- [x] **Step 3: Implementar configuración Dual simultánea en `firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c`**

- Declarar `ADC_HandleTypeDef hadc2;` y reemplazar `dma_buffer` por `static uint32_t dma_buffer_words[ADC_ACQUISITION_DMA_WORD_LENGTH];`.
- Implementar las funciones estáticas auxiliares (cada una `< 40` líneas, estilo Allman, variables al inicio y Doxygen en español):
  - `static HAL_StatusTypeDef configure_adc_master(void)`: `ADC1`, `ScanConvMode = DISABLE`, `ContinuousConvMode = DISABLE`, `ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING`, `ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO`, `NbrOfConversion = 1U`, `DMAContinuousRequests = ENABLE`, `EOCSelection = ADC_EOC_SINGLE_CONV`, y `ADC_CHANNEL_0` en `Rank = 1` con `ADC_SAMPLETIME_84CYCLES`.
  - `static HAL_StatusTypeDef configure_adc_slave(void)`: `ADC2`, `ScanConvMode = DISABLE`, `ContinuousConvMode = DISABLE`, `ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE`, `ExternalTrigConv = ADC_SOFTWARE_START`, `NbrOfConversion = 1U`, `DMAContinuousRequests = DISABLE`, `EOCSelection = ADC_EOC_SINGLE_CONV`, y `ADC_CHANNEL_1` en `Rank = 1` con `ADC_SAMPLETIME_84CYCLES`.
  - `static HAL_StatusTypeDef configure_dual_multimode(void)`: `HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode)` con `Mode = ADC_DUALMODE_REGSIMULT`, `DMAAccessMode = ADC_DMAACCESSMODE_2`, `TwoSamplingDelay = ADC_TWOSAMPLINGDELAY_5CYCLES`.
  - `static void configure_trigger_timer(void)`: configuración de `TIM2` (`PSC = 83U`, `ARR = 99U`, `CR2 = TIM_CR2_MMS_1`).
- En `adc_acquisition_start(void)`:
  - Llamar a `HAL_ADC_Start(&hadc2)` y comprobar el estado. Si falla, retornar el error sin iniciar DMA ni TIM2.
  - Llamar a `HAL_ADCEx_MultiModeStart_DMA(&hadc1, dma_buffer_words, ADC_ACQUISITION_DMA_WORD_LENGTH)`. Si falla, detener ADC2 y dejar ADC1/DMA en estado detenido/limpio antes de retornar `status`.
  - Habilitar `TIM2->CR1 |= TIM_CR1_CEN` sólo si ambos pasos retornaron `HAL_OK`.
- En `HAL_ADC_ConvHalfCpltCallback` y `HAL_ADC_ConvCpltCallback`:
  - Pasar `(const uint16_t *)&dma_buffer_words[0]` y `(const uint16_t *)&dma_buffer_words[ADC_ACQUISITION_SAMPLES_PER_CHANNEL]` respectivamente a `publish_dma_half()`.

- [x] **Step 4a: Compilar firmware STM32 (`Debug` y `Release`), ejecutar pytest y smoke test en placa (`COM6`)**

Run: `python tools/build_firmware.py --build` -> `0 errors, 0 warnings` en `Debug` y `Release`.
Run: `python -m pytest software/uart_adc_viewer` -> `102 passed`.
Run: `python tools/build_firmware.py --flash` + `python firmware/stm32-f446re-power-meter/tests/board_smoke_test.py COM6 --seconds 3.0` -> `235 MSG_SAMPLES`, `16 MSG_POWER_MEASUREMENTS`, `saltos de secuencia: 0`.

- [ ] **Step 4b: Validación metrológica en banco físico (Asignado a Francisco)**

- [ ] Ejecutar las pruebas C de host en entorno Linux/WSL o con `gcc` en PATH (`python tools/build_firmware.py --test`).
- [ ] Capturar temporalmente el buffer DMA (depurador o captura de `MSG_SAMPLES`) aplicando niveles DC distintos y conocidos a `PA0` y `PA1`. Verificar que los halfwords bajo/alto se exponen como `[V, I]`, que las muestras de cada canal corresponden a su entrada y que cada bloque contiene 128 pares.
- [ ] Aplicar una misma señal coherente a ambas entradas (`PA0` y `PA1` en paralelo) y estimar el skew sobre las muestras crudas. Registrar método, incertidumbre y resultado; FP≈1/Q≈0 no bastan para demostrar orden ni skew.
- [ ] Verificar en ensayo sostenido la continuidad de los callbacks de mitad y fin, la cadencia de bloques de 12,8 ms y el manejo de errores/overrun ADC y DMA.

- [x] **Step 5: Commit (`bbb8243`)**

```bash
git add firmware/stm32-f446re-power-meter/Core/Inc/adc_acquisition.h firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c firmware/stm32-f446re-power-meter/Core/Src/stm32f4xx_hal_msp.c
git commit -m "feat(adc): use Dual ADC1+ADC2 simultaneous regular sampling"
```
