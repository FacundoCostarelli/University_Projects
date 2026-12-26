# Integración del microcontrolador con el visor ADC

## Objetivo y alcance

Esta guía define cómo adquirir muestras ADC temporalmente relacionadas y
enviarlas al visor PyQt. La primera integración propuesta utiliza dos canales,
tensión y corriente, pero el formato admite hasta 16 canales.

La guía no fija una API HAL concreta ni reemplaza la configuración generada por
STM32CubeIDE. El firmware STM32 del proyecto todavía no está configurado. El
flujo descrito debe conservarse aunque cambien el microcontrolador o el driver.

## Configuración inicial recomendada

| Parámetro | Valor inicial |
|---|---:|
| Canales ADC | 2: tensión y corriente |
| Resolución | 12 bits |
| Tasa por canal | 10000 muestras/s |
| Muestras por bloque y canal | 128 |
| Orden de scan | tensión, corriente |
| Trigger ADC | TRGO de timer |
| DMA ADC | circular, `uint16_t` |
| UART | 921600 baud, 8N1, sin flow control |
| Transmisión UART | DMA, no bloqueante |

Cada evento del timer inicia un scan completo. Para dos canales a 10 kS/s por
canal, el timer genera 10000 eventos por segundo, no 20000.

```text
timer_clock / ((prescaler + 1) × (period + 1)) = sample_rate_hz
```

## Organización de las muestras

El DMA debe conservar el orden de scan del ADC. Para los canales `V` e `I`:

```text
V[0], I[0], V[1], I[1], ..., V[127], I[127]
```

Para `C` canales y `N` instantes, el buffer contiene `C × N` valores
`uint16_t`. Este mismo orden se copia al payload sin separar los canales.
Como el DMA circular se divide en dos mitades, su buffer completo contiene
`2 × C × N` valores. Para `C = 2` y `N = 128`, deben reservarse 512 valores
`uint16_t`, equivalentes a 1024 bytes.

El mapa de canales debe ser fijo y estar documentado. Por ejemplo:

| Índice | Señal |
|---:|---|
| 0 | tensión fase A |
| 1 | corriente fase A |

El protocolo todavía no transmite nombres ni unidades de canales.

## Pipeline requerido

```text
Timer
  ↓
ADC scan
  ↓
DMA circular
  ↓
mitad A / mitad B
  ↓
cola de bloques listos
  ↓
header + muestras + CRC16
  ↓
COBS + delimitador 0x00
  ↓
UART DMA
```

Las interrupciones de mitad y fin del DMA ADC solamente deben marcar un bloque
como disponible. El CRC, COBS y la transmisión se ejecutan en el bucle principal
o en una tarea de menor prioridad. No deben ejecutarse dentro de la ISR.

Cada mitad debe tener ownership inequívoco: DMA mientras se llena y tarea de
transmisión una vez completada. Si la tarea no terminó antes de que DMA necesite
reutilizar esa mitad, se registra un bloque perdido y no se envían datos
parcialmente sobrescritos. En una implementación con cola, los índices y flags
compartidos entre ISR y tarea deben actualizarse de manera atómica.

Mientras el ADC llena una mitad, el firmware procesa la otra. La UART también
debe usar al menos dos buffers para que uno pueda transmitirse mientras se
prepara el siguiente.

## Constantes de referencia

```c
#define PROTOCOL_VERSION           0x01U

#define MSG_SAMPLES                0x01U
#define MSG_MEASUREMENTS           0x02U
#define MSG_STATUS                 0x03U
#define MSG_CONFIG                 0x04U
#define MSG_ERROR                  0x05U

#define ADC_CHANNEL_COUNT          2U
#define ADC_BITS                   12U
#define ADC_SAMPLE_RATE_HZ         10000UL
#define ADC_SAMPLES_PER_BLOCK      128U

#define SAMPLE_FRAME_HEADER_SIZE   16U
#define SAMPLE_VALUE_SIZE          2U
#define CRC_SIZE                   2U
#define FRAME_DELIMITER            0x00U

#define FRAME_RAW_SIZE \
    (SAMPLE_FRAME_HEADER_SIZE + \
     (ADC_CHANNEL_COUNT * ADC_SAMPLES_PER_BLOCK * SAMPLE_VALUE_SIZE) + \
     CRC_SIZE)

#define FRAME_ENCODED_MAX_SIZE \
    (FRAME_RAW_SIZE + (FRAME_RAW_SIZE / 254U) + 3U)
```

Con dos canales y 128 muestras por canal, el paquete crudo ocupa 530 bytes:
16 de cabecera, 512 de muestras y 2 de CRC.

## Construcción del paquete

La definición normativa de offsets está en [PROTOCOL.md](PROTOCOL.md). Los
campos multibyte se serializan explícitamente en little-endian. No se debe
transmitir una `struct` mediante un cast a `uint8_t *`, porque su padding y su
alineación dependen del compilador y de la arquitectura.

Orden de construcción:

