# Plan de integración del display TFT ILI9341 — 18 de octubre de 2026

- **Estado:** aprobado por Francisco el 18/10/2026 y ejecutado en esta rama
- **Rama:** `feat/pantalla-tft`, creada desde `main` en `3d954cf`
- **Objetivo:** un solo firmware que mida con los algoritmos de la cadena de
  medición y muestre los valores reales en el display, sin perder la telemetría
  al visor de la PC
- **Fuera de alcance, por ahora:** los dígitos grandes (`CONTEXTO.md` §12 del
  proyecto de la pantalla). El gráfico de armónicos, que también estaba
  afuera, entró el 05/11/2026 con el issue #31: ver la §10.

Documentación relacionada:
[cableado](../../hardware/tft-ili9341-cableado.md) ·
[hallazgos para Enzo](../../status/2026-10-18-pendientes-enzo-integracion-tft.md)

---

## 1. Dirección elegida

**Base: el firmware de medición, al que se le suman los módulos de pantalla.**

No había motivo para hacerlo al revés. El proyecto de medición es dueño del
DSP, de CMSIS-DSP, de la telemetría con COBS y CRC, de la cola de bloques, de
las pruebas de host, de la documentación y de las herramientas de compilación.
Y, sobre todo, ya exponía los dos enganches `__weak` para esto:
`display_platform_init()` y `display_platform_present()`, documentados en
[`2026-10-17-pendientes-francisco.md`](../../status/2026-10-17-pendientes-francisco.md)
§3. El proyecto de la pantalla aporta diez archivos y ningún recurso compartido.

Los módulos importados desde `TFT_ILI9341_F446`, que es sólo de consulta y no se
modificó:

| Archivo | Qué aporta |
|---|---|
| `ili9341.{c,h}` | controlador del panel por SPI |
| `ili9341_gfx.{c,h}` | primitivas gráficas y dibujo de caracteres |
| `ili9341_font.{c,h}` | fuentes 7×10, 11×18 y 16×26 |
| `tft_ui.{c,h}` | campos de ancho fijo con redibujado parcial |
| `tft_pantallas.{c,h}` | las tres páginas del instrumento |

No se importó `tft_image.{c,h}`: `tft_pantallas` no lo usa, las imágenes ya
estaban deshabilitadas en el origen (`IMG_CANTIDAD = 0`) y su arreglo de tamaño
cero habría generado un warning en un build que debe quedar en 0/0. Con eso, el
problema de los 262 KB de imágenes desaparece.

## 2. Arquitectura resultante

```text
process_adc_block()                       [medición, sin cambios]
        |
        v
display_adapter_publish()                 [ya existía]
        |
        v
display_platform_present()                [enganche __weak, ahora implementado]
        |
        v
display_tft.c        : vista plana + publicación. No toca el SPI.
medidas_adaptador.c  : unidades, escalas, redondeo y validez   <- host
medidas_fmt.c        : punto fijo con signo, guiones y '#'      <- host
        |
        v
tft_pantallas.c -> tft_ui.c -> ili9341_gfx.c -> ili9341.c -> HAL SPI
        ^
        |
display_tft_poll()                        [lazo principal, cada iteración]
```

Los dos módulos marcados `host` no incluyen el HAL, de modo que toda la lógica
de conversión, validez y formato se prueba en la PC.

`display_tft_poll()` existe porque `display_adapter_poll()` sólo llama a
`display_platform_present()` cuando hay un resultado nuevo: por sí solo nunca
podría reflejar en pantalla que los resultados dejaron de llegar, ni avanzar el
redibujado de página.

## 3. Decisiones tomadas

