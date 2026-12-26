# STM32F446RE: adquisición ADC por DMA y streaming UART

[English](README_ENG.md) | **Español**

Firmware para adquirir dos canales analógicos V/I a 10 kpares/s en una
NUCLEO-F446RE y enviar bloques de muestras mediante USART2. Cada bloque se serializa de forma
explícita, se protege con CRC-16/CCITT-FALSE, se codifica con COBS y termina en
`0x00`.

## Estado actual

La versión actual implementa dos canales intercalados. La calibración física y
de fase todavía está pendiente:

| Parámetro | Configuración |
|---|---|
| Microcontrolador | STM32F446RE |
| Entradas | ADC1_IN0/PA0/A0 (V), ADC1_IN1/PA1/A1 (I provisional) |
| Canales | 2, orden V/I |
| Resolución | 12 bits |
| Frecuencia | 10 000 pares/s, por canal |
| Muestras por bloque | 128 pares |
| Buffer ADC | 512 valores `uint16_t`, dos mitades de 128 pares |
| UART | USART2 TX, 921600 baud, 8N1 |
| Protocolo | little-endian + CRC16 + COBS + `0x00` |

El flujo implementado es:

```text
TIM2 TRGO a 10 kHz
        |
        v
ADC1_IN0 (PA0) + ADC1_IN1 (PA1)
        |
        v
DMA2 Stream 0 circular
  mitad A: 128 pares V/I
  mitad B: 128 pares V/I
        |
        v
cola de 3 bloques estables
        |
        v
bucle principal
  serialización -> CRC16 -> COBS -> 0x00
        |
        v
doble buffer UART
        |
        v
USART2 TX mediante DMA1 Stream 6
```

## Conexión

La tensión se conecta a `A0`/`PA0`; la corriente se propone en `A1`/`PA1` y debe
confirmarse contra el front-end antes de energizar. Ambas señales deben respetar
el rango eléctrico admitido por la placa, normalmente entre GND y 3,3 V. El
firmware transmite códigos crudos entre 0 y 4095 y mantiene puntos explícitos de
ganancia/offset para la calibración física.

USART2 usa `PA2` como TX y está conectado al puerto serie virtual del ST-LINK
en la NUCLEO-F446RE. La recepción UART no se utiliza.

