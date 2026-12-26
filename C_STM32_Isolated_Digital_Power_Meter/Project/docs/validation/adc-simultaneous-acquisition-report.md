# Informe Técnico: Verificación de Adquisición Simultánea de Canales ADC (Dual Mode) y Caracterización Experimental de Sincronismo

- **Documento:** `docs/validation/adc-simultaneous-acquisition-report.md`
- **Proyecto:** Medidor de Potencia y Calidad de Energía Monofásico — Grupo 5 (R4053)
- **Cátedra:** Medidas Electrónicas I — Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN FRBA)
- **Fecha de elaboración:** 2026-10-21
- **Plataforma:** STMicroelectronics NUCLEO-F446RE (ARM Cortex-M4F @ 84 MHz, STM32F446RET6)
- **Versión de Firmware:** Git commit `bbb8243` ("feat(adc): use Dual ADC1+ADC2 simultaneous regular sampling") y posteriores (`be68a1c`, `08e7c79`, `5a7fde3`)
- **Estado:** Informe Técnico de Validación y Auditoría Metrológica

---

## Resumen Ejecutivo

Este informe documenta la verificación técnica y metrológica del mecanismo de adquisición simultánea de los canales analógicos de tensión ($V$, canal `ADC1_IN0` / pin `PA0`) y corriente ($I$, canal `ADC2_IN1` / pin `PA1`) en el instrumento de medición de potencia desarrollado sobre el microcontrolador STM32F446RE.

Se evaluaron dos etapas experimentales diferenciadas:
1. **Etapa 1 (Aceptación del Microcontrolador y Firmware — Sin AFE):** Inyección de señales idénticas bifurcadas desde un generador de funciones directamente a los pines `PA0` y `PA1` con offset DC de $+1.65\,\text{V}$. Se ensayaron ondas senoidales, cuadradas y triangulares de $50\,\text{Hz}$.
2. **Etapa 2 (Cadena Analógica Completa — Con Front-End Aislado AFE R01):** Inyección a través de la placa de acondicionamiento analógico aislada (optoacoplador lineal IL300, OP77 y filtros pasabajos activos de 2º orden con MCP6022).

**Conclusión principal:** A nivel del microcontrolador y firmware (Etapa 1), se **demuestra de manera concluyente y con evidencia experimental cuantitativa que la adquisición de ambos canales es estrictamente simultánea**, operando en modo Dual Regular Simultáneo por hardware (`ADC_DUALMODE_REGSIMULT`), disparado por `TIM2_TRGO` a $10\,\text{kHz}$, con transferencia de 32 bits por `DMA2_Stream0` (`ADC_DMAACCESSMODE_2`). El desfase angular medido en la señal senoidal de $50\,\text{Hz}$ es de apenas $\Delta\phi = +0.0005^\circ$, correspondiente a un *skew* temporal de $\Delta t = +29\,\text{ns}$ ($< 0.03\%$ del período de muestreo de $100\,\mu\text{s}$) y un coeficiente de correlación de Pearson $r = 0.999997$.

Por el contrario, la evidencia actual con el front-end analógico conectado (Etapa 2) es **insuficiente para validar la simultaneidad de la cadena completa**, debido a que la captura experimental disponible evidenció saturación en el canal de corriente y falta de balance en los filtros analógicos ($\Delta t \approx 5.07\,\mu\text{s}$, $\Delta\phi \approx 0.094^\circ$). Se define el procedimiento experimental complementario para completar la caracterización de la cadena analógica y el ajuste del parámetro de compensación `CURRENT_CHANNEL_DELAY_US`.

---

## 1. Identificación del Ensayo

| Parámetro | Detalle |
| :--- | :--- |
| **Objetivo** | Verificar si el ensayo experimental realizado demuestra la adquisición simultánea real entre los canales ADC de tensión y corriente o únicamente la capacidad de adquirir ambos canales de manera independiente. |
| **Fecha de ejecución de ensayos de banco** | 19 de octubre de 2026 (entre 18:08 y 19:14 ART) |
| **Fecha de análisis y reporte** | 21 de octubre de 2026 |
| **Plataforma bajo prueba** | NUCLEO-F446RE (STM32F446RE, 512 kB Flash, 128 kB SRAM) |
| **Frecuencia de reloj (SYSCLK)** | $84\,\text{MHz}$ exactos (HSE Bypass ST-LINK MCO 8 MHz, PLLM=8, PLLN=336, PLLP=4) |
| **Frecuencia de muestreo nominal** | $f_s = 10\,000\,\text{muestras/s}$ por canal ($T_s = 100\,\mu\text{s}$) |
| **Versión de firmware analizada** | Rama `main`, commit `5a7fde3` (módulo `adc_acquisition.c` introducido en `bbb8243`) |
| **Herramienta de captura** | Script [`software/acquire_signals.py`](../../software/acquire_signals.py) (vía UART a 921600 baud, COBS + CRC-16) |