| # | Decisión | Resuelta así |
|---|---|---|
| D1 | `PA8`: display o selector de rango | **El selector conserva `PA8` (`D7`)**, su especificación no se modificó. `TFT_DC` se movió a `PC7` (`D9`): un solo cable a cambiar. |
| D2 | Estrategia con el `.ioc` | **No se toca.** Todo el hardware del display se inicializa desde `tft_platform.c`, un archivo propio. La desincronización del `.ioc` queda documentada como tarea pendiente. |
| D3 | Grupo de prioridades del NVIC | **`NVIC_PRIORITYGROUP_0` → `GROUP_4`**, desde `USER CODE BEGIN MspInit 1`. Las prioridades 0 y 1 que ya asignaba la medición no tenían efecto de anidamiento con el grupo 0. |
| D4 | Semántica de `MEAS_FLAG_INVALID` | **Validez por magnitud.** Se revisaron las ocho asignaciones de la bandera: todas vienen con una bandera específica, y la falta de calibración se informa con `CAL:PEND`. Se invalida **todo** cuando la invalidez no se puede atribuir a ninguna magnitud, por dos vías complementarias: un bit de `flags` que el adaptador no conoce, con o sin `MEAS_FLAG_INVALID`, o `MEAS_FLAG_INVALID` sin ninguna de las ocho causas conocidas. Hacen falta las dos: la segunda no se cumple nunca mientras `CALIBRATION_IDENTITY` esté permanentemente activa. |
| D5 | `SAT` sin detector real | **Guiones en gris tenue**, no apagada: apagada afirmaría que no hay saturación. No se simula. |
| D6 | `ADC_ACQUISITION_BLOCK_QUEUE_DEPTH` 3 → 8 | **No se cambia.** Con el redibujado por etapas no hace falta. Queda como refuerzo si falla la prueba B2. |
| D7 | Formatos y escalas | **Autoescala** en V, I, P, Q, S y D, y esos campos pasan a **mili-unidades**. Q y D en **var**. FP con signo y 3 decimales. |
| D8 | Datos viejos | **Umbral de 1000 ms** (cinco ventanas) y estado `MED_ADQ_SIN_DATOS`, que se dibuja `----` en rojo. |
| D9 | `malloc()` en `ili9341_new()` | **Instancia estática.** El driver vive dentro del proyecto, así que se puede tocar, y así se cumple `AGENTS.md` sin excepciones. |
| D10 | Convenciones por archivo | Los archivos del stack de pantalla (`ili9341*`, `tft_*`, `medidas.h`, `medidas_fmt.*`) conservan las convenciones del proyecto de la pantalla: español sin tildes, guardas `_NOMBRE_H_`, textos de interfaz sin acentos. `medidas_adaptador.*`, `tft_platform.*` y `display_tft.*`, que consumen las APIs del repositorio, siguen las de `AGENTS.md`. |

Además, dos criterios que fijó Francisco al aprobar:

- **Si el signo de Q no es confiable** (`PHASE_UNCALIBRATED`), Q se muestra en
  **valor absoluto**, sin signo: si el indicador ind/cap dice `---`, el signo
  del número no puede afirmar por otra vía lo que el indicador no afirma.
- **La autoescala se extiende a V, I, P, Q, S y D**, con más decimales cuando
  el valor es chico, porque mientras `CAL` esté en `PEND` las lecturas son
  volts en el pin del ADC y las potencias quedan en fracciones.