El display TFT ocupa `PA5`, `PA6`, `PA7`, `PB6`, `PC7` y `PA9`, y las páginas
se cambian con un pulsador externo de contacto conmutado: NA en `PB8` (`D15`),
NC en `PB9` (`D14`) y el común a `GND`, desde el
[issue #33](https://github.com/ebelmonteutn/power-meter/issues/33). `B1`
(`PC13`) quedó sin uso. La tabla completa y el diagrama están en
[`docs/hardware/tft-ili9341-cableado.md`](../../docs/hardware/tft-ili9341-cableado.md).
`PA5` deja de estar disponible como `LD2`.

Configuración del puerto serie en la computadora:

```text
Baud:         921600
Bits:         8
Paridad:      ninguna
Stop bits:    1
Flow control: ninguno
```

El flujo es binario. No debe abrirse esperando texto legible en una terminal.

## Adquisición

TIM2 recibe un reloj de 84 MHz y se configura con:

```text
prescaler = 83
period    = 99

84 MHz / ((83 + 1) * (99 + 1)) = 10 000 Hz
```

Cada evento de actualización genera un TRGO y dispara un scan ADC de tensión
seguido por corriente. El ADC usa 12 bits, alineación a la derecha y un sample
time de 84 ciclos por canal.

TIM2 se configura directamente mediante registros porque este proyecto
generado no incluye el módulo HAL TIM. La configuración del ADC, ambos DMA, la
UART, las callbacks y las interrupciones utiliza HAL.

El ADC se inicia con `HAL_ADC_Start_DMA()` antes de habilitar TIM2. El DMA es
circular y genera una callback al completar cada mitad:

- `HAL_ADC_ConvHalfCpltCallback()` copia los primeros 128 pares.
- `HAL_ADC_ConvCpltCallback()` copia los segundos 128 pares.

Las callbacks copian la mitad completada a una cola fija de tres bloques. El
bucle principal toma el bloque más antiguo, lo procesa y lo libera de forma
explícita. De esta manera nunca procesa directamente una región que el DMA
puede comenzar a sobrescribir. Si no hay un bloque libre, se descarta la mitad
completa, se cuenta en `queue_overruns` y el bloque siguiente sale marcado con
`gap_before` (issue #12; ver `adc_acquisition_get_counters()`).

Las callbacks no calculan el CRC, no ejecutan COBS y no transmiten por UART.
Ese trabajo se realiza fuera de la interrupción.

Cada bloque contiene 128 pares V/I y representa:

```text
128 / 10000 = 0,0128 s = 12 800 us
```

## Formato transmitido

Todos los enteros multibyte están codificados en little-endian.

| Offset | Tamaño | Campo | Valor actual |
|---:|---:|---|---:|
| 0 | 1 | `version` | 1 |
| 1 | 1 | `message_type` | `0x01` |
| 2 | 2 | `sequence` | contador módulo 65536 |
| 4 | 4 | `timestamp_us` | tiempo de adquisición |
| 8 | 4 | `sample_rate_hz` | 10000 |
| 12 | 2 | `samples_per_channel` | 128 |
| 14 | 1 | `channel_count` | 2 |
| 15 | 1 | `adc_bits` | 12 |
| 16 | 512 | muestras | 256 valores `uint16_t` intercalados |
| 528 | 2 | CRC | CRC-16/CCITT-FALSE |

Tamaños para la configuración actual:

```text
Cabecera:       16 bytes
Muestras:      512 bytes
CRC:             2 bytes
Total crudo:   530 bytes
Buffer COBS:   535 bytes reservados, incluido el delimitador
```

El CRC se calcula sobre la cabecera y las muestras. Sus parámetros son:

```text
Polinomio: 0x1021
Inicial:   0xFFFF
RefIn:     false
RefOut:    false
XorOut:    0x0000
```

Durante el arranque se comprueba el vector ASCII `123456789`. El resultado
debe ser `0x29B1`; de lo contrario el firmware entra en `Error_Handler()`.

Después de agregar el CRC se aplica COBS y finalmente se añade `0x00`. El
delimitador no forma parte del CRC ni de los datos codificados.

La especificación detallada y genérica del protocolo está en
[PROTOCOL.md](PROTOCOL.md).

## Doble buffer de transmisión

La UART utiliza dos buffers independientes. Cada uno atraviesa estos estados:

```text
FREE -> BUILDING -> READY -> TRANSMITTING -> FREE
```

La transmisión se inicia con `HAL_UART_Transmit_DMA()`. Cuando el DMA termina,
la IRQ de USART2 espera el fin físico del último byte y finalmente
`HAL_UART_TxCpltCallback()` libera el buffer.

Si ambos buffers están `READY`, se transmite primero el bloque más antiguo. Si
no queda ningún buffer libre al llegar un bloque ADC, el bloque se descarta y
se incrementa `telemetry_dropped_frame_count`.

## Secuencia, timestamp y diagnóstico

- `sequence` aumenta por cada trama lógica producida, incluso cuando se
  descarta por falta de buffer UART, para que el receptor detecte la pérdida
  (hallazgo F01, auditoría 2026-09-28).
- El primer bloque tiene `timestamp_us = 0`.
- Desde el issue #12 la base de tiempo es TIM5, libre a 1 MHz: con
  adquisición continua cada bloque incrementa el timestamp en 12 800 us, y
  ante un hueco (cola llena, reinicio del ADC, `TIM2` detenido o una pausa del
  depurador) el timestamp salta lo medido y el bloque sale con `gap_before`.
  Ese bloque no entra en ninguna ventana de medición (`measurement_window.c`).
- El timestamp representa tiempo desde el inicio de la adquisición, no tiempo
  de calendario ni tiempo desde el reset.
- `adc_acquisition_get_counters()` da los bloques publicados, los descartados
  por cola llena, los reinicios del ADC y los huecos que midió TIM5.
- `telemetry_dropped_frame_count` cuenta tramas que no pudieron obtener un
  buffer UART.

Desde el issue #12 todo eso, más el tiempo de `process_adc_block()` medido con
`DWT->CYCCNT`, se transmite una vez por segundo en el `MSG_STATUS` (ver
`PROTOCOL.md`). *Supersedido:* antes había un único
`adc_acquisition_overrun_count`, observable sólo desde el depurador.

## Interrupciones y DMA

Todas bajo `NVIC_PRIORITYGROUP_4`, fijado desde
`/* USER CODE BEGIN MspInit 1 */` en `stm32f4xx_hal_msp.c`. El `.ioc` genera
`NVIC_PRIORITYGROUP_0`, que no reserva ningún bit de preempción y por lo tanto
dejaba sin efecto de anidamiento las prioridades que el código ya asignaba.

| Interrupción | Prioridad | Función |
|---|---|---|
| `DMA2_Stream0_IRQHandler` | 0 | mitad y fin del buffer ADC |
| `DMA1_Stream6_IRQHandler` | 1 | transferencia DMA de USART2 TX |
| `USART2_IRQHandler` | 1 | final físico de transmisión UART |
| `DMA2_Stream3_IRQHandler` | 2 | transferencia DMA de SPI1 TX hacia el display |
| `SPI1_IRQHandler` | 2 | errores del enlace SPI del display |

El DMA del ADC tiene la prioridad más alta y puede desplazar a la telemetría y
al display, de modo que la adquisición no pierde muestras por culpa de ellos.
El pulsador de cambio de página no usa interrupciones: se lee por sondeo en el
lazo principal (issue #33; hasta entonces, `B1` usaba `EXTI15_10` con
prioridad 5).

`DMA2_Stream3_IRQHandler` es imprescindible: el driver del display espera el fin
de cada transferencia girando sobre `HAL_DMA_GetState()`, y sin esa interrupción
el estado nunca abandona `HAL_DMA_STATE_BUSY`.

## Compilación

El proyecto soporta compilación oficial con STM32CubeIDE en Windows y compilación cruzada / pruebas en Linux nativo o WSL.

### Opción A: STM32CubeIDE headless en Windows (CLI oficial)

Utiliza el ejecutable de línea de comandos de STM32CubeIDE (`stm32cubeidec.exe`):

```powershell
& "D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\stm32cubeidec.exe" `
  --launcher.suppressErrors -nosplash `
  -data "$env:TEMP\cube_ws" `
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild `
  -import "D:\Proyectos\power-meter\firmware\stm32-f446re-power-meter" `
  -build all
```

Genera `Debug/stm32-f446re-power-meter.elf` y `Release/stm32-f446re-power-meter.elf` con cero errores y advertencias.

### Opción B: Linux nativo / WSL

Para compilar de forma independiente con `arm-none-eabi-gcc`:

```bash
python3 docs/audits/evidence/2026-09-05/build_arm.py
```

O utilizando `make` sobre la configuración generada:

```bash
make -C Debug all -j4
```

El ejecutable generado queda en:

```text
Debug/stm32-f446re-power-meter.elf
```

### Pruebas en el host (Linux nativo / WSL)

La suite de algoritmos de procesamiento (`signal_tools`, `signal_processor`, CMSIS-DSP) se valida en host con GCC:

```bash
gcc -std=c11 -Wall -Wextra \
  -DARM_MATH_CM4 -DARM_MATH_LOOPUNROLL \
  -ICore/Inc -IDrivers/CMSIS/Include \
  -IDrivers/CMSIS/DSP/Include -IDrivers/CMSIS/DSP/PrivateInclude \
  tests/test_signal_tools.c Core/Src/signal_tools.c Core/Src/signal_processor.c \
  Drivers/CMSIS/DSP/Source/StatisticsFunctions/arm_rms_f32.c \
  Drivers/CMSIS/DSP/Source/StatisticsFunctions/arm_mean_f32.c \
  Drivers/CMSIS/DSP/Source/BasicMathFunctions/arm_dot_prod_f32.c \
  Drivers/CMSIS/DSP/Source/BasicMathFunctions/arm_offset_f32.c \
  Core/Src/cmsis_rfft/arm_mult_f32.c \
  Core/Src/cmsis_rfft/arm_rfft_fast_f32.c \
  Core/Src/cmsis_rfft/arm_rfft_fast_init_f32.c \
  Core/Src/cmsis_rfft/arm_cfft_f32.c \
  Core/Src/cmsis_rfft/arm_cfft_init_f32.c \
  Core/Src/cmsis_rfft/arm_cfft_radix8_f32.c \
  Core/Src/cmsis_rfft/arm_bitreversal2.c \
  Core/Src/cmsis_rfft/arm_common_tables.c \
  Core/Src/cmsis_rfft/arm_const_structs.c \
  -lm -o /tmp/test_signal_tools
/tmp/test_signal_tools
```

Y la validación de serialización y CRC del registro de calibración:

```bash
gcc -std=c11 -Wall -Wextra -ICore/Inc \
  tests/test_calibration_record.c Core/Src/calibration_record.c \
  -lm -o /tmp/test_calibration_record
/tmp/test_calibration_record
```

Las suites del display que no dependen del HAL:

```bash
gcc -std=c11 -Wall -Wextra -ICore/Inc \
  tests/test_medidas_fmt.c Core/Src/medidas_fmt.c \
  -lm -o /tmp/test_medidas_fmt
/tmp/test_medidas_fmt

gcc -std=c11 -Wall -Wextra -ICore/Inc \
  tests/test_medidas_adaptador.c Core/Src/medidas_adaptador.c \
  -lm -o /tmp/test_medidas_adaptador
/tmp/test_medidas_adaptador

gcc -std=c11 -Wall -Wextra -ICore/Inc \
  tests/test_tft_barras.c Core/Src/tft_barras.c \
  -lm -o /tmp/test_tft_barras
/tmp/test_tft_barras

gcc -std=c11 -Wall -Wextra -DSTM32F446xx \
  -Itests/host_stubs -ICore/Inc \
  tests/test_tft_layout.c tests/host_stubs/ili9341_stub.c \
  Core/Src/tft_pantallas.c Core/Src/tft_ui.c Core/Src/medidas_fmt.c \
  Core/Src/medidas_adaptador.c Core/Src/tft_barras.c \
  -lm -o /tmp/test_tft_layout
/tmp/test_tft_layout
```

`test_tft_layout` compila la capa de páginas contra los sustitutos de
`tests/host_stubs`, que reemplazan al driver ILI9341 y al HAL y registran qué
celdas se dibujarían. Verifica que las tres páginas entren en los 240×320, que
ninguna celda pise a otra ni a un rótulo, que el fondo de escala no desborde
ningún campo, que los valores inválidos se vean con guiones, que el redibujado
parcial transmita sólo lo que cambió y que el cambio de página cubra el área de
contenido exactamente una vez en etapas acotadas. También verifica la
geometría del pie juntando sus dos tandas de dibujo —los rótulos fijos de
`pantallas_init()` y los campos del primer tick—, los cinco rótulos de rango y
sus guiones, que el sobre-rango pinte el indicador en video inverso rojo y
sólo a él, y que el estado del pulsador se vea en el pie, también en falla y
durante un cambio de página. Desde el issue #31 el sustituto pinta además un
framebuffer de 240×320, y la prueba compara la zona de barras de la página 3
píxel por píxel con lo que tiene que mostrar; `test_tft_barras` prueba la
escala con histéresis y la altura de las barras.

La lógica del pulsador externo (issue #33) no depende del HAL:

```bash
gcc -std=c11 -Wall -Wextra -ICore/Inc \
  tests/test_page_button.c Core/Src/page_button.c \
  -o /tmp/test_page_button
/tmp/test_page_button
```

Cubre la pulsación limpia, el botón apretado durante el arranque, los rebotes
al apretar y al soltar, el intervalo mínimo de 200 ms, un tránsito lento, la
falla por cable cortado y por corto, la salida de la falla con reposo
continuo, cada cable cortado por separado, el desborde de `HAL_GetTick()` y
las lecturas irregulares de un lazo con vueltas largas.

Todas las suites de host, éstas y las demás, corren juntas con
`python tools/build_firmware.py --test`.


## Archivos principales

- `Core/Src/adc_acquisition.c`: configuración ADC/TIM2, buffer circular DMA,
  callbacks y cola de bloques estables con ownership explícito.
- `Core/Src/signal_processor.c`: estado, configuración, calibración y resultados
  independientes por canal para señales ADC intercaladas.
- `Core/Src/telemetry.c`: serialización, CRC, COBS y doble buffer UART.
- `Core/Src/main.c`: coordinación legible entre adquisición, procesamiento y
  telemetría.
- `Core/Src/stm32f4xx_hal_msp.c`: GPIO y configuración de ambos DMA.
- `Core/Src/stm32f4xx_it.c`: handlers de DMA, USART2 y SPI1.
- `Core/Inc/stm32f4xx_it.h`: declaraciones de las interrupciones.
- `PROTOCOL.md`: especificación del protocolo recibido por el visor.

Del display TFT:

- `Core/Src/tft_platform.c`: SPI1, GPIO del panel y del pulsador, DMA2_Stream3
  y NVIC. Todo el
  hardware del display vive acá, fuera del alcance de una regeneración del
  `.ioc`, igual que `adc_acquisition.c` con la cadena de medición.
- `Core/Src/display_tft.c`: implementación de los hooks de `display_adapter.c`,
  tarea periódica del bucle principal y lectura del pulsador.
- `Core/Src/page_button.c`: pulsador de contacto conmutado (NA y NC):
  pulsaciones, rebotes y fallas del cable. No incluye el HAL.
- `Core/Inc/medidas.h`: modelo de datos del instrumento en punto fijo, con la
  validez de cada campo. No incluye el HAL.
- `Core/Src/medidas_adaptador.c`: conversión de unidades y escalas y derivación
  de la validez a partir de las banderas de la telemetría. No incluye el HAL.
- `Core/Src/medidas_fmt.c`: formateo en punto fijo con signo, autoescala,
  guiones para lo inválido y `#` para lo que no entra. No incluye el HAL.
- `Core/Src/tft_pantallas.c`: las tres páginas, la barra de estado y el
  redibujado de página por etapas.
- `Core/Src/tft_ui.c`: campos de ancho fijo con redibujado parcial por carácter.
- `Core/Src/ili9341.c`, `ili9341_gfx.c`, `ili9341_font.c`: driver del panel,
  primitivas gráficas y fuentes.

## Herramientas de procesamiento de señal

Las herramientas originalmente validadas en Linux se integraron en
`Core/Inc/signal_tools.h` y `Core/Src/signal_tools.c`. La API disponible incluye:

- calibración lineal mediante ganancia y offset;
- RMS, media y eliminación de componente continua;
- estimación de frecuencia mediante cruces por cero ascendentes;
- extracción armónica y THD de tensión y corriente;
- potencia activa, aparente, reactiva y factor de potencia.

El firmware acumula 2000 pares y calcula RMS V/I, potencia activa, aparente,
factor de potencia, frecuencia y THD. Los resultados quedan disponibles en el
debugger y se transmiten mediante `MSG_POWER_MEASUREMENTS` cada 200 ms. Esta
ventana continua equivale a diez ciclos de una señal de 50 Hz y evita la
variación causada por calcular sobre bloques DMA de sólo 12,8 ms. La
trama incluye también los niveles DC y flags de validez. La conversión supone
una referencia ADC de 3,3 V y escala completa de 4095. Las calibraciones actuales
son identidad, de modo que los valores no deben tratarse como magnitudes físicas
finales hasta calibrar el front-end.

`calibration_save()` y `calibration_load()` conservan el estado de operación no
soportada hasta definir una región de memoria no volátil.

El formato del registro persistente ya está definido en
`Core/Inc/calibration_record.h` y `Core/Src/calibration_record.c` (hallazgo
F05, auditoría 2026-09-28). Tiene 44 bytes little-endian: magic `PMCL`, versión
de formato 1, tamaño de carga útil, ganancia y offset de tensión y de
corriente, retardo de fase V/I en µs, referencia ADC usada al calibrar,
identificador de rango de corriente, flags (validado, fase calibrada) y CRC-32
IEEE. La decodificación rechaza magic, versión, tamaño o CRC incorrectos y
valores no finitos. Los límites de plausibilidad los provee la aplicación
(`CalibrationLimits`), porque dependen del hardware y no se fijaron valores.
Siguen **pendientes**: el sector de Flash y su efecto sobre el linker script,
la integración con `calibration_save/load`, los valores de rango y los
coeficientes medidos. La prueba `tests/test_calibration_record.c` usa un
vector de referencia generado de forma independiente con Python; se compila
con:

```bash
gcc -std=c11 -Wall -Wextra -Werror -ICore/Inc \
  tests/test_calibration_record.c Core/Src/calibration_record.c \
  -lm -o /tmp/test_calibration_record
/tmp/test_calibration_record
```

El cálculo de THD usa
una RFFT CMSIS-DSP de 2048 puntos sobre 2000 muestras con ventana Hann y relleno
de 48 ceros; el procedimiento completo, sus propiedades observadas y lo que
falta contrastar con IEC 61000-4-7 están en
[`docs/specs/2026-09-29-metodo-thd.md`](docs/specs/2026-09-29-metodo-thd.md)
(no se afirma conformidad normativa). Las fuentes mínimas de transformación y sus tablas están en
`Core/Src/cmsis_rfft`. Los filtros continúan sin integrarse. Tampoco se incorporó
la plantilla `utils/foo`, ya que no proporciona una utilidad real.

## Integración de pantalla TFT

El display ILI9341 de 240×320 está integrado y muestra las magnitudes reales en
tres páginas que se recorren con el pulsador externo. El cableado está en
[`docs/hardware/tft-ili9341-cableado.md`](../../docs/hardware/tft-ili9341-cableado.md)
y las decisiones de diseño en
[`docs/superpowers/plans/2026-10-18-integracion-tft-ili9341.md`](../../docs/superpowers/plans/2026-10-18-integracion-tft-ili9341.md).

`Core/Src/display_adapter.c` mantiene un snapshot coherente de la última
medición y limita la presentación. `main.c` publica cada nueva medición y llama
al adaptador y a la tarea del display desde el bucle principal; ninguna función
de pantalla se ejecuta desde una interrupción, y el pulsador no usa ninguna: se
lee por sondeo.

Cadena de presentación:

```text
process_adc_block() -> display_adapter_publish() -> display_platform_present()
                                                          |
                             display_tft.c ---------------+
                             medidas_adaptador.c   unidades, escalas y validez
                             medidas_fmt.c         punto fijo con signo
                                                          |
            tft_pantallas.c -> tft_ui.c -> ili9341_gfx.c -> ili9341.c -> HAL SPI
```

`Core/Src/display_tft.c` provee las implementaciones fuertes de los dos hooks
declarados en `Core/Inc/display_adapter.h`:

```c
bool display_platform_init(void);
bool display_platform_present(const DisplayMeasurementSnapshot *snapshot);
```

`display_platform_present()` no toca el SPI: sólo convierte el resultado y lo
publica en el adaptador de medidas, así que nunca bloquea. Devuelve `false`
mientras haya un redibujado de página en curso, para que el adaptador reintente.

`display_tft_poll()`, llamada en cada iteración del bucle principal, concentra
todo el trabajo con tiempo real acotado: lee el pulsador (una pulsación cuenta
cuando NA baja con NC en alto, se rearma en reposo y conserva los 200 ms
mínimos entre pulsaciones de `B1`), avanza una etapa del redibujado de página y
refresca los números a 4 Hz. Con los dos contactos en alto o en bajo más de
250 ms el pulsador está en falla, no cambia de página y el pie lo dice en rojo.
Ese refresco periódico es además lo que permite reflejar en pantalla que dejaron
de llegar resultados, algo que `display_adapter_poll()` no puede hacer por sí
solo porque sólo invoca el hook cuando hay un dato nuevo.

### Tiempo real

El cambio de página es el único redibujado grande: limpiar el área de contenido
de 240×286 son 137 280 bytes por SPI, unos 26 ms a 42 Mbit/s, y con los rótulos
y el primer volcado de los campos el total llega a 32–34 ms. El bucle principal
tiene 38,4 ms de margen antes de que se llenen los tres bloques de la cola del
ADC, así que ese bloqueo era inaceptable.

Por eso `pantallas_siguiente()` no dibuja: marca el cambio como pendiente y el
bucle lo completa en etapas de 1,15 ms como máximo, una por iteración,
drenando bloques del ADC entre una y otra. Sumando el refresco de la barra y
el pie que puede caer sobre una etapa, el bloqueo máximo por iteración queda
en 1,74 ms. El reparto y su razón están en
[`docs/status/2026-10-19-diagnostico-saltos-de-secuencia-b2.md`](../../docs/status/2026-10-19-diagnostico-saltos-de-secuencia-b2.md).

### Validez de los valores

Ningún valor que no se pueda afirmar se muestra como número: en su lugar se ven
guiones. La barra de estado (`ADQ`, `CAL`, `SAT`, `CLP`, `PM`) sale de
detectores reales, y el indicador `SAT` muestra guiones porque la saturación del
front-end analógico todavía no tiene detector: apagado afirmaría que no hay
saturación. Ver
[`docs/status/2026-10-18-pendientes-enzo-integracion-tft.md`](../../docs/status/2026-10-18-pendientes-enzo-integracion-tft.md).

El pie muestra además el **rango de tensión activo** (`Rango: 10V`), con `----`
cuando la posición de la llave no es única y estable, y en **rojo en video
inverso** cuando el RMS de alterna supera `0,95 · V_FS/√2` del rango, retenido
dos segundos como `CLP` y `PM` y descartado al cambiar de rango. Ese umbral lo
evalúa el firmware (`range_selector_is_over_range()`, sólo con posición válida)
y lo transmite en el bit 12 de `flags`, `MEAS_FLAG_VOLTAGE_OVER_RANGE`: la
pantalla y el visor leen la misma bandera y no pueden discrepar. No es el detector de `SAT`: afirma que el
rango elegido se queda chico, no que el front-end haya salido de zona lineal.
Ver
[`docs/status/2026-10-20-indicador-de-rango-y-sat.md`](../../docs/status/2026-10-20-indicador-de-rango-y-sat.md).

**V e I se muestran con el RMS de alterna** (`voltage_ac_rms_v` y
`current_ac_rms_a`), no con el total: es el mismo RMS con el que se calculan P,
S y FP, de modo que en la pantalla V · I = S y P / S = FP cierran entre sí. El
visor de la PC sigue mostrando los dos, total y alterna.

Las magnitudes V, I, P, Q, S y D se guardan en mili-unidades y el formateador
elige la cantidad de decimales según el valor, de modo que el mismo campo de
seis caracteres muestre `0.500` mientras la calibración esté pendiente y
`230.10` una vez calibrado, y llegue a ` 40000` en el fondo de escala.

### CMSIS-DSP

El proyecto incluye una copia fijada de CMSIS-DSP 1.17.1 en
`Drivers/CMSIS/DSP`. Se incorporaron las cabeceras oficiales y únicamente los
kernels requeridos actualmente:

| API del proyecto | Kernel CMSIS-DSP |
|---|---|
| `rms_calculate()` | `arm_rms_f32()` |
| `signal_calculate_dc_offset()` | `arm_mean_f32()` |
| `signal_remove_dc_offset()` | `arm_offset_f32()` |
| `power_calculate_active()` | `arm_dot_prod_f32()` |

CubeIDE compila directamente esos cuatro fuentes oficiales. La configuración
persistente de `.cproject` agrega las rutas públicas y privadas de CMSIS-DSP,
define `ARM_MATH_CM4` y `ARM_MATH_LOOPUNROLL`, y utiliza la FPU del Cortex-M4F
con ABI `hard`. La licencia Apache-2.0 y la versión exacta están en
`Drivers/CMSIS/DSP/LICENSE` y `Drivers/CMSIS/DSP/VERSION.txt`.

THD conserva su fórmula propia; las amplitudes se obtienen por proyección
seno/coseno con ventana Hann. No se implementa una FFT de propósito general.

## Limitaciones actuales

- PA1/A1 como entrada física de corriente debe confirmarse contra el front-end.
- Las ganancias, offsets y el desfase V/I todavía requieren calibración física en banco contra instrumental patrón (Fluke 435-II).
- Los mensajes `MSG_STATUS`, `MSG_CONFIG` y `MSG_ERROR` están reservados pero
  todavía no se generan.
- La comunicación, adquisición y telemetría están validadas en banco sobre NUCLEO-F446RE mediante `board_smoke_test.py` (0 pérdidas, 0 overruns y 0 saltos de secuencia) y suite de PC.
- Inicializaciones protegidas frente a CubeMX: `hdma_usart2_tx`, `MX_DMA_Init()` y `HAL_ADC_MspInit/DeInit` fueron blindados dentro de bloques `USER CODE` (`PV`, `SysInit`, `4` y `1`) y `NVIC.PriorityGroup=NVIC_PRIORITYGROUP_4` fue sincronizado en el `.ioc`. Una regeneración accidental desde CubeMX ya no destruye la adquisición dual ni la telemetría.
- Base de tiempo: El PLL se alimenta de **HSE Bypass** (8 MHz provisto por ST-LINK MCO con `PLLM=8`, generando `SYSCLK=84 MHz` exactos), eliminando el error de escala de ±1 % del HSI en la frecuencia de muestreo y en la estimación de frecuencia de línea. Posee conmutación y respaldo seguro a HSI interno ante fallas de oscilador. Desde el 20/10/2026 ese respaldo deja de ser silencioso: el firmware lo lee del RCC al arrancar y activa `MEAS_FLAG_CLOCK_HSI_FALLBACK` (bit 13) junto con `MEAS_FLAG_INVALID`; la pantalla muestra la frecuencia con guiones, porque su error supera los dígitos que muestra, y el visor lo advierte.
- `PA5` dejó de ser utilizable como `LD2`: lo ocupa `SPI1_SCK` del display.
- Detector de saturación analógica: **no existe.** `alarma_sat` vale siempre `MED_ALARMA_SIN_DETECTOR` y el badge `SAT` muestra guiones. La comparación contra el 95 % del fondo de escala que se le había puesto el 19/10 se revirtió el 20/10: medía sobre-rango del rango elegido, no saturación del front-end, y mientras estuvo ahí la pantalla afirmaba «no hay saturación» sin tener con qué.
- Los dígitos grandes de la pantalla quedaron fuera de alcance; la página 1 ya
  reserva su espacio. *Supersedido para el gráfico de armónicos:* desde el
  issue #31 la página 3 muestra las barras de los armónicos 2 a 15 de la
  corriente, cos φ1 en lugar de la f y el factor de cresta de V e I. Sólo en
  la pantalla: el `MSG_POWER_MEASUREMENTS` sigue en la versión 2.