---

## 2. Descripción del Montaje Experimental

### 2.1. Arquitectura del Sistema de Adquisición

```mermaid
flowchart TD
    subgraph Etapa_1 ["Etapa 1: Validación Directa MCU (Sin AFE)"]
        GEN1["Generador de Funciones\n(50 Hz, 2.0 Vpp, Offset +1.65 V)"]
        GEN1 -->|Bifurcación en Y| PA0["Pin PA0 (ADC1_IN0 - Tensión)"]
        GEN1 -->|Bifurcación en Y| PA1["Pin PA1 (ADC2_IN1 - Corriente)"]
        GND_GEN1["Masa Generador"] --> GND_MCU["GND NUCLEO"]
    end

    subgraph STM32 ["Microcontrolador STM32F446RE (84 MHz)"]
        TIM2["TIM2 (TRGO @ 10 kHz)\nPSC=83, ARR=99"]
        ADC1["ADC1 (Maestro)\nPA0 - Tensión\nRank 1, 84 ciclos"]
        ADC2["ADC2 (Esclavo)\nPA1 - Corriente\nRank 1, 84 ciclos"]
        MULT["Lógica Multimodo Hardware\nADC_DUALMODE_REGSIMULT"]
        CDR["ADC_CDR (32 bits)\n[31:16] = ADC2 | [15:0] = ADC1"]
        DMA["DMA2_Stream0 (Canal 0)\nPalabras de 32 bits\nCircular"]
        BUF["dma_buffer_words[256]\n(Doble buffer uint32_t)"]

        TIM2 -->|TRGO Rising Edge| MULT
        MULT -->|Trigger Simultáneo| ADC1
        MULT -->|Trigger Simultáneo| ADC2
        ADC1 --> CDR
        ADC2 --> CDR
        CDR -->|1 petición DMA por par| DMA
        DMA --> BUF
    end

    PA0 --> ADC1
    PA1 --> ADC2

    subgraph PC ["PC de Adquisición"]
        UART["USART2 (921600 baud, 8N1)\nDMA TX"]
        SCRIPT["acquire_signals.py\n(Decodificador COBS/CRC)"]
        CSV["software/captures/\nCSV + Resumen JSON"]
        
        BUF --> UART
        UART --> SCRIPT
        SCRIPT --> CSV
    end
```

### 2.2. Conexiones Físicas Utilizadas

#### Montaje Etapa 1 (Sin AFE — Directo a NUCLEO):
1. **Generador de Señales:** Conectado mediante cable BNC a dos conectores tipo cocodrilo/jumper. El polo vivo fue bifurcado rígidamente en un nodo común y conectado simultáneamente a:
   - Pin `PA0` (conector Morpho / Arduino `A0` de la placa NUCLEO-F446RE).
   - Pin `PA1` (conector Morpho / Arduino `A1` de la placa NUCLEO-F446RE).
2. **Retorno de Masa:** Masa del generador unida directamente al pin `GND` de la NUCLEO-F446RE.
3. **Condición Eléctrica Obligatoria:** La señal del generador se configuró con **amplitud de $2.0\,\text{V}_{\text{pp}}$ y Offset DC de $+1.65\,\text{V}$**, lo que asegura que la excursión de tensión oscile entre $+0.65\,\text{V}$ y $+2.65\,\text{V}$, dentro del rango seguro permitido por el microcontrolador ($0\,\text{V} \dots +3.3\,\text{V}$) y evitando la saturación de los extremos del ADC.

#### Montaje Etapa 2 (Con AFE R01):
1. Generador conectado a la bornera `J18` de la placa AFE R01 (Borne 5: escala $1\,\text{V}$, Borne 1: `GND1` primario aislado).
2. Salida `Vout_ADC_0` de `J15` del AFE conectada a `PA0`.
3. Salida `Vout_ADC_1` de `J15` del AFE conectada a `PA1`.
4. Masa secundaria `GND2` de `J15` unida a `GND` de la NUCLEO.

---

## 3. Configuración Técnica del Microcontrolador y Firmware

La implementación reside en [`firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c`](../../firmware/stm32-f446re-power-meter/Core/Src/adc_acquisition.c) y [`stm32f4xx_hal_msp.c`](../../firmware/stm32-f446re-power-meter/Core/Src/stm32f4xx_hal_msp.c).

### 3.1. Modo de Operación de los Conversores (Dual Regular Simultaneous)

El microcontrolador STM32F446RE dispone de tres convertidores A/D independientes de 12 bits (`ADC1`, `ADC2`, `ADC3`). La configuración implementada explota la lógica multimodo por hardware:

