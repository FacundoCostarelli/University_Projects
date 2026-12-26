# Especificación de implementación: segundo canal ADC de corriente

Fecha: 4 de septiembre de 2026  
Estado: especificación implementable; la conexión y el cierre metrológico quedan
condicionados a completar los valores marcados `PENDIENTE DE HARDWARE`.

## 1. Objetivo

Incorporar un segundo canal ADC para corriente al firmware existente, manteniendo
la frecuencia de 10 000 conjuntos de muestras por segundo y produciendo bloques
intercalados con este orden fijo:

```text
V[t0], I[t0], V[t1], I[t1], ...
```

La entrega mínima debe:

- adquirir tensión y corriente con una relación temporal conocida;
- conservar la propiedad actual de los buffers mediante la cola de bloques
  estables;
- transmitir ambos canales crudos con `MSG_SAMPLES`;
- calcular y exponer `Vrms`, `Irms`, potencia activa, potencia aparente y factor
  de potencia usando las funciones ya presentes;
- calcular THD de tensión y corriente reutilizando `thd_calculate()`;
- dejar ganancia y offset de ambos canales en puntos de configuración evidentes
  para calibración en banco;
- mantener funcionando la adquisición, telemetría y pruebas existentes.

Esta etapa no incluye persistencia de calibración en Flash, comandos UART,
potencia de distorsión ni una definición nueva de potencia reactiva. La
extracción armónica necesaria para THD sí forma parte de la entrega; no obliga a
incorporar una FFT si una proyección armónica directa satisface las pruebas.

## 2. Estado de partida y código que se reutiliza

| Pieza existente | Uso en esta implementación |
|---|---|
| `adc_acquisition.c` | Se extiende el scan de ADC1 y el tamaño de sus buffers; se conserva la cola con estados `FREE/COPYING/READY/IN_USE`. |
| `signal_processor_process_interleaved()` | Procesa los dos canales en orden V/I. |
| `Calibration { gain, offset }` | Convierte volts en el pin ADC a la unidad física de cada canal. |
| `signal_processor_take_results()` | Entrega los resultados RMS independientes de V e I. |
| `power_calculate()` y auxiliares | Calculan P, S y PF sobre ventanas V/I calibradas muestra a muestra. |
| `thd_calculate()` | Calcula THD cuando recibe la amplitud de la fundamental seguida por las amplitudes armónicas. |
| `telemetry_queue_samples()` | Ya admite hasta dos canales y 128 muestras por canal. |
| CRC, COBS y doble buffer UART | Se mantienen sin cambios conceptuales. |

El firmware actual fija un canal en `main.c` y configura sólo `ADC1_IN0/PA0`.
El `.ioc` tampoco representa todavía el timer, DMA y sample time usados por el
código; debe actualizarse como parte del cambio para que una regeneración no
elimine la configuración.

## 3. Decisiones de interfaz de hardware

### 3.1 Mapa de canales

El mapa lógico obligatorio es:

| Índice | Magnitud | Entrada propuesta | Pin NUCLEO | Estado |
|---:|---|---|---|---|
| 0 | Tensión | `ADC1_IN0` | `PA0 / A0` | Existente |
| 1 | Corriente | `ADC1_IN1` | `PA1 / A1` | `PENDIENTE DE HARDWARE`: confirmar contra el esquemático antes de soldar o energizar |

La confirmación de `PA1/A1` es una precondición para conectar el front-end. Si el
hardware asigna la corriente a otra entrada de ADC1 compatible con el mismo
scan, se cambia su constante, GPIO y `.ioc`; si requiere otro ADC o DMA, se debe
revisar esta arquitectura. En todos los casos el índice lógico y el orden
transmitido siguen siendo V primero e I después.

Ambas entradas deben permanecer dentro del rango permitido por el ADC
(`0 ... VDDA`) en todas las condiciones, incluidos transitorios. El firmware no
reemplaza las protecciones, aislamiento ni limitaciones del front-end.

### 3.2 Temporización

Se usará un único ADC en modo scan, disparado por TIM2 a 10 kHz. Cada TRGO inicia
una secuencia de dos conversiones:

1. rank 1: tensión;
2. rank 2: corriente.

