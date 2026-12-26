# Especificación de Diseño: Adquisición Simultánea de Tensión y Corriente en Modo Dual ADC (`ADC1` + `ADC2`)

- **Fecha:** 2026-10-17
- **Estado:** Implementado en firmware (`bbb8243`) y flasheado en NUCLEO-F446RE; validación en banco asignada a Francisco
- **Decisión arquitectónica asociada:** [ADR-001](2026-10-17-dual-adc-simultaneous-sampling-adr.md)
- **Módulos afectados:**
  - `firmware/stm32-f446re-power-meter/Core/Inc/adc_acquisition.h`
  - `firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c`
  - `firmware/stm32-f446re-power-meter/Core/Src/stm32f4xx_hal_msp.c`

---

## 1. Problema y Motivación

Actualmente [`adc_acquisition.c`](../../../firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c) convierte los dos canales analógicos (`PA0` = Tensión, `PA1` = Corriente) usando únicamente `ADC1` en modo *Scan* secuencial (`ScanConvMode = ENABLE`, `NbrOfConversion = 2`) disparado por `TIM2_TRGO` a $10\,\text{kHz}$.

Con $\text{ADCCLK} = 21\,\text{MHz}$ y `ADC_SAMPLETIME_84CYCLES` ($84 + 12 = 96\text{ ciclos}$ por conversión), el canal de corriente se muestrea $\Delta t = 4.571\,\mu\text{s}$ después que el de tensión. Esto introduce:
1. Un desfasaje sistemático de $0.0823^\circ$ a $50\,\text{Hz}$ y de $h \times 0.0823^\circ$ en el armónico de orden $h$ (llegando a $3.29^\circ$ en el armónico 40).
2. Conmutación serie del mismo capacitor interno de *Sample & Hold* ($C_{\text{ADC}}$) entre los canales de tensión y corriente.

El STM32F446RE permite que `ADC1` y `ADC2` conviertan canales regulares en modo **Dual Regular Simultaneous (`ADC_DUALMODE_REGSIMULT`)** usando el trigger de `ADC1` y un trigger simultáneo para `ADC2`. Esto alinea el inicio de ambas conversiones con el mismo evento de trigger; no demuestra por sí solo desfase nulo entre las aperturas analógicas de los dos Sample & Hold. El desfase residual deberá caracterizarse en placa.

---

## 2. Objetivos y Criterios de Éxito

1. **Trigger compartido:** `ADC1` (Maestro, `PA0` / `ADC_CHANNEL_0`) y `ADC2` (Esclavo, `PA1` / `ADC_CHANNEL_1`) reciben el mismo evento de inicio asociado al flanco ascendente de `TIM2_TRGO` ($10\,\text{kHz}$). El desfase efectivo entre aperturas de muestreo es una magnitud a caracterizar, no se presupone $\Delta t = 0$.
2. **Transparencia de interfaz y layout de memoria:** El buffer de salida entregado en `AdcAcquisitionBlock.samples` conserva exactamente el formato intercalado `uint16_t` `[V0, I0, V1, I1, ...]` de `128` muestras por canal por bloque (`256` valores `uint16_t`), sin requerir cambios en `main.c`, `signal_processor.c`, `signal_tools.c` ni `telemetry.c`.
3. **Alineación garantizada de DMA en 32 bits:** La transferencia por `DMA2_Stream0` en `ADC_DMAACCESSMODE_2` opera con palabras de 32 bits (`DMA_PDATAALIGN_WORD` / `DMA_MDATAALIGN_WORD`) desde `ADC123_COMMON->CDR` hacia un buffer alineado a 4 bytes.
4. **Cumplimiento de convenciones del proyecto:** Código en inglés, comentarios y bloques Doxygen `/*! @brief ... */` en español, llaves en estilo Allman, funciones de menos de 40 líneas y compilación limpia (`0 errors, 0 warnings`) en `Debug` y `Release`.

---

## 3. Diseño Detallado por Componente

### 3.1. Interfaz Pública (`adc_acquisition.h`)

- Se agrega la declaración externa del manejador del segundo conversor:
  ```c
  extern ADC_HandleTypeDef hadc2;
  ```
- Se define la constante para la longitud de transferencia DMA en palabras de 32 bits (pares de muestras `[V, I]`):
  ```c
  #define ADC_ACQUISITION_DMA_WORD_LENGTH \
    (ADC_ACQUISITION_SAMPLES_PER_CHANNEL * 2U)
  ```
  *(Nota: `ADC_ACQUISITION_DMA_BUFFER_LENGTH` sigue siendo `512` `uint16_t`, mientras que `ADC_ACQUISITION_DMA_WORD_LENGTH` es `256` palabras de 32 bits para el doble buffer completo).*

