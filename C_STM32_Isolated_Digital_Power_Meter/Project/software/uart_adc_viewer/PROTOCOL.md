# Protocolo UART para bloques ADC

## Transporte

- USART2 TX a **921600 baud**, 8 bits de datos, sin paridad, 1 bit de parada
  (8N1), sin control de flujo.
- Cada trama se codifica con **COBS** y termina con el delimitador `0x00`.
- Todos los enteros multibyte usan orden **little-endian**.
- El CRC se calcula sobre cabecera + muestras, antes de aplicar COBS.

No existe marcador de inicio ni campo de longitud exterior. El receptor acumula
bytes hasta `0x00`, descarta el delimitador, decodifica COBS y recién entonces
interpreta la cabecera. Un byte `0x00` nunca aparece dentro de una trama COBS
válida. El delimitador no participa del CRC.

COBS permite encontrar el comienzo de la siguiente trama aunque se pierdan o
se inserten bytes. El CRC-16/CCITT-FALSE detecta tramas dañadas.

El receptor limita la acumulación sin delimitador a `MAX_ENCODED_FRAME_SIZE`
bytes (131 607), derivado de la trama de muestras más grande admitida
(16 + 4096 × 16 × 2 + 2 bytes más el overhead COBS). Si se supera, descarta los
bytes hasta el próximo `0x00`, contabiliza un único error de protocolo y
acepta normalmente la trama siguiente (hallazgo F04, auditoría 2026-09-28).

## Paquete decodificado

Todos los offsets de este documento corresponden al paquete binario después de
decodificar COBS. No son offsets dentro de la secuencia UART codificada.

| Offset | Tamaño | Campo | Valor |
|---:|---:|---|---|
| 0 | 1 | `version` | `1` |
| 1 | 1 | `message_type` | `1` = bloque ADC |
| 2 | 2 | `sequence` | contador por paquete, módulo 65536 |
| 4 | 4 | `timestamp_us` | instante de la primera muestra, módulo 2^32 |
| 8 | 4 | `sample_rate_hz` | frecuencia de conjuntos, también frecuencia por canal |
| 12 | 2 | `samples_per_channel` | cantidad de instantes del bloque |
| 14 | 1 | `channel_count` | cantidad de canales intercalados |
| 15 | 1 | `adc_bits` | resolución efectiva, por ejemplo 12 |
| 16 | 2 × N × C | `samples` | muestras `uint16_t` intercaladas por instante |
| 16 + 2NC | 2 | `crc` | CRC-16/CCITT-FALSE |

El CRC es **CRC-16/CCITT-FALSE**:

```text
width   = 16
poly    = 0x1021
init    = 0xFFFF
refin   = false
refout  = false
xorout  = 0x0000
check("123456789") = 0x29B1
```

Se calcula sobre todos los bytes decodificados excepto los dos bytes finales de
CRC. El resultado se transmite little-endian: primero `crc & 0xFF` y después
`crc >> 8`.

`samples_per_channel` debe estar entre 1 y 4096 y `channel_count`
entre 1 y 16. Una trama COBS inválida,
con longitud incoherente o CRC incorrecto se descarta completa.

## Secuencia y tiempo

- `sequence` es un `uint16_t` compartido por todos los tipos de mensaje.
- Se asigna e incrementa por cada trama lógica producida; el siguiente valor
  después de `65535` es `0`.
- Si no hay buffer UART libre, la trama se descarta y **consume igualmente un
  número de secuencia** (desde 2026-09-29, hallazgo F01 de la auditoría del
  28/09). El receptor observa el salto y contabiliza la pérdida. Antes, el
  descarte no consumía secuencia y la pérdida era invisible (supersedido).
- Un fallo posterior durante codificación/publicación puede consumir un número
  sin transmitirlo, por lo que el receptor debe tratar cualquier salto como
  discontinuidad y no intentar adivinar su causa.
- Al resetear o volver a energizar el micro, comienza nuevamente en `0`.
- El receptor interpreta la diferencia módulo 65536. Un salto puede indicar una
  trama perdida; un salto acompañado por timestamp reiniciado sugiere reset.