**Pulsador de cambio de página (11/11/2026, [issue #33](https://github.com/ebelmonteutn/power-meter/issues/33)).**
*Supersede* el uso de `B1` (`PC13`, EXTI por flanco con antirrebote de 200 ms)
que describe este plan, incluidas las pruebas de §8 que dicen «pulsando `B1`»:
la NUCLEO va dentro de una carcasa y `B1` queda inaccesible. Las páginas se
cambian con un pulsador externo de contacto conmutado, NA en `PB8` (`D15`) y
NC en `PB9` (`D14`), leído por sondeo y no por interrupción; `PC13` y
`EXTI15_10` quedan sin uso. Una pulsación avanza una página, como antes. El
pie dice `Boton: pagina` en lugar de `B1: siguiente`, y `BOTON: CABLE` o
`BOTON: CORTO` en rojo si el pulsador está en falla. Las pruebas en placa con
el pulsador nuevo se llaman BT1 a BT5, para no chocar con la numeración B de
§8: [guía](../../testing/2026-11-11-guia-pulsador-externo.md) y
[cableado](../../hardware/tft-ili9341-cableado.md#pulsador-de-cambio-de-página-issue-33).

## 4. Tabla del adaptador, campo por campo

Escalas de entrada: todo lo que publica la medición viene en `float` y unidades
SI. El THD viaja como **fracción**, no como porcentaje.

| Campo de `medidas_t` | Origen | Unidad de origen | Escala | Ancho | Formato | Rango cubierto | Inválido cuando |
|---|---|---|---|---|---|---|---|
| `v_rms_mv` | `voltage_ac_rms_v` (hasta el 20/10/2026, `voltage_rms_v`) | V | ×1000 | 6 | autoescala | 0 … 400 V | `VOLTAGE_CLIPPED` ∨ `ADC_DISCONTINUITY` ∨ no finito |
| `i_rms_ma` | `current_ac_rms_a` (hasta el 20/10/2026, `current_rms_a`) | A | ×1000 | 6 | autoescala | 0 … 100 A | `CURRENT_CLIPPED` ∨ `ADC_DISCONTINUITY` ∨ no finito |
| `p_mw` | `active_power_w` | W | ×1000 | 7 / 6 | autoescala con signo | ±40 kW | recorte de cualquier canal ∨ `ADC_DISCONTINUITY` ∨ no finito |
| `q_mvar` | `fundamental_reactive_power_var` | var | ×1000 | 6 | autoescala, con signo sólo si la fase está calibrada | ±40 kvar | ídem P ∨ `FUNDAMENTAL_INVALID` |
| `s_mva` | `apparent_power_va` | VA | ×1000 | 6 | autoescala sin signo | 0 … 40 kVA | ídem P |
| `d_mvar` | `distortion_power_var` | var | ×1000 | 6 | autoescala sin signo | 0 … 40 kvar | ídem P ∨ `FUNDAMENTAL_INVALID` |
| `fp_x1000` | `power_factor` | — | ×1000 | 6 | `±d.ddd` | −1,000 … 1,000 | ídem P ∨ `S ≤ 0` ∨ no finito |
| `fp_tipo` | signo de Q1 | — | — | 3 | `ind` / `cap` / `---` | — | `PHASE_UNCALIBRATED` ∨ Q1 inválida ∨ Q1 = 0 |
| `f_hz_x100` | `frequency_hz` | Hz | ×100 | 6 | `ddd.dd` | 30,00 … 100,00 Hz | fuera de 30–100 Hz ∨ `ADC_DISCONTINUITY` ∨ no finito |
| `thd_u_x10` | `voltage_thd` | fracción | ×1000 | 5 | `ddd.d` | 0 … 999,9 % | `VOLTAGE_THD_INVALID` ∨ `VOLTAGE_CLIPPED` ∨ `ADC_DISCONTINUITY` ∨ no finito |
| `fp1_x1000` | `fundamental_power_factor`, cos φ1 (issue #31) | — | ×1000 | 6 | `±d.ddd` | −1,000 … 1,000 | ídem Q1 ∨ no finito |
| `fc_u_x100` | `voltage_crest_factor` (issue #31) | — | ×100 | 5 | `dd.dd` | 1,00 … 99,99 | `VOLTAGE_CLIPPED` ∨ `ADC_DISCONTINUITY` ∨ 0, el canal sin señal ∨ no finito |
| `fc_i_x100` | `current_crest_factor` (issue #31) | — | ×100 | 5 | `dd.dd` | 1,00 … 99,99 | `CURRENT_CLIPPED` ∨ `ADC_DISCONTINUITY` ∨ 0, el canal sin señal ∨ no finito |
| `armonicos_i_x10[14]` | `current_harmonic_ratio`, del h2 al h15 (issue #31) | fracción de I1 | ×1000 | barras; el mayor en `ddd.d` | — | 0 … 999,9 % | ídem `thd_i_x10`; uno no finito invalida la fila |
| `thd_i_x10` | `current_thd` | fracción | ×1000 | 5 | `ddd.d` | 0 … 999,9 % | `CURRENT_THD_INVALID` ∨ `CURRENT_CLIPPED` ∨ `ADC_DISCONTINUITY` ∨ no finito |
| `adq` | antigüedad del resultado | — | — | 4 | `INIT` / `RUN` / `----` | — | — |
| `cal` | `CALIBRATION_IDENTITY` | — | — | 4 | `PEND` / `OK` | — | — |
| `alarma_sat` | sin detector | — | — | 3 | `---` | — | — |
| `alarma_clip` | `VOLTAGE_CLIPPED` ∨ `CURRENT_CLIPPED` | — | — | 3 | `CLP` | — | — |
| `alarma_perdida` | `ADC_DISCONTINUITY` | — | — | 2 | `PM` | — | — |

> **Supersedido el 20/10/2026:** V e I salían del RMS total. Por decisión de
> Enzo salen del RMS de **alterna**, que es el mismo con el que la medición
> calcula P, S y FP: así V · I = S y P / S = FP cierran en la pantalla. Con el
> total entraba en V e I la continua residual del acondicionamiento, que no
> entra en las potencias.

Reglas transversales:

- **Redondeo** siempre al más cercano, con el empate alejándose de cero. Truncar
  sesgaba todas las lecturas hacia abajo.
- **Inválido** llena el campo de guiones. **No entra** lo llena de `#`.
- Un valor fuera del rango de `int32_t` se recorta a propósito, para que el
  formateador lo muestre con `#`: el campo no puede representarlo, y eso hay que
  verlo.
- Si pasan **1000 ms** sin un resultado nuevo, todos los campos pasan a guiones
  y `ADQ` muestra `----` en rojo.
- Un **bit de `flags` que el adaptador no conoce** invalida todas las
  magnitudes. Es lo que cubre una causa de invalidez futura sin tener que tocar
  el display. Su contracara está anotada en los pendientes para Enzo: una causa
  nueva necesita su propio bit, y un campo de datos dentro de `flags` necesita
  entrar en la máscara de bits conocidos.

### Escalones de la autoescala

`medidas_fmt_mili()` elige la mayor cantidad de decimales, hasta tres, que entre
en el ancho del campo. Con un campo de 6 caracteres sin signo:

| Magnitud | Decimales | Ejemplo | Cuándo aparece |
|---|---|---|---|
| < 10 | 3 | `0.500`, `1.224` | sin calibrar: volts en el pin del ADC |
| 10 … 99,999 | 3 | `99.999` | corrientes y tensiones chicas |
| 100 … 999,99 | 2 | `230.10`, `400.00`, `100.00` | tensión de línea, corriente de la pinza |
| 1000 … 9999,9 | 1 | `9999.9` | potencias medianas |
| ≥ 10000 | 0 | ` 40000` | fondo de escala de potencia |

En los campos con signo la columna del signo se reserva **también para los
positivos**, para que el valor no cambie de resolución al cruzar el cero.

## 5. Desbordes corregidos

| Campo | Antes | Ahora |
|---|---|---|
| Corriente | desbordaba desde 100 A | `100.00` |
| Frecuencia | desbordaba en 100,00 Hz | ancho 5 → 6 en las páginas 1 y 3 |
| P, Q, S, D de la página 2 | desbordaban desde 10000 | autoescala hasta ` 40000` |
| FP | perdía el signo: −0,5 se leía ` 0.5` | ancho 5 → 6, signo construido desde el valor completo |

Cuatro rótulos corridos para que nada se solape: `"Hz"` de la página 1 de
x=206 a 214, `"Hz"` de la página 3 de 196 a 212, el indicador ind/cap de la
página 1 de 92 a 102 y el de la página 2 de 136 a 148. Los rótulos `"VAr"` y
`"VA"` de las filas de Q y D ahora dicen `"var"`.

## 6. El redibujado de página, por etapas

Era el único punto que ponía en riesgo la adquisición.

| Operación | Bytes por SPI | A 42 Mbit/s |
|---|---|---|
| Una celda 16×26 | 832 | 158 µs |
| `pantallas_tick()`, peor caso | ~26 KB | ~5,0 ms |
| Limpiar el área de contenido de una vez | 137 280 | ~26,1 ms |
| Cambio de página completo | ~170 KB | **~32–34 ms** |

El lazo principal tiene **38,4 ms** de margen duro antes de que se llenen los
tres bloques de la cola del ADC, y unos 25 ms de margen cómodo. Un bloqueo de
32–34 ms quedaba por encima del margen cómodo y pegado al límite duro, sin dejar
aire para `telemetry_poll()` ni para el `process_adc_block()` que cierra una
ventana de 2000 muestras.

La solución, sin tocar nada de la adquisición: **nueve etapas de ≤ 3,3 ms**.

| Etapa | Qué hace | Tiempo |
|---|---|---|
| 0 … 7 | limpia el área de contenido en ocho franjas de 240×36 | 3,3 ms cada una |
| 8 | rótulos estáticos e inicialización de los campos | ~3 ms |
| (primer tick posterior) | pinta los campos completos | ~5 ms |

`pantallas_siguiente()` sólo marca el cambio; el lazo lo completa llamando a
`pantallas_avanzar_dibujo()` una vez por iteración. Entre etapa y etapa el lazo
vuelve a drenar bloques del ADC. El bloqueo máximo por iteración baja de 32–34 ms
a unos **5 ms**.

`pantallas_init()` conserva el redibujado completo de una sola vez, porque en el
arranque es gratis: `display_adapter_init()` corre antes de
`adc_acquisition_start()`.

## 7. Pasos ejecutados

| Paso | Commit | Qué |
|---|---|---|
| 0 | — | Rama `feat/pantalla-tft` desde `main` actualizado; `.settings/language.settings.xml` restaurado y marcado `skip-worktree` |
| 1 | `build(hal)` | Driver HAL de SPI desde STM32Cube FW_F4 V1.28.3 y `HAL_SPI_MODULE_ENABLED` |
| 2 | `feat(tft)` | Importación de los diez archivos de pantalla; instancia estática y detección de familia |
| 3 | `feat(tft)` | `tft_platform.{c,h}`, handlers de interrupción y `NVIC_PRIORITYGROUP_4` |
| 4 | `feat(medidas)` | `medidas.h`, `medidas_fmt.{c,h}` y su prueba de host |
| 5 | `feat(medidas)` | `medidas_adaptador.{c,h}` y su prueba de host |
| 6 | `feat(tft)` | Anchos, formatos, validez y rótulos; arnés de layout en host |
| 7 | `feat(tft)` | Redibujado de página por etapas |
| 8 | `feat(tft)` | `display_tft.{c,h}` y las dos líneas en `main.c` |
| 9 | `docs` | Cableado, hallazgos para Enzo, este plan y el README del firmware |

Todos los archivos propios viven en bloques USER CODE o en archivos nuevos. El
**único** archivo generado por CubeMX que se modificó es
`Core/Inc/stm32f4xx_hal_conf.h`, y se limita a descomentar una línea.

## 8. Verificación

### En host

```bash
python tools/build_firmware.py --test
```

| Suite | Qué cubre |
|---|---|
| `test_medidas_fmt` | signo en valores chicos, los cinco escalones de la autoescala y sus fronteras, acarreo del redondeo, desborde, guiones, formatos de escala fija, fondo de escala |
| `test_medidas_adaptador` | unidades y escalas de las once magnitudes, THD de fracción a porcentaje, fondo de escala con negativos, no finitos, fronteras de frecuencia, las ocho banderas una por una, las dos mitades de D4, antigüedad y vuelta del contador de `HAL_GetTick()`, `SAT` sin detector con los seis identificadores de rango, traducción del rango, umbral de sobre-rango rango por rango, alterna contra total, retención de 2 s y su descarte al cambiar de rango |
| `test_tft_layout` | las tres páginas entran en 240×320, ninguna celda pisa a otra ni a un rótulo, el fondo de escala no desborda, los inválidos se ven con guiones, un cambio de un dígito transmite una sola celda, las nueve etapas del cambio de página, la cobertura exacta del área de contenido, la geometría del pie con sus dos tandas de dibujo y el video inverso del sobre-rango. Desde el issue #31, la página 3: las barras dentro de su zona y sin pisar rótulos, el repintado de sólo la diferencia, los guiones sin THD válido, la barra recortada en rojo, la escala sin saltos, nada de barras fuera de la página 3 ni durante un cambio de página, y B2 simulado sobre la página 3 |
| `test_tft_barras` | la escala de las barras (issue #31): sube en el acto, baja con un 20 % de holgura durante cinco refrescos, reinicia la cuenta, baja varios pasos de una vez y no desborda; las alturas y el armónico mayor |

`test_tft_layout` compila la capa de páginas contra los sustitutos de
`tests/host_stubs`, que reemplazan al driver y al HAL y registran qué celdas se
dibujarían.

### En la placa

| # | Prueba | Criterio |
|---|---|---|
| B1 ✅ | `board_smoke_test.py COM6 --seconds 10.0` con el TFT refrescando | 0 saltos de secuencia, **0 overruns de ADC**, y la frecuencia de muestreo efectiva compatible con 10 kHz dentro de su incertidumbre. **Aprobado el 20/10 con HSE**: 782 bloques, 0 saltos, 0 faltantes, 0 de 50 ventanas con `ADC_DISCONTINUITY` |
| B2 ✅ | Ídem, pulsando `B1` cada ~300 ms durante 30 s | **0 overruns**; `PM` nunca se enciende. Es la prueba del redibujado por etapas. **Aprobado el 20/10 con HSE**: 2344 bloques, 0 saltos, 0 faltantes, 0 de 150 ventanas con `ADC_DISCONTINUITY` |
| B3 ✅ | Generador a `PA0`/`PA1` (50 Hz, 2 Vpp, +1,65 V DC) **con `D5` a `GND`**: leer las 12 magnitudes en la pantalla y en el visor a la vez | coincidencia dentro del último dígito mostrado; con el rango de 10 V, `V ≈ 4,29` (**no** 0,707) e `I ≈ 0,707`. *26/10: sólo una foto de la pantalla con 2 Vpp en el rango de 1 V, sin visor ([estado](../../status/2026-10-26-ensayos-pantalla-con-generador.md)).* **Aprobado por Enzo el 30/10** con la pantalla y el generador del 26/10 ([comentario en el PR #6](https://github.com/ebelmonteutn/power-meter/pull/6#issuecomment-6530852290)); la comparación con el visor se cubre en B4 |
| B4 | La señal de B3 (50 Hz en el rango de 10 V) y, además, 30 Hz, 100 Hz y onda cuadrada, con la pantalla y el visor a la vez | ídem; THD inválido ⇒ guiones en la pantalla y bandera en el visor. *26/10: cuadrada de 2 Vpp en 10 V sólo en la pantalla, con THD de 47,2 %, el esperado; faltan 30 y 100 Hz y el visor. 04/11: suma la senoidal de 50 Hz en 10 V, para cubrir la comparación con el visor de B3* |
| B5 | Entrada abierta, sin señal | `FUNDAMENTAL_INVALID` ⇒ Q, D e ind/cap en guiones, nunca en 0,0 |
| B6 | 3,3 V DC a `PA0` | `CLP` en rojo invertido y V en guiones |
| B7 | Arranque en frío | `ADQ:INIT` y guiones los primeros ~200 ms, después `RUN` con números |
| B8 ✅ | Pausar el lazo con el depurador y continuar | a los 1000 ms la pantalla muestra `ADQ:----`, todos los campos en guiones y `Rango: ----`. **Aprobado el 04/11 con `TIM2` detenido 5,2 s en caliente**: `ADQ:----` y guiones a ~1 s, números de vuelta en menos de 0,5 s, 0 saltos; sin `ADC_DISCONTINUITY` ni `PM`, que es la línea de base del #12 ([estado](../../status/2026-11-04-ensayo-b8-tim2-detenido.md)). *29/10: con el núcleo detenido no avanza `HAL_GetTick()` ni se refresca la pantalla, así que una pausa del depurador no puede mostrarlo; detener `TIM2` en caliente ([estado](../../status/2026-10-26-ensayos-pantalla-con-generador.md#7-qué-falta-para-cerrar-los-ensayos-del-pr-6))* |
| B9 ✅ | Sin ningún jumper de rango, y después con `D5` a `GND` | sin jumper: todo en guiones y `Rango: ----`; con `D5` a `GND`: `Rango: 10V` y las magnitudes con número. **Aprobado el 20/10**, con las cinco posiciones (`D2`, `D4`, `D5`, `D6`, `D7`) y los dos casos de posición inválida |
| B10 | Con `D5` a `GND`, subir el generador a 3,2 Vpp. El umbral equivale a 3,135 Vpp en el pin, así que 3,2 Vpp lo supera por apenas un 2 % | `Rango: 10V` en rojo invertido si y sólo si `V` llega a 6,72, `CLP` apagado, y el rojo se retiene ~2 s después de bajar la señal. **Descarte al cambiar de rango:** bajar la señal y, antes de que pasen los 2 s, pasar el cable a `D6`: el rojo se apaga al apoyar en `D6`. Pasarlo con la señal todavía alta **no** lo apaga y no es falla: en el banco el generador entra directo al pin, y el umbral equivale en todos los rangos a 1,108 Vrms en el pin (`0,95 · 1,65/√2`), así que el rango nuevo también está en sobre-rango. *Criterio corregido el 21/10* ([estado](../../status/2026-10-21-ensayos-b1-120s-range-id-y-transporte.md#5-criterio-de-b10-corregido)). *26/10: sin cruzar el umbral; una cuadrada de 2 Vpp en el rango de 10 V, al 90 % del umbral, mostró el rojo en una foto y queda por repetir con el script ([estado](../../status/2026-10-26-ensayos-pantalla-con-generador.md#5-el-indicador-de-rango-en-rojo-con-la-cuadrada))* |

### En la placa, la página 3 (issue #31)

| # | Prueba | Criterio |
|---|---|---|
| B11 | Entradas abiertas, en la página 3 ([guía](../../testing/2026-11-05-guia-armonicos-en-casa.md)) | THDu, THDi, FP1, el armónico mayor y la escala en guiones, y un guion gris en lugar de cada barra; el factor de cresta, con el número del ruido de la entrada, o en guiones si el canal queda por debajo de 1 mV de RMS. Sin calibración, la corriente queda en volts del pin y ese piso es poco más de 1 LSB: FC `I` puede alternar entre número y guiones |
| B12 | B2 con la página 3: `B1` cada ~300 ms durante 30 s, con el smoke test ([guía](../../testing/2026-11-05-guia-armonicos-en-casa.md)) | 0 saltos, 0 tramas faltantes y 0 ventanas con `ADC_DISCONTINUITY`; `PM` nunca se enciende. El tiempo de `process_adc_block` del `MSG_STATUS`, comparado con el del #29: unos 0,05 ms más en todos los bloques, en Release |
| B13 | Generador a `PA0`/`PA1` como en B3, con `D5` a `GND`: cuadrada, triangular y senoidal de 50 Hz y 2 Vpp, y una de 120 Hz ([guía](../../testing/2026-11-05-guia-armonicos-laboratorio.md)) | el armónico mayor con número, ±0,1 % en el último dígito: H3 33,3 % en la escala de 50 % con la cuadrada y 11,1 % en la de 20 % con la triangular. Los demás, como alto de barra con ±1 píxel: el H5 y el H7 de la cuadrada, 26 y 18 píxeles. Senoidal: barras al ras, en la de 5 %; 120 Hz: guiones. Los pares de la cuadrada, hasta ~0,8 %, son normales. Factor de cresta: 1,00 a 1,05, 1,71 a 1,75 y 1,41 o 1,42. El H5 y el H7 con número, sólo con el modo de armónicos del generador o en la segunda etapa, con el visor |

## 9. Lo que queda pendiente

- Los **dígitos grandes**, que estaban fuera de alcance. La página 1 ya
  reserva el espacio de `f1_p`. Al encararlos habrá que importar
  `tft_draw_buffer`, que esta integración no trajo. *El gráfico de
  armónicos, que también estaba afuera, entró el 05/11/2026 (§10): la
  página 3 ya no tiene el rectángulo rotulado `reservado: armonicos`.*
- El estado **`MED_ADQ_HOLD`** sigue sin usarse, reservado para un modo HOLD de
  usuario.
- Los puntos abiertos de
  [`2026-10-18-pendientes-enzo-integracion-tft.md`](../../status/2026-10-18-pendientes-enzo-integracion-tft.md):
  el detector de saturación del front-end (punto 4, que volvió a abrirse el
  20/10) y las tres consultas del punto 8 sobre el selector y la calibración.
- De las **diez pruebas en la placa** de la sección anterior, las que
  siguen abiertas: **B4** y **B10**. B1, B2 y B9 se aprobaron
  el 20/10 con la base de tiempo HSE, B5, B6 y B7 el 19/10, B3 el 30/10
  (Enzo, [comentario en el PR #6](https://github.com/ebelmonteutn/power-meter/pull/6#issuecomment-6530852290); la comparación con el visor pasa
  a B4) y B8 el 04/11 con `TIM2` detenido en caliente
  ([estado](../../status/2026-11-04-ensayo-b8-tim2-detenido.md)). El 26/10 hubo
  lecturas parciales de B3, B4 y B10, sólo en fotos de la pantalla, que no
  cierran B4 ni B10; queda además repetir con el script la cuadrada de 2 Vpp que
  encendió el indicador de rango ([estado](../../status/2026-10-26-ensayos-pantalla-con-generador.md)).

## 10. La página 3: armónicos, cos φ1 y factor de cresta (issue #31)

Primera etapa del [issue #31](https://github.com/ebelmonteutn/power-meter/issues/31),
aprobada por Enzo el 05/11/2026. Detalle, decisiones y verificación en el
[estado](../../status/2026-11-05-armonicos-pagina-3.md).

| Fila (y) | Antes | Ahora |
|---|---|---|
| 28 y 82 | THDu y THDi | sin cambios |
| 136 | f, la misma de la página 1 | FP1 = cos φ1, con su ind/cap |
| 174 | — | factor de cresta de V y de I, en 11×18 |
| 200 a 295 | rectángulo `reservado: armonicos` | barras de los armónicos 2 a 15 de I, con el mayor en números y la escala |

- **Barras:**
  - 10 px de ancho cada 16 px, hasta 64 px de alto sobre el eje de la fila
    282, con los números de los impares debajo;
  - en cian, o en rojo y recortada la de un armónico de más del 100 %.
- **Escala:**
  - 5, 10, 20, 50 o 100 %: la más chica que contiene al armónico mayor;
  - sube en el acto, y baja cuando el mayor entra con un 20 % de holgura en
    un paso más chico durante cinco refrescos seguidos (`tft_barras`);
  - un refresco sin THD válido no la cambia, pero corta esa cuenta.
- **Sin THD válido:** un guion gris en lugar de cada barra, y guiones en el
  armónico mayor y en la escala. Una zona vacía se leería como 0 %.
- **Redibujado:**
  - las barras no se pintan en el tick, que sólo fija sus alturas;
  - `pantallas_avanzar_barras()` pinta una por vuelta del lazo, cuando no hay
    cambio de página pendiente, y sólo la diferencia: a lo sumo 640 píxeles
    más un guion, contra los 3000 de una etapa;
  - las catorce de una vez, sumadas al resto de la página 3, pasarían de los
    14 000 píxeles de un tick.
- **Canal:** sólo la corriente. Alternar V e I con una pulsación larga de `B1`
  queda para otro PR, con su repetición de B2.