Por lo tanto, `sample_rate_hz = 10000` significa 10 000 pares V/I por segundo,
no 10 000 conversiones totales por segundo.

Con ADC a 21 MHz, resolución de 12 bits y sample time de 84 ciclos, estimar y
luego verificar:

```text
tiempo por conversión ~= (84 + 12) / 21 MHz = 4,57 us
tiempo de scan        ~= 2 * 4,57 us       = 9,14 us
período entre scans   = 1 / 10 kHz         = 100 us
```

El margen calculado es suficiente, pero las muestras no son simultáneas: I queda
aproximadamente una conversión después de V. Registrar el desfase medido en
`CURRENT_CHANNEL_DELAY_US`. No compensarlo silenciosamente. A 50/60 Hz el valor
teórico ronda 0,082/0,099 grados, pero el valor aceptado debe provenir de una
medición de hardware con la misma señal aplicada a ambos canales.

Convención de signo: `CURRENT_CHANNEL_DELAY_US > 0` significa que la muestra de
corriente representa un instante posterior al de tensión del mismo par. Hasta
medir el retardo y compararlo con la tolerancia de potencia, P se debe marcar
como no calibrada en fase.

> **Supersedido el 24/10/2026.** `CURRENT_CHANNEL_DELAY_US` ya no existe y
> **la convención de signo vigente es la opuesta** a la de arriba:
> `phase_delay_us > 0` significa que la corriente llega **tarde** respecto de
> la tensión, y es el opuesto del `temporal_skew_us` de `acquire_signals.py`.
> El retardo se carga por escala en el registro de calibración
> ([plan de calibración por rango](../../../../docs/superpowers/plans/2026-10-21-calibracion-por-rango.md),
> D4). El ADC ya no convierte en secuencia: desde el modo dual simultáneo,
> el desfase propio del ADC es de 29 ns (issue #7).

## 4. Cambios requeridos

### 4.1 Constantes y metadatos de adquisición

Definir en `adc_acquisition.h` una única fuente de verdad:

```c
#define ADC_ACQUISITION_CHANNEL_COUNT        2U
#define ADC_ACQUISITION_SAMPLES_PER_CHANNEL  128U
#define ADC_ACQUISITION_VALUES_PER_BLOCK \
  (ADC_ACQUISITION_CHANNEL_COUNT * ADC_ACQUISITION_SAMPLES_PER_CHANNEL)
#define ADC_ACQUISITION_DMA_BUFFER_LENGTH \
  (2U * ADC_ACQUISITION_VALUES_PER_BLOCK)

typedef enum {
  ADC_CHANNEL_VOLTAGE = 0,
  ADC_CHANNEL_CURRENT = 1
} AdcLogicalChannel;
```

`AdcAcquisitionBlock` debe describir explícitamente el bloque, aunque algunos
campos sean constantes en esta versión:

```c
typedef struct {
  const uint16_t *samples;
  uint16_t samples_per_channel;
  uint8_t channel_count;
  uint32_t sample_rate_hz;
  uint32_t timestamp_us;
} AdcAcquisitionBlock;
```

El timestamp continúa representando el instante de V del primer par del bloque.
El período del bloque sigue siendo `128 / 10000 = 12 800 us`; no debe duplicarse
por haber dos canales.

### 4.2 ADC1 y GPIO

En `adc_acquisition_init()`:

- habilitar `ScanConvMode`;
- configurar `NbrOfConversion = 2`;
- mantener trigger externo por flanco ascendente de TIM2;
- configurar `ADC1_IN0` con rank 1 y `ADC1_IN1` con rank 2;
- usar inicialmente el mismo sample time de 84 ciclos en ambos canales;
- mantener `EOCSelection = ADC_EOC_SEQ_CONV` y DMA circular.

En `HAL_ADC_MspInit()` y `HAL_ADC_MspDeInit()` agregar `PA1` como analógico sin
pull. Actualizar el `.ioc` con PA0, PA1, los dos ranks, sample time real, TIM2
TRGO y DMA2 Stream 0.

No configurar dos ADC independientes en esta entrega. Si la calibración de fase
demuestra que el scan secuencial no cumple el error permitido, abrir un cambio
separado para modo dual simultáneo ADC1/ADC2.

### 4.3 DMA y cola de bloques

Cada mitad del DMA debe contener 128 pares, es decir 256 valores `uint16_t`.
El buffer circular completo contiene 512 valores.

Actualizar:

- `dma_buffer` a `ADC_ACQUISITION_DMA_BUFFER_LENGTH`;
- `AdcOwnedBlock.samples` a `ADC_ACQUISITION_VALUES_PER_BLOCK`;
- la copia de cada mitad a 256 valores;
- el inicio de la segunda mitad a `ADC_ACQUISITION_VALUES_PER_BLOCK`.

No cambiar la máquina de estados ni devolver punteros directos al DMA. Un
overrun descarta un bloque completo V/I y avanza el timestamp 12 800 us.

### 4.4 Procesamiento por canal

En `main.c`, reemplazar `ADC_CHANNEL_COUNT = 1` por la constante compartida y
crear dos configuraciones:

```c
static const SignalChannelConfig signal_configs[2] = {
  [ADC_CHANNEL_VOLTAGE] = {
    10000.0f, ADC_REFERENCE_VOLTAGE, 4095U, 2000U,
    { VOLTAGE_CAL_GAIN, VOLTAGE_CAL_OFFSET }
  },
  [ADC_CHANNEL_CURRENT] = {
    10000.0f, ADC_REFERENCE_VOLTAGE, 4095U, 2000U,
    { CURRENT_CAL_GAIN, CURRENT_CAL_OFFSET }
  }
};
```

Los nombres `rms_volts`, `ac_rms_volts` y `dc_volts` de `AdcRmsResult` son
heredados y resultan engañosos para corriente. En esta entrega se permite
reutilizarlos internamente, pero al mapear resultados debe quedar explícito:

```text
results[VOLTAGE].ac_rms_volts -> voltage_rms_v
results[CURRENT].ac_rms_volts -> current_rms_a
```

Para señales de red con bias analógico se usa el RMS AC como magnitud física de
V e I; el RMS total incluye el bias y no debe presentarse como Vrms/Irms de red.
Conservar media DC por canal como diagnóstico del punto de polarización.

### 4.5 Calibración muestra a muestra y potencia

La calibración existente implementa exactamente:

```text
y = gain * x + offset
x = raw_code * ADC_REFERENCE_VOLTAGE / ADC_MAX_CODE
```

Para tensión, `y` se expresa en V. Para corriente, `y` se expresa en A. Por
consiguiente:

```text
VOLTAGE_CAL_GAIN    [V/V]
VOLTAGE_CAL_OFFSET  [V]
CURRENT_CAL_GAIN    [A/V]
CURRENT_CAL_OFFSET  [A]
```

La potencia activa requiere señales instantáneas calibradas. No es correcto
multiplicar solamente `Vrms * Irms`, ni alcanza con calibrar los resúmenes de
`SignalProcessor`. Antes de llamar a `power_calculate()` se debe formar una
ventana alineada de 2000 muestras físicas por canal:

```c
voltage[n] = calibration_apply(adc_pin_volts(raw[2*n]), &voltage_cal);
current[n] = calibration_apply(adc_pin_volts(raw[2*n + 1]), &current_cal);
power_calculate(&power, voltage, current, 2000U);
```

Para evitar duplicar buffers grandes, se recomienda extender
`SignalProcessor` con un acumulador de pares calibrados o reemplazar sus dos
acumuladores internos por ventanas físicas V/I compartidas. El cálculo debe
ejecutarse cuando ambos canales completan la misma ventana. El signo de P y PF
debe conservarse.

La función actual `power_calculate_reactive()` sólo calcula
`sqrt(S^2 - P^2)`, sin signo y sin separar distorsión. Puede transmitirse como
valor experimental sólo si se etiqueta de ese modo; no forma parte del criterio
de aceptación del segundo canal.

### 4.6 Extracción armónica y THD

`thd_calculate()` ya implementa:

```text
THD = sqrt(A2^2 + A3^2 + ... + AH^2) / abs(A1)
```

Falta obtener `A1 ... AH` desde las ventanas físicas. Implementar una etapa
`harmonics_extract()` independiente del cálculo final, aplicada tanto a V como
a I después de remover la media DC.

Para esta primera versión:

- estimar la fundamental desde tensión mediante búsqueda de máxima energía de
  proyección en 30...100 Hz: barrido inicial de 0,1 Hz y refinamiento parabólico
  con el máximo y sus dos vecinos;
- exigir error absoluto `<= 0,05 Hz` en las señales sintéticas de aceptación;
- aceptar fundamentales entre 30 y 100 Hz;
- calcular desde la fundamental hasta el armónico 40;
- omitir cualquier armónico cuya frecuencia alcance o supere Nyquist;
- devolver amplitudes pico o RMS de manera consistente: el cociente THD es el
  mismo, pero no se pueden mezclar ambas convenciones;
- usar Hann simétrica
  `w[n] = 0.5 * (1 - cos(2*pi*n/(N-1)))`;
- devolver amplitud pico con
  `A = (2/sum(w)) * sqrt(C^2 + S^2)`, donde C y S son las proyecciones
  ponderadas por la ventana;
- usar `float` en firmware para aprovechar la FPU del Cortex-M4F; las referencias
  independientes de los tests se calculan en `double`;
- marcar THD inválida si la frecuencia no es finita/fuera de rango o si A1 está
  por debajo del umbral físico configurable de su canal:
  `VOLTAGE_THD_MIN_FUNDAMENTAL_V` y `CURRENT_THD_MIN_FUNDAMENTAL_A`. Ambos
  comienzan como `PENDIENTE DE HARDWARE`; para pruebas host se usan valores
  explícitos suministrados por cada caso.

La implementación recomendada es una proyección seno/coseno en las frecuencias
`h * fundamental_hz`. Evita exigir una FFT y permite analizar la ventana actual
de 2000 pares aun cuando la frecuencia no coincida exactamente con un bin. Si el
tiempo de ejecución no cumple el presupuesto, reemplazarla por una RFFT de
CMSIS-DSP en un cambio medido, conservando la misma API y criterios.

Resultados públicos:

```text
voltage_thd = thd_calculate(voltage_harmonics, valid_harmonic_count)
current_thd = thd_calculate(current_harmonics, valid_harmonic_count)
```

Ambos valores son cocientes adimensionales. El protocolo transmite el cociente
(`0.05` significa 5 %); la interfaz de usuario puede multiplicarlo por 100.

La API debe devolver un estado diferenciado, no confundir error con THD cero:

```c
typedef enum {
  HARMONICS_OK = 0,
  HARMONICS_INVALID_ARGUMENT,
  HARMONICS_FUNDAMENTAL_OUT_OF_RANGE,
  HARMONICS_FUNDAMENTAL_TOO_SMALL
} HarmonicsStatus;
```

`harmonics[0]` siempre es A1 y los elementos siguientes son A2...AH sin huecos.
La capacidad mínima es 2; `harmonic_count` se pone en cero ante error. El
extractor genérico omite desde el primer armónico `h*f0 >= sample_rate/2`; la
validación 30...100 Hz pertenece al procesador del instrumento, lo que permite
probar por separado el límite de Nyquist con otros parámetros.

## 5. Puntos de calibración

### 5.1 Constantes editables iniciales

Hasta implementar Flash o comandos, declarar todos los coeficientes juntos en
un archivo de configuración o en una sección claramente delimitada de `main.c`:

```c
/* CALIBRACIÓN DE BANCO: reemplazar luego de medir el hardware final. */
#define VOLTAGE_CAL_GAIN          1.0f  /* V/V  - PENDIENTE */
#define VOLTAGE_CAL_OFFSET        0.0f  /* V    - PENDIENTE */
#define CURRENT_CAL_GAIN          1.0f  /* A/V  - PENDIENTE */
#define CURRENT_CAL_OFFSET        0.0f  /* A    - PENDIENTE */
#define CURRENT_CHANNEL_DELAY_US  0.0f  /* us   - PENDIENTE DE MEDICIÓN */
```

Los valores identidad permiten probar el recorrido digital, pero no constituyen
una calibración física. El firmware debe compilar y funcionar con ellos.

`ADC_REFERENCE_VOLTAGE` conserva inicialmente el valor existente de `3.3f` y
representa VDDA usado para convertir códigos a volts. Durante la calibración se
debe registrar si se usa 3,3 V nominal, VDDA medida externamente o una estimación
por VREFINT. Como ganancia y offset se ajustan de extremo a extremo, no se deben
mezclar coeficientes obtenidos con una definición de VDDA y ejecutarlos con otra.

### 5.2 Procedimiento de offset

Con el hardware a temperatura estable y sin señal física aplicada:

1. capturar al menos 10 ventanas completas;
2. registrar la media en volts ADC de cada canal;
3. obtener un valor de referencia física cero;
4. calcular el offset con la misma ecuación lineal usada por el código;
5. repetir al comienzo, centro y fin del tiempo de ensayo para observar deriva.

Para corriente bipolar polarizada a media alimentación, el cero físico no
implica cero volts en el ADC. Si se conserva `gain`, el offset inicial es:

```text
CURRENT_CAL_OFFSET = -CURRENT_CAL_GAIN * adc_pin_volts_at_zero_current
```

No restar el bias una segunda vez fuera de `calibration_apply()`.

### 5.3 Procedimiento de ganancia

Aplicar al menos dos valores DC trazables con signo que cubran el rango útil,
evitando la saturación. Si el front-end no admite calibración DC, usar amplitud
y fase conocidas y documentar el procedimiento alternativo. No usar la media de
una senoide bipolar, porque es cero y no identifica la ganancia:

```text
gain   = (physical_2 - physical_1) / (adc_volts_2 - adc_volts_1)
offset = physical_1 - gain * adc_volts_1
```

Validar después con un tercer punto no usado en el ajuste. Para corriente,
probar ambos sentidos si el instrumento debe medir flujo bidireccional.

### 5.4 Calibración de fase

Aplicar una misma senoide segura a ambos canales o señales provenientes de una
fuente con fase conocida. Medir el retardo total, que incluye multiplexado ADC,
filtros y sensores. Registrar:

- retardo en microsegundos;
- fase equivalente a 50 Hz y 60 Hz;
- signo del retardo;
- incertidumbre/repetibilidad.

Esta entrega sólo debe medir, almacenar como constante y reportar el dato. La
compensación fraccional de fase queda para un cambio posterior salvo que el
error de potencia exceda el criterio definido por el equipo.

### 5.5 Validación de coeficientes

Antes de inicializar el procesador, rechazar coeficientes `NaN`, infinitos y
ganancias con magnitud menor a `1.0e-6f`. Hasta caracterizar el front-end, no
imponer un máximo arbitrario: registrar como `PENDIENTE DE HARDWARE` los límites
de magnitud que luego deberán validarse. `calibration_save()` y
`calibration_load()` permanecen como no soportadas en esta entrega; no simular
persistencia.

## 6. Telemetría

### 6.1 `MSG_SAMPLES`

Usar el formato existente sin cambiar versión:

- `channel_count = 2`;
- `samples_per_channel = 128`;
- `sample_rate_hz = 10000`;
- payload intercalado V/I;
- timestamp referido a V del primer par.

La trama cruda pasa de 274 a 530 bytes. A 78,125 bloques/s, el tráfico crudo es
aproximadamente 41,4 kB/s más la pequeña expansión COBS. USART2 a 921600 baud
ofrece unos 92,16 kB/s con 8N1, por lo que el enlace continúa por debajo del
70 % recomendado.

El cliente debe validar `channel_count` y dejar de asumir 128 valores totales:
recibirá 256 valores por bloque.

### 6.2 Mediciones

La trama `MSG_MEASUREMENTS (0x02)` actual conserva su formato para compatibilidad
con un canal. Agregar `MSG_POWER_MEASUREMENTS (0x06)` con este payload
decodificado, siempre little-endian:

| Offset | Tamaño | Campo | Formato/unidad |
|---:|---:|---|---|
| 0 | 1 | `version` | `1` |
| 1 | 1 | `message_type` | `0x06` |
| 2 | 2 | `sequence` | `uint16_t` |
| 4 | 4 | `timestamp_us` | `uint32_t`, inicio de ventana |
| 8 | 4 | `voltage_rms_v` | binary32, RMS de la señal física calibrada |
| 12 | 4 | `current_rms_a` | binary32, RMS de la señal física calibrada |
| 16 | 4 | `voltage_dc_v` | binary32, media física calibrada |
| 20 | 4 | `current_dc_a` | binary32, media física calibrada |
| 24 | 4 | `frequency_hz` | binary32 |
| 28 | 4 | `active_power_w` | binary32 |
| 32 | 4 | `apparent_power_va` | binary32 |
| 36 | 4 | `power_factor` | binary32 |
| 40 | 4 | `voltage_thd` | binary32, cociente adimensional |
| 44 | 4 | `current_thd` | binary32, cociente adimensional |
| 48 | 4 | `flags` | `uint32_t` |
| 52 | 2 | `crc` | CRC-16/CCITT-FALSE sobre bytes 0..51 |

Flags iniciales:

```c
#define MEAS_FLAG_VOLTAGE_CLIPPED       (1UL << 0)
#define MEAS_FLAG_CURRENT_CLIPPED       (1UL << 1)
#define MEAS_FLAG_ADC_DISCONTINUITY     (1UL << 2)
#define MEAS_FLAG_CALIBRATION_IDENTITY  (1UL << 3)
#define MEAS_FLAG_PHASE_UNCALIBRATED    (1UL << 4)
#define MEAS_FLAG_VOLTAGE_THD_INVALID    (1UL << 5)
#define MEAS_FLAG_CURRENT_THD_INVALID    (1UL << 6)
#define MEAS_FLAG_INVALID               (1UL << 31)
```

Todos los campos físicos deben provenir de la misma ventana contigua de 2000
pares. `timestamp_us` identifica el V del primer par de esa ventana. Se calcula
`S = voltage_rms_v * current_rms_a`; si S no es finita o su magnitud es menor a
`1.0e-6f`, PF vale `0.0f` y se activa `MEAS_FLAG_INVALID`. Cualquier clipping,
discontinuidad o calibración inválida también activa `MEAS_FLAG_INVALID`.
Si una THD es inválida, transmitir `0.0f`, activar su flag específico y también
`MEAS_FLAG_INVALID`. Una frecuencia de tensión inválida invalida ambas THD; una
fundamental de corriente insuficiente invalida sólo THD I. Una THD real igual a
cero se distingue porque no tiene flags de THD inválida.
Actualizar `PROTOCOL.md` y el cliente en el mismo cambio que el firmware.

## 7. Diagnóstico y condiciones inválidas

Por bloque contar códigos `<= 4` y `>= 4091` de manera independiente para V e
I. Una sola muestra que cumpla el criterio marca el canal como clipped y la
ventana como inválida; los contadores conservan la cantidad exacta para permitir
ajustar estos umbrales más adelante.

El sistema debe conservar y poder observar:

- `adc_acquisition_overrun_count` por bloques V/I perdidos;
- `telemetry_dropped_frame_count`;
- clipping bajo/alto por canal;
- último timestamp y secuencia;
- coeficientes de calibración activos;
- `CURRENT_CHANNEL_DELAY_US` medido.

Una discontinuidad reinicia la ventana sincronizada completa, incluidos potencia
y ambos acumuladores RMS, para impedir que se mezclen muestras no contiguas. La
primera ventana completa posterior lleva `MEAS_FLAG_ADC_DISCONTINUITY` para que
el receptor conozca el corte.

## 8. Pruebas

### 8.1 Pruebas host obligatorias

Extender la suite para cubrir:

1. desempaquetado intercalado V/I y orden correcto;
2. 128 pares por bloque y ventanas que cruzan límites de bloque;
3. calibraciones distintas en cada canal;
4. cero de corriente con bias ADC no nulo;
5. ganancia y offset calculados por dos puntos;
6. rechazo de calibración no finita o ganancia cero;
7. RMS de V e I contra una referencia independiente en `double`;
8. P, S y PF para senos en fase, 90 grados, 180 grados y con amplitudes
   diferentes;
9. conservación del signo de P y PF;
10. THD V/I para seno puro y señales con armónicos conocidos;
11. rechazo de THD con fundamental ausente, demasiado pequeña o fuera de rango;
12. frecuencias fundamentales no alineadas exactamente con un bin;
13. error de frecuencia `<= 0,05 Hz`, ruido, fase inicial y THD baja;
14. clipping y reinicio por discontinuidad;
15. serialización de una trama de dos canales, longitud, CRC, flags y THD
    inválida serializada como cero;
16. rollover de secuencia y timestamp.

No usar `power_calculate()` para generar los valores esperados de sus propios
tests.

### 8.2 Pruebas en placa obligatorias

1. Aplicar una señal segura conocida a A0 y A1 y verificar el orden V/I.
2. Medir TIM2/TRGO o un GPIO de instrumentación y confirmar 10 k pares/s.
3. Confirmar que no hay overrun ni pérdida UART durante al menos 30 minutos.
4. Aplicar la misma señal a ambos canales y medir amplitud y desfase relativo.
5. Ejecutar calibración de offset y ganancia con el hardware final.
6. Comparar Vrms, Irms y P contra el instrumento patrón en al menos tres puntos
   del rango y con PF cercano a 1 y distinto de 1.
7. Inyectar armónicos conocidos y comparar THD V/I con el patrón.
8. Forzar clipping y verificar que se informa como medición inválida.

Las tolerancias metrológicas deben completarse antes de cerrar la tarea:

| Magnitud | Rango de ensayo | Error máximo | Patrón | Estado |
|---|---|---:|---|---|
| Vrms | PENDIENTE | PENDIENTE | PENDIENTE | Definir |
| Irms | PENDIENTE | PENDIENTE | PENDIENTE | Definir |
| P | PENDIENTE | PENDIENTE | PENDIENTE | Definir |
| PF | PENDIENTE | PENDIENTE | PENDIENTE | Definir |
| THD V | PENDIENTE | PENDIENTE | PENDIENTE | Definir |
| THD I | PENDIENTE | PENDIENTE | PENDIENTE | Definir |
| Fase V/I | 50 y 60 Hz | PENDIENTE | PENDIENTE | Definir |

## 9. Criterios de aceptación

La implementación se considera terminada cuando:

- ADC1 adquiere scans V/I a 10 kHz con orden documentado;
- cada bloque estable contiene 128 pares y nunca apunta a memoria propiedad del
  DMA;
- `MSG_SAMPLES` transmite `channel_count = 2` y el cliente reconstruye ambos
  canales sin errores de longitud, CRC ni orden;
- Vrms e Irms se calculan en unidades físicas mediante coeficientes distintos;
- P se calcula con productos instantáneos de muestras V/I calibradas de la
  misma ventana, no como `Vrms * Irms`;
- S y PF coinciden con la referencia host dentro de tolerancias explícitas;
- THD V/I usa armónicos extraídos de la misma ventana y coincide con señales
  sintéticas de referencia;
- los puntos editables de ganancia, offset y retardo están centralizados,
  documentados y validados;
- clipping, overruns y calibración identidad quedan visibles mediante flags o
  diagnóstico;
- las pruebas host compilan con warnings tratados como errores;
- un build limpio genera el ELF y la configuración `.ioc` conserva el segundo
  canal al regenerar;
- las tolerancias de banco pendientes están completadas y el ensayo en placa
  queda registrado.

## 10. Orden de implementación recomendado

1. Confirmar pin y rango eléctrico del canal de corriente.
2. Actualizar constantes, estructuras, ADC scan, GPIO, DMA y `.ioc`.
3. Probar adquisición y telemetría cruda de dos canales.
4. Inicializar `SignalProcessor` con dos calibraciones identidad.
5. Agregar ventanas físicas sincronizadas y reutilizar `power_calculate()`.
6. Extraer armónicos y reutilizar `thd_calculate()` para THD V/I.
7. Versionar la telemetría de mediciones y actualizar el cliente.
8. Agregar validación, clipping y reinicio ante discontinuidades.
9. Ejecutar pruebas host y medir el costo del análisis armónico.
10. Medir offset, ganancia y fase; reemplazar los valores `PENDIENTE`.
11. Ejecutar y documentar la validación en placa, incluida THD.

## 11. Fuera de alcance y trabajo posterior

- persistencia versionada de calibración en Flash;
- configuración/calibración remota por UART RX;
- compensación digital de fase fraccional;
- ADC dual simultáneo;
- una FFT completa o espectro de propósito general;
- definición normativa de Q y potencia de distorsión.
