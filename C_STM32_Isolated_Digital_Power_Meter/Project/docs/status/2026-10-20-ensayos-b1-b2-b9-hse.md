# Ensayos B1, B2 y B9 con la base de tiempo HSE — 20 de octubre de 2026

- **Autor del trabajo:** Francisco
- **Rama:** `feat/pantalla-tft` (PR #6)
- **Firmware ensayado:** versión del 20/10 (indicador de rango en el pie,
  `SAT` en guiones), con el reloj **HSE Bypass** que `main` trajo en `6047e5d`
- **Qué NO se tocó:** el ADC, los timers, el DMA, `telemetry.c`,
  `base_measurement_flags()`, las constantes de calibración ni
  `range_selector`.

Documentación relacionada:
[indicador de rango y `SAT`](2026-10-20-indicador-de-rango-y-sat.md) ·
[diagnóstico de los saltos de secuencia de B2](2026-10-19-diagnostico-saltos-de-secuencia-b2.md) ·
[verificación del selector de rango](2026-10-19-verificacion-selector-rango.md) ·
[hallazgos para Enzo §3](2026-10-18-pendientes-enzo-integracion-tft.md#3-el-reloj-sigue-en-hsi-la-frecuencia-y-el-muestreo-heredan-su-error)

---

## 1. Resultados

Los tres ensayos se corrieron con el panel conectado y el TFT refrescando.

| Ensayo | Resultado | Veredicto |
|---|---|---|
| **B1** — 10 s sin tocar nada | 782 bloques (esperados ~785), **0 tramas inválidas**, **0 saltos de secuencia**, **0 tramas faltantes**, **0 de 50 ventanas con `ADC_DISCONTINUITY`** | ✅ |
| **B2** — 30 s pulsando `B1` ~3 veces por segundo | 2344 bloques (esperados ~2346), **0 inválidas**, **0 saltos**, **0 faltantes**, **0 de 150 ventanas con `ADC_DISCONTINUITY`** | ✅ |
| **B9** — posiciones de la llave | sin cable: todo en guiones y `Rango: ----`; con `D5` a `GND`: `Rango: 10V` y las magnitudes con número; `D2`, `D4`, `D6` y `D7` muestran `0.1V`, `1V`, `100V` y `220V`; dos cables a la vez: `----` y guiones | ✅ |

B1 y B2 eran repeticiones: se habían corrido el 19/10 con el PLL alimentado
del HSI, y el reloj cambió. **Los 0 saltos de B2 se sostienen con HSE**, que
es lo que la prueba del redibujado por etapas tiene que demostrar.

B9 cubre las cinco posiciones y los dos caminos de posición inválida —ningún
contacto y dos a la vez—, de modo que el indicador de rango queda verificado
en el panel físico y no sólo en las pruebas de geometría de host.

## 2. La frecuencia de muestreo efectiva que informaba el script era falsa

Las dos corridas informaron **9962,8 Hz (−0,37 %)** y **9990,7 Hz
(−0,09 %)**, y de ahí el script deducía que una línea de 50 Hz se leería
50,19 Hz. **Eso es falso, y el defecto es del script, no de la placa.**

### El indicio: el signo de la cuenta no escala con la duración

| Corrida | Bloques | Esperados por duración | Diferencia | En porcentaje |
|---|---|---|---|---|
| B2 con HSI, 30 s (19/10) | 2358 | ~2349 | **+9** | +0,38 % |
| B1 con HSI, 10 s (19/10) | ~789 | ~785 | **+4** | +0,5 % |
| B1 con HSE, 10 s (20/10) | 782 | ~785 | **−3** | −0,38 % |
| B2 con HSE, 30 s (20/10) | 2344 | ~2346 | **−2** | −0,09 % |

Las dos clases de error se distinguen por cómo escalan:

- Un **error de escala del reloj** es proporcional a la duración: produce un
  porcentaje constante y una diferencia de bloques que crece con la corrida.
  Es lo que pasaba con HSI, donde el exceso fue +4 bloques en 10 s y +9 en
  30 s, siempre del orden del 0,4 %.
- Una **pérdida en los bordes** es una cantidad fija de bloques: el script
  abre el puerto a mitad de una trama y corta en otra, y eso cuesta dos o
  tres bloques sea la corrida corta o larga. Es lo que pasa ahora: faltan 3
  bloques en 10 s y 2 en 30 s, y el porcentaje cae de −0,38 % a −0,09 %
  justamente porque los mismos pocos bloques pesan menos sobre una corrida
  tres veces más larga.

Un bloque sobre los ~785 de una corrida de 10 s es 0,13 %, así que dos o tres
bloques de borde alcanzan para fabricar un «error de base de tiempo» del
orden del que se buscaba medir. **El HSE anda bien; lo que estaba mal era el
método.**

El mismo razonamiento no invalida la medición del 19/10 con HSI: ahí el sesgo
de borde iba en contra del efecto —restaba bloques mientras el reloj los
sumaba—, de modo que el +0,41 % informado era una **cota inferior** del exceso
real, como ya decía el §3 de los hallazgos. La conclusión que respaldó el paso
a HSE se sostiene.

### La corrección: medir entre dos tramas concretas, con incertidumbre

`board_smoke_test.py` ya no divide la cuenta total de bloques por la duración
de la corrida. Ahora:

1. Guarda, de cada `MSG_SAMPLES` válida, su **número de secuencia
   desenvuelto** y el instante de llegada del bloque de bytes que la trajo.
2. Mide el tramo entre la **primera y la última** de esas tramas. Lo que pasó
   antes de la primera o después de la última deja de intervenir, que es lo
   que elimina el error de borde.
3. Cuenta los bloques de ese tramo **con los números de secuencia**: entre la
   primera y la última, el firmware emitió `última − primera` tramas, y los
   bloques son las que no eran de medición.
4. Informa el resultado como `valor ± U` con `k = 2`, y el desvío respecto de
   los 10 000 Hz nominales.
5. **Informa la lectura equivalente de una línea de 50 Hz sólo cuando el
   desvío supera esa incertidumbre.** Por debajo de ella no hay error de
   escala medido, y escribir la cifra igual afirma un corrimiento de la base
   de tiempo que la corrida no sostiene. Era exactamente la afirmación falsa
   de las dos corridas de arriba.

### De dónde sale la incertidumbre

Dos contribuciones, combinadas en cuadratura:

- **El tramo medido.** El puerto no entrega las tramas cuando la placa las
  emite sino a ráfagas, según cuándo el sistema operativo devuelve el buffer:
  cada marca de llegada es el instante de emisión más un retardo de
  transporte desconocido. Tomando esos retardos independientes, la varianza
  de los intervalos entre llegadas consecutivas vale el doble que la del
  retardo, y la del tramo —que son dos marcas— vuelve a valer el doble: el
  desvío estándar de los intervalos estima directamente la incertidumbre del
  tramo. Las ráfagas, que hacen que varias tramas compartan marca, lo
  ensanchan, y eso es conservador, que es el lado correcto para no afirmar un
  error que no se midió.
- **Las tramas perdidas dentro del tramo.** Una trama que falta no dice de
  qué tipo era, así que la cuenta de bloques queda indeterminada entre dos
  hipótesis —todas de medición o todas de muestras—. Se adopta el reparto
  proporcional a los tipos recibidos y el ancho del intervalo entra como una
  contribución rectangular. Con 0 tramas perdidas, que es el caso de B1 y B2,
  esta contribución desaparece.

Las marcas de llegada pasaron de `time.monotonic()` a `time.perf_counter()`:
en Windows el primero avanza en saltos de unos 16 ms, más que un bloque
entero de muestras, y acá sostienen una medición de frecuencia.

La incertidumbre del tramo es un tiempo fijo dividido por la duración de la
corrida, así que **una corrida larga resuelve mejor**: 30 s acotan unas tres
veces más fino que 10 s. Conviene correr B1 largo cuando lo que se busca es
caracterizar la base de tiempo, y no al revés.

### Lo que esto deja pendiente

**Las dos corridas de arriba no traen una medición utilizable de la base de
tiempo:** sus números de frecuencia efectiva salieron del método viejo y
quedan superados por esta corrección. La contraprueba del hallazgo del reloj
—verificar con HSE que el exceso de bloques desaparece— pide **una corrida
nueva con el script corregido**. Lo que sí quedó demostrado hoy es que el
exceso proporcional a la duración que tenía el HSI no está más.

Sigue valiendo lo que ya decía el §3 de los hallazgos sobre qué clase de
número es éste: **no es trazable**. El reloj de la PC acota el error, no lo
certifica, y la referencia del proyecto para eso es el Fluke 435-II.

## 3. Sobre-rango: la retención ya no sobrevive a un cambio de rango

Encontrado al revisar los resultados de B9, antes de correr B10.

El aviso de sobre-rango se retenía 2 s, como `CLP` y `PM`, **sin atender a
qué rango lo había producido**. Con «10V» en rojo, al pasar la llave a 100 V
el indicador mostraba **«100V» en rojo durante dos segundos**, afirmando un
sobre-rango del rango nuevo que nunca ocurrió. El efecto práctico es el peor
posible para este indicador: empuja al operador a seguir subiendo de rango
cuando ya había resuelto el problema.

La retención queda atada al rango con el que se midió. Apoyarse en un rango
distinto la descarta, y el indicador vuelve a decir lo que corresponde al
rango nuevo: guiones blancos si está en rango, rojo si también se pasa por su
propio mérito.

Una **posición inválida no cuenta como cambio de rango**. La llave cruza por
ahí cada vez que se mueve —ningún contacto, o dos a la vez—, y mientras no se
apoye en un rango distinto no hay nada nuevo contra lo cual el aviso resulte
falso: el rojo sigue conviviendo con los guiones, como estaba documentado.

Cuatro pruebas nuevas en `test_medidas_adaptador.c`:

| Prueba | Qué fija |
|---|---|
| `test_sobre_rango_se_borra_al_cambiar_de_rango` | de 10 V en rojo a 100 V con la misma señal: el aviso se apaga en el acto y no reaparece en el refresco siguiente |
| `test_sobre_rango_vuelve_con_el_rango_nuevo` | si la señal también pasa el umbral del rango nuevo, el aviso le corresponde a éste y queda encendido, con la retención contada desde su ventana |
| `test_sobre_rango_sobrevive_a_la_posicion_invalida` | el tránsito de la llave no borra el aviso; apoyarse en el rango nuevo, sí |
| `test_sobre_rango_mismo_rango_conserva_la_retencion` | sin cambio de rango la retención de 2 s es la de antes, íntegra |

El criterio de **B10** se amplía con este caso: después de ver el rojo
retenido 2 s en el mismo rango, mover la llave a 100 V tiene que apagarlo de
inmediato.

> **Corrección del 21/10/2026:** así escrito, el caso no se puede ver en el
> banco. Con el generador directo al pin el umbral equivale en todos los
> rangos a 1,108 Vrms en el pin, y con la señal alta el rango de 100 V
> también está en sobre-rango. La prueba es bajar la señal y pasar a 100 V
> antes de que venzan los 2 s de retención. Ver
> [ensayos del 21/10 §5](2026-10-21-ensayos-b1-120s-range-id-y-transporte.md#5-criterio-de-b10-corregido).

## 4. Verificación hecha

- **Debug y Release: 0 errores y 0 warnings** con la CLI de STM32CubeIDE.
- **Seis suites C de host aprobadas** con
  `python tools/build_firmware.py --test`, con las cuatro pruebas nuevas de
  sobre-rango.
- **119 pruebas Python aprobadas** con
  `python tools/build_firmware.py --pc-test`: 110 del visor UART y **9 nuevas**
  del estimador de frecuencia de muestreo, en
  `firmware/stm32-f446re-power-meter/tests/test_board_smoke_rate.py`. Esa suite corre
  contra capturas sintéticas y verifica, sobre todo, que recortar bloques de
  los bordes **no cambie** la frecuencia informada, que un error de escala
  real sí se informe, que una trama perdida en el medio ensanche la
  incertidumbre en vez de falsear la cuenta, y que la línea de 50 Hz se
  calle cuando el desvío no supera la incertidumbre. Quedó enganchada a
  `--pc-test` para que corra con el resto.
- **Los ensayos B1, B2 y B9 de la sección 1 son físicos**, con el panel
  conectado. Todo lo demás de este documento es verificación de host.
- **Pendientes: B3, B4, B8 y B10.** Ninguno se corrió, y el cambio de
  sobre-rango de la sección 3 no se vio todavía en el panel. B10 es el ensayo
  que lo cubre.