### 3.2. Inicialización de Relojes, GPIO y DMA (`stm32f4xx_hal_msp.c`)

En `HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)`:
- Cuando `hadc->Instance == ADC1`:
  - Habilitar relojes `__HAL_RCC_ADC1_CLK_ENABLE()`, `__HAL_RCC_ADC2_CLK_ENABLE()` y `__HAL_RCC_GPIOA_CLK_ENABLE()`.
  - Mantener `PA0` y `PA1` en `GPIO_MODE_ANALOG`, `GPIO_NOPULL`.
  - Configurar `hdma_adc1` (`DMA2_Stream0`, `DMA_CHANNEL_0`, `DMA_PERIPH_TO_MEMORY`, `DMA_CIRCULAR`, `DMA_PRIORITY_HIGH`):
    - `PeriphDataAlignment = DMA_PDATAALIGN_WORD` (lectura de 32 bits desde `ADC->CDR`).
    - `MemDataAlignment = DMA_MDATAALIGN_WORD` (escritura de 32 bits en `dma_buffer_words`).
- Cuando `hadc->Instance == ADC2`:
  - Habilitar `__HAL_RCC_ADC2_CLK_ENABLE()` (no requiere canal DMA propio porque el maestro `ADC1` gobierna `ADC->CDR`).

En `HAL_ADC_MspDeInit(ADC_HandleTypeDef *hadc)`:
- Si `hadc->Instance == ADC1`, deshabilitar `__HAL_RCC_ADC1_CLK_DISABLE()`, `HAL_GPIO_DeInit(GPIOA, GPIO_PIN_0 | GPIO_PIN_1)` y `HAL_DMA_DeInit(hadc->DMA_Handle)`.
- Si `hadc->Instance == ADC2`, deshabilitar `__HAL_RCC_ADC2_CLK_DISABLE()`.

### 3.3. Configuración de `ADC1`, `ADC2` y Modo Dual (`adc_acquisition.c`)

1. **Buffer DMA alineado a 32 bits:**
   - Definir el almacenamiento del doble buffer DMA asegurando alineación de 4 bytes:
     ```c
     static uint32_t dma_buffer_words[ADC_ACQUISITION_DMA_WORD_LENGTH];
     ```
   - `publish_dma_half()` recibe `const uint16_t *samples`:
     - En `HAL_ADC_ConvHalfCpltCallback()`: pasa `(const uint16_t *)&dma_buffer_words[0]`.
     - En `HAL_ADC_ConvCpltCallback()`: pasa `(const uint16_t *)&dma_buffer_words[ADC_ACQUISITION_SAMPLES_PER_CHANNEL]`.
   - En arquitectura Cortex-M4 (*little-endian*), cada `uint32_t` leído de `ADC->CDR` (`(ADC2_DR << 16) | ADC1_DR`) ubica `ADC1_DR` (Tensión) en el primer `uint16_t` y `ADC2_DR` (Corriente) en el segundo `uint16_t`, preservando el orden `[V0, I0, V1, I1, ...]`.

2. **Subfunciones de inicialización (< 40 líneas cada una, estilo Allman):**
   - `configure_adc_master(void)`:
     - `hadc1.Instance = ADC1`
     - `ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4`
     - `Resolution = ADC_RESOLUTION_12B`
     - `ScanConvMode = DISABLE`
     - `ContinuousConvMode = DISABLE`
     - `DiscontinuousConvMode = DISABLE`
     - `ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING`
     - `ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO`
     - `DataAlign = ADC_DATAALIGN_RIGHT`
     - `NbrOfConversion = 1U`
     - `DMAContinuousRequests = ENABLE`
     - `EOCSelection = ADC_EOC_SINGLE_CONV`
     - Canal regular: `ADC_CHANNEL_0` (`PA0`), `Rank = 1`, `SamplingTime = ADC_SAMPLETIME_84CYCLES`.
   - `configure_adc_slave(void)`:
     - `hadc2.Instance = ADC2`
     - Mismos parámetros de reloj, resolución y alineación que `ADC1`.
     - `ScanConvMode = DISABLE`, `ContinuousConvMode = DISABLE`, `DiscontinuousConvMode = DISABLE`.
     - `ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE`
     - `ExternalTrigConv = ADC_SOFTWARE_START` (el disparo lo recibe internamente del maestro `ADC1` a través del modo Dual).
     - `NbrOfConversion = 1U`, `DMAContinuousRequests = DISABLE`, `EOCSelection = ADC_EOC_SINGLE_CONV`.
     - Canal regular: `ADC_CHANNEL_1` (`PA1`), `Rank = 1`, `SamplingTime = ADC_SAMPLETIME_84CYCLES`.
   - `configure_dual_multimode(void)`:
     - Configura `ADC_MultiModeTypeDef multimode`:
       - `Mode = ADC_DUALMODE_REGSIMULT`
       - `DMAAccessMode = ADC_DMAACCESSMODE_2` (1 solicitud DMA de 32 bits por cada par de conversiones completadas)
       - `TwoSamplingDelay = ADC_TWOSAMPLINGDELAY_5CYCLES` (valor válido requerido por la validación HAL; el retardo sólo es funcional en modos intercalados y no define el skew de aperturas en este modo).
     - Llama a `HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode)`.
   - `configure_trigger_timer(void)`:
     - Mantiene la configuración exacta de `TIM2` (`PSC = 83U`, `ARR = 99U`, `CR2 = TIM_CR2_MMS_1` para `10 kHz`).

