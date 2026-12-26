# Calibración por rango y compensación de retardo — plan de implementación

> **Para agentes:** SUB-SKILL REQUERIDA: usar `subagent-driven-development`
> (recomendado) o `executing-plans` para implementarlo tarea por tarea. Los
> pasos usan casillas (`- [ ]`) para el seguimiento. Cada tarea sigue
> `test-driven-development`, y ninguna se da por terminada sin
> `verification-before-completion` (build 0/0 y todas las pruebas).

**Objetivo:** que el firmware aplique coeficientes calibrados **por rango**
leídos de un `CalibrationRecord`, con la calibración nominal como respaldo,
que `CALIBRATION_IDENTITY` y `PHASE_UNCALIBRATED` se decidan por el rango
activo, y que `CURRENT_CHANNEL_DELAY_US` se aplique de verdad en la medición;
y que los tres protocolos de Enzo carguen sus resultados por ese camino.

**Arquitectura:** el registro pasa a la versión 2, con una tabla de
coeficientes por `VoltageRangeId` y otra por `CurrentRangeId`, más máscaras
de «validado» por rango. Un módulo nuevo, `calibration_table`, deserializa
el registro, lo valida contra la calibración nominal y responde, para el
rango aplicado, qué coeficientes usar y qué banderas encender. El retardo se
compensa con un filtro de retardo fraccionario (sinc enventanado) sobre el
canal de corriente y un retardo entero igual en el de tensión, sólo en las
ventanas físicas que alimentan P, Q1, N, D y THD.

**Tecnologías:** C11 con HAL y CMSIS-DSP (`arm_dot_prod_f32`, ya incluida),
pruebas de host con GCC (`tools/build_firmware.py --test`), Python 3 y
pytest para el generador del registro y los scripts de banco.

