# Ensayos en casa de los PR #28, #29 y #32 — 10 de noviembre de 2026

- **Ensayo:** Francisco, en su casa, el 10/11/2026 entre las 13:55 y las
  14:46.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341, sin AFE y sin señal en
  `A0`/`A1`, `D5` a `GND` (`range_id` = 3 y `RANGE_UNSTABLE` en 0 en todas
  las ventanas), registro de calibración vacío. ST-LINK en `COM5`.
- **Firmware:** `fix/prioridad-dma-adc` en `88813a0` para el #28 (es lo que
  `main` tiene en `5802f8c`), `fix/continuidad-temporal` en `1dd60cc` para el
  #29 y `feat/armonicos-pagina-3` en `ee31eb0` para el #32. Todo en Release
  salvo el ensayo 1b del #29, en Debug. Los hashes de los ELF no quedaron
  anotados. La placa quedó con el Release del #32. Ni el #29 ni el #32
  tienen mergeado el #28: en esos ensayos el DMA del ADC corrió con prioridad
  alta, como en B1 y B2.
- **Smoke test:** el de `fix/continuidad-temporal` en los tres casos; el de
  `feat/armonicos-pagina-3` es el mismo.
- **Evidencia:** `software/captures/pruebas-casa/` en la PC de Francisco (la
  carpeta `software/captures/` no se versiona): `pr28-smoke.txt`,
  `pr29-continuidad-release.txt`, `pr29-continuidad-debug.txt`,
  `pr29-tim2.txt` con `pr29-tim2-llegadas.csv`, `pr29-descarte.txt`,
  `pr32-b2.txt` y las fotos `pr32-pagina3.jpg` y `pr32-pagina3-sin-d5.jpg`.
  Los `.txt` los escribió `Tee-Object` en UTF-16 con los acentos rotos
  (§4.6); en el §7 se copian corregidos.