3. **Secuencia de arranque en `adc_acquisition_start(void)`:**
   - Paso 1: Habilitar el ADC esclavo mediante `HAL_ADC_Start(&hadc2)` para que quede listo (`ADON = 1`) esperando el disparo simultáneo del maestro. Comprobar y propagar su estado de retorno; ante error no arrancar DMA ni timer.
   - Paso 2: Iniciar el modo multimodo con DMA sobre el maestro mediante:
     ```c
     status = HAL_ADCEx_MultiModeStart_DMA(&hadc1, dma_buffer_words,
                                           ADC_ACQUISITION_DMA_WORD_LENGTH);
     ```
   - Paso 3: Si ambos pasos retornan `HAL_OK`, habilitar el contador del timer (`TIM2->CR1 |= TIM_CR1_CEN`). Si falla el inicio DMA del maestro, detener el esclavo y limpiar el estado del ADC maestro/DMA según el estado alcanzado antes de retornar error. No habilitar TIM2 en ninguna ruta de fallo.

---

## 4. Manejo de Errores y Casos de Borde

- Si cualquiera de las llamadas de inicialización (`configure_adc_master`, `configure_adc_slave`, `configure_dual_multimode`) falla, `adc_acquisition_init()` retorna `HAL_ERROR` y `main()` invoca `Error_Handler()`.
- En caso de saturación de la cola de bloques (`block_queue`), el mecanismo de `adc_acquisition_overrun_count` y el flag `MEAS_FLAG_ADC_DISCONTINUITY` permanecen intactos.
- Esta cola detecta overrun de software, pero la implementación debe comprobar también los errores ADC/DMA del modo dual y definir cómo se recupera o se detiene la adquisición si el DMA deja de recibir pares.
- Los callbacks `HAL_ADC_ConvHalfCpltCallback` y `HAL_ADC_ConvCpltCallback` son llamados automáticamente por `ADC_MultiModeDMAHalfConvCplt` y `ADC_MultiModeDMAConvCplt` dentro de `stm32f4xx_hal_adc_ex.c` pasando `hadc = &hadc1`.

---

## 5. Plan de Verificación

1. **Compilación ARM (`stm32-build-and-test`):**
   - Ejecutar `python tools/build_firmware.py --build` verificando `0 errors, 0 warnings` tanto en configuración `Debug` como `Release`.
2. **Pruebas unitarias de host y visor Python:**
   - Ejecutar `python tools/build_firmware.py --test` y `python -m pytest software/uart_adc_viewer` para confirmar que no hay regresiones.
3. **Verificación en placa (`NUCLEO-F446RE`):**
   - Flashear el binario (`python tools/build_firmware.py --flash`) y ejecutar `board_smoke_test.py` para verificar tasa de paquetes y continuidad.
   - Con una captura diagnóstica del buffer DMA, aplicar niveles DC distintos y conocidos a PA0 y PA1 y comprobar que cada mitad de palabra corresponde al canal esperado y que `[V0, I0, ...]` conserva el orden y la longitud de bloque.
   - Aplicar una señal común coherente a ambas entradas, capturar muestras crudas y estimar el desfase efectivo entre canales. Registrar método, incertidumbre y resultado; no usar FP≈1 como única prueba de simultaneidad o de orden de palabras.