- `timestamp_us` es un `uint32_t` sin signo y representa microsegundos desde el
  inicio de la adquisición, no tiempo calendario.
- Identifica la primera muestra de tensión del bloque o ventana.
- **Desde el issue #12 (noviembre de 2026)** la base de tiempo es TIM5, un
  contador libre de 32 bits a 1 MHz que se lee en cada mitad del DMA:
  - Con adquisición continua avanza exactamente 12 800 us por bloque ADC,
    `nuevo = (anterior + 12800) mod 2^32`, como antes. Un bloque descartado
    por cola llena también ocupa su lugar en el tiempo.
  - Si el tiempo entre dos mitades del DMA se aparta de 12 800 us en más de
    una muestra (100 us) —`TIM2` detenido, una pausa del depurador, un
    reinicio del ADC—, el timestamp del bloque siguiente **salta lo medido**.
    Entre dos `MSG_SAMPLES` sin tramas perdidas en el medio, todo paso que no
    sea 12 800 us es un hueco de la adquisición.
  - Con `TIM2` detenido el corte cae dentro del bloque que sigue al hueco, en
    un lugar que no se conoce: ese bloque se transmite, pero no entra en
    ninguna ventana de medición.
  - *Supersedido:* hasta el issue #12 el timestamp era un contador de mitades
    de DMA y seguía contiguo a través de un corte que no descartara bloques
    (B8 del 04/11/2026).
- En `MSG_POWER_MEASUREMENTS` es el instante de la **primera muestra de la
  ventana**: la que sigue a la última de la ventana anterior o, después de un
  hueco o de un cambio de rango, la primera del bloque siguiente más el
  cebado del retardo entre canales (62 muestras) si está activo.
- Al resetear el micro comienza nuevamente en `0`.

## Flujo recomendado en el micro

1. ADC disparado por temporizador y DMA circular.
2. En interrupción de mitad/completo de DMA, marcar el bloque disponible.
3. En el bucle principal o una tarea de baja prioridad, construir y transmitir
   el paquete. No codificar ni transmitir dentro de la ISR.
4. Incrementar `sequence` en cada paquete y obtener `timestamp_us` de un timer
   libre. El timestamp identifica el primer conjunto temporal del bloque.
5. Preferir UART con DMA TX y doble buffer para no bloquear la adquisición.

El payload se ordena `CH0[t0], CH1[t0], ..., CHn[t0], CH0[t1], ...`. En la
configuración actual CH0 es tensión y CH1 corriente. El orden de canales debe
permanecer fijo y documentarse en la configuración del equipo.
Esto conserva la asociación entre tensión y corriente. Si el ADC multiplexa
canales secuencialmente, todavía existe un desfase intra-scan: debe medirse y
compensarse, o usarse adquisición simultánea cuando la exactitud de fase lo
requiera.

## Tipos de mensaje