Documentación relacionada:
guías del [#28](https://github.com/ebelmonteutn/power-meter/blob/main/docs/testing/2026-11-05-guia-prioridad-dma-pr28.md),
del [#29](../testing/2026-11-05-guia-continuidad-pr29.md) y del
[#32](https://github.com/ebelmonteutn/power-meter/blob/feat/armonicos-pagina-3/docs/testing/2026-11-05-guia-armonicos-en-casa.md) ·
[estado del #12](2026-11-05-continuidad-temporal-issue-12.md) ·
[estado del #31](https://github.com/ebelmonteutn/power-meter/blob/feat/armonicos-pagina-3/docs/status/2026-11-05-armonicos-pagina-3.md) ·
[B8 del 04/11](https://github.com/ebelmonteutn/power-meter/blob/feat/b4-b8-b10/docs/status/2026-11-04-ensayo-b8-tim2-detenido.md) ·
[PR #28](https://github.com/ebelmonteutn/power-meter/pull/28) ·
[PR #29](https://github.com/ebelmonteutn/power-meter/pull/29) ·
[PR #32](https://github.com/ebelmonteutn/power-meter/pull/32)

---

## 1. Qué se corrió

| # | Guía | Ensayo | Configuración | Duración | Desvío respecto de la guía |
|---|---|---|---|---|---|
| 1 | #28 | registro `DMA2_S0CR` y smoke test con el redibujado de B2 | Release | 60 s | la guía pide 120 s |
| 2 | #29, ensayo 1a | continuidad con B2 | Release | 120 s | — |
| 3 | #29, ensayo 1b | continuidad sin pulsar | Debug | 120 s | — |
| 4 | #29, ensayo 2 | `TIM2` detenido en caliente, dos corridas | Release | 60 s | la salida de la primera corrida se pisó con la segunda; lo que se anotó de ella está en §3 |
| 5 | #29, ensayo 3 | descarte forzado con el parche | Release | 60 s, encadenado al flasheo | — |
| 6 | #32, B11 | página 3 con las entradas abiertas, con y sin `D5` | Release | — | — |
| 7 | #32, B12 | B2 con la página 3 | Release | 60 s | la guía pide 120 s |

Los ensayos del #29 se hicieron en el orden de su guía; después del
ensayo 3 se quitó el parche, `git status` quedó limpio y se recompiló y
regrabó el Release sin él. El #32 se corrió al final, y la placa quedó con
ese firmware.

## 2. Resultados contra lo esperado

### 2.1 PR #28

| Qué | Esperado | Observado | |
|---|---|---|---|
| `DMA2_S0CR` con la placa corriendo | `0003551F`: `PL` en `11` | `0003551F` | ✅ |
| Transporte | 0 inválidas, 0 saltos, 0 faltantes | 0, 0 y 0 | ✅ |
| `ADC_DISCONTINUITY` | 0 | 0 de 300 | ✅ |
| `MSG_STATUS` | 0: este firmware no lo emite | 0 | ✅ |
| Frecuencia de muestreo | 10 kHz en 1 tramo | 9999,74 ± 0,10 Hz, −25,6 ppm, 1 tramo | ✅ |
| `PM` | apagado, también con `B1` | apagado | ✅ |

La corrida fue de 60 s y no de 120 s. B1 y B2, de 120 s, ya habían dado 0
pérdidas con la prioridad anterior; lo que el #28 cambia es el registro, y
el registro leyó lo esperado.

### 2.2 PR #29, ensayo 1: continuidad de 120 s

| Línea de la salida | Release (1a, con B2) | Debug (1b) | Esperado |
|---|---|---|---|
| Tramas inválidas / saltos / faltantes | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| `ADC_DISCONTINUITY` | 0 de 600 | 0 de 600 | 0 |
| `MSG_STATUS` | 120 | 120 | unas 120 |
| Saltos de timestamp | 0 | 0 | 0 |
| Huecos en las llegadas | ninguno | ninguno | ninguno |
| Frecuencia de muestreo | 9999,85 ± 0,03 Hz, −15,1 ppm, 1 tramo | 9999,88 ± 0,07 Hz, −12,2 ppm, 1 tramo | 10 kHz en 1 tramo, como la B1 |
| cola llena / reinicios / huecos | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| tramas descartadas por la UART | 0 | **1** | 0 |
| intermedios, mínimo / máximo | 1,495 / 1,504 ms | 1,828 / 4,121 ms | — |
| cierre de ventana, mínimo / máximo | 5,667 / 5,833 ms | 18,363 / **19,235 ms** | por debajo de 12,8 ms |
| `PM` | apagado, también con `B1` | apagado | apagado |

Las dos corridas cumplen. En Debug el cierre de ventana pasa de los 12,8 ms
del período y hubo una trama descartada por la UART antes de la captura; la
guía ya lo preveía para el cierre, y los dos puntos están analizados en
§4.1 y §4.2. Ninguno es una falla del #29.

### 2.3 PR #29, ensayo 2: `TIM2` detenido (corrida 2, la de los archivos)

| | B8 del 04/11 | Esperado con el #29 | Observado | |
|---|---|---|---|---|
| `TIM2->CR1` | `1` → `0` → `1` | igual | `00000001`, `00000000`, `00000001` | ✅ |
| Detenido | 5,245 s | unos 5 s | 5,203 s entre las dos escrituras: 14:10:13.591 y 14:10:18.794 | — |
| Saltos de secuencia | 0 | 0 | 0 | ✅ |
| `ADC_DISCONTINUITY` | 0 | exactamente 1 | 1 de 274 | ✅ |
| Hueco en las llegadas | el smoke test no lo veía | 1, de unos 5,2 s | 1: 5,13 s entre las secuencias 1729 y 1735, a los 20,64 s | ✅ |
| Salto de timestamp | no había | 1, de unos +5,2 s | +5,203530 s entre 1729 y 1735: 0,5 ms más que lo que midió el reloj de la PC | ✅ |
| Frecuencia de muestreo | 8836 Hz | 10 kHz en 2 tramos | 9999,65 ± 0,34 Hz, −35,5 ppm, 2 tramos | ✅ |
| Estado del firmware | no existía | `huecos: 1`, `cola llena: 0`, `reinicios: 0` | `huecos: 2` (las dos corridas, sin reiniciar la placa), `0` y `0` | ✅ |
| Pantalla | `ADQ:----` a ~1 s; números al reanudar; `PM` apagado | lo mismo, con `PM` encendido unos 2 s al reanudar | `PM` encendido unos 2 s al reanudar; sin otras diferencias informadas | ✅ |

Las cinco tramas entre las secuencias 1729 y 1735 son los cinco
`MSG_STATUS` que el firmware siguió emitiendo durante el corte (en
`pr29-tim2-llegadas.csv` figuran como `M`). Los 5,13 s del hueco son los
5,2035 s del salto menos lo que las lecturas del puerto predicen para los
bloques de los dos lados.

### 2.4 PR #29, ensayo 3: descarte forzado

| Línea de la salida | Esperado | Observado | |
|---|---|---|---|
| cola llena | 1 o 2 (3 si había un bloque esperando) | 2 | ✅ |
| reinicios / huecos de adquisición | 0 / 0 | 0 / 0 | ✅ |
| `ADC_DISCONTINUITY` | exactamente 1 | 1 de 300 | ✅ |
| Salto de timestamp | 1, de +0,0128 s por bloque descartado | +0,025600 s entre 2397 y 2401: los dos bloques | ✅ |
| Saltos de secuencia | 0, o limpios | 1 salto limpio, de 2 tramas | ✅ |
| tramas descartadas por la UART | las de los saltos limpios | 2 | ✅ |
| Hueco en las llegadas | no aparece | no aparece | ✅ |
| `PM` | encendido unos 2 s a los ~30 s, `ADQ` en `RUN` | encendido cerca de los 30 s | ✅ |

Los dos descartes de la UART y el salto de 2 tramas son consecuencia de
vaciar la cola de golpe, como anticipaba la guía: §4.5 reconstruye cuáles
fueron.

### 2.5 PR #32, B11: la página 3 con las entradas abiertas

| Campo | Esperado | Observado con `D5` a `GND` | |
|---|---|---|---|
| THDu y THDi | guiones | guiones | ✅ |
| FP1 y su `ind`/`cap` | guiones | guiones, con `---` | ✅ |
| FC `V` | con número | 3,09 | ✅ |
| FC `I` | con número, o alternando con guiones | 2,54 | ✅ |
| Encabezado de la zona | `I`, `H-- -----%` y `esc ----` | igual | ✅ |
| Barras | un guion gris corto en cada uno de los catorce lugares | igual | ✅ |
| Debajo del eje | `3 5 7 9 11 13 15` | igual | ✅ |
| Pie | `Rango: 10V` | `Pag 3/3 Rango: 10V` | ✅ |
| Sin `D5` | todo en guiones, el factor de cresta incluido, y `Rango: ----` | igual | ✅ |

Sin textos encimados. La línea fina en L arriba a la derecha de
`pr32-pagina3.jpg` es el borde de la pestaña del film protector del panel,
no un resto de dibujo.

### 2.6 PR #32, B12: B2 con la página 3 y el tiempo de `process_adc_block`

| Línea de la salida | #29, Release (1a) | #32 | Esperado |
|---|---|---|---|
| Tramas inválidas / saltos / faltantes | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| `ADC_DISCONTINUITY` | 0 de 600 | 0 de 300 | 0 |
| `MSG_STATUS` | 120 | 60 | una por segundo |
| Saltos de timestamp, huecos en las llegadas | 0, ninguno | 0, ninguno | 0, ninguno |
| Frecuencia de muestreo | 9999,85 ± 0,03 Hz | 9999,91 ± 0,10 Hz, −9,0 ppm, dentro de la incertidumbre | 10 kHz |
| cola llena / reinicios / huecos / descartadas | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 |
| intermedios, último / mínimo / máximo | 1,496 / 1,495 / 1,504 ms | 1,563 / 1,563 / 1,572 ms | unos 0,05 ms más |
| cierre de ventana, último / mínimo / máximo | 5,767 / 5,667 / 5,833 ms | 5,756 / 5,699 / 5,957 ms | unos 0,05 ms más, por debajo de 12,8 ms |
| `PM` | apagado | apagado | apagado |

Los intermedios suben 0,067 ms en los tres valores, y el cierre, de −0,01
a +0,12 ms según el valor: es lo que la guía estimaba para el seguimiento
de los extremos, con la dispersión de un bloque.

## 3. Lo que no está en los archivos

- **#28:** `DMA2_S0CR` leyó `0003551F` con la placa corriendo.
- **Ensayo 2 del #29, `TIM2->CR1`:** `00000001` antes, `00000000` detenido
  y `00000001` al final, en las dos corridas.
- **Ensayo 2, corrida 1** (la salida se pisó): detenido a las 14:08:21.298
  y arrancado a las 14:08:26.519 (5,221 s). Salto de timestamp de
  +5,225329 s, 1 ventana con `ADC_DISCONTINUITY` y `huecos de adquisición:
  1`. Pero **2 huecos en las llegadas**: 0,10 s entre las secuencias 1284 y
  1285, y 5,12 s entre 1285 y 1291; la frecuencia salió en 3 tramos. Y
  **`V/CH0` min = 641 e `I/CH1` min = 643**, contra 1106 a 1113 y 773 a 796
  en las demás corridas del día (§4.4).
- **Ensayo 2, corrida 2:** detenido a las 14:10:13.591 y arrancado a las
  14:10:18.794 (5,203 s).
- **Ensayo 3:** se quitó el parche, `git status` quedó limpio y se
  recompiló.
- **Pantalla:** `PM` no se encendió en las corridas con B2 (#28, #29 Release
  y Debug, #32). Se encendió unos 2 s al reanudar en el ensayo 2 y cerca de
  los 30 s en el ensayo 3.

## 4. Análisis

### 4.1 Margen de la cola de bloques en Debug

Datos: en Debug el cierre de ventana tarda de 18,4 a 19,2 ms (máximo
19,235), los intermedios 4,08 ms (máximo 4,121), el período de bloque es
12,8 ms, la cola tiene 3 lugares (`ADC_ACQUISITION_BLOCK_QUEUE_DEPTH`) y una
ventana cierra cada 15,625 bloques. No hubo `cola llena`.

- **Carga media.** Por ventana: (14,625 × 4,121 + 19,235) / 15,625 =
  5,09 ms por bloque, el 40 % del período. El lazo da abasto de sobra; el
  problema es sólo el pico.
- **Ocupación.** El bloque que se procesa ocupa su lugar de la cola hasta
  que `adc_acquisition_release_block()` lo devuelve. Mientras el cierre
  corre sus 19,2 ms entra un bloque, a los 12,8 ms: 2 lugares de 3. Al
  terminar, el lazo interno de `main.c` toma ese bloque sin pasar por la
  pantalla y lo despacha en 4,1 ms, antes de que llegue el siguiente a los
  25,6 ms. La cola vuelve a vacía en un bloque.
- **Límite.** Se pierde un bloque sólo si uno tarda más de 38,4 ms desde que
  se toma: a los 12,8 y a los 25,6 ms entran dos, y el de los 38,4 ms no
  encuentra lugar. El cierre medido podría duplicarse. Lo único que lo
  acerca al límite es lo que corre justo antes y demora su arranque: como el
  lazo interno drena la cola de corrido, es a lo sumo una etapa del
  redibujado (3000 píxeles, 1,15 ms de SPI) o un tick (hasta 14 000
  píxeles, 5,3 ms de SPI, más el rasterizado de los glifos en `-O0`).
- **Con el retardo activo, en Debug.** `fractional_delay_process()` hace un
  producto de 63 términos por muestra y por canal con `arm_dot_prod_f32`,
  que en Debug compila de fuente en `-O0`
  (`Drivers/CMSIS/DSP/Source`): 16 128 multiplicaciones por bloque. Estimo
  de 2 a 3 ms más por bloque: cierre de unos 22 ms e intermedios de unos
  7 ms, una media de unos 8 ms por período. Sigue lejos de los 38,4 ms.
- **Con el #32, en Debug.** Su guía estima 0,2 ms más por bloque por el
  seguimiento de los extremos: cierre de unos 19,5 ms. No hace falta
  correrlo.
- **Salvedad.** El Debug se midió con ruido. Sin fundamental válida, el
  cierre saltea las dos RFFT de 2048 puntos, el THD y los fasores de la
  fundamental (§4.3). Con una senoidal de 50 Hz esas rutinas corren, y en
  Debug lo hacen en `-O0`: las RFFT compilan de fuente en
  `Core/Src/cmsis_rfft` y los fasores son 2000 iteraciones de
  `hann_projection_sums()` en `signal_tools.c`. El cierre en Debug con señal
  podría acercarse al límite de 38,4 ms; **no está medido**. Release, que es
  la configuración de los ensayos y de la entrega, no tiene ese problema:
  §4.3 estima el cierre con señal entre 7 y 9 ms.

### 4.2 La trama descartada por la UART en Debug

- **Dónde cayó.** Antes de la captura: en los 120 s capturados no hubo
  ningún salto de secuencia, y el contador del `MSG_STATUS` es acumulado
  desde el arranque. La captura arrancó unos 6 s después del arranque
  (`MSG_STATUS` a los 126,0 s, corrida de 120,09 s).
- **No fue el `MSG_STATUS`:** `telemetry_queue_status()` sólo emite con los
  dos buffers libres y no consume secuencia si no puede.
- **El mecanismo.** `telemetry.c` tiene dos buffers de transmisión. Un
  `MSG_SAMPLES` son 534 bytes, 5,8 ms a 921 600 baudios. Las tramas sólo
  arrancan desde `telemetry_poll()`, que durante la puesta al día después de
  un cierre corre sólo dentro de `telemetry_queue_samples()`. Después de un
  cierre quedan la trama del bloque que cerró transmitiendo y la del
  siguiente esperando. El tercer bloque llega 25,6 ms después del que cerró
  y pide buffer a los 25,6 + 1,8 = 27,4 ms; el buffer se libera a los
  19,2 + 5,8 = 25,0 ms. **Quedan 2,4 ms de margen.** Si una iteración de más
  de 2,3 ms demora el arranque del cierre, el tercer bloque ya está
  esperando cuando termina el segundo, pide buffer 0,1 ms después de que se
  libera, y cualquier latencia lo descarta. En Release el cierre dura 5,7 ms
  y las tramas salen antes de que llegue el bloque siguiente: no hay
  contención.
- **Qué pudo ser.** Una iteración larga de la pantalla justo antes de un
  cierre. En Debug el tick repinta cada celda cuyo carácter cambió
  (`ui_field_render()`), unos 70 µs por celda en `-O0`, y con ruido cambian
  casi todos los dígitos; el primer tick con valores, el que reemplaza los
  guiones, repinta todos los campos. Es compatible con el dibujo inicial,
  pero **no está demostrado**: el instante no se puede recuperar de la
  evidencia, y las 600 ventanas de la captura pasaron sin descartes. Para
  ubicarlo alcanza con correr Debug con el smoke test encadenado al
  flasheo, como en el ensayo 3, así la captura empieza en el arranque y el
  salto sale con su secuencia y su instante.
- **No es del #29.** El doble buffer, el costo del armado en `-O0` y el tick
  de la pantalla son anteriores a la rama. Lo que la rama agregó en el lazo,
  `DWT->CYCCNT` y `measurement_window`, es despreciable al lado.
- **De paso, el costo del armado de un `MSG_SAMPLES` en Debug:** 4,08 −
  1,83 = 2,25 ms. El mínimo de 1,828 ms de los intermedios es justamente el
  bloque cuya trama se descartó: sin CRC ni COBS.

### 4.3 Los 5,7 ms del cierre contra los 3,11 ms de la P3

- **Con ruido el cierre hace menos trabajo, no más.** Sin fundamental válida
  (`validated_fundamental_hz()` devuelve 0 Hz), `calculate_harmonics_rfft()`
  vuelve antes de la RFFT, `thd_calculate()` no corre y
  `calculate_fundamental_power()` tampoco. Lo que queda no depende de la
  señal: el cierre de las dos ventanas RMS (RMS, continua, frecuencia por
  cruces con histéresis, prefijo coherente), P, S y N sobre 2000 muestras,
  la trama de medición y la de muestras. El barrido de cruces es la única
  parte sensible a la señal, y está acotado por las 2000 muestras.
- **La diferencia está en la P3.** Fueron lecturas sueltas de `DWT->CYCCNT`
  por SWD, sin anotar si eran de Debug o de Release, con un mínimo y un
  máximo y sin medición bloque por bloque; que el máximo fuera el cierre de
  ventana era una inferencia del código. El `MSG_STATUS` guarda ahora el
  mínimo y el máximo de toda la corrida, con los cierres aparte, y por eso
  los ve siempre.
- **Lo que sale de los datos del día, en Release:** armar y encolar un
  `MSG_SAMPLES` cuesta 0,72 ms (0,804 − 0,089 ms de los dos bloques
  marcados del §4.5; el cierre con la trama descartada da lo mismo, 5,7 −
  4,96); el resto de un bloque intermedio, 0,78 ms; y el cierre de ventana
  suma 4,2 ms sobre un intermedio.
- **Predicción para el laboratorio.** Con una senoidal de 50 Hz el cierre en
  Release tiene que dar **más** que 5,7 ms: las dos RFFT de 2048, los fasores
  sobre el prefijo coherente, los armónicos y el THD. Estimo de 1,5 a 3 ms
  más, un cierre de 7 a 9 ms, por debajo de los 12,8 ms. Conviene
  confirmarlo con el smoke test corriendo mientras hay senoidal, con un
  firmware que emita `MSG_STATUS`.

### 4.4 El hueco de 0,10 s y los mínimos de 641 y 643 (corrida 1)

- **El hueco de 0,10 s es demora de transporte.** No tuvo salto de timestamp
  ni sumó un hueco de adquisición, y el momento coincide con la primera
  conexión del CLI por SWD en HotPlug: mientras el ST-LINK atiende el puerto
  de depuración, el puente serie espera. El umbral del smoke test es
  justamente 0,1 s, así que un retraso de ese orden lo cruza por poco. El
  hueco de 5,12 s y el salto de +5,2253 s son el corte de `TIM2`.
- **Sí conviene separarlos en el smoke test.** Con `MSG_STATUS` presente, el
  timestamp de TIM5 es la autoridad sobre los huecos de la adquisición: un
  hueco en las llegadas sin un salto de timestamp que lo cubra es demora de
  transporte, y hay que informarlo así, en un `DIAGNÓSTICO` propio y sin
  sumarlo a «la adquisición se interrumpió». Sin `MSG_STATUS` (firmware
  anterior al #29) queda el texto actual. Es un cambio chico del script,
  anotado en el estado del #12 como pendiente.
- **Los mínimos de 641 y 643 no se pueden verificar.** La salida de la
  corrida 1 se pisó y el CSV sólo guarda llegadas, no muestras. El
  mecanismo es plausible: con el disparo detenido 5 s la entrada al aire no
  se muestrea, su tensión deriva, y las primeras conversiones después del
  rearranque leen esa deriva hasta que el muestreo la vuelve al equilibrio
  en unas pocas muestras. `PA0` y `PA1` son pines vecinos y los dos al aire,
  y eso explica que leyeran casi lo mismo (641 y 643 son 0,52 V). Que la
  corrida 2 no lo mostrara (mínimos 1108 y 788) va con una deriva que
  depende de la carga estática del momento. La B8 del 04/11 también había
  dado un mínimo algo más bajo de lo habitual (1049).
- **Dónde caen, por el código.** El bloque marcado es la mitad del DMA en
  que `TIM2` se detuvo: se completa después del rearranque, con muestras de
  antes y de después del corte, y `measurement_window` no lo mete en
  ninguna ventana. Las muestras del rearranque caen primero ahí, hasta 127
  de ellas según dónde cayó el corte. Si la recuperación durara más que lo
  que queda de ese bloque, lo que siga cae en la primera ventana después
  del hueco, que sale con `ADC_DISCONTINUITY` e `INVALID`. Para llegar a una
  ventana sin bandera tendría que durar más de 200 ms, que no es lo que se
  espera de una entrada al aire. El mínimo del smoke test cuenta todas las
  `MSG_SAMPLES`, el bloque marcado incluido.
- **Para la próxima:** que el smoke test imprima la secuencia de la trama en
  que cayó el mínimo y el máximo de cada canal; con eso se sabe en qué
  bloque cayeron sin capturar muestras. Anotado como pendiente.

### 4.5 Los mínimos de `process_adc_block`

| Valor | Corrida | Qué bloque es | Cómo cierra |
|---|---|---|---|
| 0,804 ms, intermedios | `TIM2` detenido | el bloque marcado: `measurement_window` reinicia el procesador y no lo procesa, y su `MSG_SAMPLES` sale, porque la UART estuvo libre 5 s | reinicio más una trama: 0,09 + 0,72 |
| 0,089 ms, intermedios | descarte forzado | el bloque marcado, con su trama descartada: los dos buffers estaban ocupados por la puesta al día de los tres bloques de la cola | sólo el reinicio |
| 4,957 ms, cierre de ventana | descarte forzado | **no reinicia la ventana**: es el cierre que cayó dentro de la puesta al día, con su `MSG_SAMPLES` descartado | 5,7 − 0,72 |

Con eso cierran los 2 descartes de la UART, el único salto limpio de 2
tramas consecutivas y el salto de +25,6 ms entre las secuencias 2397 y
2401: el `MSG_POWER_MEASUREMENTS` del cierre salió (2398), su `MSG_SAMPLES`
(2399) y el del bloque marcado (2400) se descartaron, y el bloque siguiente
(2401) llegó 64 ms después del 2397: cinco bloques, dos de ellos los
descartados por cola llena.

### 4.6 Los acentos rotos de las salidas

`Duraci├│n` es `ó` en UTF-8 (`C3 B3`) decodificado como CP850. Python
escribió UTF-8 en la tubería y PowerShell la decodificó con la página de
códigos de la consola; `Tee-Object` guardó eso en UTF-16. Lo arregla
`[Console]::OutputEncoding = [Text.Encoding]::UTF8` antes de la tubería;
quedó en la preparación de las guías del #29, del #32 (casa y laboratorio)
y de B4/B10 y B8 del #19. Los archivos de hoy se recuperan recodificando el
texto a CP850 y leyéndolo como UTF-8; así se hicieron las copias del §7.

## 5. Veredicto

- **PR #28: aprobado en placa.** El registro tiene la prioridad nueva y la
  corrida con B2 no perdió nada.
- **PR #29: los tres ensayos aprobados.** Cada corte deja el rastro que el
  #12 pedía: timestamp que salta lo medido, exactamente una ventana con
  `ADC_DISCONTINUITY`, contadores que dicen la causa y el smoke test que
  parte la recta en el hueco. Lo de Debug no es del #29. **Pasa a listo para
  revisión.**
- **PR #32: B11 y B12 aprobados.** B13 queda para el laboratorio, con B4 y
  B10. Pasa a listo cuando el #29 esté en `main` y se le cambie la base.

## 6. Pendientes que salen de estos ensayos

1. **Smoke test:** informar como demora de transporte los huecos en las
   llegadas que ningún salto de timestamp cubre, cuando hay `MSG_STATUS`
   (§4.4); imprimir la secuencia de la trama del mínimo y del máximo de cada
   canal (§4.4). *Hechos el 12/11*, en la rama `fix/smoke-diagnosticos`.
2. **Laboratorio:** con una senoidal de 50 Hz y un firmware que emita
   `MSG_STATUS`, anotar las dos líneas `process_adc_block`: es el cierre de
   ventana con las RFFT, que en casa no se puede medir (§4.3).
3. **Debug con señal:** si alguna vez se usa Debug para medir con señal,
   medir antes el cierre de ventana (§4.1). No hace falta para los ensayos.
4. **Ubicar el descarte de Debug,** si interesa: Debug con el smoke test
   encadenado al flasheo (§4.2).
5. **B13** del #32 en el laboratorio.
6. El #29 y el #32 no tienen el #28 adentro: mergear `main` en las ramas
   (con merge, sin rebase) cuando convenga; no cambia nada de lo ensayado
   salvo la prioridad del DMA, que el #28 ya probó.

## 7. Salidas completas de los smoke tests

Copiadas de los `.txt` del día, con los acentos recuperados (§4.6).

### 7.1 PR #28, smoke test de 60 s con B2 (Release)

```text
Duración: 60.00 s
MSG_SAMPLES válidas: 4686 (esperadas ~4688)
MSG_POWER_MEASUREMENTS válidas: 300 (esperadas ~300)
Tramas inválidas: 0; saltos de secuencia: 0; tramas faltantes: 0
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 0 saltos, 0 tramas
Ventanas con ADC_DISCONTINUITY: 0 de 300
MSG_STATUS válidas: 0
Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: 0 (0.000000 s en total)
Frecuencia de muestreo efectiva: 9999.74 ± 0.10 Hz (k=2)
  recta de llegadas sobre 615 lecturas en 59.8913 s: 4679 bloques x 128 muestras en 1 tramo(s) sin huecos, entre las tramas de secuencia 1 y 4985 (0 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -0.26 Hz (-25.6 ppm), mayor que la incertidumbre pero dentro de la tolerancia de los relojes de referencia (±100 ppm): no se nota en la frecuencia mostrada
  umbral de error de escala: ±1.10 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
Banderas por ventana:
  ADC_DISCONTINUITY: 0
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 300
  PHASE_UNCALIBRATED: 300
  VOLTAGE_THD_INVALID: 300
  CURRENT_THD_INVALID: 300
  FUNDAMENTAL_INVALID: 300
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 300
V/CH0: min=1106 max=1447 media=1258.62
I/CH1: min=773 max=1217 media=975.42
Última medición:
  Vrms=3.85002, Irms=0.865798, Vrms-AC=0.261062, Irms-AC=0.0595513, Vdc=-3.83975, Idc=-0.863747, Hz=553.09, P=0.0110205, S=0.0155228, PF=0.709955, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.0109319 var, D=0 var
```

### 7.2 PR #29, ensayo 1a: 120 s en Release con B2

```text
Duración: 120.02 s
MSG_SAMPLES válidas: 9375 (esperadas ~9377)
MSG_POWER_MEASUREMENTS válidas: 600 (esperadas ~600)
Tramas inválidas: 0; saltos de secuencia: 0; tramas faltantes: 0
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 0 saltos, 0 tramas
Ventanas con ADC_DISCONTINUITY: 0 de 600
MSG_STATUS válidas: 120
Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: 0 (0.000000 s en total)
Frecuencia de muestreo efectiva: 9999.85 ± 0.03 Hz (k=2)
  recta de llegadas sobre 1232 lecturas en 119.9140 s: 9368 bloques x 128 muestras en 1 tramo(s) sin huecos, entre las tramas de secuencia 0 y 10094 (0 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -0.15 Hz (-15.1 ppm), mayor que la incertidumbre pero dentro de la tolerancia de los relojes de referencia (±100 ppm): no se nota en la frecuencia mostrada
  umbral de error de escala: ±1.03 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
Estado del firmware (último MSG_STATUS, a los 126.6 s del arranque, núcleo a 84.0 MHz):
  bloques adquiridos: 9781; cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 0
  process_adc_block, bloques intermedios: último 1.496 ms, mínimo 1.495 ms, máximo 1.504 ms
  process_adc_block, bloques que cierran ventana: último 5.767 ms, mínimo 5.667 ms, máximo 5.833 ms (período de bloque: 12.8 ms)
Banderas por ventana:
  ADC_DISCONTINUITY: 0
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 600
  PHASE_UNCALIBRATED: 600
  VOLTAGE_THD_INVALID: 600
  CURRENT_THD_INVALID: 600
  FUNDAMENTAL_INVALID: 600
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 600
V/CH0: min=1111 max=1457 media=1274.70
I/CH1: min=794 max=1238 media=993.50
Última medición:
  Vrms=3.76809, Irms=0.851344, Vrms-AC=0.129968, Irms-AC=0.0580302, Vdc=-3.76567, Idc=-0.849092, Hz=1878.89, P=0.00504812, S=0.00751985, PF=0.671306, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.00557357 var, D=0 var
```

### 7.3 PR #29, ensayo 1b: 120 s en Debug

```text
Duración: 120.09 s
MSG_SAMPLES válidas: 9381 (esperadas ~9382)
MSG_POWER_MEASUREMENTS válidas: 600 (esperadas ~600)
Tramas inválidas: 0; saltos de secuencia: 0; tramas faltantes: 0
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 0 saltos, 0 tramas
Ventanas con ADC_DISCONTINUITY: 0 de 600
MSG_STATUS válidas: 120
Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: 0 (0.000000 s en total)
Frecuencia de muestreo efectiva: 9999.88 ± 0.07 Hz (k=2)
  recta de llegadas sobre 1235 lecturas en 119.9858 s: 9374 bloques x 128 muestras en 1 tramo(s) sin huecos, entre las tramas de secuencia 0 y 10100 (0 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -0.12 Hz (-12.2 ppm), mayor que la incertidumbre pero dentro de la tolerancia de los relojes de referencia (±100 ppm): no se nota en la frecuencia mostrada
  umbral de error de escala: ±1.07 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
Estado del firmware (último MSG_STATUS, a los 126.0 s del arranque, núcleo a 84.0 MHz):
  bloques adquiridos: 9730; cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 1
  process_adc_block, bloques intermedios: último 4.076 ms, mínimo 1.828 ms, máximo 4.121 ms
  process_adc_block, bloques que cierran ventana: último 18.597 ms, mínimo 18.363 ms, máximo 19.235 ms (período de bloque: 12.8 ms)
Banderas por ventana:
  ADC_DISCONTINUITY: 0
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 600
  PHASE_UNCALIBRATED: 600
  VOLTAGE_THD_INVALID: 600
  CURRENT_THD_INVALID: 600
  FUNDAMENTAL_INVALID: 600
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 600
V/CH0: min=1111 max=1459 media=1274.36
I/CH1: min=796 max=1235 media=994.27
Última medición:
  Vrms=3.77014, Irms=0.851057, Vrms-AC=0.162889, Irms-AC=0.058469, Vdc=-3.76685, Idc=-0.849017, Hz=1662.08, P=0.0065928, S=0.00950629, PF=0.69352, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.00684869 var, D=0 var
```

### 7.4 PR #29, ensayo 2: `TIM2` detenido, corrida 2

```text
DIAGNÓSTICO: se perdieron muestras en la adquisición (cola de bloques llena, reinicio del ADC o disparo interrumpido; ver el estado del firmware).
DIAGNÓSTICO: la adquisición se interrumpió sin saltar la secuencia: 1 hueco(s) en las llegadas, 1 salto(s) de timestamp.
Duración: 60.02 s
MSG_SAMPLES válidas: 4281 (esperadas ~4689)
MSG_POWER_MEASUREMENTS válidas: 274 (esperadas ~300)
Tramas inválidas: 0; saltos de secuencia: 0; tramas faltantes: 0
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 0 saltos, 0 tramas
Ventanas con ADC_DISCONTINUITY: 1 de 274
MSG_STATUS válidas: 60
Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: 1 (5.203530 s en total)
  +5.203530 s entre las secuencias 1729 y 1735
Frecuencia de muestreo efectiva: 9999.65 ± 0.34 Hz (k=2)
  recta de llegadas sobre 564 lecturas en 59.9238 s: 4268 bloques x 128 muestras en 2 tramo(s) sin huecos, entre las tramas de secuencia 0 y 4614 (0 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -0.35 Hz (-35.5 ppm), mayor que la incertidumbre pero dentro de la tolerancia de los relojes de referencia (±100 ppm): no se nota en la frecuencia mostrada
  umbral de error de escala: ±1.34 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
  1 hueco(s) en las llegadas sin salto de secuencia, fuera del ajuste:
    5.13 s entre las secuencias 1729 y 1735, a los 20.64 s de la corrida
Estado del firmware (último MSG_STATUS, a los 222.7 s del arranque, núcleo a 84.0 MHz):
  bloques adquiridos: 16477; cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 2; tramas descartadas por la UART: 0
  process_adc_block, bloques intermedios: último 1.496 ms, mínimo 0.804 ms, máximo 1.504 ms
  process_adc_block, bloques que cierran ventana: último 5.747 ms, mínimo 5.654 ms, máximo 5.863 ms (período de bloque: 12.8 ms)
Llegadas guardadas en C:\Users\usuario\Documents\power-meter\software\captures\pruebas-casa\pr29-tim2-llegadas.csv
Banderas por ventana:
  ADC_DISCONTINUITY: 1
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 274
  PHASE_UNCALIBRATED: 274
  VOLTAGE_THD_INVALID: 274
  CURRENT_THD_INVALID: 274
  FUNDAMENTAL_INVALID: 274
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 274
V/CH0: min=1108 max=1450 media=1272.28
I/CH1: min=788 max=1230 media=985.74
Última medición:
  Vrms=3.77548, Irms=0.854805, Vrms-AC=0.136369, Irms-AC=0.0553707, Vdc=-3.77342, Idc=-0.853271, Hz=1784.64, P=0.00484338, S=0.00756, PF=0.640658, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.00580477 var, D=0 var
```

### 7.5 PR #29, ensayo 3: descarte forzado

```text
DIAGNÓSTICO: se perdieron muestras en la adquisición (cola de bloques llena, reinicio del ADC o disparo interrumpido; ver el estado del firmware).
DIAGNÓSTICO: la adquisición se interrumpió sin saltar la secuencia: 0 hueco(s) en las llegadas, 1 salto(s) de timestamp.
DIAGNÓSTICO: el firmware descartó tramas enteras: 1 saltos limpios, 2 tramas.
Duración: 60.02 s
MSG_SAMPLES válidas: 4683 (esperadas ~4689)
MSG_POWER_MEASUREMENTS válidas: 300 (esperadas ~300)
Tramas inválidas: 0; saltos de secuencia: 1; tramas faltantes: 2
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 1 saltos, 2 tramas
Ventanas con ADC_DISCONTINUITY: 1 de 300
MSG_STATUS válidas: 59
Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: 1 (0.025600 s en total)
  +0.025600 s entre las secuencias 2397 y 2401
Frecuencia de muestreo efectiva: 9999.39 ± 0.48 Hz (k=2)
  recta de llegadas sobre 617 lecturas en 59.9064 s: 4671 bloques x 128 muestras en 2 tramo(s) sin huecos, entre las tramas de secuencia 0 y 5043 (2 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -0.61 Hz (-61.3 ppm), mayor que la incertidumbre pero dentro de la tolerancia de los relojes de referencia (±100 ppm): no se nota en la frecuencia mostrada
  umbral de error de escala: ±1.48 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
Estado del firmware (último MSG_STATUS, a los 60.5 s del arranque, núcleo a 84.0 MHz):
  bloques adquiridos: 4616; cola llena: 2; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 2
  process_adc_block, bloques intermedios: último 1.497 ms, mínimo 0.089 ms, máximo 1.503 ms
  process_adc_block, bloques que cierran ventana: último 5.697 ms, mínimo 4.957 ms, máximo 5.801 ms (período de bloque: 12.8 ms)
Banderas por ventana:
  ADC_DISCONTINUITY: 1
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 300
  PHASE_UNCALIBRATED: 300
  VOLTAGE_THD_INVALID: 300
  CURRENT_THD_INVALID: 300
  FUNDAMENTAL_INVALID: 300
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 300
V/CH0: min=1108 max=1443 media=1259.85
I/CH1: min=789 max=1190 media=975.23
Última medición:
  Vrms=3.87536, Irms=0.871579, Vrms-AC=0.238072, Irms-AC=0.0550515, Vdc=-3.86769, Idc=-0.869722, Hz=361.483, P=0.00943571, S=0.0130547, PF=0.722782, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.00902181 var, D=0 var
```

### 7.6 PR #32, B12: 60 s con la página 3 y B2

```text
Duración: 60.01 s
MSG_SAMPLES válidas: 4686 (esperadas ~4688)
MSG_POWER_MEASUREMENTS válidas: 300 (esperadas ~300)
Tramas inválidas: 0; saltos de secuencia: 0; tramas faltantes: 0
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 0 saltos, 0 tramas
Ventanas con ADC_DISCONTINUITY: 0 de 300
MSG_STATUS válidas: 60
Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: 0 (0.000000 s en total)
Frecuencia de muestreo efectiva: 9999.91 ± 0.10 Hz (k=2)
  recta de llegadas sobre 616 lecturas en 59.9031 s: 4679 bloques x 128 muestras en 1 tramo(s) sin huecos, entre las tramas de secuencia 0 y 5045 (0 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -0.09 Hz (-9.0 ppm), dentro de la incertidumbre: no hay error de escala medido
  umbral de error de escala: ±1.10 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
Estado del firmware (último MSG_STATUS, a los 141.6 s del arranque, núcleo a 84.0 MHz):
  bloques adquiridos: 10954; cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 0
  process_adc_block, bloques intermedios: último 1.563 ms, mínimo 1.563 ms, máximo 1.572 ms
  process_adc_block, bloques que cierran ventana: último 5.756 ms, mínimo 5.699 ms, máximo 5.957 ms (período de bloque: 12.8 ms)
Banderas por ventana:
  ADC_DISCONTINUITY: 0
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 300
  PHASE_UNCALIBRATED: 300
  VOLTAGE_THD_INVALID: 300
  CURRENT_THD_INVALID: 300
  FUNDAMENTAL_INVALID: 300
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 300
V/CH0: min=1113 max=1423 media=1267.80
I/CH1: min=791 max=1181 media=974.75
Última medición:
  Vrms=3.84866, Irms=0.867217, Vrms-AC=0.202026, Irms-AC=0.0533284, Vdc=-3.84345, Idc=-0.865909, Hz=747.357, P=0.00742233, S=0.0107719, PF=0.689043, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.00780665 var, D=0 var
```
