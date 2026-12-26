# ADR-001: Adquisición Simultánea de Tensión y Corriente mediante Modo Dual ADC (`ADC1` + `ADC2`)

- **Estado:** Implementado en firmware (`bbb8243`); validación metrológica en banco asignada a Francisco
- **Fecha:** 2026-10-17
- **Decisores:** Equipo de Ingeniería — Grupo 5, Medidas Electrónicas I (UTN FRBA)
- **Módulos afectados:**
  - `firmware/stm32-f446re-power-meter/Core/Inc/adc_acquisition.h`
  - `firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c`
  - `firmware/stm32-f446re-power-meter/Core/Src/stm32f4xx_hal_msp.c`

---

## 1. Contexto

En la implementación actual de `adc_acquisition.c`, la captura de los canales de tensión (`PA0`, `ADC_CHANNEL_0`) y corriente (`PA1`, `ADC_CHANNEL_1`) se realiza utilizando **un único conversor (`ADC1`) en modo *Scan*** (`ScanConvMode = ENABLE`, `NbrOfConversion = 2`), disparado a $f_s = 10\,\text{kHz}$ ($T_s = 100\,\mu\text{s}$) por el evento de actualización `TIM2_TRGO`.

Con el reloj del ADC configurado en $\text{ADCCLK} = \text{PCLK2} / 4 = 21\,\text{MHz}$ y un tiempo de muestreo de $84\text{ ciclos}$ más $12\text{ ciclos}$ de aproximaciones sucesivas (SAR de 12 bits), cada conversión insume $96\text{ ciclos}$ de reloj:

$$\Delta t = \frac{96}{21\,\text{MHz}} \approx 4.571\,\mu\text{s}$$

Debido a esta conversión secuencial:
1. **Desfasaje sistemático entre canales:** La muestra de corriente se toma $4.571\,\mu\text{s}$ después que la de tensión en cada período de muestreo. A $50\,\text{Hz}$ esto equivale a $\Delta\varphi_1 \approx 0.0823^\circ$ ($1.436\,\text{mrad}$), lo que introduce un error sistemático de $\sim 0.11\%$ en potencia activa a $\text{FP} = 0.8$ y de hasta $\sim 0.70\%$ a $\text{FP} = 0.2$.
2. **Desfasaje creciente con la frecuencia (armónicos):** Para el armónico de orden $h$, el error de fase escala linealmente ($\Delta\varphi_h = h \cdot 0.0823^\circ$), alcanzando $2.06^\circ$ en el armónico 25 y $3.29^\circ$ en el armónico 40 ($2\,\text{kHz}$). Esto degrada el producto instantáneo $v[n] \cdot i[n]$ en presencia de distorsión armónica en ambos canales.
3. **Acoplamiento por multiplexación:** Al conmutar secuencialmente el circuito *Sample & Hold* de un solo ADC entre `PA0` y `PA1`, puede haber memoria de carga cuyo efecto depende de la impedancia de salida del AFE. Esto es una hipótesis de acoplamiento a evaluar; no describe todos los mecanismos posibles de diafonía analógica.

---

## 2. Decisión

Migrar la adquisición de `ADC1` en modo *Scan* secuencial a **Modo Dual Regular Simultáneo (`ADC_DUALMODE_REGSIMULT`) utilizando `ADC1` (Maestro) y `ADC2` (Esclavo)**. `ADC1` recibe `TIM2_TRGO` a $10\,\text{kHz}$ y el modo dual distribuye el evento de trigger a `ADC2`; los pares de muestras se transfieren desde el registro común `ADC_CDR` mediante `DMA2_Stream0`.

- **`ADC1` (Maestro):** Convierte exclusivamente `ADC_CHANNEL_0` (`PA0` — Tensión, Rank 1), disparado por `TIM2_TRGO`.
- **`ADC2` (Esclavo):** Convierte exclusivamente `ADC_CHANNEL_1` (`PA1` — Corriente, Rank 1), iniciado por el trigger simultáneo distribuido por el modo dual. El skew efectivo de las aperturas se caracteriza en placa.
- **Empaquetado en memoria:** El registro común `ADC_CDR` contiene `ADC1_DR` en los 16 bits inferiores (`[15:0]`) y `ADC2_DR` en los 16 bits superiores (`[31:16]`). Con DMA de 32 bits (`ADC_DMAACCESSMODE_2`) y un arreglo `uint32_t` alineado, la representación little-endian permite exponer los halfwords en el orden `[V0, I0, V1, I1, ...]` que consume `signal_processor_process_interleaved()`. La implementación concreta del buffer se especifica en el diseño asociado.

---

## 3. Opciones Consideradas

### Opción A: Mantener `ADC1` en modo *Scan* secuencial (Estado actual)

| Dimensión | Evaluación |
|---|---|
| Complejidad de firmware | Baja (ya implementado) |
| Costo de hardware | Nulo |
| Alineación temporal | Los inicios de muestreo están separados por el tiempo de conversión de la primera secuencia; $\Delta\varphi_h \propto h$ |
| Acoplamiento por multiplexación | Posible memoria de carga al compartir el *Sample & Hold*; magnitud dependiente del AFE |