| Valor | Nombre | Uso |
|---:|---|---|
| `0x01` | `MSG_SAMPLES` | formas de onda intercaladas |
| `0x02` | `MSG_MEASUREMENTS` | RMS total, RMS AC, nivel DC y frecuencia |
| `0x03` | `MSG_STATUS` | estado del firmware, una vez por segundo (desde el issue #12) |
| `0x04` | `MSG_CONFIG` | reservado; no emitido actualmente |
| `0x05` | `MSG_ERROR` | reservado; no emitido actualmente |
| `0x06` | `MSG_POWER_MEASUREMENTS` | Vrms, Irms, P, S, FP, THD V/I y, desde v2, Q1, N y D |

El firmware actual emite `0x01`, `0x03` y `0x06`. El viewer debería aceptar
además `0x02` para reproducir capturas o firmware anteriores. Los tipos `0x04`
y `0x05` pueden ignorarse hasta que se defina su payload. Un tipo desconocido
con COBS y CRC válidos se omite completo sin perder sincronización, pero su
número de secuencia cuenta: el receptor no debe tratarlo como un salto.

El firmware también emite `MSG_MEASUREMENTS` una vez por cada ventana continua
de 2000 muestras (200 ms a 10 kS/s, diez ciclos a 50 Hz). Su
trama decodificada actual es:

| Offset | Tamaño | Campo | Formato |
|---:|---:|---|---|
| 0 | 1 | `version` | `1` |
| 1 | 1 | `message_type` | `0x02` |
| 2 | 2 | `sequence` | entero little-endian |
| 4 | 4 | `timestamp_us` | entero little-endian |
| 8 | 4 | `rms_volts` | IEEE-754 binary32 little-endian |
| 12 | 4 | `ac_rms_volts` | IEEE-754 binary32 little-endian |
| 16 | 4 | `dc_volts` | IEEE-754 binary32 little-endian |
| 20 | 4 | `frequency_hz` | IEEE-754 binary32 little-endian |
| 24 | 2 | `crc` | CRC-16/CCITT-FALSE |

`rms_volts` incluye la componente continua. `ac_rms_volts` calcula el RMS tras
restar la media de la ventana; `dc_volts` es esa media y `frequency_hz` se
estima mediante cruces ascendentes por ella. La trama mide 26 bytes antes de
COBS y el CRC cubre los primeros 24 bytes.

`MSG_CONFIG` y `MSG_ERROR` continúan reservados.

### Estado del firmware (`MSG_STATUS`)

Desde el issue #12 el firmware emite una vez por segundo una trama de 62
bytes antes de COBS, **sólo con la UART libre**: si hay una transmisión en
curso o en espera no la emite, no consume secuencia ni cuenta un descarte, y
la reintenta en la vuelta siguiente del lazo. Así nunca le quita lugar a las
muestras. Los contadores son desde el arranque.

| Offset | Tamaño | Campo | Formato/unidad |
|---:|---:|---|---|
| 0 | 1 | `version` | `1` |
| 1 | 1 | `message_type` | `0x03` |
| 2 | 2 | `sequence` | entero little-endian |
| 4 | 4 | `timestamp_us` | timestamp del último bloque procesado, misma base que `MSG_SAMPLES` |
| 8 | 4 | `uptime_ms` | `HAL_GetTick()` |
| 12 | 4 | `core_clock_hz` | frecuencia del núcleo, para pasar ciclos a tiempo |
| 16 | 4 | `blocks_acquired` | bloques entregados a la cola |
| 20 | 4 | `queue_overruns` | bloques descartados por cola llena |
| 24 | 4 | `adc_restarts` | reinicios del ADC por error |
| 28 | 4 | `time_gaps` | huecos que midió TIM5 entre dos mitades del DMA |
| 32 | 4 | `telemetry_dropped_frames` | tramas descartadas por buffer UART ocupado |
| 36 | 4 | `block_cycles_last` | `process_adc_block`, último bloque intermedio, ciclos |
| 40 | 4 | `block_cycles_min` | ídem, mínimo (`0xFFFFFFFF` sin medición) |
| 44 | 4 | `block_cycles_max` | ídem, máximo |
| 48 | 4 | `window_cycles_last` | `process_adc_block`, último bloque que cerró ventana, ciclos |
| 52 | 4 | `window_cycles_min` | ídem, mínimo (`0xFFFFFFFF` sin medición) |
| 56 | 4 | `window_cycles_max` | ídem, máximo |
| 60 | 2 | `crc` | CRC sobre bytes 0 a 59 |

Los tiempos se miden con `DWT->CYCCNT` alrededor de `process_adc_block()`,
encolado de `MSG_SAMPLES` y `MSG_POWER_MEASUREMENTS` incluido. Los bloques que
cierran ventana van aparte porque hacen las dos RFFT del THD y publican la
medición: son los del peor caso, que tiene que quedar por debajo del período
de bloque de 12,8 ms.

### Medición V/I y potencia (`MSG_POWER_MEASUREMENTS`)

Con dos canales, el firmware emite una medición cada 2000 pares (200 ms). Desde
el 30/09/2026 (hallazgo F06) la trama usa **`version = 2`** y agrega `Q1`, `N` y
`D` después de `flags`; los primeros 60 bytes conservan el formato de la
versión 1, que queda supersedida pero debe seguir aceptándose en el receptor
para reproducir capturas anteriores.

| Offset | Tamaño | Campo | Formato/unidad |
|---:|---:|---|---|
| 0 | 1 | `version` | `2` (`1` en la trama supersedida de 60 bytes) |
| 1 | 1 | `message_type` | `0x06` |
| 2 | 2 | `sequence` | entero little-endian |
| 4 | 4 | `timestamp_us` | inicio de ventana |
| 8 | 4 | `voltage_rms_v` | binary32, RMS total AC+DC, V |
| 12 | 4 | `current_rms_a` | binary32, RMS total AC+DC, A |
| 16 | 4 | `voltage_ac_rms_v` | binary32, RMS AC, V |
| 20 | 4 | `current_ac_rms_a` | binary32, RMS AC, A |
| 24 | 4 | `voltage_dc_v` | binary32, V |
| 28 | 4 | `current_dc_a` | binary32, A |
| 32 | 4 | `frequency_hz` | binary32, Hz |
| 36 | 4 | `active_power_w` | binary32, potencia AC, W |
| 40 | 4 | `apparent_power_va` | binary32, `Vrms_ac × Irms_ac`, VA |
| 44 | 4 | `power_factor` | binary32, potencia AC |
| 48 | 4 | `voltage_thd` | binary32, cociente |
| 52 | 4 | `current_thd` | binary32, cociente |
| 56 | 4 | `flags` | máscara `uint32_t` |
| 60 | 4 | `fundamental_reactive_power_var` | binary32, `Q = Q1 = V1·I1·sin φ1`, var, con signo (sólo v2) |
| 64 | 4 | `nonactive_power_var` | binary32, `N = √max(0, S² − P²)`, var (sólo v2) |
| 68 | 4 | `distortion_power_var` | binary32, `D = √max(0, N² − Q1²)`, var (sólo v2) |
| 72 | 2 | `crc` | CRC sobre bytes 0 a 71 (v1: offset 60, sobre 0 a 59) |

Las definiciones de `Q1`, `N` y `D` son las adoptadas en
[`definiciones_potencias_IEEE1459.md`](../../docs/references/definiciones_potencias_IEEE1459.md)
(IEEE Std 1459-2010). `Q1 > 0` indica carga inductiva a la frecuencia
fundamental y `Q1 < 0`, capacitiva. `V1`, `I1` y `φ1` se estiman por
proyección con ventana de Hann a la frecuencia fundamental estimada.

Una THD de `0.05` representa 5 %. Los flags son:

| Bit | Nombre | Significado |
|---:|---|---|
| 0 | `VOLTAGE_CLIPPED` | tensión alcanzó el umbral ADC |
| 1 | `CURRENT_CLIPPED` | corriente alcanzó el umbral ADC |
| 2 | `ADC_DISCONTINUITY` | primera ventana después de un hueco de la adquisición (cola llena, reinicio del ADC o disparo interrumpido). Desde el issue #12 la ventana ya no mezcla muestras de los dos lados del hueco; la causa la dicen los contadores del `MSG_STATUS` |
| 3 | `CALIBRATION_IDENTITY` | calibración no validada para el rango activo (tensión o sensor de corriente) |
| 4 | `PHASE_UNCALIBRATED` | desfase V/I no caracterizado; signo de `Q1` provisorio |
| 5 | `VOLTAGE_THD_INVALID` | THD V no determinable |
| 6 | `CURRENT_THD_INVALID` | THD I no determinable |
| 7 | `FUNDAMENTAL_INVALID` | `Q1` y `D` no determinables (sólo v2) |
| 8–10 | `VOLTAGE_RANGE_ID` | identificador del rango de tensión, `0..5`; es un dato, no una anomalía |
| 11 | `RANGE_UNSTABLE` | el selector de rango no tiene una posición única y estable |
| 12 | `VOLTAGE_OVER_RANGE` | RMS AC de tensión ≥ 0,95 · V_FS/√2 del rango activo (desde el 20/10/2026) |
| 13 | `CLOCK_HSI_FALLBACK` | el reloj cayó al HSI de respaldo; la frecuencia no es confiable (desde el 20/10/2026) |
| 31 | `INVALID` | medición no válida para uso final |

Los bits 14 a 30 no están definidos. Un receptor que encuentre uno de ellos
encendido no puede saber si las magnitudes siguen valiendo: la pantalla del
instrumento las muestra todas con guiones. Del lado del firmware eso no puede
pasar sin que alguien lo note: todo bit definido en `telemetry.h` se suma a
`MEAS_FLAG_DEFINED_MASK`, y `display_tft.c` exige en compilación que esa
máscara sea igual a la lista de bits que registra el adaptador de la pantalla
(`MEDIDAS_FLAGS_REGISTRADAS`); `tests/test_telemetry_flags.py` verifica que
ningún `MEAS_FLAG_*` haya quedado fuera de la máscara y que el visor y el smoke
test conozcan cada uno con el mismo valor.

El bit 3 conserva su nombre histórico, pero desde el selector físico de rango
**no significa «ganancia 1»**: significa **«calibración no validada para el
rango activo»**. El canal de tensión ya trabaja con la ganancia nominal de cada
rango (`V_FS / 1,65 V`, del divisor de diseño, sin verificar contra el Fluke
435-II) y el de corriente sigue en identidad; ninguno de los dos tiene una
calibración trazable. El bit se apagará cuando la haya para el rango con que se
mide (decisión del 20/10/2026: no se renombra ni se agrega otro bit).

Una THD inválida se transmite como `0.0` y se distingue mediante los bits 5 o
6. Mientras la calibración permanezca en identidad se activan los bits 3, 4 y
31.

Los bits 8 a 10 transportan `voltage_range_id`, el identificador del rango de
tensión: `0` ADC directo, `1` 0,1 V, `2` 1 V, `3` 10 V, `4` 100 V y `5`
220 Vrms (400 V de pico). **Es el rango cuya calibración se aplicó a las
magnitudes de esa medición**, no la posición que lee la llave en ese instante,
y **el bit 11 dice si corresponde a una posición leída**:

- Con el bit 11 apagado, la llave está en una posición única y estable, y el
  identificador es esa posición.
- Con el bit 11 encendido —llave abierta, dos contactos a la vez o en pleno
  antirrebote—, el identificador sigue siendo el del último rango aceptado,
  porque la calibración no cambia hasta que se acepta otra posición. Desde el
  arranque, y hasta que se acepte una posición, es `3` (10 V), el respaldo.
  Las magnitudes de esas ventanas están calculadas con esa calibración y, como
  el bit 11 se acompaña con el 31, no son válidas.

No se reserva un valor para «sin posición» (decisión del 20/10/2026). El
identificador `0` queda para el modo ADC directo, que el selector físico no
produce.

El bit 12 lo evalúa el firmware al cerrar cada ventana con
`range_selector_is_over_range()`: compara el RMS **de alterna** de la tensión
contra `0,95 · V_FS/√2`, con `V_FS` el fondo de escala de pico del rango activo
(0,1, 1, 10, 100 y 400 V), y **sólo con posición válida** (bit 11 apagado).
Con la posición inválida el bit queda en `0`, lo que no afirma que la tensión
esté en rango: no se evaluó. Es un aviso de que el rango elegido se queda
chico, **no una causa de invalidez**: no activa el bit 31 y no invalida
ninguna magnitud. Si la señal llega a recortar en el ADC lo informa el bit 0,
y tampoco equivale a saturación del front-end analógico. El umbral existe sólo
en el firmware: la pantalla y el visor leen el bit, no lo recalculan.

El bit 13 se activa, junto con el 31, cuando `SystemClock_Config()` no logra
arrancar el PLL desde HSE (ni en bypass, con los 8 MHz del ST-LINK, ni como
cristal) y cae al HSI interno. El firmware lo lee del RCC al arrancar, así que
es permanente hasta el próximo reinicio. Con HSI la frecuencia de muestreo
hereda el error del oscilador —según la tabla 41 de la hoja de datos, ±1 % a
25 °C con la pieza sin soldar y ±4 % entre −10 y 85 °C; +0,41 % medido en
placa el 19/10/2026— y con ella `frequency_hz`: a 50 Hz son de 0,5 a 2 Hz. RMS,
potencias y THD no dependen de la escala de tiempo y siguen siendo
utilizables. La pantalla muestra la frecuencia con guiones y el visor
advierte que no es confiable.

El indicador `Q_sign_valid` de §4 de las definiciones adoptadas **equivale a
la negación del bit 4**: no se transmite un bit separado. Mientras el bit 4
esté activo, `|Q1|`, `N` y `D` son utilizables y el signo de `Q1` es
provisorio, porque el desfase entre canales (incluido el retardo de
conversión secuencial del ADC) no está compensado.

El bit 7 se activa, junto con el 31, cuando la fundamental no cumple los
criterios de §5 que también usa THD: frecuencia estimada fuera de 30–100 Hz,
amplitud de `V1` menor que 1 mV o de `I1` menor que 1 mA. En ese caso `Q1` y
`D` se transmiten como `0.0`. `N` se calcula en el dominio del tiempo y se
transmite siempre. `Q1` y `D` heredan el dominio 30–100 Hz (hallazgo F07
pendiente).

## Vector completo de referencia

Este vector de `MSG_POWER_MEASUREMENTS` versión 2 usa:

```text
sequence       = 0x1234
timestamp_us   = 0x01020304
Vrms           = 230.0
Irms           = 5.0
Vrms-AC        = 229.0
Irms-AC        = 4.9
Vdc            = 1.65
Idc            = 1.64
frequency      = 50.0
P              = 1000.0
S              = 1150.0
PF             = 0.8695652
THD-V          = 0.05
THD-I          = 0.12
flags          = 0x80000018
Q1             = 500.0
N              = 567.8908
D              = 269.2582
CRC            = 0x6867
```

Paquete decodificado de 74 bytes. Los dos últimos bytes son el CRC en orden
little-endian (`67 68`):

```text
02 06 34 12 04 03 02 01 00 00 66 43 00 00 a0 40
00 00 65 43 cd cc 9c 40 33 33 d3 3f 85 eb d1 3f
00 00 48 42 00 00 7a 44 00 c0 8f 44 d3 9b 5e 3f
cd cc 4c 3d 8f c2 f5 3d 18 00 00 80 00 00 fa 43
03 f9 0d 44 0e a1 86 43 67 68
```

Bytes exactos sobre UART después de COBS, incluido el delimitador final `00`
(76 bytes):

```text
09 02 06 34 12 04 03 02 01 01 03 66 43 01 03 a0
40 01 0f 65 43 cd cc 9c 40 33 33 d3 3f 85 eb d1
3f 01 03 48 42 01 03 7a 44 11 c0 8f 44 d3 9b 5e
3f cd cc 4c 3d 8f c2 f5 3d 18 01 02 80 01 0d fa
43 03 f9 0d 44 0e a1 86 43 67 68 00
```

El paquete v2 decodificado contiene `<BBHI12fI3f` más el CRC; el v1
contiene `<BBHI12fI` más el CRC. El visor decodifica ambos: en v1,
`Q1`, `N` y `D` quedan como `None` y las tarjetas se muestran sin dato.

### Vector de la versión 1 (supersedida)

Con los mismos valores hasta `flags` y `version = 1`, el paquete de 62 bytes
de la versión 1 tiene CRC `0xA4D3`:

```text
01 06 34 12 04 03 02 01 00 00 66 43 00 00 a0 40
00 00 65 43 cd cc 9c 40 33 33 d3 3f 85 eb d1 3f
00 00 48 42 00 00 7a 44 00 c0 8f 44 d3 9b 5e 3f
cd cc 4c 3d 8f c2 f5 3d 18 00 00 80 d3 a4
```

## Dimensionamiento

UART 8N1 transporta aproximadamente `baud / 10` bytes/s. El caudal útil ADC
es `canales × muestras/s × 2 bytes`, más 18 bytes por bloque antes de COBS. Se
recomienda mantener el uso calculado por debajo del 70 % para absorber jitter.