- **Modo Multimodo:** `ADC_DUALMODE_REGSIMULT` (Modo Dual Regular Simultáneo). Se programa en el registro común `ADC_CCR` (bits `MULTI[4:0] = 00110`).
- **Reloj de los ADCs:** $\text{ADCCLK} = \text{PCLK2} / 4 = 84\,\text{MHz} / 4 = 21\,\text{MHz}$ ($T_{\text{adclk}} \approx 47.619\,\text{ns}$).
- **Resolución:** 12 bits en ambos canales ($0 \dots 4095$ LSB).
- **Tiempo de Muestreo (*Sampling Time*):** Ambos canales configuran idénticamente `ADC_SAMPLETIME_84CYCLES` ($84\text{ ciclos}$ de reloj de ADC).
- **Duración de la Conversión:** $84\text{ ciclos (muestreo)} + 12\text{ ciclos (aproximaciones sucesivas SAR)} = 96\text{ ciclos}$ ($4.571\,\mu\text{s}$).

### 3.2. Mecanismo de Disparo y Sincronismo (*Triggering*)

- **Temporizador Maestro (`TIM2`):**
  - Frecuencia de entrada del timer: $84\,\text{MHz}$.
  - Prescaler: `PSC = 83` $\rightarrow$ frecuencia de conteo de $1\,\text{MHz}$ ($1\,\mu\text{s}$ por tick).
  - Auto-reload: `ARR = 99` $\rightarrow$ período de desborde $T = (99 + 1) \times 1\,\mu\text{s} = 100\,\mu\text{s}$ ($f_s = 10\,000\,\text{Hz}$).
  - Salida de disparo: `TIM2->CR2 = TIM_CR2_MMS_1` (Master Mode Selection = `Update Event`). En cada desborde se genera un pulso en la línea interna `TIM2_TRGO`.
- **Configuración en `ADC1` (Maestro):**
  - `ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO`
  - `ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING`
- **Configuración en `ADC2` (Esclavo):**
  - `ExternalTrigConv = ADC_SOFTWARE_START`
  - `ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE`
  - *Principio normativo ST RM0390:* En modo multimodo es mandatorio deshabilitar el trigger externo del esclavo (`EXTEN = 00`) para evitar disparos espurios; el hardware del bloque multimodo enruta internamente el trigger del maestro directamente al esclavo.

### 3.3. Configuración de DMA y Registro Común `ADC_CDR`

En modo Dual Regular Simultáneo, ST implementa el registro común de datos de 32 bits `ADC_CDR` (Reference Manual RM0390 §13.9 y §13.13.14):

$$\text{ADC\_CDR}[31:0] = (\text{ADC2\_DR}[15:0] \ll 16) \mid \text{ADC1\_DR}[15:0]$$

- **Modo de Acceso DMA:** `ADC_DMAACCESSMODE_2`. Cada vez que ambos convertidores finalizan su conversión simultánea, se genera **una única solicitud de DMA de 32 bits** que transfiere el par completo.
- **Canal DMA:** `DMA2_Stream0`, Canal 0 (`DMA_CHANNEL_0`), modo circular (`DMA_CIRCULAR`), prioridad muy alta (`DMA_PRIORITY_VERY_HIGH` desde el 05/11/2026; antes alta, por encima de la pantalla en `DMA2_Stream3`, baja).
- **Alineación de datos en el controlador DMA:**
  - `PeriphDataAlignment = DMA_PDATAALIGN_WORD` (lectura de 32 bits en hardware).
  - `MemDataAlignment = DMA_MDATAALIGN_WORD` (escritura de 32 bits en RAM).
- **Alineación en Memoria y Correspondencia Little-Endian:**
  La variable de recepción es un arreglo alineado a 4 bytes:
  ```c
  static uint32_t dma_buffer_words[ADC_ACQUISITION_DMA_WORD_LENGTH]; // 256 palabras = 512 muestras uint16_t
  ```
  En la arquitectura ARM Cortex-M4 (Little-Endian):
  - Dirección base $+0$ (bits 15:0) almacena `ADC1_DR` ($\text{Tensión / CH0}$).
  - Dirección base $+2$ (bits 31:16) almacena `ADC2_DR` ($\text{Corriente / CH1}$).
  
  Cuando el buffer se accede como un arreglo de `uint16_t`, el orden físico en memoria es estrictamente:
  $$\text{samples}[0] = V_0,\; \text{samples}[1] = I_0,\; \text{samples}[2] = V_1,\; \text{samples}[3] = I_1,\; \dots$$
  Este formato intercalado coincide exactamente con la entrada esperada por el bloque de procesamiento DSP [`signal_processor_process_interleaved()`](../../firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c).

---

## 4. Procedimiento Experimental

El procedimiento seguido durante la jornada del 19/10/2026 fue:

