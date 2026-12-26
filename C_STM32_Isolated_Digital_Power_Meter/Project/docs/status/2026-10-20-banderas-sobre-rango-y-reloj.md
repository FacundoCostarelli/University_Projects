# Banderas de sobre-rango y de reloj, y registro de bits — 20 de octubre de 2026

- **Autor del trabajo:** Francisco
- **Rama:** `feat/pantalla-tft` (PR #6)
- **Origen:** respuestas de Enzo a las consultas del punto 8 de
  [los pendientes](2026-10-18-pendientes-enzo-integracion-tft.md) y a las
  decisiones abiertas de la pantalla.
- **Alcance:** `telemetry.h`, `range_selector`, `main.c`, adaptador de medidas
  del display, visor de la PC y `PROTOCOL.md`.
- **Qué NO se tocó:** `telemetry.c` (ver §7), las constantes de calibración y
  los algoritmos de DSP.

Documentación relacionada:
[indicador de rango y `SAT`](2026-10-20-indicador-de-rango-y-sat.md) ·
[ensayos B1, B2 y B9 con HSE](2026-10-20-ensayos-b1-b2-b9-hse.md) ·
[protocolo](../../firmware/stm32-f446re-power-meter/PROTOCOL.md)

---

## 1. V e I en pantalla: RMS de alterna

**Decisión de Enzo.** La pantalla muestra `voltage_ac_rms_v` y
`current_ac_rms_a`, no el RMS total. Es el mismo RMS con el que la medición
calcula P, S y FP, así que en la pantalla `V · I = S` y `P / S = FP` cierran
entre sí. El total suma la continua que quede después del offset del
acondicionamiento, que no entra en las potencias: con la entrada abierta, el
ensayo 1 del selector midió 5,34 V de continua contra 0,025 V de alterna en el
rango de 10 V.

`MeasurementView` dejó de transportar los RMS totales. El visor de la PC sigue
mostrando los dos.

## 2. Sobre-rango: una bandera del firmware

Hasta hoy el adaptador del display comparaba el RMS de alterna contra el fondo
de escala del rango, con una copia propia de los fondos de escala de
`range_selector.h`. Ahora:

| | Antes | Ahora |
|---|---|---|
| Quién evalúa el umbral | `medidas_adaptador.c` | `range_selector_is_over_range()`, llamado desde `process_adc_block()` |
| Dónde viaja | no viajaba: sólo existía en la pantalla | bit 12 de `flags`, `MEAS_FLAG_VOLTAGE_OVER_RANGE` |
| Fondos de escala | duplicados en el adaptador | sólo en `range_selector`, que también arma la calibración con ellos |
| Visor | no lo mostraba | mismo aviso en el banner y la tarjeta de tensión resaltada |

- **Umbral:** RMS de alterna `≥ 0,95 · V_FS/√2` del rango activo, con `V_FS`
  el fondo de escala de pico (0,1, 1, 10, 100 y 400 V).
  `RANGE_OVER_RANGE_FRACTION` es el único lugar donde vive el 0,95.
- **Sólo con posición válida.** Con `RANGE_UNSTABLE` el bit queda en `0`, que
  no afirma que la tensión esté en rango: no se evaluó. La pantalla, sin rango
  que mostrar, deja la alarma en `SIN_DETECTOR`.
- **No es una causa de invalidez.** No activa `MEAS_FLAG_INVALID` ni invalida
  magnitudes: afirma que el rango se queda chico, y si la señal recorta lo dice
  `VOLTAGE_CLIPPED`. Tampoco es saturación del front-end: `SAT` sigue en
  guiones.
- **La pantalla conserva la retención de 2 s y su descarte al cambiar de
  rango**, sin cambios. Lo único que cambió es de dónde sale la condición.

`range_selector_get_calibration()` pasó a derivar ganancia y offset del mismo
`range_selector_full_scale_volts()` (`gain = V_FS / 1,65`, `offset = −V_FS`).
Da exactamente los mismos coeficientes que antes, incluido el modo ADC
directo (`V_FS = 1,65 V`, ganancia 1).

### Pruebas

- `test_signal_tools.c`, `check_range_over_range()`: el umbral rango por rango
  (99 % y 101 %), el caso de 10 V con los 4,29 V de B3 y los 6,72 V del límite,
  RMS no finito, y posición inválida por los tres caminos (llave al aire, dos
  contactos, antirrebote).
- `test_medidas_adaptador.c`: la alarma sale de la bandera y no de la tensión
  (1000 V sin bandera no la encienden, 0 V con bandera sí), no invalida
  magnitudes, sin rango queda en `SIN_DETECTOR`, y las pruebas de retención y
  de descarte por cambio de rango reescritas sobre la bandera.
- `test_main_window.py`: el visor muestra «sobre-rango de tensión» y resalta la
  tarjeta sólo con la bandera, sin mirar la tensión, y sigue mostrando el
  valor.

## 3. Reloj de respaldo: bit 13

`SystemClock_Config()` intenta HSE en bypass, después HSE como cristal, y si
los dos fallan cae al HSI interno. Hasta hoy esa caída era silenciosa: el
instrumento seguía midiendo con una base de tiempo de ±1 % a 25 °C, y hasta
±4 % en temperatura (hoja de datos, tabla 41, `ACC_HSI`), sin decirlo.

- **Detección.** `system_clock_runs_on_hse()` lee del RCC si `SYSCLK` sale del
  PLL y si el PLL se alimenta de HSE, en el bloque `USER CODE SysInit`, justo
  después de `SystemClock_Config()`. Se lee el registro en vez de anotarlo
  dentro de `SystemClock_Config()` porque esa función está fuera de los
  bloques `USER CODE` y CubeMX la regenera: así la bandera describe el reloj
  que quedó configurado, sea cual sea el camino que llevó ahí.
- **Bandera.** `MEAS_FLAG_CLOCK_HSI_FALLBACK` (bit 13), junto con
  `MEAS_FLAG_INVALID`, en `base_measurement_flags()`: viaja en todas las
  ventanas hasta el próximo reinicio.
- **Pantalla.** La frecuencia va a guiones: con HSI su error, de 0,5 a 2 Hz a
  50 Hz, es cincuenta veces o más la centésima que muestra. Ninguna otra magnitud se
  invalida: RMS, potencias y THD no dependen de la escala de tiempo. Como es
  una causa conocida, `MEAS_FLAG_INVALID` con ella sola tampoco cae en la
  regla de invalidez no atribuible.
- **Visor.** Banner «reloj HSI de respaldo: frecuencia no confiable (hasta
  ±4 %)» y
  la tarjeta de frecuencia resaltada, aunque la frecuencia caiga dentro del
  rango operativo.
- **Smoke test.** `board_smoke_test.py` cuenta las ventanas con el bit 13,
  como con las demás banderas.

### Pruebas

- `test_medidas_adaptador.c`, `test_frecuencia_con_reloj_de_respaldo()`: con la
  bandera la frecuencia es inválida y todo lo demás sigue valiendo, también
  con `MEAS_FLAG_INVALID` sola; sin ella la misma ventana la muestra.
- `test_tft_layout.c`, `test_frecuencia_en_guiones_con_hsi()`: de punta a punta,
  de la vista al dibujo. `50.02` no aparece en las páginas 1 y 3, la tensión y
  el THD sí, y con HSE vuelve a aparecer. La suite enlaza ahora también
  `medidas_adaptador.c`.
- `test_main_window.py`, `test_hsi_fallback_warns_about_frequency()`.

**Lo que no se puede probar en host** es la detección misma: depende de los
registros del RCC. Para verla en la placa hay que forzar la caída quitándole
al micro la señal MCO del ST-LINK en `OSC_IN` (los puentes de soldadura que la
conectan están en el manual UM1724 de la Nucleo-64), y comprobar que el smoke
test cuenta el bit 13 en todas las ventanas y que la pantalla deja la
frecuencia en guiones. Queda como ensayo pendiente.

## 4. Registro de bits

Dos bits nuevos en un día ponen a prueba la regla de la pantalla: **un bit que
el adaptador no conoce deja todas las magnitudes en guiones.** La regla sigue
igual —es la que impide mostrar números que nadie sabe si valen—, pero hasta
hoy olvidarse de registrar un bit nuevo se descubría recién en el banco, con la
pantalla entera en guiones. Ahora no compila.

| Pieza | Dónde | Qué hace |
|---|---|---|
| `MEAS_FLAG_DEFINED_MASK` | `telemetry.h` | todos los bits que el archivo define, rango incluido |
| `MEDIDAS_FLAGS_CAUSAS` | `medidas_adaptador.h` | los que invalidan alguna magnitud (antes `FLAGS_CAUSAS_CONOCIDAS`, privada del `.c`) |
| `MEDIDAS_FLAGS_REGISTRADAS` | `medidas_adaptador.h` | todos los que el adaptador interpreta: causas, `INVALID`, rango y sobre-rango (antes `FLAGS_CONOCIDAS`) |
| `_Static_assert(MEAS_FLAG_DEFINED_MASK == MEDIDAS_FLAGS_REGISTRADAS)` | `display_tft.c` | rompe el build ARM si las dos listas difieren, en cualquier sentido |
| `tests/test_telemetry_flags.py` | pytest, en `--pc-test` | lee `telemetry.h` y exige que cada `MEAS_FLAG_*` esté en la máscara, sin bits repetidos, y que la copia del adaptador, el visor y el smoke test tengan cada uno con su valor |

La prueba en Python existe porque C no permite recorrer los `#define` de un
archivo: el `_Static_assert` compara dos máscaras, y un bit definido pero
olvidado en `MEAS_FLAG_DEFINED_MASK` pasaría. Las dos defensas se verificaron en
negativo el 20/10, con cambios temporales que se revirtieron:

- Sacando `MEAS_FLAG_CLOCK_HSI_FALLBACK` de la máscara, pytest falla con
  «definidos y fuera de MEAS_FLAG_DEFINED_MASK».
- Definiendo un bit de prueba (`1UL << 14`) y sumándolo a la máscara sin
  registrarlo en el adaptador, el build ARM falla en `display_tft.c` con
  «static assertion failed: hay bits de flags definidos en telemetry.h que el
  adaptador de la pantalla no registra».

**Al agregar un bit:** definirlo en `telemetry.h` y sumarlo a
`MEAS_FLAG_DEFINED_MASK`; duplicarlo en `medidas_adaptador.h` y sumarlo a
`MEDIDAS_FLAGS_REGISTRADAS` (y a `MEDIDAS_FLAGS_CAUSAS` si invalida algo);
agregar su `_Static_assert` de valor en `display_tft.c`; agregarlo al visor
(`protocol.py`) y a la tabla `MEAS_FLAGS` de `board_smoke_test.py`, y
documentarlo en `PROTOCOL.md`. Si falta cualquiera de los pasos de código,
falla el build o falla pytest.

`test_medidas_adaptador.c` suma `test_registro_de_bits()`: recorre los 32 bits
uno por uno y verifica que cada bit fuera del registro deje todas las
magnitudes en guiones y que ninguno registrado se lleve la tensión salvo los
que afectan a ese canal.

## 5. `range_id` con posición inválida

**Decisión de Enzo: queda como está**, sin reservar un valor para «sin
posición», y se documenta su semántica: **`range_id` es el rango cuya
calibración se aplicó, y `RANGE_UNSTABLE` dice si corresponde a una posición
leída.** Está en `telemetry.h` y en `PROTOCOL.md`.

Al documentarla apareció un caso en que el código no la cumplía:

| Paso | Llave | `active_range` del selector | Calibración cargada | `range_id` transmitido |
|---|---|---|---|---|
| 1 | 100 V, aceptada | 100 V | 100 V | 4 |
| 2 | abierta, < 100 ms | 100 V | 100 V | 4 |
| 3 | abierta, ≥ 100 ms | **10 V** (respaldo) | **100 V** | antes **3**, ahora **4** |

`handle_open_circuit()` pasa `active_range` al respaldo de 10 V a los 100 ms,
pero `poll_range_selector()` sólo recarga la calibración cuando se acepta una
posición. `base_measurement_flags()` codificaba `range_selector_get_active()`,
así que en el paso 3 transmitía 10 V mientras los números seguían calculados
con la ganancia de 100 V. Consultado con Francisco, se eligió el cambio más
chico que hace cierta la semántica: **`main.c` transmite el rango aplicado**
(`applied_voltage_range`, que antes era una variable local estática de
`poll_range_selector()` y ahora es del archivo).

- Con posición válida no cambia nada: el rango aceptado y el aplicado son el
  mismo. La pantalla, que sólo muestra el rango con posición válida, y el
  sobre-rango, que sólo se evalúa con posición válida, no se ven afectados.
- Lo que cambia es la llave abierta después de haber estado en otro rango que
  no sea 10 V: el visor, que ajusta la escala del gráfico según `range_id`, ya
  no salta a 10 V con números calculados en 100 V.
- Con la llave abierta desde el arranque se sigue transmitiendo `3`, que es lo
  que registró el ensayo 1 de la
  [verificación del selector](2026-10-19-verificacion-selector-rango.md).

**Sin prueba de host:** `main.c` no compila fuera del ARM. Queda como ensayo
en placa, con `board_smoke_test.py`: llave en 100 V, abrirla más de 100 ms y
comprobar que los bits 8..10 siguen en `4` con el bit 11 encendido.

## 6. `CALIBRATION_IDENTITY`: qué afirma

**Decisión de Enzo: el bit no cambia** —ni nombre, ni valor, ni cuándo se
activa— y se documenta lo que significa: **«calibración no validada para el
rango activo»**. El nombre quedó de antes del selector, cuando el canal de
tensión estaba de verdad en identidad; hoy trabaja con la ganancia nominal del
rango (`V_FS / 1,65 V`, 6,06 para 10 V), que sale del divisor de diseño y no
está verificada contra el Fluke 435-II.

- Documentado en `telemetry.h`, en `CALIBRATION_VALIDATED` de `main.c`, en
  `MED_CAL_PEND` de `medidas.h`, en el encabezado del adaptador y en
  `PROTOCOL.md`.
- La pantalla no cambia: sigue mostrando `CAL:PEND`, que ya decía eso.
- El visor sí cambia el texto de la advertencia: decía «calibración en
  identidad», que con la ganancia nominal cargada es falso, y ahora dice
  «calibración no validada para el rango activo».
- **La calibración por rango queda como tarea aparte** en los pendientes de
  Enzo, igual que la del canal de corriente: ver los puntos 8.2 y 8.3 de
  [los pendientes](2026-10-18-pendientes-enzo-integracion-tft.md).

## 7. Repositorio

- **`telemetry.c` no se tocó.** B2 dio 0 saltos con la pantalla acotada, y
  B1, B2 y B9 con HSE también. Encadenar la transmisión desde la interrupción
  (`telemetry_poll()` al final de `telemetry_uart_tx_complete()`) queda como
  mejora futura, anotada en el punto 7 de los pendientes de Enzo.
- **`.settings/language.settings.xml` dejó de versionarse.** CubeIDE lo
  reescribe al compilar con el `env-hash` del entorno del compilador de cada
  PC, así que cada máquina lo dejaba modificado y había que ocultarlo con
  `skip-worktree`. Se sacó del índice, se agregó al `.gitignore` y se quitó la
  marca local. Al traer este cambio, Git borra la copia local del archivo;
  CubeIDE lo vuelve a generar en la próxima compilación.
- **ClickUp:** la lista de tareas de la pantalla para actualizar está en
  [`docs/audits/2026-10-20-clickup-pendiente.md`](../audits/2026-10-20-clickup-pendiente.md).
  No se aplicó nada en el tablero.
- **La corrección de Enzo del 19/10** (tensión sin nada conectado y bias de
  `PA0`) no estaba subida a ninguna rama al integrar `main` el 20/10: el merge
  no trajo nada nuevo y todo lo de arriba se hizo sin ella. Queda anotada como
  pendiente de integrar en los pendientes de Enzo. *04/11: cerrado; fue sólo el
  cambio de `R7` a 5k6, en el hardware, ya contemplado en la predicción de M2.*

## 8. Verificación

En cada uno de los commits de este trabajo:

- **Debug y Release: 0 errores y 0 warnings** con la CLI de STM32CubeIDE.
- **Seis suites C de host aprobadas** (`python tools/build_firmware.py --test`).
- **pytest:** 113 pruebas del visor, más 9 del estimador de fs y 5 del
  registro de bits (`--pc-test`).

**Pendiente en placa**, nada de esto se ensayó todavía con hardware:

1. Sobre-rango con el generador (B10): el pie en rojo y el mismo aviso en el
   visor. El criterio se corrigió el 21/10: con el generador directo al pin,
   pasar a `D6` con la señal alta no apaga el rojo
   ([§5](2026-10-21-ensayos-b1-120s-range-id-y-transporte.md#5-criterio-de-b10-corregido)).
2. Caída al HSI: quitar la señal MCO en `OSC_IN` y comprobar el bit 13 y la
   frecuencia en guiones.
3. `range_id` con la llave abierta después de estar en 100 V: tiene que seguir
   en `4` con el bit 11 encendido. **Aprobado el 21/10**: `flags=0x80000CF8`,
   `RANGE_UNSTABLE` en 29 de 50 ventanas y `Vdc=−37,87`, que es la
   calibración de 100 V
   ([ensayos del 21/10](2026-10-21-ensayos-b1-120s-range-id-y-transporte.md)).
