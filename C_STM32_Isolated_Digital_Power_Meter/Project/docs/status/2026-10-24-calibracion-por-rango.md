# Calibración por rango y compensación de retardo — estado del 24/10/2026

- **Rama:** `feat/calibracion-por-rango` (PR #11, integrado en `feat/pantalla-tft` en `b5650e7` el 26/10/2026)
- **Plan:** [`docs/superpowers/plans/2026-10-21-calibracion-por-rango.md`](../superpowers/plans/2026-10-21-calibracion-por-rango.md)
- **Resuelve:** el [punto 9 de los pendientes](2026-10-18-pendientes-enzo-integracion-tft.md#9-choques-entre-los-protocolos-de-calibración-y-el-firmware)
  (los tres choques entre los protocolos de calibración y el firmware)

**Qué es y qué no es este documento.** Describe código implementado y
probado en host, y documentación corregida. **No hay ningún coeficiente
medido cargado**: el registro compilado está vacío y el firmware se comporta
como antes, con la nominal y las banderas de calibración encendidas. Los
ensayos en placa de firmware (tarea 8: **P1, P2, P3 y P4**) están **todos aprobados** (26/10/2026); sólo quedan pendientes las mediciones analógicas **M1 y M2** con el AFE.

## Qué quedó implementado

| Tarea | Qué hace | Commit |
|---|---|---|
| 1 | Registro de calibración v2: un par ganancia/offset por `VoltageRangeId` y por `CurrentRangeId`, un retardo por toma de tensión y máscaras de validado. Fase validable sólo en 100 V y 220 V. Límites: ganancia de tensión ±10 % de la nominal; corriente en las ventanas ×13,5 o ×1; reposo implícito 1,65 V ± 15 %; retardo ≤ 500 µs. | `5566b5c`, `8e9e6dc` |
| 2 | `calibration_table`: carga el registro, cae a la nominal si falla y decide, por rango, coeficientes y banderas (tabla D3). | `4808e67` |
| 2b | Umbral de sobre-rango (bit 12) calculado con la calibración aplicada: con la nominal es el de antes, y con un reposo descentrado o una ganancia menor, avisa antes del recorte. | `8008818` |
| 3 | `tools/generate_calibration_data.py`: valida un JSON con los mismos límites que el firmware y genera `calibration_data.c`. Formato en [`docs/calibration/datos/`](../calibration/datos/README.md). | `937cbfc` |
| 4 | Retardo fraccionario entre canales: FIR sinc enventanado de 63 coeficientes sobre la corriente y retardo entero exacto de 31 muestras sobre la tensión, sólo en las ventanas de P, S, FP, Q1, N, D y THD. | `4d981b2`, `9a91a07` |
| 5 | `main.c` aplica coeficientes, retardo y banderas por rango; desaparecen `CALIBRATION_VALIDATED`, `PHASE_CALIBRATED`, `CURRENT_CAL_*` y `CURRENT_CHANNEL_DELAY_US`. | `50662cf`, `49f317c` |
| 6 | `acquire_signals.py` imprime `current_channel_delay_us = −temporal_skew_us`, el valor a cargar; el texto del bit 3 dice «(tensión o sensor de corriente)». | `65d3b6c` |
| 7 | Protocolos de tensión (§4, §8.1), corriente (§2, §7.1) y desfasaje (§2.1, §3, §4.2) cargan por el registro; lo anterior queda supersedido. | `693a008` |

## Verificación

- **Host (C):** 8 suites aprobadas con `python tools/build_firmware.py --test`,
  dos de ellas nuevas (`test_calibration_table`, `test_fractional_delay`).
  Las pruebas existentes que fijan la nominal y el sobre-rango no se
  modificaron y siguen pasando.
- **PC (pytest):** 119 pruebas del visor y 64 del resto de `--pc-test`
  (incluidas las 34 del generador).
- **ARM:** Debug y Release, 0 errores y 0 warnings.
- **Placa — P1 aprobada (26/10/2026):** NUCLEO-F446RE (`Release/stm32-f446re-power-meter.elf`, registro vacío, sin AFE ni TFT, `D5` a `GND`). Corrida de 120,01 s con `board_smoke_test.py COM6 --seconds 120`: 9374 `MSG_SAMPLES` y 599 `MSG_POWER_MEASUREMENTS`, **0 tramas inválidas, 0 saltos de secuencia, 0 tramas faltantes y 0 ventanas con `ADC_DISCONTINUITY`**. Frecuencia de muestreo efectiva: 9999,74 ± 0,03 Hz ($k=2$, −26,2 ppm, dentro de ±100 ppm de tolerancia de los relojes); `CLOCK_HSI_FALLBACK = 0`. `flags = 0x800003F8` (`CALIBRATION_IDENTITY = 599/599`, `PHASE_UNCALIBRATED = 599/599`, `INVALID = 599/599`, `range_id = 3` para 10 V; 9 ventanas aisladas con `RANGE_UNSTABLE` por contacto del jumper).
- **Placa — P2 aprobada (26/10/2026):** compilado con `tests/fixtures/calibracion_ejemplo_p2.json` (144 B, CRC `0x8F3C68A7`, sólo 10 V nominal y 100 A a 7,5 A/V validados). Barrido `D5` (10 V) → `D6` (100 V) → `D5` (10 V): en `D5` `flags = 0x800003F0` (`range_id = 3`, `CALIBRATION_IDENTITY = 0`, `RANGE_UNSTABLE = 0`), tensión igual que con registro vacío (`Vrms = 3,698 V`, `Vdc = −3,697 V`) y corriente escalada ×7,5 (`Irms = 6,108 A`, `Idc = −6,105 A` contra `0,815 A` / `−0,814 A` en P1 sobre las mismas ~1036 cuentas de `CH1`); al pasar a `D6`, `flags = 0x800004F8` (`range_id = 4`, `CALIBRATION_IDENTITY = 1`), `Vrms = 36,951 V` y la corriente se mantuvo en ×7,5 (`Irms = 6,114 A`, `Idc = −6,110 A`); al volver a `D5`, regresó a `flags = 0x800003F0` (`CALIBRATION_IDENTITY = 0`, `Vrms = 3,699 V`, `Irms = 6,113 A`). El barrido se hizo **sin señal**: sólo continua en los pines (`Vrms` ≈ |`Vdc`|, con `CH1` en unas 1036 cuentas). **Los valores con senoidal no salen de esta corrida:** `Irms-AC` de `1,0550 A` a `7,9083 A` (×7,496) con `Vrms-AC` de `63,929 V` y `63,898 V` coinciden dígito por dígito con la P3 de abajo —registro vacío contra `calibracion_ejemplo.json` con +100 µs, en `D6`—, cuyo slot de corriente es el mismo de 7,5 A/V. Confirman la escala de corriente con señal, pero en una sola posición de la llave y con el registro de la P3. Sin el TFT conectado, `CAL:OK`/`CAL:PEND` no se vio en la pantalla; la traducción del bit 3 la cubre `test_medidas_adaptador`.
- **Placa — P3 aprobada (26/10/2026):** senoidal de 50 Hz y 3 Vpp centrada en ~1,68 V aplicada en paralelo a `PA0` y `PA1` (`CH0` y `CH1` entre ~170 y ~4025 cuentas, sin recorte), llave en `D6` (100 V).
  - **Sin retardo (registro vacío):** `Hz = 50,000 Hz`, `Vrms-AC = 63,929 V`, `Irms-AC = 1,0550 A`, `P = 67,442 W`, `S = 67,442 VA`, **`PF = 1,0000`**, **`Q1 = −0,0014 var`** ($Q_1/S = -0,00002$), `flags = 0x80000418`.
  - **Con `+100 µs` (`tests/fixtures/calibracion_ejemplo.json`, CRC `0x3B40EDF8`):** `flags = 0x00000400` (`CALIBRATION_IDENTITY = 0`, `PHASE_UNCALIBRATED = 0`, `INVALID = 0`, `range_id = 4`), `Vrms-AC = 63,898 V`, `Irms-AC = 7,9083 A`, `P = 505,407 W`, `S = 505,698 VA`, **`PF = 0,99943`** (criterio: $0,9995$) y **`Q1 = −15,862 var`** $\implies |Q_1|/S = \mathbf{0,03137}$ (criterio: $\sin(1,8^\circ) = 0,0314 \pm 0,002$).
  - **Con `−100 µs` (CRC `0x966ADC4B`):** `flags = 0x00000400`, `Vrms-AC = 63,947 V`, `Irms-AC = 7,9142 A`, `P = 505,775 W`, `S = 506,067 VA`, **`PF = 0,99942`** y **`Q1 = +15,885 var`** (signo invertido, $Q_1/S = \mathbf{+0,03139}$). Ese JSON no está en el repositorio: es `calibracion_ejemplo.json` con `phase_delay_us = −100`, que reproduce el CRC (verificado el 29/10, igual que los de P2 y de +100 µs).
  - **Signo esperado, y por qué.** Con la misma señal en los dos canales no hay retardo real entre ellos. `phase_delay_us` es el retardo de la corriente que el firmware compensa: `signal_processor_set_current_delay_us()` retrasa la tensión 31 muestras y la corriente `31 − d·fs`, así que con +100 µs (una muestra) **adelanta la corriente 100 µs**, 1,8° a 50 Hz. La carga queda capacitiva y, con la convención de `power_calculate_fundamental_reactive()` ($Q_1 = V_1 I_1 \sin(\varphi_V - \varphi_I)$, positiva inductiva), **Q1 sale negativo: −15,862 var**. Con −100 µs la corriente queda 1,8° atrasada, la carga inductiva y **Q1 positivo: +15,885 var**. En los dos casos $|Q_1|/S \approx \sin 1{,}8^\circ = 0{,}0314$ (0,03137 y 0,03139). Es la misma convención que fija `check_delay_compensated_power()` en `test_signal_tools.c`.
  - **FP.** 0,99943 y 0,99942 quedan 8 y 9·10⁻⁵ por debajo de cos 1,8° = 0,99951; el plan no le había dado tolerancia al FP. La diferencia no está en Q1 ($|Q_1|/S$ equivale a 1,798°): con el retardo aparece una potencia no activa residual $D = \sqrt{S^2 - P^2 - Q_1^2} \approx 6{,}5$ VA (1,3 % de S), que sin retardo es nula (FP = 1,0000). Es compatible con contenido de banda ancha común a los dos canales —el generador entra directo al pin, sin filtro antialias— que el corrimiento de una muestra decorrelaciona; no se verificó. El criterio que decide la P3 es $Q_1/S$.
  - **Tiempo de `process_adc_block` con el retardo activo:** de `116 719` a `260 960` ciclos de `DWT->CYCCNT` a 84 MHz, **1,39 a 3,11 ms** por bloque de 128 muestras, por debajo de los 5 ms y del período de bloque de 12,8 ms, con 0 ventanas con `ADC_DISCONTINUITY`.
    - **Cómo se midió:** con lecturas de `DWT->CYCCNT` agregadas temporalmente al firmware y leídas por SWD con el depurador conectado en caliente (HotPlug, sin reiniciar la placa). Esa instrumentación no se commiteó: el 29/10, `git grep` de `CYCCNT`, `DWT->` y `DEMCR` sólo la encuentra en las cabeceras CMSIS.
    - **Con qué firmware:** el de la P3 con `calibracion_ejemplo.json` (+100 µs, CRC `0x3B40EDF8`) más esa instrumentación. **No quedó anotado si fue la configuración Debug (`-O0`) o Release (`-Os`), y no se puede recuperar:** Enzo no lo recuerda (04/11). **En Release, que es lo que se graba, cumple igual:** si se midió con Debug, Release es más rápido; si se midió con Release, el máximo en Release es 3,11 ms. Queda abierto el margen en Debug con el retardo activo, que se mide con la medición permanente del tiempo de `process_adc_block` del [#12](https://github.com/ebelmonteutn/power-meter/issues/12).
    - **Dónde cae el máximo:** se anotaron sólo el mínimo y el máximo. Por el código, el máximo es el bloque que completa la ventana de 2000 muestras (uno cada 15 o 16 bloques): ahí `signal_processor_process_interleaved()` llama a `calculate_power_quality()` —dos RFFT de 2048 puntos para el THD de V e I, los fasores de la fundamental, P, S, Q1, N y D— y `process_adc_block()` publica a la pantalla y encola `MSG_POWER_MEASUREMENTS`. El mínimo es un bloque intermedio, que acumula, pasa las muestras por las dos líneas de retardo y encola `MSG_SAMPLES` con su CRC y su COBS. Es una inferencia del código, no una medición por bloque.
    - **Sin comparación en bypass:** no se midió con el registro vacío, así que el costo propio del filtro no se separa del total. La estimación del plan era de unos 0,4 ms por bloque. Queda como pendiente opcional.
- **Placa — P4 aprobada (26/10/2026):** sobre el mismo registro de P2 se alteró el último byte del CRC (`0x8F` → `0x00`). Con `D5` a `GND`, el firmware rechazó el registro corrupto y cayó a la tabla nominal: `flags = 0x800003F8` (`CALIBRATION_IDENTITY = 1` en todas las ventanas), `Vrms = 3,697 V` e `Irms = 0,816 A` (`Idc = −0,815 A`, identidad 1,0 A/V). Al finalizar se restauró y regrabó el firmware con registro vacío.
- **Exactitud del retardo, medida en float32:** con |d| ≤ 300 µs, de 50 Hz a
  2,5 kHz, 0,00017 % en magnitud y 0,00007° en fase. A FP 0,5 con la
  corriente 150 µs tarde, P pasa de −8,3 % de error sin compensar a menos de
  0,05 % compensado, con los dos signos y en ±500 µs.
- **Pruebas que se comprobaron con mutantes:** el signo del retardo, el
  cebado que frena las dos ventanas, el vaciado de las líneas en el reset y
  las reglas del registro. Se inyectaron errores plausibles y las pruebas
  los detectan. La del vaciado llama al reset justo en el hueco; cuándo lo
  llama `main.c` es otra cosa (ver «Riesgos»).
- **Revisión de toda la rama** por subagente: sin bugs de firmware. Con
  el registro vacío, el comportamiento es el de la base. Barrió los bordes
  de cada ventana y del reposo a través del firmware real: nada que acepte
  el generador lo rechaza el firmware. Sus hallazgos están corregidos en el
  último commit: el generador exige los valores medidos de los slots validados, sólo
  admite `true`/`false`, rechaza secciones desconocidas y JSON mal formados
  sin traceback, y acepta `informe` como lista. Además hay un ejemplo propio
  para la P2 de placa, la aclaración de que `reference_voltage` es sólo
  trazabilidad y marcas de supersedido en dos documentos viejos que
  indicaban cargar `CURRENT_CHANNEL_DELAY_US` (uno de ellos con el signo
  opuesto).
- **Revisiones por subagente** después de la tarea 1 y de la tarea 4: sin
  bugs de firmware. Las correcciones (un límite `NaN` que aceptaba cualquier
  retardo, pruebas que faltaban y documentación) están en `8e9e6dc` y
  `9a91a07`. La revisión de la tarea 4 confirmó, con un comparador contra la
  versión anterior, que con el retardo en bypass el procesador es bit a bit
  el de antes.

## Correcciones al plan durante la implementación

- **Cebado (D4, `e94e183`).** El plan cebaba sólo la ventana de potencia.
  Eso la corría 62 muestras respecto de la RMS para siempre, y `main.c`, que
  publica sólo si las dos terminan en el mismo bloque de 128 muestras,
  habría perdido la mitad de las mediciones con el retardo activo. Ahora el
  cebado frena las dos, y una prueba de 17 ventanas en bloques de 128, con y
  sin retardo y con un reset en el medio, lo fija. Consultado y aprobado por
  Francisco antes de implementar.
- **Registro v1 (tarea 1).** Para que un registro v1 de 44 bytes se informe
  como versión no soportada y no como buffer corto, la cabecera se valida
  antes que el tamaño total.

## Riesgos y limitaciones conocidos

- **Corrimiento de 31 muestras con el retardo activo.** La ventana de
  potencia cubre muestras crudas 31 anteriores (3,1 ms) que la RMS. Un
  recorte en las últimas 31 muestras de una ventana entra en la potencia de
  la siguiente, que se publica sin esa bandera. Es de la familia de H03
  (issue #12); sólo ocurre con la fase validada.
- **El reinicio por `ADC_DISCONTINUITY` no cae en el hueco (H04, 29/10).**
  Vaciar las líneas de retardo en el reset evita que el filtro mezcle
  muestras de los dos lados de un hueco sólo si el reset cae en el hueco.
  Mientras no se corrija H04, no cae ahí: `main.c` lo dispara cuando ve que
  cambió el contador global de overruns, al procesar el bloque siguiente, y
  si había bloques en cola ese bloque es anterior al hueco. Con la cola de 3
  bloques, un descarte por cola llena deja siempre al menos dos encolados.
  La ventana nueva y el filtro juntan esos bloques con los posteriores: la
  ventana sale con `ADC_DISCONTINUITY`, pero mezcla períodos. Se corrige en
  el [#12](https://github.com/ebelmonteutn/power-meter/issues/12).
- **Armónicas.** La pinza no es un retardo puro. Calibrado a 50 Hz, el
  retardo corrige la fundamental; en las armónicas la compensación no queda
  validada.
- **Tiempo de procesamiento.** Medido en placa en la P3 (26/10/2026) con `DWT->CYCCNT` a 84 MHz: con el retardo
  fraccionario activo, `process_adc_block` toma entre 1,39 ms y 3,11 ms por bloque de 128 muestras
  (incluyendo el encolado COBS/CRC de `MSG_SAMPLES`), por debajo del límite de 5 ms y del período de 12,8 ms.
  Es el total del bloque, no el costo del filtro: sin la misma medición en bypass no se separa (la
  estimación era de unos 0,4 ms). Firmware, configuración de build y bloque del máximo, en la P3 de arriba.
- **Flash (F05).** Sigue sin backend: recalibrar es regenerar, compilar y
  grabar (respuesta P5 de Enzo).

## Pendiente

**En placa, sin Fluke (tarea 8 del plan):** **P1, P2, P3 y P4 aprobadas** el 26/10/2026; quedan pendientes las
mediciones **M1** (ganancia de `U11A`, con el generador en `J19`) y **M2**
(reposo y ganancia de `PA0` con `R7` = 5,6 kΩ). Se graba sólo firmware con
el registro vacío o con el fixture de ejemplo, nunca con el ejemplo como si
fuera una calibración real.

**De la P3, opcional:** medir `process_adc_block()` con el registro vacío
(retardo en bypass), con la misma instrumentación y la misma configuración de
build, para separar el costo del filtro. La configuración de la medición del
26/10 no se puede recuperar (Enzo no la recuerda, 04/11); en Release cumple
igual, y el margen en Debug con el retardo activo se mide con la medición
permanente del tiempo de `process_adc_block` del #12.

**De Enzo:**
- Si M1 da ×13,5: mantener esa ganancia (hasta unos 8 A, 6,2 mA por
  cuenta) y limitar los puntos del issue #9, o retrabajar `U11A` para llegar
  a 100 A. **Enzo lo deja para más adelante (24/10)**, igual que la fecha de
  M1 y M2; las dos ventanas quedan como están.
- **Respondido el 24/10:** `R9` no se tocó, y `R8` y `R10` siguen como el
  17/10. Vale la predicción del reposo de `PA0`: unos 1,52 V con `R8` de 3k3,
  o unos 1,70 V con 5k. M2 la confirma e identifica `R8`, cuyo valor sigue
  sin confirmar. La media de 1,8177 V del 19/10 no encaja con ninguna de las
  dos predicciones, y no es un efecto del recorte: en esa captura `CH0` fue
  de 2009 a 2498 cuentas, sin tocar los extremos.
- **Pin de `J15`:** Enzo no lo sabe. M2 mide en `A0`, y el pin se determina
  con el multímetro en continuidad, con el AFE sin alimentación.

**En el banco con el Fluke 435-II:** las planillas de tensión y corriente,
las Etapas A y B de fase en 220 V y 100 V, y los informes que piden los
issues #8, #9 y #10. Sólo con esos informes aprobados se carga un JSON en
`docs/calibration/datos/`.