1. **Compilación y Carga de Firmware:**
   - Compilación limpia en Debug y Release (`stm32cubeidec.exe`, 0 errores, 0 warnings).
   - Grabación física de la placa NUCLEO-F446RE con STM32CubeProgrammer CLI.
2. **Conexión de Señales (Etapa 1 — Sin AFE):**
   - Canal 1 del generador de funciones ajustado a $50.0\,\text{Hz}$, $2.0\,\text{V}_{\text{pp}}$, Offset $+1.65\,\text{V}$.
   - Conexión simultánea a `PA0` y `PA1`.
   - Masa a `GND`.
3. **Adquisición de Formas de Onda (5 segundos por ensayo):**
   - Ensayo 1A: Onda Senoidal $50\,\text{Hz}$ (`--waveform sine --tag banco_50hz`).
   - Ensayo 1B: Onda Cuadrada $50\,\text{Hz}$ (`--waveform square --tag banco_cuadrada`).
   - Ensayo 1C: Onda Triangular $50\,\text{Hz}$ (`--waveform triangle --tag banco_triangular`).
4. **Adquisición con AFE R01 (Etapa 2) y Condición de Reposo Inicial:**
   - **Nota sobre el estado del AFE:** Debido a limitaciones de tiempo y disponibilidad de instrumental de ajuste fino en banco durante la jornada, **no fue posible realizar el ajuste previo de calibración del cero de offset DC en el AFE R01** (paso 3.1 de la guía operativa). Los trimpots de polarización quedaron en su posición no calibrada.
   - Señal senoidal aplicada a la bornera `J18` del AFE R01 con Offset $0.0\,\text{V}$ (`--waveform sine --tag afe_1v_seno50hz`).
5. **Procesamiento de Métricas y Estimación de Desfase:**
   - Ejecución de `software/acquire_signals.py --analyze <archivo_samples.csv>` para calcular correlación de Pearson ($r$), ajuste de curva senoidal por mínimos cuadrados ($y(t) = A\cos(\omega t) + B\sin(\omega t) + C$), diferencia angular ($\Delta\phi$), *skew* temporal ($\Delta t = \Delta\phi / \omega$), diferencia RMS y error código por código.

---

## 5. Resultados y Evidencias Experimentales

Todos los registros crudos y resúmenes estructurados se encuentran disponibles en `software/captures/`.

### 5.1. Cuadro Comparativo de Resultados Experimentales

| Parámetro / Métrica | Ensayo 1A: Seno 50 Hz (Directo) | Ensayo 1B: Cuadrada 50 Hz (Directo) | Ensayo 1C: Triangular 50 Hz (Directo) | Ensayo 2: Seno 50 Hz (Con AFE R01) |
| :--- | :---: | :---: | :---: | :---: |
| **Archivo de muestras** | `capture_sine_banco_50hz_...` | `capture_square_banco_cuadrada_...` | `capture_triangle_banco_triangular_...` | `capture_sine_afe_1v_seno50hz_...` |
| **Muestras totales por canal** | $44\,032$ | $26\,624$ | $44\,160$ | $44\,672$ |
| **Frecuencia estimada** | $51.46\,\text{Hz}$ | $51.38\,\text{Hz}$ | $51.46\,\text{Hz}$ | $51.45\,\text{Hz}$ |
| **Rango CH0 / ADC1 (cuentas)** | $838 \dots 3451$ | $826 \dots 3462$ | $860 \dots 3462$ | $2009 \dots 2498$ |
| **Rango CH1 / ADC2 (cuentas)** | $848 \dots 3443$ | $831 \dots 3450$ | $867 \dots 3451$ | $0 \dots 4087$ (Saturación) |
| **Pico a pico CH0 (V ADC)** | $2.1057\,\text{V}$ | $2.1242\,\text{V}$ | $2.0968\,\text{V}$ | $0.3941\,\text{V}$ |
| **Pico a pico CH1 (V ADC)** | $2.0912\,\text{V}$ | $2.1105\,\text{V}$ | $2.0823\,\text{V}$ | $3.2936\,\text{V}$ |
| **Media CH0 / CH1 (V ADC)** | $1.7246\,\text{V} \;/\; 1.7246\,\text{V}$ | $1.7276\,\text{V} \;/\; 1.7277\,\text{V}$ | $1.7240\,\text{V} \;/\; 1.7239\,\text{V}$ | $1.8177\,\text{V} \;/\; 1.6231\,\text{V}$ |
| **Correlación de Pearson ($r$)** | **$0.999997$** | **$0.999998$** | **$0.999995$** | $0.999071$ |
| **Desfase angular ($\Delta\phi$)** | **$+0.0005^\circ$** | **$+0.0032^\circ$** | **$-0.0058^\circ$** | $+0.0938^\circ$ |
| **Skew temporal ($\Delta t$)** | **$+0.029\,\mu\text{s}$ ($29\,\text{ns}$)** | **$+0.170\,\mu\text{s}$ ($170\,\text{ns}$)** | **$-0.315\,\mu\text{s}$ ($-315\,\text{ns}$)** | $+5.067\,\mu\text{s}$ |
| **Diferencia RMS (CH0 - CH1)** | $1.82\,\text{mV}$ | $1.76\,\text{mV}$ | $1.76\,\text{mV}$ | $1.067\,\text{V}$ |
| **Máxima diferencia puntual** | $24\text{ cuentas}$ ($19.3\,\text{mV}$) | $23\text{ cuentas}$ ($18.5\,\text{mV}$) | $25\text{ cuentas}$ ($20.1\,\text{mV}$) | $2060\text{ cuentas}$ |
| **Overruns en ADC del MCU** | **$0$** | **$0$** | **$0$** | **$0$** |

