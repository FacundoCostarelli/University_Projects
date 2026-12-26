# Ensayos de la pantalla con el generador — 26 de octubre de 2026

- **Ensayos:** Francisco, en el laboratorio, el mismo día en que Enzo corrió
  P1 a P4 de la calibración por rango ([estado](2026-10-24-calibracion-por-rango.md)).
- **Evidencia:** fotos de la pantalla. **No hay salida del script ni del
  visor:** los valores son los dígitos que muestra el panel, y no hay
  registro de `flags` ni de cuánto duró cada indicación.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341, generador de funciones con
  la misma señal en `A0` (`PA0`) y `A1` (`PA1`), directo a los pines, sin
  AFE, a 50 Hz. Registro de calibración vacío: `CAL:PEND` en todas las fotos.
  No quedó anotado el commit del firmware grabado. Los rangos de cada foto
  los confirmó Enzo el 04/11: 10 V, 1 V, 10 V y 100 V.
- **Rama:** `feat/pantalla-tft` (PR #6). El firmware no cambió por estos
  ensayos; se sumaron una prueba de host y documentación del umbral de
  sobre-rango (`e79314a`).

Documentación relacionada:
[plan de la pantalla, §8](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md#8-verificación) ·
[ensayos del 21/10 y criterio de B10](2026-10-21-ensayos-b1-120s-range-id-y-transporte.md) ·
[banderas de sobre-rango y de reloj](2026-10-20-banderas-sobre-rango-y-reloj.md)

---

## 1. Qué se esperaba

Con el registro vacío, la tensión usa la nominal del rango —ganancia
`V_FS/1,65` y offset `−V_FS`— y la corriente sigue en identidad, 1 A/V. La
pantalla muestra V e I con el RMS de alterna. Con la misma señal en los dos
pines, FP = 1 y P = S = V·I.

| Señal en el pin | RMS en el pin | Rango | V | I | P |
|---|---|---|---|---|---|
| Senoidal de 2 Vpp | 0,7071 V | 1 V | 0,4286 V | 0,7071 A | 0,3030 W |
| Senoidal de 3 Vpp | 1,0607 V | 100 V | 64,28 V | 1,0607 A | 68,18 W |
| Cuadrada de 2 Vpp | 1,0000 V | — | — | — | — |

## 2. Resultados

| # | Señal | Rango | Pantalla | Comparación |
|---|---|---|---|---|
| 1 | Senoidal de 1 Vpp | 10 V | `CLP` en rojo, todas las magnitudes en guiones, f = 49,99 Hz | Sin offset la señal baja de 0 V y recorta (§3) |
| 2 | Senoidal de 2 Vpp | 1 V | V = 0,426 V, I = 0,703 A, P = 0,300 W, FP = 1,000, f = 50,00 Hz | V −0,6 %, I −0,6 %, P −1,0 %; FP y f exactos |
| 3 | Cuadrada de 2 Vpp | 10 V | THDu = THDi = 47,2 %, f = 50,00 Hz, sin `CLP`, **indicador de rango en rojo** | THD exacto (§4); el rojo no lo explica el umbral (§5) |
| 4 | Senoidal de 3 Vpp | 100 V | V = 63,885 V, I = 1,054 A, P = 67,348 W, FP = 1,000, f = 50,00 Hz, sin sobre-rango | V −0,6 %, I −0,6 %, P −1,2 %; sin rojo, como corresponde: 95 % del umbral de 67,18 V |

**Los dos casos senoidales dan −0,6 % en los dos canales.** Es una escala
común a tensión y corriente, así que sale de lo que comparten: la referencia
del ADC o la señal. Es compatible con un VDDA de unos 3,32 V (el firmware
convierte con 3,3 V) o con la amplitud del generador. Se separan midiendo con
el multímetro el 3V3 de la NUCLEO y la amplitud del generador. No afecta a B3
ni a B4, que comparan la pantalla contra el visor.

La foto 4 coincide con la P3 de Enzo sin retardo, con la misma señal y el
mismo día (63,929 V, 1,0550 A y 67,442 W), a menos de 0,15 %.

Todas las fotos muestran `CAL:PEND` con el registro vacío: es la parte de
pantalla del criterio de la P1, que Enzo corrió sin el TFT.

## 3. La senoidal de 1 Vpp sin offset

Sin offset, el pin va de −0,5 a +0,5 V. El semiciclo negativo se recorta en
el código 0, los dos canales encienden su bandera de recorte y la pantalla
pone en guiones V, I, las potencias, FP y THD. La frecuencia no se invalida
con el recorte —así está hecho en `derivar_validez()` de
`medidas_adaptador.c`—, y por eso se ve. Los 49,99 Hz, una centésima por
debajo de las otras fotos, no se analizaron: la forma de onda está recortada.

**Cuidado al conectar sin offset.** −0,5 V en el pin está por debajo del
mínimo absoluto de VSS − 0,3 V (DS10693 Rev 11, tabla 13). La corriente que
entra por el diodo de protección la limita la impedancia de salida del
generador, pero la hoja de datos advierte (nota de la sección 6.3.21) que la
inyección negativa en un pin analógico degrada la conversión de los otros.
Conviene ajustar el offset con la salida apagada y conectar después.

## 4. El THD de la cuadrada

Con armónicas hasta la 40, como el firmware:

| Modelo | THD |
|---|---|
| Cuadrada continua: armónicas impares de amplitud 1/n | 47,0 % |
| Cuadrada muestreada a 200 muestras por período (100 arriba y 100 abajo): amplitudes proporcionales a 1/sen(πn/200) | **47,2 %** |
| El algoritmo del firmware (Hann sobre 2000 muestras, RFFT de 2048, ±2 bins) sobre esa cuadrada muestreada | **47,2 %** |

La pantalla mostró 47,2 % en los dos canales: es el THD de la señal que ve el
ADC, no un error. La diferencia con el 47,0 % es del muestreo: en la cuadrada
muestreada las armónicas altas pesan un poco más que 1/n. La prueba de host
`check_square_over_range()` fija el 47,2 %.

## 5. El indicador de rango en rojo con la cuadrada

**El umbral no lo explica.** Una cuadrada de 2 Vpp tiene 1,0 Vrms en el pin,
y el umbral equivale, con la nominal y en cualquier rango, a 1,108 Vrms en el
pin (`0,95 · 1,65/√2`). La prueba de host `check_square_over_range()` pasa
una cuadrada por el procesador con la nominal de 1 V y con la de 10 V, el
rango de la foto (dato de Enzo del 04/11), y lo confirma en los dos: 2 Vpp no
avisa, el aviso empieza en 2,217 Vpp, y 2,3 Vpp avisa sin llegar a los
códigos de `CLP`. En 10 V, 2 Vpp de cuadrada se leen como 6,06 V, contra un
umbral de 6,72 V.

Quedan dos explicaciones, que una foto no distingue:

1. **La retención de 2 s.** La foto es un instante: si al cambiar la forma de
   onda o la amplitud hubo una ventana por encima del umbral, el rojo queda
   encendido 2 s.
2. **Una amplitud real mayor que 2,22 Vpp**, un 11 % más que lo pedido. Con
   las senoidales el generador dio 0,6 % menos, así que haría falta que su
   salida cuadrada esté calibrada distinto.

**Pendiente:** repetir en placa con la cuadrada de 2 Vpp y offset de 1,65 V,
en el rango de 10 V (`D5`) como en la foto, sin tocar el generador durante la
corrida ([guía de laboratorio](../testing/2026-11-05-guia-laboratorio-b4-b10.md)). `board_smoke_test.py` informa en
cuántas ventanas se encendió `VOLTAGE_OVER_RANGE` (bit 12), y
`acquire_signals.py --waveform square` da el pico a pico real de `CH0`. Si
el bit 12 queda encendido con 2 Vpp reales, hay un problema del firmware que
la prueba de host no ve.

### El umbral supone una senoidal

Quedó escrito en `telemetry.h`, `range_selector.h` y `PROTOCOL.md`. El umbral
es el RMS de una senoidal con el pico en el 95 % del margen hasta el recorte.
Con otras formas de onda:

- **Cuadrada** (factor de cresta 1): avisa desde 2,22 Vpp en el pin, con el
  pico en 1,11 V, el 67 % del margen. Avisa antes y lejos del recorte.
- **Factor de cresta mayor que √2/0,95 ≈ 1,49:** la señal recorta antes de
  que el RMS llegue al umbral. No hay aviso de sobre-rango antes del recorte;
  avisa `CLP` (bits 0 y 1).

**El criterio no se cambió.** Propuesta, para decidir con Enzo: sumar al RMS
un criterio de pico, el máximo de |muestra − reposo| de la ventana contra el
95 % del margen. Avisaría antes del recorte con cualquier forma de onda y con
una senoidal daría lo mismo que hoy. Es barato: `process_adc_block()` ya
recorre las muestras para el recorte. Lo que hay que acordar es qué afirma el
indicador: hoy, «el RMS se acerca al del fondo de escala de una senoidal»;
con el pico, «la señal se acerca al recorte».

## 6. A qué ensayos del PR #6 corresponden

| Ensayo | Qué pide | Qué aportan las fotos | Estado |
|---|---|---|---|
| B3 | 50 Hz, 2 Vpp y +1,65 V con `D5` a `GND`; las 12 magnitudes en la pantalla y en el visor a la vez, iguales en el último dígito | Foto 2: la misma señal en el rango de 1 V, sólo la pantalla; V, I, P, FP y f coherentes con lo esperado | **Aprobado por Enzo** el 30/10 ([comentario en el PR #6](https://github.com/ebelmonteutn/power-meter/pull/6#issuecomment-6530852290)); la comparación con el visor pasa a B4 |
| B4 | B3 a 30 Hz, 100 Hz y con cuadrada; THD inválido ⇒ guiones y bandera | Foto 3: la cuadrada en 10 V, sólo la pantalla, con el THD esperado | **Pendiente**; desde el 04/11 suma la senoidal de 50 Hz en 10 V, con el visor |
| B10 | Sobre-rango con `D5` y 3,2 Vpp, retención de 2 s y descarte al cambiar de rango | Foto 4: 3 Vpp en 100 V sin rojo, al 95 % del umbral; foto 3: un rojo en 10 V que el umbral no explica | **Pendiente**, con la cuadrada por aclarar |

La foto 1 no corresponde a ninguno: es un recorte, como el de B6, aprobado el
19/10. **Ninguna foto cierra un ensayo:** B3 y B4 exigen comparar contra el
visor, y B10, cruzar el umbral. No estaban registradas en el repositorio.

> **30/10/2026: Enzo da B3 por aprobada** con la pantalla y el generador del
> 26/10 ([comentario en el PR #6](https://github.com/ebelmonteutn/power-meter/pull/6#issuecomment-6530852290)), y así queda. La comparación con
> el visor que pedía el criterio se cubre en B4: a su corrida se suma la
> senoidal de 50 Hz en el rango de 10 V, la señal de B3, con la pantalla y el
> visor a la vez.

## 7. Qué falta para cerrar los ensayos del PR #6

Con el panel conectado, `D5` a `GND`, el generador con offset de 1,65 V y el
visor abierto al mismo tiempo:

- **B3** (aprobada por Enzo el 30/10; esta lectura pasa a B4). 50 Hz, 2 Vpp.
  Las 12 magnitudes en la pantalla y en el visor, iguales en el último dígito. Con el −0,6 % del 26/10: V ≈ 4,26 (no 0,707),
  I ≈ 0,703, P ≈ S ≈ 3,0, FP = 1,000, Q y D ≈ 0, f = 50,00, THD ≈ 0,
  `Rango: 10V` en blanco, `SAT` en guiones y `CAL:PEND`.
- **B4.** Lo mismo a 30 Hz, a 100 Hz y con cuadrada; con la cuadrada, THD de
  47,2 % en los dos lados. Si en algún caso el THD sale inválido, guiones en
  la pantalla y la bandera en el visor.
- **B8.** El criterio sigue igual: sin mediciones nuevas, a los 1000 ms
  `ADQ:----`, todos los campos en guiones y `Rango: ----`. **El procedimiento
  hay que cambiarlo** (revisión del 29/10): con el núcleo detenido por el
  depurador tampoco avanza SysTick —`HAL_GetTick()`, con la que el adaptador
  mide los 1000 ms— ni se refresca la pantalla, así que una pausa no puede
  mostrar `ADQ:----`, y al continuar la antigüedad sigue siendo chica. Sirve
  detener la adquisición sin detener el núcleo: con STM32CubeProgrammer en
  modo HotPlug, leer `TIM2->CR1` (0x40000000), escribirlo con `CEN` en 0,
  esperar más de 1 s y volver a escribir el valor leído. Al reanudar, la
  ventana en curso mezcla muestras de antes y de después del corte sin
  `ADC_DISCONTINUITY`: es un caso del issue #12, no un fallo de B8.
- **B10.** Subir a 3,2 Vpp: `Rango: 10V` en rojo invertido si y sólo si V
  llega a 6,72, con `CLP` apagado. Bajar la señal: el rojo sigue unos 2 s.
  **Descarte al cambiar de rango:** bajar la señal y, antes de que pasen los
  2 s, pasar el cable a `D6`; el rojo se apaga al apoyar en `D6`. Pasarlo con
  la señal todavía alta no lo apaga y no es falla (criterio del 21/10). Con
  el −0,6 % del 26/10, 3,2 Vpp en el generador se leen como 3,18 Vpp y el
  umbral (3,135) se sigue cruzando, por un 1,5 %. No subir más: con 3,3 Vpp el
  mínimo llega a 0 V y enciende `CLP`.
- **La cuadrada de 2 Vpp con el script** (§5).

Fuera de los B, la caída al HSI (bit 13) sigue sin ensayo en placa; el PR #6
la lista como pendiente, pero no como condición para mergear.
