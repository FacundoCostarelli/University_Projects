# Continuidad temporal y detección de pérdidas (issue #12) — 5 de noviembre de 2026

- **Rama:** `fix/continuidad-temporal`, desde `main` (`dcdc877`), PR contra
  `main`, listo para revisión desde el 10/11/2026 con los tres ensayos en
  placa aprobados (§4).
- **Decisiones de Enzo (30/10, en el #12):** TIM5 para los timestamps y
  `MSG_STATUS` aprobados, revisando antes el PR abierto. El PR abierto el 30/10
  era el #6, ya mergeado; ninguno de los abiertos el 05/11 (#19, #27, #28) toca
  `main.c`, el visor ni el smoke test.
- **Línea de base:** la B8 del 04/11 con `TIM2` detenido 5,245 s
  ([registro](2026-11-04-ensayo-b8-tim2-detenido.md#5-línea-de-base-para-el-issue-12)).

Documentación relacionada: [`PROTOCOL.md`](../../firmware/stm32-f446re-power-meter/PROTOCOL.md) ·
[issue #12](https://github.com/ebelmonteutn/power-meter/issues/12)

---

## 1. Qué cambia

| Hallazgo | Antes | Ahora |
|---|---|---|
| H04: dónde cae el reinicio | `process_adc_block()` reiniciaba al ver cambiar el contador global de overruns, en el bloque siguiente; con bloques en cola, antes del hueco | El bloque lleva `gap_before` y `measurement_window` reinicia el procesador justo en él |
| Ventanas mezcladas | La ventana en curso juntaba los dos lados de un hueco, con `ADC_DISCONTINUITY` | Ninguna ventana tiene muestras de los dos lados; el bloque marcado no entra en ninguna, y la primera ventana después lleva `ADC_DISCONTINUITY` |
| H04: timestamp de ventana | La primera ventana después de un reinicio publicaba el timestamp de la anterior | El de su primera muestra, más el cebado de 62 muestras con el retardo activo |
| Timestamps sintéticos | Contador de mitades de DMA: contiguo a través de `TIM2` detenido o de una pausa | TIM5 a 1 MHz: sin hueco avanza 12 800 µs exactos; con hueco, salta lo medido |
| H03: recortes por bloque | Todo el bloque a la ventana que cerraba en él | Muestra por muestra; con el retardo, un recorte en las últimas 62 muestras va también a la siguiente |
| Descartes detectables | `ADC_DISCONTINUITY` sin causa; `telemetry_dropped_frame_count` sin transportar | `MSG_STATUS` cada segundo: cola llena, reinicios del ADC, huecos de TIM5, tramas descartadas por la UART |
| Tiempo de `process_adc_block` | Medido una vez en la P3, sin anotar la configuración | Medición permanente con `DWT->CYCCNT`, último, mínimo y máximo, con los bloques que cierran ventana aparte, en el `MSG_STATUS` |
| Smoke test | Con `TIM2` detenido: «1 tramo sin huecos» y 8836 Hz | Informa el hueco en las llegadas y lo deja fuera del ajuste; con las llegadas de la B8: 9999,80 ± 0,21 Hz en 2 tramos |

## 2. Decisiones

- **TIM5 en USER CODE, no en el `.ioc`.** Se configura por registros en
  `adc_acquisition.c`, igual que TIM2 y el DMA del ADC, que tampoco están en el
  `.ioc`. Una regeneración de CubeMX no lo pisa ni lo duplica. Si el `.ioc`
  llegara a habilitar un timer, CubeMX define `HAL_TIM_MODULE_ENABLED` y la
  compilación se detiene en `adc_acquisition.c` con un `#error` para revisar
  que no sea TIM2 ni TIM5. Ponerlo en el `.ioc` habría exigido sumar los
  drivers de TIM del HAL y regenerar sin CubeMX instalado.
- **Tolerancia del hueco: una muestra (100 µs).** La interrupción del DMA tiene
  prioridad 0 y su latencia es de microsegundos; un corte del disparo más corto
  que una muestra no pierde ninguna.
- **El bloque marcado no entra en ninguna ventana.** Con `TIM2` detenido el
  corte cae dentro de ese bloque, en un lugar desconocido. Para un descarte por
  cola llena el bloque estaría limpio, pero perder 12,8 ms después de un hueco
  no cambia nada y la regla queda única.
- **`MSG_STATUS` sólo con la UART libre.** Si hay algo en curso o en espera no
  se emite ni consume secuencia; se reintenta en la vuelta siguiente. Nunca le
  quita un buffer a las muestras. El visor, el smoke test y
  `acquire_signals.py` lo aceptaban antes de que el firmware lo emitiera.
- **El reinicio por cambio de rango no pone `ADC_DISCONTINUITY`:** no es un
  hueco de la adquisición; lo dice `RANGE_UNSTABLE`.
- **Umbral de hueco en las llegadas del smoke test: 0,1 s.** En la B8 las
  lecturas se apartaron a lo sumo 20 ms de lo que predicen sus bloques.

## 3. Verificación

- **Host:** 12 suites C aprobadas, cuatro nuevas: `test_block_timing`,
  `test_measurement_window` (contra el procesador real), `test_process_timing`
  y `test_telemetry_status`. `test_measurement_window` cubre recortes en las
  muestras 1999, 2000 y 2001 sin retardo y en la frontera 2062 con retardo, la
  ventana que cierra a mitad de bloque, un hueco con bloques en cola, varios
  descartes seguidos, el desborde del timestamp y el cambio de rango a mitad
  de ventana; sin huecos, las ventanas son bit a bit las del procesador
  directo. Cinco mutantes plausibles quedan detectados. La prueba de
  alineación de ventanas de `test_signal_tools` sigue aprobada.
- **Python:** 129 pruebas del visor y 80 del smoke test, el registro de bits y
  las herramientas.
- **ARM:** build limpio, Debug y Release 0 errores y 0 warnings.
- **`main.c`:** todo lo que cambió está dentro de bloques USER CODE y en CRLF.
- **De paso:** `acquire_signals.py` seguía la secuencia sólo entre bloques y
  contaba cada `MSG_POWER_MEASUREMENTS` como un salto; se corrigió.

## 4. Ensayos en placa, aprobados el 10/11/2026

Los tres ensayos de la [guía de los ensayos en casa](../testing/2026-11-05-guia-continuidad-pr29.md)
los corrió Francisco el 10/11 con `1dd60cc`, en Release y, el primero,
también en Debug, sin AFE ni señal y con `D5` a `GND`. Registro completo,
con las salidas, lo que no quedó en los archivos y el análisis:
[ensayos en casa del 10/11](2026-11-10-ensayos-en-casa-pr28-pr29-pr32.md).

| Ensayo | Esperado | Resultado |
|---|---|---|
| 1. Continuidad, 120 s, en Release con B2 y en Debug | 0 inválidas, 0 saltos, 0 `ADC_DISCONTINUITY`, 0 huecos en las llegadas, 0 saltos de timestamp, unas 120 `MSG_STATUS`, fs en 10 kHz y 1 tramo, contadores en 0, cierre de ventana por debajo de 12,8 ms | ✅ en las dos. Release: fs 9999,85 ± 0,03 Hz, intermedios 1,50 ms, cierre 5,67 a 5,83 ms. Debug: fs 9999,88 ± 0,07 Hz, intermedios 4,1 ms, cierre **18,4 a 19,2 ms**, y 1 trama descartada por la UART antes de la captura: los dos puntos, analizados abajo, no son fallas |
| 2. `TIM2` detenido en caliente, 5,203 s | 1 hueco en las llegadas y 1 salto de timestamp de unos 5 s, exactamente 1 ventana con `ADC_DISCONTINUITY`, `huecos de adquisición: 1`, fs en 10 kHz y 2 tramos, `PM` unos 2 s al reanudar | ✅ Hueco de 5,13 s y salto de +5,203530 s entre las secuencias 1729 y 1735, 0,5 ms más que el reloj de la PC; 1 ventana de 274; `huecos: 2` porque la placa no se reinició entre las dos corridas; 9999,65 ± 0,34 Hz en 2 tramos; `PM` unos 2 s. En la corrida 1 hubo además un hueco de 0,10 s de transporte, por la conexión del CLI, que el script sumó a «la adquisición se interrumpió» (§5) |
| 3. Descarte forzado con el parche | `cola llena` en 1 o 2, exactamente 1 ventana con `ADC_DISCONTINUITY`, 1 salto de timestamp de 12,8 ms por bloque descartado, saltos limpios posibles, sin hueco en las llegadas | ✅ `cola llena: 2`, 1 ventana de 300, +0,025600 s entre 2397 y 2401, 1 salto limpio de 2 tramas igual a `tramas descartadas por la UART: 2`, sin hueco en las llegadas, `PM` a los 30 s |

**Debug: el cierre de ventana pasa del período, y no es un problema.** La
cola tiene 3 bloques y el que se procesa ocupa su lugar: durante los 19,2 ms
del cierre entra un bloque, la ocupación llega a 2 de 3 y el lazo interno,
que drena la cola sin pasar por la pantalla, se pone al día en un bloque de
4,1 ms. Se perdería un bloque recién si uno tardara más de 38,4 ms desde que
se toma; el cierre medido podría duplicarse. La carga media es de 5,1 ms
por bloque de 12,8 ms. Con el retardo activo, el producto de 63 términos
por muestra y canal corre en `-O0` en Debug: estimo un cierre de unos 22 ms,
y con el #32, de unos 19,5 ms; ninguno se acerca. Salvedad: las dos corridas
fueron con ruido, sin fundamental, y el cierre saltea las dos RFFT y los
fasores; con una senoidal, en Debug esas rutinas corren en `-O0` y el cierre
podría acercarse al límite. No está medido, y Debug no es la configuración
de los ensayos. La trama descartada en Debug viene del doble buffer de la
UART: después de un cierre quedan dos tramas en vuelo y el tercer bloque
pide buffer con 2,4 ms de margen, que una iteración larga de la pantalla
justo antes del cierre deja en 0,1 ms. Es anterior a esta rama; el
`MSG_STATUS` no interviene, porque sólo sale con los dos buffers libres.
Detalle, con los números, en el registro del 10/11, §4.1 y §4.2.

**El cierre de ventana con señal no está medido en placa con este firmware.**
Los 5,7 ms del cierre en Release son con ruido: sin fundamental válida no
corren las dos RFFT de 2048, el THD ni los fasores. Con una senoidal de
50 Hz tiene que dar más, estimo de 7 a 9 ms, por debajo de 12,8. Los
3,11 ms de la P3 del 26/10 no sirven de comparación: fueron lecturas sueltas
por SWD, sin configuración anotada y sin medición bloque por bloque
(registro del 10/11, §4.3).

**Lo que cuesta cada cosa, en Release,** deducido de los bloques marcados y
del cierre con la trama descartada del ensayo 3 (registro del 10/11, §4.5):

| Parte de `process_adc_block` | Tiempo |
|---|---|
| armar y encolar un `MSG_SAMPLES` (CRC, COBS, DMA) | 0,72 ms |
| el resto de un bloque intermedio | 0,78 ms |
| lo que suma el cierre de ventana, con ruido | 4,2 ms |

## 5. Revisión por subagente (05/11)

No encontró bugs en el firmware. Los dos que encontró en el smoke test se
corrigieron: el `MSG_STATUS` contaba como trama perdida en el ajuste de la
frecuencia (y con `TIM2` detenido escondía el hueco en las llegadas), y una
trama perdida cualquiera apagaba la búsqueda de saltos de timestamp.

Quedan como observaciones, sin cambiar en este PR:

- **Sobre-escritura del ADC sin interrupción (de antes).** `ADC_IRQn` no está
  habilitada: un `OVR` del ADC no llama a `HAL_ADC_ErrorCallback`, el ADC deja
  de pedir DMA y la adquisición se detiene sin que el firmware lo marque,
  porque `block_timing` mide sólo cuando llega una mitad. La pantalla lo
  muestra (`ADQ:----`) y el smoke test también (deja de haber bloques), pero
  `adc_restarts` no lo cuenta. Abierto como
  [issue #30](https://github.com/ebelmonteutn/power-meter/issues/30). La
  propuesta ya no es el vigilante en el lazo que se pensó acá, sino habilitar
  `ADC_IRQn` y definir `ADC_IRQHandler`. Así el `OVR` llega al
  `HAL_ADC_ErrorCallback()` que ya existe.
- **Tolerancia contra latencia.** Una interrupción del DMA atrasada entre
  100 µs y 12,8 ms no pierde muestras, pero se tomaría como hueco. Hoy no hay
  secciones críticas largas. Leer `DMA2_Stream0->NDTR` junto con TIM5
  quitaría esa dependencia.
- **Bloque marcado con `TIM2` detenido:** sus muestras anteriores al corte se
  fechan corridas lo que duró el corte. No entra en ninguna ventana, pero el
  visor lo dibuja así.
- **Retardo activo:** la ventana de potencia usa muestras crudas que empiezan
  hasta 62 muestras antes del timestamp de la ventana, que es el de la RMS.
- **`block_cycles_min`** incluye los bloques marcados, que no se procesan.
  Se vio el 10/11: 0,804 ms con `TIM2` detenido y 0,089 ms con el descarte
  forzado, donde además la trama del bloque marcado se descartó.
- **Demora de transporte en el smoke test (10/11).** En la corrida 1 del
  ensayo 2, la conexión del CLI por SWD demoró el puente serie 0,10 s, sin
  salto de timestamp ni hueco de adquisición, y el script lo sumó a «la
  adquisición se interrumpió». Con `MSG_STATUS` presente, un hueco en las
  llegadas que ningún salto de timestamp cubre es demora de transporte y
  hay que informarlo aparte; sin `MSG_STATUS` queda el texto de hoy.
  **Hecho el 12/11** en `fix/smoke-diagnosticos`: el informe pone la causa
  a cada hueco, un `DIAGNÓSTICO` propio dice «demora del transporte, no de
  la adquisición» y esos huecos ya no hacen fallar la corrida. Sin
  `MSG_STATUS`, todo hueco sigue contando como corte.
- **La secuencia del mínimo y del máximo (10/11).** La corrida 1 del
  ensayo 2 dio mínimos de 641 y 643 en los dos canales, contra 1106 a 1113 y
  773 a 796 en las demás corridas: compatibles con las primeras muestras
  después del rearranque, con las entradas al aire, pero no se pueden
  verificar porque el script sólo guarda el mínimo. Imprimir la secuencia de
  la trama en que cayó cada extremo lo resolvería sin capturar muestras.
  **Hecho el 12/11** en `fix/smoke-diagnosticos`: de cada extremo se
  informan la secuencia y la llegada de su trama, y si cae junto a un hueco
  que midió el firmware, en el bloque marcado, en la primera ventana después
  del hueco o en su borde con la segunda.