**Especificación:** no hay una aparte. Este plan parte del
[punto 9 de los pendientes](../../status/2026-10-18-pendientes-enzo-integracion-tft.md#9-choques-entre-los-protocolos-de-calibración-y-el-firmware)
(los tres choques y la respuesta de Enzo del 21/10), de la decisión del 20/10
sobre `CALIBRATION_IDENTITY` (punto 8.2 del mismo documento) y de los
protocolos de [tensión](../../calibration/protocolo-calibracion-canal-tension.md),
[corriente](../../calibration/protocolo-calibracion-canal-corriente.md) y
[desfasaje](../../calibration/protocolo-calibracion-desfase-angular.md). La
sección «Diseño» de abajo hace de especificación.

**Revisión del 24/10:** incorpora las respuestas de Enzo a P1–P5 (ver
[«Respuestas de Enzo»](#respuestas-de-enzo-del-2410)) y lo que piden los
issues [#8](https://github.com/ebelmonteutn/power-meter/issues/8),
[#9](https://github.com/ebelmonteutn/power-meter/issues/9),
[#10](https://github.com/ebelmonteutn/power-meter/issues/10) y
[#12](https://github.com/ebelmonteutn/power-meter/issues/12) (ver
[«Relación con los issues»](#relación-con-los-issues)). Cambios de diseño:
fase sólo en 100 V y 220 V (D1, D2), límite de offset por reposo implícito
(D2), dos ventanas de ganancia de corriente hasta medir `U11A` (D2, D3),
líneas de retardo que se reinician con cada discontinuidad (D4), contrato de
los coeficientes (D7) y umbral de sobre-rango con la calibración aplicada
(D8, tarea 2b). Se suman las mediciones de banco M1 y M2 (tarea 8).

**Estado al 29/10:** el PR #11 se integró en `feat/pantalla-tft` el 26/10
(`b5650e7`) y llega a `main` con el PR #6. Las tareas 1 a 7 están hechas. De
la 8, **P1 a P4 quedaron aprobadas en placa el 26/10** ([estado](../../status/2026-10-24-calibracion-por-rango.md))
y **M1 y M2 siguen pendientes**. El registro compilado sigue vacío.

## Restricciones globales

- Código en inglés; documentación y comentarios en español.
- Estilo C de `AGENTS.md`: Allman, `snake_case`, `UPPER_CASE` para macros y
  enums, `PascalCase` para tipos, Doxygen `/*! @brief */` en cada archivo y
  cada declaración, guardas `POWERMETER_PATH_FILE_H_`, variables al
  principio de la función, sin números mágicos, funciones de menos de 40
  líneas, sin memoria dinámica y sin variables globales nuevas (el estado
  vive en `static` de `main.c`, como `signal_processor`).
- La aplicación no llama a `arm_*`: lo hace `fractional_delay.c`, como wrapper DSP.
- `MEAS_FLAG_*` no cambia de significado ni de posición. **Este plan no
  agrega bits.** Si alguna tarea terminara necesitando uno, va a
  `MEAS_FLAG_DEFINED_MASK` y a `MEDIDAS_FLAGS_REGISTRADAS`, o el build falla.
- `CALIBRATION_IDENTITY` (bit 3) significa «calibración no validada para el
  rango activo» (decisión de Enzo del 20/10). `PHASE_UNCALIBRATED` (bit 4)
  sigue siendo la negación de `Q_sign_valid`.
- Con el registro vacío o rechazado, el firmware se comporta **igual que
  hoy**: los mismos coeficientes nominales y las mismas banderas. Se comprueba
  con las pruebas existentes sin modificarlas.
- Ningún coeficiente medido, ni valor inventado que lo parezca, entra en
  `docs/calibration/` ni en `Core/`. Los registros de ejemplo de las pruebas
  viven en `firmware/stm32-f446re-power-meter/tests/fixtures/` y se llaman `ejemplo`.
  Así se evita repetir lo de `fb29dd6`, revertido en `e5c6d55`.
- Debug y Release 0 errores y 0 warnings con `python tools/build_firmware.py --build`.

## Diseño

### D1. Registro v2

`CALIBRATION_RECORD_FORMAT_VERSION` pasa a 2. Nunca se persistió un registro
v1, porque no hay backend de Flash (F05), así que la v1 se rechaza con
`CALIBRATION_RECORD_UNSUPPORTED_VERSION` y no hace falta migrarla.

```c
#define CALIBRATION_VOLTAGE_RANGE_COUNT 6U /*!< VoltageRangeId 0..5 */
#define CALIBRATION_CURRENT_RANGE_COUNT 5U /*!< CurrentRangeId 0..4 */

typedef struct
{
  Calibration voltage[CALIBRATION_VOLTAGE_RANGE_COUNT];
  Calibration current[CALIBRATION_CURRENT_RANGE_COUNT];
  float phase_delay_us[CALIBRATION_VOLTAGE_RANGE_COUNT];
  float reference_voltage;
  uint32_t current_range_id;       /*!< Sensor instalado. */
  uint32_t voltage_validated_mask; /*!< Bit k: VoltageRangeId k validado. */
  uint32_t current_validated_mask; /*!< Bit k: CurrentRangeId k validado. */
  uint32_t phase_validated_mask;   /*!< Bit k: fase validada en el rango k. */
} CalibrationRecord;
```

Carga útil: 6·8 + 5·8 + 6·4 + 4 + 4·4 = **132 bytes**, todo little-endian.
`CALIBRATION_RECORD_FLAG_*` y el campo `flags` desaparecen: las máscaras los
reemplazan.

- **La fase va por rango de tensión.** El retardo del canal de tensión
  depende de la toma del divisor: la de 220 V pasa por 30 MΩ y cualquier
  capacidad parásita de pocos pF da constantes de tiempo de decenas de µs,
  del orden del desfasaje que se quiere corregir. `phase_delay_us[k]` es el
  retardo de la corriente respecto de la tensión **con el sensor
  `current_range_id` y la toma k**.
- **La fase sólo se calibra en 100 V y 220 V** (respuesta P3): 220 V para la
  red del hospital y 100 V para equipos de 110 V y ensayos con variac a
  tensión reducida. En 0,1, 1 y 10 V la potencia se calcula y se muestra,
  pero sin compensación de retardo y con `PHASE_UNCALIBRATED` siempre
  encendido. El arreglo conserva los seis slots para que el índice siga
  coincidiendo con `VoltageRangeId`; los de 0 a 3 no se validan nunca.
- **`ADC_DIRECT` (slot 0) y `CURRENT_RANGE_UNCONFIGURED` (slot 0) no se
  validan nunca:** sus bits tienen que estar en 0. Existen para que el
  índice coincida con el identificador.

### D2. Reglas de validez (`calibration_record_check_limits`)

Se conservan las reglas que Enzo agregó en `main`, adaptadas:
`current_range_id` en 1..4, `reference_voltage` en 3,0..3,6 V y máscaras sin
bits fuera de lo definido: `0x3E` para tensión, `0x1E` para corriente y
**`0x30` para fase** (sólo `VOLTAGE_RANGE_100V` y `VOLTAGE_RANGE_220VRMS`,
por P3). Se suman cuatro:

1. Un bit de fase sólo puede estar encendido si también están validados la
   tensión de ese rango **y** la corriente de `current_range_id`.
2. Para cada slot **validado**:
   - **ganancia de tensión** dentro de ±10 % de la nominal (`V_FS/1,65`);
   - **ganancia de corriente** dentro de alguna de las dos ventanas de D3
     mientras no se conozca `G_U11` (P1), y de una sola después de M1;
   - **offset** tal que el reposo implícito `V_rep = −offset/gain` quede en
     **1,65 V ± 0,2475 V** (±15 % de la semiexcursión del ADC), en los dos
     canales. Escrito así no depende de la ganancia ni del rango, y es lo
     que mide el banco (`offset = −m·V_reposo`). Ver la justificación abajo.
3. `|phase_delay_us| ≤ FRACTIONAL_DELAY_MAX_US` (500 µs) en los slots con
   fase validada.
4. Valores finitos en todos los slots, validados o no.

`CalibrationLimits` pasa a tener, por slot, ventanas de ganancia
(`CalibrationGainWindow { float minimum; float maximum; }`, dos por slot de
corriente y una por slot de tensión, la segunda vacía), la ventana de reposo
(`minimum_rest_v`, `maximum_rest_v`) y `maximum_abs_phase_delay_us`. Los
construye `calibration_table` a partir de la nominal, así
`calibration_record.c` sigue sin depender de `range_selector`.

**P2 resuelto: `R7` pasó de 4k7 a 5k6.** La fórmula del
[diagnóstico del 17/10](../../audits/2026-10-17-diagnostico-offset-level-shifter-r01.md)
(§3.2) da

`V_TP3 = V_A·[1 − k·(R7 + R8)(R9 + R10)/(R6·R12)]` y `V_PA0 = V_sh + 13,0·V_TP3`,

con `V_A = 0,7588 V`, `k` el producto de las `K3` de `U3` y `U5` y `V_sh` el
reposo del desplazador `U7A` (nominal `Vcc_3/2`). Subir `R7` **baja** `PA0`,
que es lo que hacía falta: el cambio de Enzo coincide con el primer remedio
del §3.4 del diagnóstico. (El §1 del diagnóstico dice que los presets
quedaron «en 0 Ω» y el §3.4 sugiere poner una resistencia en paralelo con
`R7`, lo que subiría `PA0`. Con la fórmula, el tope que baja `PA0` es el de
**máxima** resistencia, y así debe leerse esa medición.)

Tomando la medición del 17/10 en el tope (2,5333 V) para calibrar el `k`
desconocido, el cambio multiplica `(R7 + R8)` por `(5,6 + R8)/(4,7 + R8)`:

| `R8` máx. | `V_sh` | `PA0` mínimo con `R7` = 5k6 | `R8` para 1,650 V |
|---|---|---|---|
| 3k3 (BOM) | 1,650 V | 1,523 V | 3,19 kΩ (97 % del recorrido) |
| 3k3 (BOM) | 1,5525 V (como `U11A`) | 1,534 V | 3,20 kΩ (97 %) |
| 5k (diagnóstico) | 1,650 V | 1,700 V | no se alcanza (+50 mV) |
| 5k (diagnóstico) | 1,5525 V | 1,709 V | no se alcanza (+59 mV) |

Es una predicción, no una medición. Vale si `R9` y `R10` siguen como el
17/10. **El valor de `R9` no hace falta:** entra sólo en `(R9 + R10)`, que
es el mismo antes y después y se cancela. Lo que sí hace falta es
confirmar que `R9` **no** se tocó, que `R10` está donde estaba el 17/10 y si
`R8` es de 3k3, como dice la BOM, o de 5k, como dice el diagnóstico. Hay un
punto que no cierra con la regla de oro HT-06 del protocolo de tensión:
**`R10` a mitad de recorrido multiplica `(R9 + R10)` por 0,8**, más de lo
que gana el cambio de `R7`, y `PA0` volvería a saturar. Con `R7` = 5k6, el
cero sólo se alcanza con `R10` cerca del tope que baja `PA0`. Lo verifica M2
(tarea 8). Como `R10` es también el ajuste de ganancia del canal (la
ganancia de alterna va con `R9 + R10`), dejarlo en un tope puede correr la
ganancia respecto de la nominal más allá del ±10 % de la regla 2. M2 la
mide además con el generador; si no entra, se revisa el límite antes del
banco, y no se carga un coeficiente que el firmware rechazaría.

**El límite de offset.** El reposo predicho (1,52–1,71 V) cae dentro de
±10 % (±165 mV), pero hay dos medidas que no: el 19/10, `PA0` tenía 1,8177 V
de media
([informe del Dual ADC](../../validation/adc-simultaneous-acquisition-report.md),
§5.1, +10,2 %), y no se sabe si eso fue antes o después del cambio de `R7`.
`PA1` está en 1,5525 V (−5,9 %). Por eso el límite pasa a ±15 % (±247,5 mV).
Sigue detectando lo que tiene que detectar: un offset con el signo
invertido cae a ±200 %, y uno en mV en lugar de V, más lejos todavía. La
propuesta de 140 bytes con `V_reposo` por canal **ya no hace falta**: el
reposo está implícito en el par (`gain`, `offset`), y la carga útil queda en
132 bytes.

El costo de aceptar un reposo descentrado es que reduce la excursión útil,
y con eso el aviso de sobre-rango llegaría tarde: con `V_rep` = 1,818 V el
ADC recorta al 89,8 % del fondo de escala, antes del 95 % del bit 12. D8 lo
corrige. Aun así, el protocolo pide centrar con `R8` a
**|V_rep − 1,65| ≤ 82,5 mV** (±5 %) cuando se pueda, para no perder rango.

### D3. Qué coeficientes se aplican y qué banderas se encienden

Para el rango aplicado `r` (`applied_voltage_range`) y el sensor `s`
(`record.current_range_id`, o `CURRENT_RANGE_100A_1V` sin registro válido):

| Situación | Tensión | Corriente | `CALIBRATION_IDENTITY` | Retardo aplicado | `PHASE_UNCALIBRATED` |
|---|---|---|---|---|---|
| Registro ausente o rechazado | nominal de `r` | nominal de `s` | encendido | ninguno (bypass) | encendido |
| Válido, `r` sin validar | nominal de `r` | según su bit | encendido | ninguno | encendido |
| Válido, `s` sin validar | según su bit | nominal de `s` | encendido | ninguno | encendido |
| Válido, `r` y `s` validados, fase de `r` sin validar | medida | medida | **apagado** | ninguno | encendido |
| Válido, todo validado | medida | medida | apagado | `phase_delay_us[r]` | **apagado** |

- **Nunca se mezcla:** un slot sin su bit usa la nominal aunque el registro
  traiga números.
- **El retardo sólo se aplica con la fase validada.** Mientras tanto el
  procesador queda en bypass, idéntico a hoy. Así no se mide Q1 con un
  retardo que nadie verificó. En 0,1, 1 y 10 V eso es permanente (D1).
- Cambiar de rango cambia las tres cosas a la vez, en el mismo punto de
  `poll_range_selector()` donde hoy se carga la ganancia, y reinicia el
  procesador (ver D4).

**Nominal de corriente (P1):** para `CURRENT_RANGE_100A_1V`, la ganancia
sería `(100 A / 1 V) / G_U11` y el offset `−ganancia · 1,65 V`. Enzo no sabe
si `U11A` se retrabajó, y **en el repositorio no hay constancia**: el
esquema y la BOM de R01 siguen con `R_F2` = 25k y `R_G2` = 2k, y no hay BOM
as-built ni registro del rework. Hay dos indicios, ninguno concluyente:

- El 17/10, `PA1` en reposo daba 1,5525 V. Con la red de `U11A` del esquema,
  el reposo es `13,5·Vcc_3/27 = Vcc_3/2`. Con ganancia unitaria y la misma
  red sería `Vcc_3/27 ≈ 0,12 V`. Un rework a ganancia unitaria que conservara
  el reposo cerca de 1,65 V habría tenido que cambiar también
  `R_IN2`/`R_REF2`.
- El 19/10, la captura con AFE `capture_sine_afe_1v_seno50hz_20261019_191419`
  saturó `PA1` contra los dos rieles (0 y 4087 cuentas) con 3,29 V pico a
  pico. No está documentado qué señal entró por `J19`.

Los dos apuntan a ×13,5, pero el rework pudo ser posterior. Así que:

- La nominal de corriente **sigue en identidad** (`1,0`, `−1,65`), como hoy.
  `CURRENT_NOMINAL_AFE_GAIN` queda sin definir, con `TODO(M1)`, y una prueba
  fija la identidad vigente.
- El slot de corriente validado se acepta si su ganancia cae en alguna de
  dos ventanas, ±10 % alrededor de cada hipótesis (la tolerancia de la
  pinza entra con margen):

  | Hipótesis | Ganancia AC neta de `U11A` | Ganancia nominal | Ventana aceptada |
  |---|---|---|---|
  | Sin rework (`R_F2`/`R_G2` = 25k/2k) | 13,5 × 26/27 = 13,0 (×13,5 sin el divisor) | 7,41–7,69 A/V | **6,67–8,46 A/V** |
  | Rework a ganancia unitaria | 26/27 = 0,963 (×1 si se cambió el divisor) | 100–103,8 A/V | **90,0–114,2 A/V** |

  Una ganancia entre 8,46 y 90 A/V no corresponde a ninguna y se rechaza, y
  también la identidad (1,0 A/V): un slot de corriente **validado** nunca
  puede llevar la nominal vigente. Para los otros sensores de
  `CurrentRangeId` (60, 50 y 30 A/1 V) las ventanas se escalan con la
  corriente nominal: `(I_nom / 1 V) / G`, con las mismas dos hipótesis.
- La medición rápida M1 (tarea 8) determina `G_U11`. Después, en un commit
  chico, se borra la ventana que no corresponde y se fija
  `CURRENT_NOMINAL_AFE_GAIN`. A partir de ese commit la nominal de corriente
  deja de ser identidad y la lectura sin registro pasa a estar en amperes,
  con `CAL:PEND`. Es un cambio deliberado del «igual que hoy», que va con
  su propia prueba.
- **Si M1 da ×13,5, hay una decisión de Enzo, no un impedimento.** Con
  ×13,5 el canal recorta a unos 8 A RMS (con el reposo de 1,5525 V,
  `1,5525/(0,13·√2)` = 8,4 A), pero cada cuenta del ADC vale 6,2 mA, contra
  84 mA con ×1. Para equipos médicos de menos de 8 A eso da trece veces más
  resolución, y el ruido de cuantización deja de pesar en corrientes de
  décimas de ampere. Las dos opciones:

  | Opción | Rango | Resolución por cuenta | Qué implica |
  |---|---|---|---|
  | Mantener ×13,5 | hasta unos 8 A RMS | 6,2 mA | Los puntos del #9 se limitan a ≤ 8 A (por ejemplo 0,5, 1, 2, 4, 6 y 8 A); sin cambios en la placa |
  | Retrabajar `U11A` a ×1 | hasta 100 A RMS | 84 mA | Cambiar `R_F2`/`R_G2` **y** la red de reposo (`R_IN2`/`R_REF2`), porque con ganancia unitaria y la misma red el reposo cae a unos 0,12 V; los puntos del #9 quedan como están |

  El firmware no cambia con ninguna de las dos: sólo se borra la ventana que
  no corresponde. Conviene decidirlo antes del banco con el Fluke, porque
  fija los puntos de la planilla de corriente.

### D4. Retardo fraccionario

- **Convención de signo:** `phase_delay_us = d > 0` significa que la
  corriente llega al ADC `d` µs **tarde** respecto de la tensión. El
  `temporal_skew_us` de `acquire_signals.py` tiene el signo opuesto (con la
  corriente retrasada da negativo; ver `test_analyze_dataset_known_skew`),
  así que **`d = −temporal_skew_us`**. Es la trampa más probable del plan y
  la fijan pruebas de los dos lados.
- **Filtro:** la corriente pasa por un FIR de `FRACTIONAL_DELAY_TAPS = 63`
  coeficientes: un sinc centrado en `(63−1)/2 − d·fs`, con ventana Blackman y
  normalizado a ganancia 1 en continua. La tensión pasa por un retardo entero
  puro de 31 muestras, que es exacto. Por cálculo, con |d| ≤ 300 µs y de 50
  Hz a 2,5 kHz, el error es de 0,004 % en magnitud y 0,001° en fase. Una
  interpolación lineal perdería 19 % a 2 kHz, lo que arruinaría la THD de
  corriente, y por eso se descarta.
- **Implementación:** con un buffer de 2·63 muestras (cada muestra se escribe
  en `i` y en `i+63`), cada salida es un `arm_dot_prod_f32` contiguo de 63
  elementos, la única función CMSIS que hace falta y que ya está en el
  proyecto. Son unas 630 k MAC/s a 10 kS/s.
- **Dónde se aplica:** sólo a las muestras que se escriben en
  `physical_windows` (P, S, FP, Q1, N, D, THD). Los acumuladores RMS trabajan
  sobre los códigos crudos y sus valores no cambian; lo único que cambia es
  que no reciben las muestras del cebado (ver abajo). En bypass no hay cebado
  y las ventanas son bit a bit las de hoy.
- **Cebado:** después de `signal_processor_init()`, de
  `signal_processor_reset()` y de cargar un retardo nuevo, las primeras 62
  muestras llenan las líneas de retardo y **no entran ni en la ventana de
  potencia ni en los acumuladores RMS**. Las dos ventanas arrancan en la
  muestra 62 y terminan en la misma muestra. La primera ventana empieza con
  el filtro en régimen. A cambio, la primera ventana tras un reset o un
  cambio de rango, RMS y de potencia, tarda 6,2 ms más; los valores RMS no
  cambian.
- **Por qué el cebado también frena el RMS (24/10, corrección del plan):**
  `process_adc_block()` publica una medición sólo si la ventana RMS y la de
  potencia terminan **en el mismo bloque de 128 muestras**. La versión
  anterior de este punto cebaba sólo la ventana de potencia, y eso corría las
  dos ventanas 62 muestras **para siempre**, no sólo en la primera: la RMS
  terminaba en la muestra 2000·k y la de potencia en 2000·k + 62. Caen en el
  mismo bloque sólo si `((2000·k − 1) mod 128) + 62 ≤ 127`, es decir en
  k = 2, 4, 5 y 7 de cada ocho ventanas (el patrón se repite cada 8, porque
  8 · 2000 = 125 · 128). En las otras cuatro, cada resultado se toma y se
  descarta sin publicarse: con el retardo activo se perdería la mitad de las
  mediciones. **No «simplificar» el cebado dejando el RMS sin frenar:** lo
  fija la prueba de alineación de la tarea 4, que recorre 16 ventanas en
  bloques de 128 muestras, con y sin retardo, y con un reset en el medio.
- **Corrimiento de 31 muestras entre ventanas (revisión de la tarea 4,
  24/10).** Las dos ventanas terminan en la misma muestra de **entrada**,
  pero la de potencia cubre muestras crudas 31 anteriores (el retardo entero
  de la tensión, 3,1 ms): su inicio va 3,1 ms detrás del de la RMS, y un
  recorte en las últimas 31 muestras de una ventana entra en la potencia de
  la siguiente, que se publica sin esa bandera. Es de la misma familia que
  H03 (issue #12, asignación de saturación en los límites de ventana), y se
  resuelve con él; sólo ocurre con la fase validada.
- **Discontinuidades (issue #12).** Un FIR de 63 coeficientes mezcla 6,2 ms
  de historia. Si sobreviviera a un hueco, la primera salida combinaría
  muestras de antes y de después: exactamente lo que el #12 prohíbe
  («ninguna ventana combina muestras de períodos separados»).
  `main.c` ya llama a `signal_processor_reset()` cuando detecta
  `ADC_DISCONTINUITY` (línea 228), así que basta con que el reset vacíe y
  vuelva a cebar **las dos** líneas de retardo. Lo fija una prueba de la
  tarea 4. Si el #12 agrega otros caminos de descarte, cada uno tiene que
  pasar por ese reset.
  **Salvedad (29/10): mientras no se corrija H04, el reset no cae en el
  hueco.** `main.c` lo dispara cuando ve que cambió el contador global de
  overruns, al procesar el bloque siguiente, y si había bloques en cola ese
  bloque es anterior al hueco. Con la cola de 3 bloques, un descarte por cola
  llena deja siempre al menos dos encolados. La ventana nueva y las líneas
  del filtro juntan entonces esos bloques con los posteriores: la ventana
  sale con `ADC_DISCONTINUITY`, pero mezcla períodos. La prueba de la tarea 4
  llama al reset justo en el hueco y no cubre cuándo lo llama `main.c`. Se
  corrige con H04, en el [#12](https://github.com/ebelmonteutn/power-meter/issues/12).
- **Límite:** `|d| ≤ FRACTIONAL_DELAY_MAX_US = 500 µs` (5 muestras). Fuera de
  eso, la carga se rechaza y se queda en bypass. El protocolo espera de 110 a
  195 µs.
- **Lo que esto no corrige:** el desfasaje de la pinza no es un retardo puro
  (adelanto de fase de un transformador). Calibrado a 50 Hz, corrige la
  fundamental, que es lo que valida la Etapa B. **En las armónicas la
  compensación no queda validada**, y así debe decirlo el informe.

### D5. De dónde sale el registro

No hay backend de Flash (F05) y no es razonable escribirlo antes del 30/11.
El registro se **compila dentro del firmware**:
`tools/generate_calibration_data.py` toma un JSON de coeficientes y genera
`Core/Src/calibration_data.c` con los bytes serializados y su CRC-32. En el
arranque, `calibration_table_init()` hace con esos bytes lo mismo que haría
con una página de Flash: deserializa, verifica CRC, versión y límites y, si
algo falla, cae a la nominal. Cuando exista F05, sólo cambia de dónde vienen
los bytes.

- Recalibrar es regenerar, compilar y grabar. El JSON de cada calibración se
  versiona en `docs/calibration/datos/` con enlace a su informe, y el commit
  que lo agrega es la trazabilidad.
- El `calibration_data.c` inicial lleva **cero bytes**. Con eso el firmware
  queda exactamente igual que hoy.
- **P5 resuelto:** Enzo está de acuerdo con recalibrar regrabando el
  firmware hasta que haya Flash. El issue #9 pide «mantener documentada la
  persistencia Flash como pendiente»: lo hace el documento de estado de la
  tarea 7, que deja F05 abierto.

### D6. Qué cambia en la pantalla y en el visor

- **Pantalla:** el código no cambia. `CAL:PEND`/`CAL:OK` ya sigue al bit 3 y
  el signo de Q ya sigue al bit 4. Lo que cambia es el comportamiento: con un
  registro que valide sólo 10 V y el sensor (con una ganancia de corriente
  dentro de una de las ventanas de D3), `CAL:OK` aparece en `D5` y vuelve a
  `CAL:PEND` en `D6`. `test_medidas_adaptador.c` suma ese caso con las dos
  banderas.
- **Visor:** el texto del bit 3 pasa a «calibración no validada para el rango
  activo (tensión o sensor de corriente)», con su prueba. No se agregan bits:
  el visor no sabe cuál de los dos canales falta, y la pantalla tampoco.
  **P4 resuelto:** a Enzo le alcanza con un solo indicador para los dos
  canales. No se agrega ningún bit.
- **`acquire_signals.py`:** el resumen suma
  `current_channel_delay_us = −temporal_skew_us`, que es el valor a cargar
  en el JSON, para que nadie haga la cuenta del signo a mano.

### D7. Contrato de los coeficientes (issues #8, #9 y #10)

Los issues proponen `V = gain·adc_rms_counts + offset`, y aclaran que, si el
firmware usa otra representación, el modelo se adapta al contrato real y se
documenta. El contrato real es este:

- **Punto de aplicación:** cada muestra, antes del RMS. La entrada es la
  tensión en el pin, `v_pin = código · ADC_REFERENCE_VOLTAGE / 4095`, en V.
  La salida es `x = gain · v_pin + offset`. `apply_result_calibration()` hace
  la misma cuenta en forma algebraica sobre los acumuladores, y P, Q1, N, D
  y THD usan la ventana física ya calibrada.
- **Unidades:** tensión, `gain` en V/V y `offset` en V; corriente, `gain`
  en A/V y `offset` en A. Nunca cuentas.
- **Qué mide el banco:** `gain = m_k` (pendiente de la recta referencia
  contra `v_pin` RMS de alterna) y `offset = −m_k · V_reposo`. `b_k` no se
  carga (HT-02). La sensibilidad nominal de 0,01 V/A de la pinza **no** es la
  ganancia: lo dice el #9, y por eso existe M1.
- **Equivalencias con los nombres de los issues:**

  | En los issues | En este plan |
  |---|---|
  | `CALIBRATION_VALIDATED`, `CALIBRATION_RECORD_FLAG_VALIDATED` «desactivados hasta aprobar» | Bits de `voltage_validated_mask` y `current_validated_mask` en 0 en el registro vacío; `validado: true` en el JSON sólo con el informe aprobado |
  | `CALIBRATION_RECORD_FLAG_PHASE_CALIBRATED` | Bits 4 y 5 de `phase_validated_mask` |
  | `#define CURRENT_CHANNEL_DELAY_US` y `record.phase_offset_us` (#10) | `tension.100V.phase_delay_us` y `tension.220V.phase_delay_us` del JSON; la macro desaparece en la tarea 5 |
  | Límites de `calibration_record_check_limits()` (#9) | D2 |

- **Informes:** el campo `informe` del JSON apunta a los nombres que fijan
  los issues: `docs/calibration/voltage-channel-calibration-report.md`
  (#8), `current-channel-calibration-report.md` (#9) y
  `phase-compensation-report.md` (#10). El generador rechaza un JSON con
  `validado: true` cuyo `informe` no exista en el repositorio.

### D8. Umbral de sobre-rango con la calibración aplicada

Hoy el bit 12 se enciende con `RMS_AC ≥ 0,95 · V_FS/√2`, con el `V_FS`
nominal. Eso supone el reposo en 1,65 V y la ganancia nominal. Con
coeficientes calibrados deja de valer de dos maneras: un reposo descentrado
recorta antes de un lado (D2), y una ganancia medida un 8 % menor que la
nominal hace que el ADC recorte al 92 % del fondo de escala nominal, antes
de que llegue el aviso. Las dos cosas las admiten los límites de D2.

Por eso el umbral se calcula con la calibración aplicada:

`V_rep = −offset/gain`, `margen = min(V_rep, ADC_REFERENCE_VOLTAGE − V_rep)`,
`umbral = 0,95 · |gain| · margen / √2`.

Con la nominal (`gain = V_FS/1,65`, `offset = −V_FS`) da `V_rep` = 1,65 V,
`margen` = 1,65 V y `umbral = 0,95 · V_FS/√2`, es decir, **lo de hoy**, salvo
el redondeo de `float` (las pruebas existentes de sobre-rango no se tocan y
tienen que seguir pasando). Con `V_rep` = 1,818 V, el aviso pasa a
0,95 · 0,898 del FS, antes del recorte. No cambia el significado del bit ni se agregan bits. Lo implementa
la tarea 2b.

## Foco de revisión

1. **El signo del retardo.** Si `d` y `temporal_skew_us` se confunden, la
   compensación duplica el error en vez de anularlo. Las pruebas de la tarea
   4, con `d = ±150 µs`, deben bajar el error de P a FP 0,5 de unos ±8 % a
   menos de 0,05 %, y las de la tarea 6 fijan `−skew`.
2. **El cambio de rango a mitad de ventana.** Coeficientes, retardo y
   banderas cambian juntos, y la ventana que estaba en curso se descarta.
   Una ventana no puede mezclar la ganancia de un rango con las banderas de
   otro. Prueba en la tarea 5.
3. **Un registro con números en un slot sin su bit.** Tiene que dar la
   nominal, no los números. Prueba en la tarea 2.
4. **Registro vacío.** Con cero bytes, banderas y coeficientes idénticos a
   los de hoy. Lo cubren las pruebas existentes de `test_signal_tools.c` y
   `test_medidas_adaptador.c`, que **no se modifican**.
5. **Fase validada con la tensión o la corriente sin validar.** El registro
   se rechaza entero (D2, regla 1), no se aplica a medias. Prueba en la
   tarea 1.
6. **Fase validada en 0,1, 1 o 10 V.** Se rechaza el registro entero (máscara
   `0x30`). Prueba en la tarea 1.
7. **Sobre-rango con reposo descentrado.** Con la nominal, el umbral es el de
   hoy; con `V_rep` lejos de 1,65 V, el aviso llega antes del recorte. Prueba
   en la tarea 2b.
8. **Hueco en la adquisición con el retardo activo.** Ninguna salida del FIR
   mezcla muestras de antes y después de una discontinuidad. Prueba en la
   tarea 4. Vale si el reset cae en el hueco; mientras no se corrija H04,
   con bloques en cola cae antes (ver D4 y el #12).

---

### Tarea 1: registro v2

**Archivos:**
- Modificar: `firmware/stm32-f446re-power-meter/Core/Inc/calibration_record.h`, `Core/Src/calibration_record.c`
- Pruebas: `firmware/stm32-f446re-power-meter/tests/test_calibration_record.c`

**Interfaces:**
- Produce: `CalibrationRecord` y `CalibrationLimits` de D1 y D2;
  `CALIBRATION_VOLTAGE_RANGE_COUNT`, `CALIBRATION_CURRENT_RANGE_COUNT`,
  `CALIBRATION_RECORD_PAYLOAD_SIZE = 132U`,
  `CALIBRATION_RECORD_FORMAT_VERSION = 2U`; las tres funciones públicas
  conservan su firma.

- [x] **Paso 1: pruebas que fallan.** `reference_values()` arma un registro
  con los cinco rangos de tensión y `CURRENT_RANGE_100A_1V` validados y la
  fase de 100 V y 220 V validada. Las tensiones llevan la nominal de cada
  rango con un corrimiento chico (+2 % en la ganancia, reposo en 1,66 V). La
  corriente lleva `gain = 7,5 A/V` y `offset = −7,5 · 1,60`, dentro de la
  ventana ×13,5: **la identidad (`1,0`, `−1,65`) no entra en ninguna ventana,
  y un slot de corriente validado con ella se rechaza**. Los retardos son
  +150 µs en 100 V y +180 µs en 220 V. Los límites los arma la prueba
  misma con los valores de D2, porque `calibration_table` todavía no existe.
  Casos:
  - ida y vuelta bit a bit;
  - tamaño serializado de `8 + 132 + 4`;
  - un buffer v1 da `UNSUPPORTED_VERSION`;
  - bit 0 en `voltage_validated_mask` da `OUT_OF_LIMITS`;
  - bit 0 en `current_validated_mask` da `OUT_OF_LIMITS`;
  - bit de fase en el rango 5 con `voltage_validated_mask` sin el bit 5 da `OUT_OF_LIMITS`;
  - bit de fase con el sensor sin validar da `OUT_OF_LIMITS`;
  - bit de fase en el rango 3 (10 V), con tensión y sensor validados, da `OUT_OF_LIMITS` (máscara `0x30`);
  - ganancia validada fuera de límites da `OUT_OF_LIMITS`;
  - ganancia fuera de límites en un slot **no** validado da `OK`;
  - corriente validada con 7,7 A/V y con 104 A/V da `OK`; con 40 A/V y con la identidad (1,0 A/V) da `OUT_OF_LIMITS`;
  - la identidad en el slot de corriente **sin validar** da `OK` (es lo que trae el registro cuando sólo se calibra tensión);
  - reposo implícito `−offset/gain` de 1,40 V o de 1,90 V da `OUT_OF_LIMITS`; de 1,818 V y de 1,5525 V da `OK`;
  - `phase_delay_us = 600` en 220 V, con fase validada, da `OUT_OF_LIMITS`;
  - un NaN en un slot no validado da `NON_FINITE`;
  - se conservan las tres pruebas de Enzo (`current_range_id = 99`,
    `reference_voltage = 2.5`, bits ajenos en las máscaras).
- [x] **Paso 2:** `python tools/build_firmware.py --test`. Se espera que `test_calibration_record` falle.
- [x] **Paso 3:** implementar, con la serialización en el orden de campos de D1. Un auxiliar por máscara mantiene `check_limits` por debajo de 40 líneas.
- [x] **Paso 4:** `--test`. Se espera `test_calibration_record: APROBADO`, y las otras cinco suites también.
- [x] **Paso 5:** commit `feat(calibracion): registro v2 con coeficientes por rango`.

### Tarea 2: `calibration_table` (nominal, carga y consulta)

**Archivos:**
- Crear: `Core/Inc/calibration_table.h`, `Core/Src/calibration_table.c`, `Core/Inc/calibration_data.h`, `Core/Src/calibration_data.c` (cero bytes)
- Crear: `firmware/stm32-f446re-power-meter/tests/test_calibration_table.c`; enganchar la suite en `tools/build_firmware.py` con `calibration_table.c`, `calibration_record.c` y `range_selector.c`
- Agregar los `.c` nuevos al proyecto CubeIDE si no se toman solos de `Core/Src` (verificar con `--build`)

**Interfaces:**
- Consume: tarea 1; `range_selector_get_calibration()` y `range_selector_full_scale_volts()` como fuente de la nominal de tensión.
- Produce:
  ```c
  typedef struct
  {
    CalibrationRecord record;        /*!< Registro aceptado o nominal. */
    CalibrationRecordStatus status;  /*!< Resultado de la carga. */
  } CalibrationTable;

  void calibration_table_init(CalibrationTable *table,
                              const uint8_t *data, uint32_t size);
  void calibration_table_nominal(CalibrationRecord *record);
  void calibration_table_limits(CalibrationLimits *limits);
  bool calibration_table_voltage(const CalibrationTable *table,
                                 VoltageRangeId range, Calibration *out);
  bool calibration_table_current(const CalibrationTable *table,
                                 Calibration *out);
  bool calibration_table_phase_delay_us(const CalibrationTable *table,
                                        VoltageRangeId range, float *delay_us);
  uint32_t calibration_table_flags(const CalibrationTable *table,
                                   VoltageRangeId range);
  void calibration_data_get(const uint8_t **data, uint32_t *size);
  ```
  Las funciones `bool` devuelven `true` sólo si el slot está validado; `out`
  recibe siempre algo utilizable, el medido o el nominal. `calibration_table_flags`
  devuelve `MEAS_FLAG_CALIBRATION_IDENTITY` y `MEAS_FLAG_PHASE_UNCALIBRATED`
  (cada uno con `MEAS_FLAG_INVALID`) según la tabla de D3.
  La nominal de corriente queda en `{1.0f, -1.65f}` con `TODO(M1)`, y
  `calibration_table_limits` arma las dos ventanas de corriente de D3 y la
  ventana de reposo de D2.

- [x] **Paso 1: pruebas que fallan.**
  - Con `size = 0`: `status != OK`; los seis rangos devuelven `false` y la nominal; `flags` da los bits 3 y 4 con `INVALID` en los seis.
  - La nominal de cada rango es igual a lo que fija `test_signal_tools.c` (mismos decimales).
  - Un registro con sólo 10 V y 100 A validados (corriente en 7,5 A/V): 10 V da `true` y la medida; 100 V da `false` y la **nominal**, aunque el slot traiga números; la corriente da `true` y 7,5 A/V en los dos rangos. `flags(10V)` deja el bit 4 y no el 3; `flags(100V)`, los dos.
  - Con 100 V, 100 A y la fase de 100 V validados: `flags(100V) == 0`, y `phase_delay_us(100V)` da `true` y el valor; `flags(10V)` sigue con el bit 4 aunque 10 V esté validado.
  - La nominal de corriente es `{1.0f, -1.65f}` (fija el valor vigente hasta M1).
  - Un registro con el CRC alterado da la nominal en todo.
  - Los límites que arma `calibration_table_limits` aceptan la nominal de cada rango **de tensión** con margen y rechazan +11 %. En corriente aceptan 7,5 y 101 A/V, rechazan 40 A/V y **rechazan la nominal vigente (identidad)**: la nominal de corriente es un respaldo sin escala, no una calibración posible.
- [x] **Paso 2:** `--test`. Se espera que la suite nueva no compile o falle.
- [x] **Paso 3:** implementar.
- [x] **Paso 4:** `--test` con siete suites aprobadas y `--build` 0/0.
- [x] **Paso 5:** commit `feat(calibracion): tabla por rango con nominal de respaldo`.

### Tarea 2b: umbral de sobre-rango con la calibración aplicada (D8)

**Archivos:**
- Modificar: `Core/Inc/range_selector.h`, `Core/Src/range_selector.c`
- Pruebas: casos nuevos en `tests/test_signal_tools.c` (los de sobre-rango existentes, líneas 509–522, **no se modifican**)

**Interfaces:**
- Produce:
  ```c
  bool range_selector_is_over_range_calibrated(const RangeSelector *selector,
                                               float ac_rms_volts,
                                               const Calibration *calibration,
                                               float reference_voltage);
  ```
  `range_selector_is_over_range()` conserva su firma y llama a la nueva con
  la nominal del rango activo y `ADC_REFERENCE_VOLTAGE`. Con `gain` no
  finito o nulo, o con `V_rep` fuera de `(0, reference_voltage)`, devuelve
  `true`: si no se puede calcular el margen, se avisa.

- [x] **Paso 1: pruebas que fallan.**
  - Con la nominal de cada rango, el umbral nuevo coincide con `0,95·V_FS/√2` con tolerancia relativa de 1e-6.
  - 10 V con `V_rep` = 1,818 V (`gain = 10/1,65`, `offset = −gain·1,818`): `false` a 0,99 de `0,95·gain·1,482/√2` y `true` a 1,01.
  - Lo mismo con `V_rep` = 1,5525 V (margen del lado de abajo).
  - Ganancia un 8 % menor que la nominal: el aviso llega antes que con la nominal.
  - `gain = 0` o NaN da `true`.
- [x] **Paso 2:** `--test`. Se espera que `test_signal_tools` no compile.
- [x] **Paso 3:** implementar. La función tiene menos de 40 líneas.
- [x] **Paso 4:** `--test`, con todas las suites aprobadas y las pruebas viejas de sobre-rango sin cambios.
- [x] **Paso 5:** commit `feat(rango): umbral de sobre-rango con la calibracion aplicada`.

### Tarea 3: generador del registro

**Archivos:**
- Crear: `tools/generate_calibration_data.py`, `tools/tests/test_generate_calibration_data.py` (enganchar a `--pc-test`)
- Crear: `firmware/stm32-f446re-power-meter/tests/fixtures/calibracion_ejemplo.json`, `tests/fixtures/calibration_record_ejemplo.h` (generado), con valores redondos marcados en el propio JSON como `"origen": "ejemplo de prueba, no medido"`, que respetan los límites de D2: tensiones con la nominal, corriente `100A_1V` en 7,5 A/V con reposo de 1,65 V, y fase validada sólo en 100 V
- Crear: `tests/fixtures/calibracion_ejemplo.md`, el «informe» al que apunta el JSON de ejemplo: dice que es un ejemplo de prueba y que no proviene de ninguna medición. Sin ese archivo, el generador rechazaría el fixture (D7)

**Interfaces:**
- Consume: el formato binario de la tarea 1.
- Produce: `python tools/generate_calibration_data.py <coeficientes.json> --salida <archivo.c|archivo.h>`. El JSON tiene `informe` (ruta del informe), `fecha`, `current_range_id`, `reference_voltage`, `tension.{0V1,1V,10V,100V,220V}.{gain,offset,validado,phase_delay_us,fase_validada}` y `corriente.{100A_1V,...}.{gain,offset,validado}`. Los slots ausentes van con la nominal y sin validar.

- [x] **Paso 1: pruebas que fallan (pytest).**
  - El CRC de `b"123456789"` es `0xCBF43926`.
  - El largo es 144.
  - Los offsets de cada campo coinciden con D1.
  - Falta `informe` → error.
  - `validado: true` con un `informe` que no existe en el repositorio → error (D7).
  - `fase_validada` sin `validado` → error, antes de compilar.
  - `fase_validada` en `0V1`, `1V` o `10V` → error (D1).
  - Reposo implícito fuera de 1,65 ± 0,2475 V o ganancia de corriente fuera de las dos ventanas → error, con el mismo criterio que D2, para que no se entere recién el firmware.
  - El `.c` generado contiene `calibration_data_get`.
- [x] **Paso 2: prueba cruzada en C.** En `test_calibration_table.c`, cargar `calibration_record_ejemplo.h` con `calibration_table_init()` y verificar `status == OK` y los valores del JSON. Esto prueba que Python y C serializan igual.
- [x] **Paso 3:** implementar y regenerar el fixture.
- [x] **Paso 4:** `--pc-test` y `--test` aprobados.
- [x] **Paso 5:** commit `feat(calibracion): generador del registro desde JSON`.

### Tarea 4: retardo fraccionario

**Archivos:**
- Crear: `Core/Inc/fractional_delay.h`, `Core/Src/fractional_delay.c`
- Modificar: `Core/Inc/signal_processor.h`, `Core/Src/signal_processor.c`
- Pruebas: `tests/test_fractional_delay.c` (suite nueva) y casos nuevos en `tests/test_signal_tools.c`

**Interfaces:**
- Produce:
  ```c
  #define FRACTIONAL_DELAY_TAPS   63U
  #define FRACTIONAL_DELAY_MAX_US 500.0f
  typedef struct { float coefficients[FRACTIONAL_DELAY_TAPS];
                   float history[2U * FRACTIONAL_DELAY_TAPS];
                   uint32_t position; uint32_t primed; } FractionalDelay;
  bool fractional_delay_init(FractionalDelay *line, float delay_samples);
  bool fractional_delay_init_integer(FractionalDelay *line);   /* 31 muestras */
  bool fractional_delay_process(FractionalDelay *line, float in, float *out);
  void fractional_delay_reset(FractionalDelay *line);
  bool signal_processor_set_current_delay_us(SignalProcessor *processor,
                                             float delay_us, bool enabled);
  ```
  `process` devuelve `false` mientras se ceba (62 muestras). Con
  `enabled = false`, el procesador queda en bypass. `SignalProcessor` suma
  `FractionalDelay voltage_delay, current_delay; bool delay_enabled;`.

- [x] **Paso 1: pruebas que fallan (`test_fractional_delay.c`).**
  - Para `d ∈ {−300, −150, −37,5, 0, 37,5, 150, 300}` µs y senos de 50, 150, 500, 1000, 2000 y 2500 Hz: |error de magnitud| ≤ 0,01 % y |error de fase| ≤ 0,005°, medidos con `fit` de 3 parámetros sobre la salida en régimen contra el seno ideal retrasado `31 − d·fs` muestras.
  - En 50 Hz, ≤ 0,002°.
  - La suma de coeficientes es 1 ± 1e-6.
  - `init` con 600 µs o NaN devuelve `false`.
  - `process` devuelve `false` 62 veces y después `true`.
  - `reset` vuelve a cebar.
- [x] **Paso 2: pruebas que fallan (`test_signal_tools.c`).**
  - Tensión de 220 V y corriente de 10 A a FP 0,5 inductivo, con la corriente retrasada artificialmente `+150 µs` (2,7° a 50 Hz). Sin compensar, el error de P es de −8,3 % (`cos 62,7° / cos 60° − 1`); la prueba lo afirma como línea base. Con `set_current_delay_us(+150, true)`, |e_P| ≤ 0,05 % y |e_Q1| ≤ 0,1 %.
  - Con `−150 µs` y la corriente adelantada, lo mismo.
  - Con el signo invertido a propósito, el error se duplica (la prueba lo afirma, para que nadie lo «arregle» cambiando el test).
  - Con `enabled = false`, la ventana física es bit a bit la de hoy.
  - Después de `signal_processor_reset()`, la primera ventana **RMS y de potencia** sale 62 muestras más tarde, y las dos terminan en la misma muestra (el mismo `completion_offset`).
  - **Alineación por bloques (D4):** alimentar el procesador en bloques de 128 muestras, como `process_adc_block()`, durante al menos 16 ventanas (dos vueltas del patrón de 8), con el retardo en bypass y con +150 µs. En cada bloque, `signal_processor_process_interleaved()` informa la ventana RMS si y sólo si `signal_processor_take_power_quality()` informa la de potencia. A mitad de la corrida, un `signal_processor_reset()` como el de una discontinuidad, y la alineación se mantiene después. Con el cebado sólo en la ventana de potencia, esta prueba falla en la primera ventana.
  - **Discontinuidad (#12):** con el retardo activo, alimentar un seno, llamar a `signal_processor_reset()` y seguir con un seno de otra fase. Las muestras de la primera ventana posterior tienen que ser idénticas a las de un procesador nuevo alimentado sólo con el segundo seno; ninguna depende de las anteriores al reset.
- [x] **Paso 3:** implementar. El diseño del sinc va en `fractional_delay_init` (una vez, con `sinf` y `cosf`); `process` usa `arm_dot_prod_f32` sobre la mitad contigua del buffer doble.
- [x] **Paso 4:** `--test` con todas las suites aprobadas y `--build` 0/0. Anotar el tiempo de `process_adc_block` antes y después, que tiene que seguir por debajo de 5 ms por bloque (README). **Sin placa no se midió (24/10).** Estimación: con el retardo activo son dos productos de 63 términos por par, unos 16 000 MAC por bloque de 128; a unos 2 ciclos por MAC en el M4 a 84 MHz, del orden de 0,4 ms. Con el registro vacío el retardo queda en bypass y no corre. La medición queda en la P3 de la tarea 8. La RAM estática sube 1,5 KB (las dos líneas). **Medido en la P3 (26/10):** 1,39 a 3,11 ms por bloque para todo `process_adc_block()` con el retardo activo, por debajo de 5 ms. El «antes» no se midió: sin la misma medición en bypass no se separa el costo del filtro de los 0,4 ms estimados (pendiente opcional, en el [estado del 24/10](../../status/2026-10-24-calibracion-por-rango.md#pendiente)).
- [x] **Paso 5:** commit `feat(dsp): compensacion de retardo fraccionario entre canales`.

### Tarea 5: integración en `main.c`

**Archivos:**
- Modificar: `Core/Src/main.c` (dentro de USER CODE), `Core/Inc/telemetry.h` (sólo comentarios del bit 3 y del 4), `firmware/stm32-f446re-power-meter/PROTOCOL.md` si describe esos bits
- Pruebas: `tests/test_medidas_adaptador.c` (caso de D6)

**Interfaces:**
- Consume: tareas 2, 2b y 4.
- Cambia: se eliminan `CALIBRATION_VALIDATED`, `PHASE_CALIBRATED`, `CURRENT_CAL_GAIN`, `CURRENT_CAL_OFFSET`, `CURRENT_CHANNEL_DELAY_US` y `(void)CURRENT_CHANNEL_DELAY_US`. `base_measurement_flags()` usa `calibration_table_flags(&calibration_table, applied_voltage_range)`. Una función nueva, `apply_range_calibration(VoltageRangeId range)`, carga tensión, corriente y retardo y reinicia el procesador; la llaman la inicialización y `poll_range_selector()`. El bit 12 pasa a `range_selector_is_over_range_calibrated()` con la calibración de tensión que se aplicó en esa ventana, la misma que fijó `apply_range_calibration()`.

- [x] **Paso 1: prueba que falla.** En `test_medidas_adaptador.c`: flags con el bit 3 apagado y el 4 encendido dan `MED_CAL_OK` y `q_con_signo == false`; con los dos apagados, `q_con_signo == true`.
- [x] **Paso 2:** implementar `apply_range_calibration()` y reemplazar las macros.
- [x] **Paso 3:** `--all`. Se espera build 0/0, todas las suites C y todo pytest aprobados, y `grep -n "CALIBRATION_VALIDATED\|PHASE_CALIBRATED\|CURRENT_CHANNEL_DELAY_US" Core/` sin resultados de código.
- [x] **Paso 4:** commit `feat(medidas): calibracion y retardo segun el rango aplicado`.

### Tarea 6: visor y `acquire_signals.py`

**Archivos:**
- Modificar: `software/uart_adc_viewer/adc_viewer/main_window.py` (texto del bit 3), `software/acquire_signals.py` (resumen)
- Pruebas: `software/uart_adc_viewer/tests/test_main_window.py` y `software/uart_adc_viewer/tests/test_acquire_signals.py`
- Modificar también: `firmware/stm32-f446re-power-meter/PROTOCOL.md`, fila del bit 3, con el mismo texto

- [x] **Paso 1: pruebas que fallan.**
  - El texto del bit 3 es «calibración no validada para el rango activo (tensión o sensor de corriente)».
  - `analyze_dataset` con la corriente retrasada una muestra da `temporal_skew_us ≈ −100` y `current_channel_delay_us ≈ +100`.
- [x] **Paso 2:** implementar, también la línea en la consola.
- [x] **Paso 3:** `--pc-test` aprobado.
- [x] **Paso 4:** commit `feat(visor): retardo a cargar con su signo y texto de calibracion`.

### Tarea 7: corrección de los tres protocolos y sincronización documental

**Archivos:**
- Modificar: `docs/calibration/protocolo-calibracion-canal-tension.md` §1, §5 (paso 6) y §8; `protocolo-calibracion-canal-corriente.md` §7; `protocolo-calibracion-desfase-angular.md` §2.1, §3 y §4.2
- Crear: `docs/calibration/datos/README.md` (formato del JSON, una línea por calibración, sin datos)
- Modificar: `docs/status/2026-10-18-pendientes-enzo-integracion-tft.md` (punto 9 como resuelto, con enlaces), `AGENTS.md`, `README.md`, y un documento de estado nuevo `docs/status/AAAA-MM-DD-calibracion-por-rango.md`

Qué cambia en cada protocolo. **El procedimiento de banco no se toca**; los cambios marcan como supersedido lo anterior, no lo borran:

- **Tensión §8:** en lugar de editar un `switch`, se cargan `gain = m_k`,
  `offset = −m_k · V_reposo` y `validado = true` de cada escala en el JSON,
  se genera `calibration_data.c`, se compila y se graba, y se verifica en la
  pantalla que `CAL:OK` aparece **sólo** en las escalas cargadas. El paso de
  `#define CALIBRATION_VALIDATED 1U` queda supersedido: la validación es por
  escala y la decide el registro. Se aclara que `b_k` no se carga (es una
  métrica de calidad, HT-02) y que la escala de 0,1 V se valida aunque la de
  1 V no, y viceversa. El contrato de D7 (punto de aplicación y unidades) se
  copia al protocolo y al informe del #8.
- **Tensión §4 (presets):** `R7` = 5k6 desde el rework de Enzo; la
  contingencia de 2,533 V queda supersedida y se reemplaza por el resultado
  de M2. La regla de oro HT-06 («`R10` a mitad de recorrido») se revisa con
  M2: con `R7` = 5k6 el cero sólo se alcanza con `R10` cerca del tope que
  baja `PA0` (D2). Se agrega la meta de centrado |V_rep − 1,65| ≤ 82,5 mV y
  el límite de aceptación de ±247,5 mV.
- **Corriente §7:** lo mismo con `corriente.100A_1V`. Las macros
  `CURRENT_CAL_*` y `record.flags |= ...` quedan supersedidas. **§2 y §4:**
  la advertencia de `U11A` (HC-01) se reemplaza por el resultado de M1 y
  por la opción que elija Enzo (D3): con ×13,5, puntos de ensayo hasta 8 A
  RMS y 6,2 mA por cuenta; con `U11A` retrabajada a ×1, los puntos hasta
  100 A del #9.
- **Desfasaje:** el retardo se carga en `tension.<escala>.phase_delay_us`
  con **`d = −Δt_script`**, el valor que ya imprime `acquire_signals.py` como
  `current_channel_delay_us`. La Etapa A se hace **en 220 V y en 100 V** (P3;
  100 V con variac), porque el retardo depende de la toma (D1). En 0,1, 1 y
  10 V no se calibra la fase. La Etapa B se corre con `fase_validada = true`
  sólo en un firmware de prueba y queda en el JSON definitivo sólo si pasa,
  con el criterio del #10: **|e_P| < 1 % a FP 0,5** frente al Fluke 435-II,
  además de FP ≈ 1. §4.2 deja de pedir implementar el filtro: ya existe. Se
  agrega la limitación de D4 sobre las armónicas, y la separación entre el
  aporte de `U7B`/`U11B` (MCP6022) y el de la pinza que pide el #10 queda
  como parte del informe, no del firmware: el firmware corrige el retardo
  total a 50 Hz.
- **Nombres de los informes:** los de D7, que son los que piden los issues.

- [x] **Paso 1:** editar los tres protocolos y crear `datos/README.md`.
- [x] **Paso 2:** revisar enlaces y que ningún documento vigente siga pidiendo `#define CALIBRATION_VALIDATED 1U`: `grep -rn "CALIBRATION_VALIDATED  *1U\|PHASE_CALIBRATED  *1U" docs README.md AGENTS.md` sólo debe encontrar menciones marcadas como supersedidas.
- [x] **Paso 3:** commit `docs(calibracion): protocolos cargan por rango a traves del registro`.

### Tarea 8: verificación en placa (sin Fluke)

Esto lo hace Francisco con la NUCLEO, el AFE y el generador. No hace falta
el banco. **Se graba sólo firmware generado con el fixture de ejemplo o con
el registro vacío, nunca con el ejemplo marcado como calibración real.**

| # | Firmware | Montaje | Criterio |
|---|---|---|---|
| P1 *(aprobada 26/10)* | registro vacío | B1 de 120 s con `D5` a `GND` | Igual que la B1 del 21/10: 0 saltos y 0 inválidas. `flags` con los mismos bits 3, 4 y 31 que antes. Pantalla con `CAL:PEND`. Sin regresión de tiempo de bloque. *(26/10, sin TFT ni AFE: 120,01 s, 9374 `MSG_SAMPLES`, 599 `MSG_POWER_MEASUREMENTS`, 0 inválidas, 0 saltos, 0 `ADC_DISCONTINUITY`, fs = 9999,74 ± 0,03 Hz, `flags = 0x800003F8`).* |
| P2 *(aprobada 26/10)* | ejemplo `tests/fixtures/calibracion_ejemplo_p2.json`: sólo 10 V y 100 A validados; 10 V **con la nominal**, y 100 A con 7,5 A/V y reposo de 1,65 V (ventana ×13,5; la identidad se rechazaría) | llave `D5` → `D6` → `D5`, con una señal del generador en `PA1` | Bit 3 apagado en `D5` y encendido en `D6`; `CAL:OK`/`CAL:PEND` acompaña; `range_id` correcto. **La tensión no cambia** respecto del firmware sin registro (misma ganancia). **La corriente sí:** pasa de volts en el pin a 7,5 veces ese valor, en las dos posiciones de la llave, porque el sensor está validado independientemente de la escala. *(26/10: `D5` `flags=0x800003F0`, bit 3=0, `Vrms=3,698 V`, `Irms=6,108 A` [×7,5 vs `0,815 A`]; `D6` `flags=0x800004F8`, bit 3=1, `range_id=4`, `Vrms=36,951 V`, `Irms=6,114 A`; vuelta a `D5` `flags=0x800003F0`, `Irms=6,113 A`; el barrido, sin señal: sólo continua en los pines. Con senoidal de 50 Hz y 3 Vpp, `Irms-AC` pasó de `1,0550 A` a `7,9083 A` [×7,50], pero esos valores son de las corridas de la P3, en `D6` y con su registro, que tiene el mismo slot de 7,5 A/V; ver el [estado del 24/10](../../status/2026-10-24-calibracion-por-rango.md#verificación)).* |
| P3 *(aprobada 26/10)* | ejemplo `tests/fixtures/calibracion_ejemplo.json`: 100 V con la nominal, 100 A con 7,5 A/V, fase de 100 V validada y `phase_delay_us = +100` (también valida 10 V, que no cambia el criterio) | la misma señal del generador **directo** en `PA0` y `PA1` (con una T), 50 Hz, llave en `D6` (100 V) | Sin retardo, FP ≈ 1 y Q1 ≈ 0. Con +100 µs, Q1/S = sin(1,8°) = 0,0314 ± 0,002 y FP = 0,9995. Con −100 µs, el signo de Q1 se invierte. Como la señal entra directo al pin, la escala sólo cambia la ganancia y Q1/S no depende de ella; por eso se puede usar la de 100 V, que es donde se permite la fase (D1). Con el retardo activo, medir el tiempo de `process_adc_block` (tiene que seguir por debajo de 5 ms; la estimación es de unos 0,4 ms). *(26/10, 50 Hz 3 Vpp en `PA0`+`PA1`, `D6`: sin retardo `PF=1,0000`, `Q1=−0,0014 var`; con `+100 µs` `flags=0x00000400`, `PF=0,99943`, `Q1=−15,862 var`, `|Q1|/S=0,03137`; con `−100 µs` `PF=0,99942`, `Q1=+15,885 var`, `Q1/S=+0,03139`. Signos esperados: sin retardo real entre canales, +100 µs adelanta la corriente 100 µs, la carga queda capacitiva y Q1 sale negativo; −100 µs la atrasa y Q1 sale positivo. FP queda 8 y 9·10⁻⁵ por debajo de cos 1,8° = 0,99951, sin que cambie Q1/S. `process_adc_block` entre 1,39 y 3,11 ms < 5 ms: total del bloque con `DWT->CYCCNT`, sin anotar si fue Debug o Release, y no se puede recuperar (04/11); en Release cumple igual, porque Release es más rápido que Debug o es el 3,11 ms medido; el margen en Debug con el retardo activo se mide con la instrumentación permanente del #12; por el código, el máximo es el bloque que cierra la ventana; sin medición en bypass, el costo del filtro no se separa).* |
| P4 *(aprobada 26/10)* | registro con el CRC roto a mano | cualquiera | Arranca con la nominal y `CAL:PEND` en todas las escalas. *(26/10: CRC de P2 alterado `0x8F` → `0x00`; en `D5` cayó a la nominal con `flags=0x800003F8`, bit 3=1 e `Irms=0,816 A` en identidad).* |

**Mediciones rápidas de banco (sin Fluke), antes de las planillas de
calibración.** Pendientes al 29/10. Las dos se hacen con el firmware actual, con la nominal de
corriente en identidad, que muestra en pantalla y en el visor el RMS de
alterna de `PA1` en volts. Se anotan en el documento de estado de la tarea
7, con fecha, posición de los presets y el valor de `Vcc_3` medido con
multímetro.

| # | Qué determina | Montaje | Cómo se lee | Criterio |
|---|---|---|---|---|
| M1 | `G_U11` (P1) | **Principal, sin red ni pinza:** la pinza desconectada y el generador en `J19`, 50 mV RMS senoidal a 50 Hz, sin offset. Se mide la amplitud del generador con el multímetro en `J19`. **Verificación opcional, con la pinza:** carga resistiva conocida a 220 V (por ejemplo 100 W, unos 0,45 A) a través de un **adaptador separador de línea**, con la pinza abrazando el conductor del adaptador y pasándolo 10 veces (`N·I` ≈ 4,5 A). **Nunca se abre un cable** para separar los conductores. No pasar de 5 A·vuelta hasta conocer la ganancia (protocolo de corriente, §2). | Con el generador: `G_U11 = V_PA1,ac / V_J19`. Con la carga: `G_U11 = V_PA1,ac / (0,01 V/A · N · I)`, con `I` medida con multímetro o estimada con `P/V` | Con el generador, ×13,0 da unos 0,65 V RMS (0,92 V pico, sin recortar sobre 1,55 V) y ×0,963, unos 48 mV. Con la carga, 0,585 V contra 43 mV. **G de 11 a 16: sin rework. G de 0,8 a 1,2: con rework a ganancia unitaria. Otro valor: parar y revisar el montaje.** Entre hipótesis hay un factor de 13,5, así que un error del 20 % en la amplitud no cambia la conclusión. El generador mide sólo la ganancia del AFE; la verificación con la carga suma la pinza. |
| M2 | Reposo de `PA0` con `R7` = 5k6 (P2) | AFE alimentado, bornera de tensión `J18` en cortocircuito, sin señal, en cada posición de la llave (`D2`, `D4`, `D5`, `D6` y `D7`). | Media de CH0 en el visor (cuentas · 3,3/4095) y multímetro en el pin `A0` de la NUCLEO. Se anotan `R8` y `R10` (vueltas desde un tope) y `PA1` en reposo. **Primero se mide sin tocar los presets**, que siguen como el 17/10: unos 1,52 V indican `R8` de 3k3, y unos 1,70 V, `R8` de 5k (segunda respuesta de Enzo). Recién después se centra con `R8`. | `V_rep` dentro de 1,65 ± 0,2475 V (límite de D2); meta, ±82,5 mV. Si con `R8` en el tope no se llega a la meta, anotar el valor y si `R10` está en el tope que baja `PA0`. Fuera del límite: no se carga ningún coeficiente de tensión, y se revisa D2. **Ganancia:** con los presets ya fijos, el generador en `J18` (50 Hz, alrededor del 50 % del fondo de escala de 1 V o de 10 V) tiene que dar una lectura dentro de ±10 % de la nominal. |

> El protocolo de tensión manda medir en `J15.1`, pero en la netlist del
> 05/09 `J15.1` es `Vcc_3`, no `PA0`. Por eso M2 mide en el pin `A0` de la
> NUCLEO. Enzo no sabe cuál es el pin de `J15` (24/10): se determina con el
> multímetro en continuidad entre `J15` y la salida del canal de tensión,
> con el AFE sin alimentación, la próxima vez que esté a mano, y con eso se
> corrige el protocolo.

## Respuestas de Enzo del 24/10

Las preguntas del 21/10 se conservan, con la respuesta y dónde impacta.

| # | Pregunta (21/10) | Respuesta de Enzo | Qué cambia en el plan |
|---|---|---|---|
| P1 | ¿`U11A` está retrabajada a ganancia unitaria? | No sabe. | No se supone: la nominal de corriente sigue en identidad, el slot validado se acepta en dos ventanas (6,67–8,46 y 90,0–114,2 A/V) y M1 la determina, con el generador en `J19`. En el repositorio no hay constancia del rework; los indicios del 17/10 y del 19/10 apuntan a ×13,5. Si se confirma, Enzo elige entre mantenerla (hasta 8 A, más resolución) o retrabajar para llegar a 100 A (D3). |
| P2 | ¿Rework de `R7`/`R9` o tope de 2,533 V? | `R7` pasó de 4k7 a 5k6. | Reposo predicho entre 1,52 y 1,71 V, límite de offset por reposo implícito en 1,65 ± 0,2475 V, sin campo `V_reposo` (132 bytes), umbral de sobre-rango con la calibración aplicada (D2, D8) y M2 para medirlo. `R9` no hace falta saberlo, pero sí que no se tocó, dónde está `R10` y si `R8` es de 3k3 o de 5k. |
| P3 | ¿En qué escalas se mide potencia? | En varias, a nuestro criterio. La fase se calibra en 220 V (red del hospital) y en 100 V (equipos de 110 V y variac). En 0,1, 1 y 10 V no se calibra, y queda `PHASE_UNCALIBRATED`. | Máscara de fase `0x30` (D1, D2); Etapa A y B en 220 V y 100 V (tarea 7); P3 de placa en 100 V (tarea 8). |
| P4 | ¿Alcanza con un bit de calibración para los dos canales? | Sí. | Sin bits nuevos (D6). |
| P5 | ¿Recalibrar regenerando y grabando hasta F05? | De acuerdo. | D5 sin cambios; F05 queda abierto en el estado (tarea 7). |

**Queda por confirmar con Enzo (no bloquea la implementación):** que `R9`
no se tocó, dónde quedó `R10` después del cambio de `R7`, el valor real de
`R8` (3k3 en la BOM, 5k en el diagnóstico) y el pin de `J15` donde sale
`PA0`. Lo resuelven M2 y una foto de la placa.

### Segunda respuesta de Enzo (24/10)

| Tema | Respuesta | Qué implica |
|---|---|---|
| `R9`, `R8` y `R10` | `R9` quedó como estaba; `R8` y `R10` siguen como el 17/10. El valor de `R8` (3k3 o 5k) sigue sin confirmar. | **Vale la predicción del reposo de `PA0` de D2**, tomando «como el 17/10» como el estado final de ese día: los dos presets en el tope donde se midieron 2,533 V. Con `R7` = 5k6, el reposo tiene que estar en **unos 1,52 V si `R8` es de 3k3** (1,523 a 1,534 V según el reposo de `U7A`), o en **unos 1,70 V si es de 5k** (1,700 a 1,709 V). M2 lo confirma y, por el valor que mida, **identifica `R8`**. Con 3k3 el reposo queda 127 mV por debajo de 1,65 V: dentro del límite de ±247,5 mV pero fuera de la meta de ±82,5 mV, que se alcanza alejando `R8` del tope (1,65 V queda al 97 % del recorrido). Con 5k, 1,70 V ya está dentro de la meta y no se puede bajar más. |
| `J15` | No lo sabe y lo deja a nuestro criterio. | M2 mide en el pin `A0` de la NUCLEO, que no tiene ambigüedad. El pin de `J15` se determina con el multímetro en continuidad, con el AFE sin alimentación, cuando lo tengamos a mano; con eso se corrige el protocolo de tensión. |
| ×13,5 o 100 A, y cuándo hacer M1 y M2 | Lo deja para más adelante. | Las dos ventanas de ganancia de corriente quedan como están, y la nominal de corriente sigue en identidad. Nada del firmware depende de esa decisión. |

> **Dato que la predicción no explica.** El 19/10, `PA0` tenía 1,8177 V de
> media (informe del Dual ADC, §5.1), con los presets «en su posición no
> calibrada» según ese informe. No coincide con ninguna de las dos
> predicciones (1,52 o 1,70 V), ni con los 2,533 V que darían los presets en
> el tope con `R7` = 4k7. Si M2 mide unos 1,82 V, la lectura de «como el
> 17/10» es otra, o algo cambió entre el 17 y el 19. Hasta M2 no se toma
> ninguna de las dos predicciones como dato.
>
> *Revisado el 29/10:* esa media salió de una captura con una senoidal en
> `J18`, pero `CH0` no recortó: fue de 2009 a 2498 cuentas (0,394 Vpp), y el
> punto medio, 2253,5 cuentas = 1,816 V, coincide con la media. Es el nivel de
> continua del canal y no un efecto del recorte, así que el dato se sostiene.
> El que recortó en esa captura fue `PA1`, de 0 a 4087 cuentas.

## Relación con los issues

Enzo abrió ocho issues el 19/10 y el 21/10 y cerró el #7. En el PR #11 no hay
revisiones ni comentarios de código, sólo el pedido de revisar los issues.

| Issue | Qué pide | Relación con este plan |
|---|---|---|
| [#7](https://github.com/ebelmonteutn/power-meter/issues/7) (cerrado) | Adquisición simultánea Dual ADC | Skew del ADC de 29 ns: el retardo a compensar es todo analógico. El Δt de 5,07 µs con AFE no sirve, porque `PA1` estaba saturado. La captura aporta el reposo de `PA0` del 19/10 (1,8177 V), que entra en D2. |
| [#8](https://github.com/ebelmonteutn/power-meter/issues/8) | Calibrar tensión: ≥ 5 puntos, repeticiones, residuales, informe `voltage-channel-calibration-report.md`, coeficientes sin activar antes de validarlos | Lo hace el banco con el protocolo; el plan da el contrato (D7), el camino de carga (D5, tarea 3) y la garantía de no activarlos: `validado` por escala y generador que exige el informe. M2 cubre «verificar el rango seguro y el margen del ADC». |
| [#9](https://github.com/ebelmonteutn/power-meter/issues/9) | Confirmar la pinza, calibrar corriente, `current_range_id`, límites de `check_limits`, flags apagados hasta aprobar, Flash como pendiente, desfase | `current_range_id` y los límites, en D2 (tarea 1); los flags pasan a ser máscaras (D7); Flash, en D5. **Decisión de Enzo:** si M1 da ×13,5, el canal llega a unos 8 A con trece veces más resolución que con ×1, que alcanza para equipos médicos de menos de 8 A. Se puede mantener así y limitar los puntos del #9 a 8 A, o retrabajar `U11A` para llegar a 100 A (D3). La identificación física de la pinza (foto de la etiqueta) sigue siendo un pendiente de banco, fuera del plan. |
| [#10](https://github.com/ebelmonteutn/power-meter/issues/10) | Caracterizar y compensar el desfasaje V-I; \|e_P\| < 1 % a FP 0,5 frente al Fluke; informe `phase-compensation-report.md` | Lo implementan D4 y la tarea 4. Diferencias: el valor no va en `#define CURRENT_CHANNEL_DELAY_US` ni en `record.phase_offset_us`, sino en `phase_delay_us` por escala (220 V y 100 V); `CALIBRATION_RECORD_FLAG_PHASE_CALIBRATED` pasa a `phase_validated_mask`. Su criterio de FP 0,5 entra en la Etapa B (tarea 7). |
| [#12](https://github.com/ebelmonteutn/power-meter/issues/12) | Continuidad temporal, overrun y huecos (H03–H05) | No es de este plan, pero lo toca: el filtro de retardo guarda 6,2 ms de historia, y un hueco no puede quedar adentro. D4 y una prueba de la tarea 4. |
| [#13](https://github.com/ebelmonteutn/power-meter/issues/13) | Unidades V/mV y A/mA en el visor | Sin relación funcional. La tarea 6 toca `main_window.py`; si el #13 avanza en paralelo, conviene coordinar para no pisarse. |
| [#14](https://github.com/ebelmonteutn/power-meter/issues/14) | Adquisición sostenida con AFE R01 | La P1 de placa (tarea 8) es una B1 sin AFE; no reemplaza al #14, pero las M1 y M2 son la primera integración con el AFE. |
| [#15](https://github.com/ebelmonteutn/power-meter/issues/15) | Validación contra el Fluke 435-II | Va después de este plan: usa el registro con todo validado. |
| [#16](https://github.com/ebelmonteutn/power-meter/issues/16) | Consolidar documentación final | Recibe el estado de la tarea 7 y los informes de D7. |

## Qué hace falta del banco

**Sin Fluke, con la NUCLEO y el AFE (Francisco o Enzo):** M1 y M2 (tarea
8), antes de las planillas de calibración.

**Con el Fluke 435-II (laboratorio):**

- Planillas de tensión de las escalas a usar, con `V_reposo` medido (M2).
- Planilla de corriente con `SCT013-100` y el arrollamiento de 10 espiras,
  con los puntos que permita la `G_U11` medida en M1.
- Etapa A de fase en 220 V y en 100 V, con 5 repeticiones y σ(Δt) ≤ 3 µs, y
  Etapa B con el firmware que trae el retardo (|e_P| < 1 % a FP 0,5).
- Incertidumbre de cada coeficiente, para el informe: no entra en el
  registro.

## Orden y dependencias

1 → 2 → 2b → 3, y 4 en paralelo con 2, 2b y 3. Después 5, que necesita 2,
2b y 4. La 6 es independiente, y la 7 va después de la 5. La 8 cierra. M1 y
M2 no dependen del firmware nuevo y conviene hacerlas cuanto antes: M1 sólo
cambia una constante y borra una ventana de la tarea 2 (un commit chico, no
bloquea), y M2 sólo puede obligar a revisar el límite de D2.