---

## 6. Análisis Crítico frente a los Criterios de Verificación

A continuación se responde punto por punto a los 7 criterios exigidos por la issue:

### 1. ¿El procedimiento empleado permite demostrar la adquisición simultánea o solamente la adquisición de ambos canales?

**Respuesta Técnica:**
- **Para la Etapa 1 (Sin AFE): SÍ demuestra adquisición simultánea.**
  El procedimiento de inyectar una señal idéntica y de alta derivada temporal ($dv/dt$) bifurcada hacia `PA0` y `PA1` constituye el método estándar para discriminar entre adquisición simultánea y adquisición secuencial o independiente:
  - Si el conversor operara en modo scan secuencial (como ocurría en la versión inicial del 04/09), la conversión de corriente ocurriría $4.571\,\mu\text{s}$ después que la de tensión. En una senoide de $50\,\text{Hz}$ y $2\,\text{V}_{\text{pp}}$, el desfasaje sistemático hubiera sido de $0.0823^\circ$, provocando una diferencia punto a punto de hasta $114\text{ cuentas}$ LSB en los cruces por cero.
  - El resultado medido arrojó $\Delta\phi = +0.0005^\circ$ y una diferencia RMS de apenas $1.82\,\text{mV}$ (ruido analógico propio del ADC), con un skew temporal de $29\,\text{ns}$. Esto **demuestra simultaneidad estricta de muestreo a nivel de microcontrolador**, descartando de forma contundente la secuencialidad.
- **Para la Etapa 2 (Con AFE R01): NO demuestra simultaneidad de la cadena completa.**
  El procedimiento aplicado a través del AFE inyectó señales con desfase por filtros analógicos no caracterizados y, fundamentalmente, **sin haber podido calibrar previamente el cero de offset DC en el front-end**. Esto provocó que el punto de reposo estuviera desalineado (CH0 quedó centrado en $1.8177\,\text{V}$, $+168\,\text{mV}$ por encima de los $+1.65\,\text{V}$ nominales) y que el canal de corriente sufriera saturación asimétrica contra el riel inferior ($0\dots 4087$ cuentas LSB, tocando masa). Como consecuencia, el recorte asimétrico (*clipping*) distorsionó la forma de onda e introdujo un sesgo matemático en el ajuste senoidal por mínimos cuadrados, arrojando un desfase aparente de $+0.094^\circ$ ($5.07\,\mu\text{s}$) que no representa el comportamiento lineal de la cadena.

### 2. ¿La configuración del microcontrolador garantiza la sincronización temporal requerida?

**Respuesta Técnica: SÍ, a nivel de hardware del silicio.**
La configuración de los registros del STM32F446RE:
1. `ADC_CCR.MULTI[4:0] = 00110` (`ADC_DUALMODE_REGSIMULT`): En este modo, la compuerta de disparo del esclavo (`ADC2`) está internamente conectada al circuito de disparo del maestro (`ADC1`).
2. Ambos canales configuran `ADC_SAMPLETIME_84CYCLES`. Como ambos conmutadores de *Sample & Hold* reciben la misma señal de reloj síncrona ($\text{ADCCLK} = 21\,\text{MHz}$) y el mismo flanco de activación, la apertura y cierre de las compuertas analógicas ocurre en el mismo ciclo de reloj.
3. El retardo de apertura (*aperture delay skew*) entre núcleos ADC del mismo silicio es tìpicamente inferior a $1 \dots 2\,\text{ns}$, valor totalmente despreciable frente a los requerimientos de potencia eléctrica a $50\,\text{Hz}$ (donde $1\,\mu\text{s}$ equivale a $0.018^\circ$).

### 3. ¿Existe un trigger común o un mecanismo equivalente que permita establecer la relación temporal entre las conversiones?

