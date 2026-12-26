# Indicador de rango en el pie y vuelta atrás del detector `SAT` — 20 de octubre de 2026

- **Autor del trabajo:** Francisco
- **Rama:** `feat/pantalla-tft` (PR #6)
- **Alcance:** capa de pantallas y adaptador de medidas del display ILI9341
- **Qué NO se tocó:** `base_measurement_flags()`, las constantes de
  calibración, el módulo `range_selector` y la cadena de medición.

Documentación relacionada:
[pendientes para Enzo](2026-10-18-pendientes-enzo-integracion-tft.md) ·
[verificación del selector de rango](2026-10-19-verificacion-selector-rango.md) ·
[diagnóstico de los saltos de secuencia de B2](2026-10-19-diagnostico-saltos-de-secuencia-b2.md)

---

> **Actualización del 20/10/2026, más tarde:** el umbral de sobre-rango ya no
> se evalúa en `medidas_adaptador.c`. Lo calcula el firmware con
> `range_selector_is_over_range()` —el mismo `0,95 · V_FS/√2` sobre el RMS de
> alterna, sólo con posición válida— y lo transmite en el bit 12 de `flags`,
> `MEAS_FLAG_VOLTAGE_OVER_RANGE`. La pantalla conserva la retención de 2 s y su
> descarte al cambiar de rango, y el visor muestra el mismo aviso. Lo que
> sigue describe el diseño original del indicador; donde dice que el
> adaptador compara la tensión, hoy compara el firmware. Ver
> [banderas de sobre-rango y de reloj](2026-10-20-banderas-sobre-rango-y-reloj.md).

## 1. Qué cambió, en una tabla

| | Antes (19/10) | Ahora (20/10) |
|---|---|---|
| Badge `SAT` | encendía con `V_RMS > 95 %` del fondo de escala del rango | **vuelve a `---`**, siempre, hasta que exista un detector real |
| Rango activo | no se mostraba en ninguna parte | **`Rango: 10V`** en el pie, con `----` si la posición no es válida |
| Sobre-rango | ocupaba el badge `SAT` | pinta el indicador de rango en **rojo en video inverso**, retenido 2 s |
| Magnitud comparada | `voltage_rms_v`, el RMS **total** | `voltage_ac_rms_v`, el RMS de **alterna** |

## 2. Por qué `SAT` vuelve a los guiones

`SAT` afirma una cosa muy concreta: que el **front-end analógico anterior al
ADC** dejó de trabajar en zona lineal. Comparar el RMS medido contra el fondo
de escala del rango activo afirma otra: que el **rango elegido se queda chico**.
No son la misma propiedad, y no son equivalentes en ninguno de los dos
sentidos:

- Un amplificador saturado **recorta** la señal, y lo que le llega al ADC
  después del recorte tiene un RMS **menor** que el de la señal verdadera. El
  detector encendía cuando el RMS era grande, de modo que podía estar apagado
  justo en el caso que decía cubrir.
- Y al revés: con el rango chico el RMS supera el umbral aunque toda la cadena
  analógica esté perfectamente lineal.

La consecuencia práctica es la que importa: con ese detector, la pantalla
mostraba `SAT` apagado —es decir, **afirmaba que no hay saturación del
front-end**— cada vez que la tensión estaba por debajo del 95 % del fondo de
escala. Eso es exactamente lo que el punto 4 de los pendientes dice que no se
puede afirmar, y es la razón por la que el badge se había diseñado con tres
estados en vez de dos.

Así que `medidas_adaptador.c` devuelve otra vez
`MED_ALARMA_SIN_DETECTOR` sin condiciones, y `test_medidas_adaptador.c`
verifica que lo haga **con los seis identificadores de rango y con la tensión
por las nubes**: no alcanza con probar el caso de hoy, porque lo que hay que
impedir es que la afirmación se cuele por algún camino.

El badge queda libre para el detector verdadero. Cuando exista, es una línea:
devolver `MED_ALARMA_INACTIVA` o `MED_ALARMA_ACTIVA`. La pantalla ya lo dibuja.

## 3. El indicador de rango

```
 Pag 1/3        Rango: 10V        B1: siguiente
```

El pie reparte sus 240 columnas en tres bloques, todos en fuente 7×10:

| x | Contenido |
|---|---|
| 2 … 22 | rótulo `Pag` |
| 30 … 50 | número de página, 3 caracteres |
| 58 … 99 | rótulo `Rango:` |
| 104 … 131 | **rango activo, 4 caracteres** |
| 146 … 236 | ayuda `B1: siguiente` |

Los rótulos son `0.1V`, `1V`, `10V`, `100V` y `220V`, uno por posición de la
llave, y `----` cuando la posición no se puede afirmar.

### Reglas

- **Sin posición válida, guiones.** Entran los dos casos: la bandera
  `MEAS_FLAG_RANGE_UNSTABLE` activa y un `voltage_range_id` que no corresponda
  a ninguna posición. Con la llave entre dos contactos el instrumento no sabe
  con qué escala está midiendo; afirmar un rango falso haría leer mal todos
  los números de la pantalla. Es la misma regla que gobierna el resto del
  instrumento: un valor que no se puede sostener se muestra con guiones.
- **Un resultado viejo también deja el rango en guiones.** El rango viaja en
  las banderas de la medición, así que con `ADQ:----` lo último que se supo de
  la llave es tan viejo como los números y la llave pudo haberse movido.
- **El sobre-rango se retiene dos segundos**, igual que `CLP` y `PM`. La
  pantalla se refresca cada 250 ms y la medición cierra una ventana cada
  200 ms: una condición que dura una sola ventana podría caer entre dos
  refrescos. Lo que el indicador afirma mientras retiene es «hubo sobre-rango
  en los últimos dos segundos», y eso sigue siendo cierto aunque la posición
  deje de ser válida en el medio; por eso el rojo puede convivir con los
  guiones durante esos dos segundos.
- **Pero un cambio de rango descarta la retención.** Es el límite que las
  otras alarmas no tienen, agregado el 20/10: el aviso vale para el rango con
  el que se midió, y al pasar de «10V» en rojo a 100 V afirmaría un
  sobre-rango del rango nuevo que nunca ocurrió, empujando a subir de rango de
  más. Una posición inválida no cuenta como cambio de rango: la llave cruza
  por ahí cada vez que se mueve. Ver
  [ensayos B1, B2 y B9 con HSE §3](2026-10-20-ensayos-b1-b2-b9-hse.md#3-sobre-rango-la-retención-ya-no-sobrevive-a-un-cambio-de-rango).
- **El umbral es `0,95 · V_FS/√2`** del rango activo, con `V_FS` el fondo de
  escala **de pico** que declara `range_selector.h`. El 0,95 hace que el aviso
  llegue antes de que la señal toque el techo del acondicionamiento, que es
  cuando todavía sirve de algo.

### Por qué el RMS de alterna y no el total

La continua que mide el instrumento es el punto medio de 1,65 V con que el
acondicionamiento centra la señal en la entrada del ADC. No consume excursión
de señal: es el cero. Contarla daría un sobre-rango **permanente** en los
rangos de 0,1 V y 1 V, donde esa continua sola ya supera el fondo de escala, y
en los demás rangos el umbral se cruzaría con una señal más chica que la que
verdaderamente agota la escala.

`MeasurementView` transporta ahora `voltage_ac_rms_v`, que
`TelemetryPowerMeasurement` ya calculaba y publicaba.

### Dónde vive, y por qué ahí

En el **pie**, fuera del área de contenido, por las mismas dos razones que la
barra de estado: sobrevive a un cambio de página sin repintarse, y el
sobre-rango se ve en el acto aunque llegue con un redibujado en curso.

Es la única alarma que no vive en la barra de estado. Está ahí a propósito:
lo que está mal no es la medición sino el rango elegido, así que el aviso se
lee sobre el dato que hay que cambiar.

### Costo

Cuatro celdas de 7×10 más en el refresco que puede caer sobre una etapa del
redibujado: de 19 a 23 celdas, de 1330 a 1610 píxeles, de 0,51 ms a 0,61 ms.
El peor bloqueo de una iteración pasa de 1,64 ms a **1,74 ms** y el margen del
cierre de ventana de 2,9 ms a **2,7 ms**. El tope por etapa no cambió y
`test_tft_layout.c` lo sigue midiendo etapa por etapa: la más cara sigue
siendo el rótulo «Potencia activa» con 2970 píxeles (1,13 ms). El tick más
caro pasó de 11 442 a 11 722 píxeles (4,47 ms), holgado contra los 12,8 ms de
un bloque del ADC.

## 4. Cómo probarlo en el banco

### Sin selector físico no hay nada que leer

Los cinco pines del selector (`D2`, `D4`, `D5`, `D6`, `D7`) tienen *pull-up*
interno. **Con todos al aire, `range_selector` nunca declara la posición
válida**: pone `MEAS_FLAG_RANGE_UNSTABLE` en cada ventana, y con eso el
adaptador invalida **todas** las magnitudes. La pantalla queda entera en
guiones, con `Rango: ----`, y eso es correcto: el instrumento no sabe con qué
escala está midiendo. El rango de respaldo de 10 V que `range_selector`
mantiene internamente **no se muestra**, porque no se puede afirmar.

Esto es importante para B3 y B4: **sin jumper no se puede leer ninguna
magnitud**, y la pantalla en guiones no es una falla.

### Simular una posición con un cable

Un cable de `D5` (`PB4`) a cualquier `GND` de la NUCLEO selecciona el rango de
**10 V**. A los 30 ms de antirrebote la posición queda válida, el pie pasa a
`Rango: 10V` y las magnitudes dejan de estar en guiones.

| Posición | Pin | Puerto |
|---|---|---|
| `0.1V` | `D2` | `PA10` |
| `1V` | `D4` | `PB5` |
| `10V` | `D5` | `PB4` |
| `100V` | `D6` | `PB10` |
| `220V` | `D7` | `PA8` |

Dos cables a la vez (dos posiciones) también dan posición inválida: el
decodificador exige un contacto único.

### Valores esperados en B3 con el rango de 10 V

B3 inyecta 50 Hz, 2 Vpp, +1,65 V de continua en `PA0` y `PA1`, con `D5` a
`GND`.

**El canal de tensión ya no muestra volts en el pin del ADC.** Desde que el
selector está integrado, cada cambio de posición carga en ese canal la
ganancia nominal del rango: para 10 V es `10,0 / 1,65 = 6,0606`, con offset
`−10,0 V`, que es lo que lleva la continua de 1,65 V a cero. El canal de
corriente, en cambio, **sigue en identidad** (`CURRENT_CAL_GAIN = 1.0f`).

| Magnitud | Esperado | De dónde sale |
|---|---|---|
| `V` | **≈ 4,29** | 2 Vpp ⇒ 0,7071 Vrms en el pin, × 6,0606 |
| `I` | ≈ 0,707 | 0,7071 Vrms en el pin, ganancia 1 |
| `P` | ≈ 3,03 | 4,2855 × 0,7071, en fase |
| `S` | ≈ 3,03 | ídem |
| `FP` | ≈ 1,000 | las dos señales son la misma |
| `Q`, `D` | ≈ 0 | sin desfasaje ni armónicos |
| `f` | **50,00** | con HSE; con HSI se habría leído 49,80 |
| `THDu`, `THDi` | ≈ 0 | senoidal pura del generador |
| `Rango` | `10V` en blanco | 4,286 V < 6,718 V de umbral |
| `SAT` | `---` | no hay detector |
| `CAL` | `PEND` | `CALIBRATION_VALIDATED = 0` |

**No esperar 0,707 en `V`.** Es el error fácil de cometer: 0,707 es lo que
mide el pin, y lo que la pantalla muestra es eso por la ganancia del rango.
El visor de la PC informa el mismo número que la pantalla, porque los dos
salen de la misma `TelemetryPowerMeasurement`.

Que la potencia sea el producto de una magnitud con ganancia nominal por otra
en volts de pin es un estado intermedio conocido y anotado en el punto 8.3 de
los pendientes de Enzo: hoy `P`, `Q`, `S` y `D` no tienen unidad física.

### Provocar el sobre-rango sin recortar el ADC

> **Corrección del 21/10/2026:** el último punto de esta lista estaba mal.
> En el banco el generador entra directo al pin, y el umbral, pasado al pin,
> vale lo mismo en todos los rangos: `0,95 · 1,65/√2 = 1,108 Vrms`, o
> 3,135 Vpp. Pasar el cable a `D6` con la señal alta no apaga el rojo, porque
> el rango de 100 V también está en sobre-rango. La prueba del descarte es
> bajar la señal y pasar el cable a `D6` antes de que venzan los 2 s. El
> umbral, además, es 3,135 Vpp y no 3,13, y 3,2 Vpp lo supera por apenas un
> 2 %. Ver
> [ensayos del 21/10 §5](2026-10-21-ensayos-b1-120s-range-id-y-transporte.md#5-criterio-de-b10-corregido).

Con el rango de 10 V el umbral son `0,95 × 10 / √2 = 6,718 V`, es decir
`1,108 Vrms` en el pin, o **3,135 Vpp**. Subiendo el generador a **3,2 Vpp**
—apenas un 2 % por encima, del orden de la exactitud de amplitud del
generador— sobre los mismos +1,65 V de continua:

- `V` pasa a ≈ 6,86 y el pie pinta `10V` en **rojo en video inverso**.
- La señal en el pin va de 0,05 V a 3,25 V, por debajo de los 3,297 V que
  disparan `CLP`: el sobre-rango se ve **solo**, sin recorte del ADC. Es la
  forma de comprobar que son dos indicadores independientes.
- El rojo enciende si y sólo si `V` llega a 6,72: si con 3,2 Vpp no
  enciende, mirar `V` antes de dar la prueba por fallada.
- Al bajar el generador, el rojo se mantiene **2 s** y recién después vuelve
  a blanco.
- ~~Y con el rojo encendido, pasar el cable de `D5` a `D6` lo apaga **en el
  acto**~~ (supersedido el 21/10, ver la nota de arriba). Con la señal alta
  el rojo **sigue** en `D6`, porque el rango de 100 V también está en
  sobre-rango en el banco. La prueba del descarte es bajar la señal y,
  antes de que pasen los 2 s, pasar el cable a `D6`: el rojo se apaga al
  apoyar en `D6`, porque el aviso retenido era del rango de 10 V.

## 5. Verificación hecha

- **Debug y Release: 0 errores y 0 warnings** con la CLI de STM32CubeIDE.
- **Seis suites C de host aprobadas** con `python tools/build_firmware.py --test`.
  Las nuevas, en `test_medidas_adaptador.c`: `SAT` sin detector con los seis
  identificadores de rango, traducción de cada posición, posición inválida por
  los dos caminos, el umbral rango por rango, alterna contra total, RMS no
  finito, retención de 2 s y rango con datos viejos. En `test_tft_layout.c`:
  geometría del pie juntando las dos tandas de dibujo, los cinco rótulos y los
  guiones, el video inverso rojo y el sobre-rango durante un redibujado de
  página, más el presupuesto de etapa y de tick, que siguen acotados.
- **Ensayado en la placa el mismo 20/10**, con el panel conectado y la base de
  tiempo HSE: **B1, B2 y B9 aprobados**, con 0 saltos, 0 tramas faltantes y 0
  ventanas con `ADC_DISCONTINUITY`, y el indicador de rango leyendo las cinco
  posiciones de la llave y los dos casos de posición inválida. El detalle está
  en [ensayos B1, B2 y B9 con HSE](2026-10-20-ensayos-b1-b2-b9-hse.md), junto
  con el análisis de la frecuencia de muestreo efectiva que el script informaba
  mal y la corrección de la retención del sobre-rango al cambiar de rango.
- **Pendientes: B3, B4, B8 y B10.** Ninguno se corrió, y el sobre-rango no se
  vio todavía en el panel: ése es B10.