1. Escribir la cabecera de 16 bytes.
2. Copiar las muestras intercaladas como `uint16_t` little-endian.
3. Calcular CRC-16/CCITT-FALSE sobre cabecera y muestras.
4. Agregar el CRC little-endian.
5. Aplicar COBS al paquete completo.
6. Agregar un byte `0x00` como delimitador.
7. Iniciar la transferencia UART DMA.

El campo `timestamp_us` identifica el primer conjunto temporal del bloque. El
contador puede desbordar naturalmente cada 2^32 microsegundos. `sequence` se
incrementa una vez por trama y desborda módulo 65536.

El timestamp no debe leerse cuando se construye tardíamente la trama. Debe
capturarse en la frontera que inicia cada mitad del DMA, o derivarse de un
timestamp de referencia y del número exacto de muestras. Para una tasa fija:

```text
duracion_bloque_us = samples_per_channel × 1000000 / sample_rate_hz
```

La implementación debe controlar el redondeo acumulado cuando la división no
sea exacta.

## CRC requerido

Se usa CRC-16/CCITT-FALSE:

| Parámetro | Valor |
|---|---:|
| Polinomio | `0x1021` |
| Valor inicial | `0xFFFF` |
| Reflexión de entrada/salida | no |
| XOR final | `0x0000` |

Antes de conectar el firmware al visor, validar este vector:

```text
Entrada ASCII: 123456789
CRC esperado:  0x29B1
```

## Estados mínimos de transmisión

Cada buffer UART debería tener uno de estos estados:

```text
FREE → BUILDING → READY → TRANSMITTING → FREE
```

Si ambos buffers están ocupados cuando llega un nuevo bloque ADC, el firmware
no debe sobrescribirlos silenciosamente. Debe incrementar un contador de bloques
perdidos; ese contador podrá exponerse posteriormente mediante `MSG_STATUS`.

La misma política aplica si se llena una cola entre ADC y UART. El bloque nuevo
se descarta completo, se incrementa el contador y `sequence` continúa avanzando,
permitiendo que el receptor identifique el hueco cuando implemente ese control.

No usar transmisión bloqueante con espera infinita en la operación final.

## Capacidad del enlace

UART 8N1 consume aproximadamente 10 bits por byte transmitido:

```text
capacidad_bytes_s = baud / 10
datos_adc_bytes_s = canales × tasa_por_canal × 2
```

A 921600 baud hay aproximadamente 92160 bytes/s antes del overhead del
protocolo. Se recomienda operar por debajo del 70 % para tolerar jitter y otras
tramas.

| Canales | Tasa por canal | Datos ADC | Evaluación a 921600 |
|---:|---:|---:|---|
| 2 | 10 kS/s | 40 kB/s | adecuado |
| 4 | 10 kS/s | 80 kB/s | sin margen suficiente |
| 6 | 10 kS/s | 120 kB/s | imposible |
| 6 | 5 kS/s | 60 kB/s | posible, margen limitado |

Para seis canales a 10 kS/s será necesario aumentar el baud rate, transmitir
ventanas bajo demanda, reducir la tasa enviada o migrar a USB/Ethernet. Otra
opción es calcular las magnitudes en el STM32 y transmitir principalmente
`MSG_MEASUREMENTS`.

## Consideración metrológica de fase

El intercalado mantiene la asociación lógica entre tensión y corriente, pero un
ADC multiplexado no convierte todos los canales exactamente al mismo tiempo:

```text
V en t
I en t + delta_t
```

Ese desfase afecta fase, potencia activa y factor de potencia. El firmware y la
validación deben:

- mantener constante el orden del scan;
- emplear el mismo tiempo de muestreo por canal cuando sea posible;
- determinar el intervalo real entre conversiones;
- medir el error con señales conocidas y documentar su incertidumbre;
- compensar el desfase solamente después de validarlo;
- considerar ADC simultáneo para los pares tensión/corriente si la exactitud lo
  requiere.

## Secuencia de puesta en marcha

1. Verificar Timer → ADC → DMA con una señal conocida y sin UART.
2. Confirmar por memoria o debugger el orden intercalado del buffer.
3. Validar CRC con el vector `123456789`.
4. Comparar una trama producida por el micro con el decoder Python.
5. Activar UART DMA a baja tasa y comprobar que no se pierden bloques.
6. Subir a 10 kS/s por canal y observar los contadores de errores.
7. Comparar frecuencia, amplitud y fase contra un generador y el Fluke 435-II.
8. Registrar cualquier desfase, clipping, pérdida o corrección aplicada.

## Criterios de aceptación

- El ADC es disparado por timer y no mediante polling de software.
- El DMA conserva el orden de canales acordado.
- Las ISR no codifican ni transmiten tramas.
- El paquete coincide byte por byte con [PROTOCOL.md](PROTOCOL.md).
- El CRC del vector conocido es `0x29B1`.
- Una pérdida de bytes no impide decodificar tramas posteriores.
- No se sobrescriben buffers UART ocupados.
- Los bloques perdidos se contabilizan.
- La tasa sostenida queda por debajo de la capacidad del enlace.
- La asociación y el desfase entre tensión y corriente quedan validados.