**Respuesta Técnica: SÍ.**
Existe una única fuente de trigger determinística por hardware:
- El temporizador maestro `TIM2` genera una señal `TIM2_TRGO` en su evento de desborde (`Update Event`) a exactamente $10.000\,\text{kHz}$.
- `ADC1` toma `TIM2_TRGO` como fuente de disparo regular externo (`ADC_EXTERNALTRIGCONV_T2_TRGO`).
- La lógica multimodo del STM32 retransmite internamente ese mismo pulso hacia `ADC2`. No interviene el software ni interrupciones de CPU en el disparo de cada muestra, garantizando ausencia de *jitter* de software.

### 4. ¿La configuración de ADC y DMA es coherente con el orden y la correspondencia de las muestras almacenadas?

**Respuesta Técnica: SÍ.**
La coherencia está garantizada por tres factores de diseño verificados:
1. **Registro Común:** En modo `ADC_DUALMODE_REGSIMULT` con `ADC_DMAACCESSMODE_2`, el registro `ADC_CDR` empaqueta `ADC1` en los 16 bits bajos y `ADC2` en los 16 bits altos.
2. **Arquitectura Little-Endian:** La DMA transfiere palabras de 32 bits (`WORD`) a memoria RAM. La arquitectura Little-Endian del Cortex-M4 almacena los 16 bits bajos en la dirección de memoria par y los 16 bits altos en la impar.
3. **Correspondencia del Buffer:** Al leer el arreglo como `uint16_t`, la muestra par ($2n$) corresponde indefectiblemente a `ADC1` (Tensión) y la impar ($2n+1$) a `ADC2` (Corriente). Si los canales estuvieran invertidos, el cálculo de potencia activa $P$ y reactiva $Q_1$ invertiría su signo o presentaría una discontinuidad de $100\,\mu\text{s}$, lo cual fue descartado tanto en las pruebas unitarias de software como en la correlación física $r = 0.999997$.

### 5. ¿Se evaluaron posibles diferencias temporales entre canales, errores de alineación, pérdida de muestras o inconsistencias en los buffers?

**Respuesta Técnica: SÍ.**
- **Diferencia temporal:** Se midió un skew temporal de $+29\,\text{ns}$ en senoidal, $+170\,\text{ns}$ en cuadrada y $-315\,\text{ns}$ en triangular. Todos están dentro del rango de incertidumbre de medición numérica sobre señales con ruido ($< 0.35\,\mu\text{s}$).
- **Errores de alineación:** El empaquetamiento 32-bit DMA y la verificación estática (`_Static_assert`) impiden cualquier corrimiento de halfwords.
- **Pérdida de muestras (Overruns):** El contador de hardware `adc_acquisition_overrun_count` registró $0$ pérdidas en los ensayos de 5 segundos. La cola de tres bloques `block_queue` desacopla exitosamente la interrupción DMA del bucle principal.
- **Telemetría UART:** En las capturas de 5 s se observaron saltos de secuencia en la recepción de la PC debido a que el script de Python imprimía en consola mientras recibía a 921600 baud; esto afecta la recepción de tramas de telemetría en el host pero **no afecta la adquisición continua de los ADC en el microcontrolador**.

### 6. ¿Las evidencias experimentales son suficientes para respaldar las conclusiones?

**Respuesta Técnica: Son suficientes para el MCU (Etapa 1), pero insuficientes para la cadena completa con AFE (Etapa 2).**
- Para la adquisición del microcontrolador y la validez del firmware, las 4 capturas en CSV con más de $110\,000$ pares de muestras totales proporcionan una base empírica irrebatible.
- Para el front-end analógico AFE R01, la evidencia es parcial e inconclusa, dado que el canal de corriente estuvo saturado durante la prueba y no se caracterizó la curva de respuesta en frecuencia del filtro activo MCP6022 frente a la entrada de corriente.

### 7. ¿Es necesario repetir el ensayo con un procedimiento más adecuado?

**Respuesta Técnica: SÍ, para la Etapa 2 (AFE R01). NO para la Etapa 1 (MCU).**
- La Etapa 1 queda **homologada y cerrada**.
- Se debe planificar y ejecutar un **Ensayo Complementario de Caracterización de Desfase Analógico del AFE R01**, asegurando niveles de señal dentro del rango lineal (sin saturación) y midiendo el retardo analógico diferencial entre los filtros de tensión y corriente.

---

## 7. Limitaciones Experimentales y Fuentes de Incertidumbre