- **Pros:** No requiere modificar la inicialización actual de periféricos.
- **Contras:** Introduce un desfasaje dependiente de la frecuencia que no puede compensarse con un simple desfasaje de fase fija si existen armónicos; exige justificar el error por multiplexación en el presupuesto de incertidumbre (GUM).

### Opción B: Modo Dual Regular Simultáneo `ADC1` + `ADC2` (Seleccionada)

| Dimensión | Evaluación |
|---|---|
| Complejidad de firmware | Baja ($\sim 45$ líneas modificadas en 3 archivos de bajo nivel) |
| Costo de hardware | Nulo (`PA0` es `ADC123_IN0` y `PA1` es `ADC123_IN1` en el STM32F446RE) |
| Alineación temporal | ADC1 y ADC2 reciben el mismo evento de trigger; el skew efectivo entre aperturas debe medirse |
| Acoplamiento por multiplexación | Evita compartir secuencialmente un único *Sample & Hold* entre ambos canales; no elimina otras diafonías analógicas |

- **Pros:**
  - Elimina el retardo de conversión secuencial entre los canales al compartir trigger; queda por caracterizar el skew de aperturas entre ADC1 y ADC2.
  - Evita que los dos canales compartan secuencialmente el mismo circuito *Sample & Hold*; no demuestra ausencia de diafonía por alimentación, referencia, PCB o AFE.
  - Mantiene intacto el formato del buffer intercalado `[V0, I0, V1, I1, ...]`, por lo que **no requiere ningún cambio en el DSP (`signal_processor.c`, `signal_tools.c`), ni en telemetría, ni en las pruebas de host**.
  - Reduce a la mitad la cantidad de solicitudes/transferencias DMA para la misma cantidad de pares: `256` transferencias de 32 bits por doble buffer completo en lugar de `512` transferencias de 16 bits. Cada mitad del buffer contiene `128` transferencias de 32 bits (`128` pares).
- **Contras:**
  - Ocupa el periférico `ADC2` (que actualmente se encuentra libre y sin uso previsto en el proyecto monofásico).

---

## 4. Análisis de Esfuerzo e Impacto en el Código

El cambio es localizado y conserva la interfaz de bloques hacia el resto del firmware; la temporización y los resultados deben volver a validarse:

1. **`stm32f4xx_hal_msp.c` (`HAL_ADC_MspInit` / `HAL_ADC_MspDeInit`):**
   - Habilitar el reloj `__HAL_RCC_ADC2_CLK_ENABLE()`.
   - Configurar `DMA2_Stream0` con alineación de palabra completa (`DMA_PDATAALIGN_WORD` y `DMA_MDATAALIGN_WORD`) para leer el registro común `ADC->CDR` de 32 bits.
2. **`adc_acquisition.c` (`adc_acquisition_init` y `adc_acquisition_start`):**
   - Instanciar `ADC_HandleTypeDef hadc2`.
   - Configurar `ADC1` con `ScanConvMode = DISABLE`, `NbrOfConversion = 1` (Rank 1 = `ADC_CHANNEL_0`).
   - Configurar `ADC2` con `ScanConvMode = DISABLE`, `NbrOfConversion = 1` (Rank 1 = `ADC_CHANNEL_1`), `ExternalTrigConv = ADC_SOFTWARE_START` (esclavo).
   - Llamar a `HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode)` con `ADC_DUALMODE_REGSIMULT` y `ADC_DMAACCESSMODE_2`.
   - En `adc_acquisition_start()`, comprobar `HAL_ADC_Start(&hadc2)` antes de continuar. Arrancar el maestro por DMA con `HAL_ADCEx_MultiModeStart_DMA(&hadc1, dma_buffer_words, ADC_ACQUISITION_DMA_WORD_LENGTH)`, usando el buffer `uint32_t` alineado descrito en la spec. Si falla cualquier inicio, no arrancar TIM2 y detener/limpiar los ADC y DMA ya iniciados.
3. **Sin cambios aguas arriba:**
   - `HAL_ADCEx_MultiModeStart_DMA()` invoca los mismos callbacks `HAL_ADC_ConvHalfCpltCallback(&hadc1)` y `HAL_ADC_ConvCpltCallback(&hadc1)`.
   - `publish_dma_half()`, `main.c`, `signal_processor.c`, `telemetry.c` y el visor en Python siguen recibiendo exactamente los mismos bloques intercalados de 128 pares `uint16_t`.

---

## 5. Consecuencias

- **Qué cambia:** El disparo compartido elimina el intervalo de conversión secuencial programado entre canales. El skew de apertura entre ADC1 y ADC2 y la fase total de la cadena deben medirse e incluirse en el presupuesto de incertidumbre; la calibración sigue incluyendo ADC, AFE, pinza y filtros.
- **Qué debe verificarse al implementar:**
  1. Compilación limpia (`0 errors, 0 warnings`) en Debug y Release con STM32CubeIDE CLI.
  2. Verificación en placa: además del `board_smoke_test.py`, capturar el buffer DMA y aplicar niveles DC distintos y conocidos a PA0 y PA1 para comprobar orden, empaquetado y correspondencia de canales. Después aplicar una señal común coherente y estimar el skew efectivo sobre las muestras crudas, documentando método e incertidumbre. FP≈1 y $Q_1\approx0$ pueden ser comprobaciones complementarias, pero no prueban por sí solos el orden ni el skew.