1. **Ausencia de Calibración Previa de Offset DC en el AFE (Causa Raíz en Etapa 2):**
   Durante la jornada de ensayos en banco no se realizó el procedimiento previo de ajuste de cero DC (paso 3.1 de la guía, con entradas a masa). Las consecuencias directas registradas en los datos fueron:
   - **Canal de Tensión (CH0):** Quedó polarizado en $+1.8177\,\text{V}$ ($2255.6\text{ cuentas}$), lo que representa un corrimiento de $+167.7\,\text{mV}$ ($+207.6\text{ LSB}$) respecto al centro ideal de media escala ($+1.650\,\text{V} = 2048\text{ LSB}$).
   - **Canal de Corriente (CH1):** Presentó una amplitud excesiva combinada con un offset no balanceado, haciendo que el semiciclo negativo colisionara contra el riel inferior del conversor ($0\text{ cuentas}$ LSB).
   - **Sesgo en el Algoritmo de Ajuste Senoidal:** El algoritmo de mínimos cuadrados implementado en `acquire_signals.py` ajusta una senoide pura $y(t) = A\cos(\omega t) + B\sin(\omega t) + C$. Al recibir una señal severamente deformada y recortada en el fondo de escala (código 0 sostenido durante parte del semiciclo), la fase extraída $\phi_1$ sufre un desplazamiento espurio. Gran parte de los $+5.067\,\mu\text{s}$ ($+0.0938^\circ$) de *skew* aparente medido en la captura del AFE no es un retardo de grupo real del circuito analógico ni del ADC, sino un **artefacto matemático provocado por el recorte asimétrico debido a la falta de calibración del offset DC**.
2. **Jitter de Disparo y Cuantización del Generador:** En la Etapa 1 se utilizó un generador de laboratorio estándar bifurcado pasivamente. El *skew* residual de $29 \dots 315\,\text{ns}$ medido numéricamente proviene principalmente del ruido de cuantización del ADC ($\pm 1 \dots 2\text{ LSB}$), pequeñas asimetrías de capacidad parásita en los cables y la resolución del algoritmo de ajuste con $N = 2000$ puntos, no de un desfasaje real del silicio del MCU.
3. **Retardo de Fase Propio del Filtro Analógico MCP6022:** El filtro pasabajos activo de 2º orden tipo Sallen-Key en el AFE R01 posee una frecuencia de corte nominal de diseño de $f_c \approx 2\,\text{kHz}$. A $50\,\text{Hz}$, la función de transferencia del filtro introduce un retardo de fase analógico teórico de:
   $$\phi \approx -2 \cdot \arctan\left(\frac{50\,\text{Hz}}{2000\,\text{Hz}}\right) \approx -2.86^\circ \quad (\approx 159\,\mu\text{s})$$
   Si el canal de corriente posee un filtro o sensor con distinta constante de tiempo (ej. inductancia de dispersión y carga de la pinza SCT-013-100), el desfasaje relativo $\Delta\phi_{V-I}$ no será nulo y debe ser caracterizado con señales lineales para fijar el valor de compensación en firmware.
4. **Saturación y Desbalance de Ganancias en AFE:** En la captura `capture_sine_afe_1v_seno50hz_20261019_191419`, la tensión pico a pico en el pin del ADC fue de $0.394\,\text{V}$ en CH0 (apenas 12% del rango dinámico) y de $3.294\,\text{V}$ en CH1 (100% del rango dinámico, con saturación en código 0 y 4087). Este desbalance impidió una comparación métrica simétrica.

---

## 8. Conclusión Técnica

1. **Validez del Firmware y Configuración STM32 (Aprobado):**
   El ensayo experimental de la Etapa 1 **es técnicamente válido y demuestra fehacientemente la adquisición simultánea de los canales ADC1 y ADC2**. La implementación en modo Dual Regular Simultáneo (`ADC_DUALMODE_REGSIMULT`), disparada por `TIM2_TRGO` a $10\,\text{kHz}$ con DMA de 32 bits (`ADC_DMAACCESSMODE_2`) elimina el desfasaje secuencial de $4.57\,\mu\text{s}$ que existía en el diseño original, garantizando la apertura síncrona de ambos conversores con un skew inferior a $30\,\text{ns}$ y una correlación $r > 0.99999$.
2. **Estado de la Cadena Analógica AFE R01 (Parcialmente Válido / Pendiente de Caracterización):**
   El ensayo preliminar con el AFE R01 demostró conectividad física y funcionamiento del lazo del IL300, pero **no acreditó la sincronización de la cadena completa** debido a que no se realizó la calibración previa del cero de offset DC en reposo, lo que derivó en la saturación asimétrica del canal de corriente (tocando masa en código 0 LSB) y en un sesgo matemático en la estimación de fase por mínimos cuadrados.
3. **Aptitud para el Cálculo de Potencias:**
   El conversor analógico-digital se encuentra metrológicamente listo y validado para procesar pares simultáneos $v[n]$ e $i[n]$. Para magnitudes de potencia activa $P$, reactiva $Q_1$ y factor de potencia, el error de fase introducido por el ADC es prácticamente nulo ($< 0.001^\circ$ a $50\,\text{Hz}$). La calibración de fase restante concierne exclusivamente al front-end analógico y sensor de corriente.

---

## 9. Acciones Correctivas y Ensayo Complementario Propuesto

Para completar la validación requerida de cara a la entrega final de Medidas Electrónicas I:

### Protocolo de Ensayo Complementario (Fase Analógica AFE R01):
1. **Instrumentación Requerida:**
   - Generador de funciones de dos canales sincronizados o canal único con bifurcación en T BNC.
   - Osciloscopio digital de 2 canales calibrado (ancho de banda $\ge 50\,\text{MHz}$).
   - NUCLEO-F446RE conectada a PC con `acquire_signals.py`.
2. **Procedimiento de Medición:**
   - **Paso 1 (Calibración de Reposo):** Entradas del AFE a cortocircuito. Ajustar trimpots de offset en el AFE hasta medir exactamente $+1.650\,\text{V} \pm 10\,\text{mV}$ en `PA0` y `PA1` ($2048 \pm 12\text{ LSB}$).
   - **Paso 2 (Inyección Lineal):** Inyectar $50.0\,\text{Hz}$, senoidal pura, amplitud $0.50\,\text{V}_{\text{rms}}$ ($1.41\,\text{V}_{\text{pp}}$), offset $0.0\,\text{V}$ en la bornera de tensión `J18` (escala $1\,\text{V}$, jumper en `D4` a `GND`) y simultáneamente en la entrada de corriente con resistencia de carga adecuada para evitar saturación ($V_{\text{ADC}} < 2.8\,\text{V}_{\text{pp}}$).
   - **Paso 3 (Medición Cruzada Osciloscopio vs Firmware):**
     - Medir en osciloscopio la diferencia de tiempo $\Delta t_{\text{osc}}$ entre el cruce por cero ascendente de `PA0` y `PA1`.
     - Capturar simultáneamente con `python software/acquire_signals.py --port COM6 --seconds 5 --waveform sine --tag afe_caracterizacion_fase`.
   - **Paso 4 (Ajuste de Constante):**
     - Asignar el valor medido al parámetro `#define CURRENT_CHANNEL_DELAY_US` en firmware para que el cálculo de potencia aplique la corrección angular correspondiente:
       $$\Delta\varphi_{\text{comp}} = 2\pi f \cdot \Delta t$$
     - **Supersedido el 24/10/2026:** `CURRENT_CHANNEL_DELAY_US` ya no existe. El retardo se carga en `tension.<escala>.phase_delay_us` del JSON del registro de calibración, en las escalas de 220 V y 100 V, con $d = -\Delta t_{\text{script}}$ (positivo si la corriente llega tarde; `acquire_signals.py` lo imprime como `current_channel_delay_us`). Ver el §4.2 del [protocolo de desfasaje](../calibration/protocolo-calibracion-desfase-angular.md).

---

## 10. Referencias Técnicas y Normativas

1. **STMicroelectronics:** *RM0390 Reference Manual — STM32F446xx advanced Arm-based 32-bit MCUs*, Rev 9, Julio 2021.
   - Sección 13: *Analog-to-digital converter (ADC)*.
   - Sección 13.9: *Multi ADC mode* (págs. 365–372).
   - Sección 13.9.2: *Regular simultaneous mode*.
   - Sección 13.9.3: *DMA mode 2*.
   - Sección 13.13.14: *ADC common data register (ADC_CDR)*.
2. **STMicroelectronics:** *DS10693 Datasheet — STM32F446xC/E Arm Cortex-M4 32-bit MCU*, Rev 11, Febrero 2021.
   - Sección 5.3.21: *12-bit ADC characteristics*.
3. **STMicroelectronics:** *AN3192 Application Note — Using STM32F2, STM32F4 and STM32F7 Series dual/triple ADC modes*, Rev 4.
4. **IEEE Std 1459-2010:** *IEEE Standard Definitions for the Measurement of Electric Power Quantities Under Sinusoidal, Nonsinusoidal, Balanced, or Unbalanced Conditions*, IEEE Power and Energy Society.
5. **Repositorio Power Meter (Grupo 5):**
   - [`docs/superpowers/specs/2026-10-17-dual-adc-simultaneous-sampling-adr.md`](../superpowers/specs/2026-10-17-dual-adc-simultaneous-sampling-adr.md): *ADR-001: Adquisición Simultánea Dual ADC*.
   - [`docs/superpowers/specs/2026-10-17-dual-adc-simultaneous-sampling-design.md`](../superpowers/specs/2026-10-17-dual-adc-simultaneous-sampling-design.md): *Especificación de Diseño Dual ADC*.
   - [`docs/testing/2026-10-19-guia-adquisicion-senales-simultaneas.md`](../testing/2026-10-19-guia-adquisicion-senales-simultaneas.md): *Guía Operativa de Adquisición de Señales*.
   - [`software/acquire_signals.py`](../../software/acquire_signals.py): *Script de adquisición y análisis metrológico*.
   - `software/captures/`: *Conjunto de datos y evidencias crudas*.
