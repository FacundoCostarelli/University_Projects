# Guía de laboratorio: B4, B10 y la cuadrada de 2 Vpp

Ensayos de la pantalla que quedan del PR #6, trasladados al PR #19. Se hacen
con el generador del laboratorio, sin AFE. Al final hay un bloque opcional
por si se lleva el AFE.

**Para la visita al laboratorio, la
[hoja del laboratorio](2026-11-13-hoja-laboratorio.md)** junta esta guía con
B13 del #32, en orden, con los tiempos y la configuración del generador.

Documentación relacionada:
[plan de la pantalla, §8](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md#8-verificación) ·
[ensayos con generador del 26/10](../status/2026-10-26-ensayos-pantalla-con-generador.md) ·
[criterio de B10 del 21/10](../status/2026-10-21-ensayos-b1-120s-range-id-y-transporte.md#5-criterio-de-b10-corregido) ·
[plan de calibración, tarea 8](../superpowers/plans/2026-10-21-calibracion-por-rango.md#tarea-8-verificación-en-placa-sin-fluke)

## 0. Antes de salir

- **Firmware:** el de `main` en Release, con el registro de calibración
  vacío. Anotar el commit:

  ```powershell
  git log --oneline -1
  python tools/build_firmware.py --build
  python tools/build_firmware.py --flash-release
  ```

- **Puerto:** **`COM5` en la PC de Francisco y `COM6` en la de Enzo.** Se ve
  en el Administrador de dispositivos o con
  `python -m serial.tools.list_ports -v`. En toda la guía va como `$puerto`:

  ```powershell
  $puerto = "COM5"   # COM6 en la PC de Enzo
  $smoke = "firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
  $cap = "software\captures\laboratorio"
  New-Item -ItemType Directory -Force $cap | Out-Null
  ```

- **Acentos en las salidas guardadas:** cada comando que guarda una salida
  empieza, en la misma línea, con `[Console]::OutputEncoding` en UTF-8 y
  corre Python con `-X utf8`. Hacen falta las dos cosas: sin `-X utf8`,
  Python 3.12 escribe en la tubería con la página de códigos de Windows
  (cp1252), y sin la consola en UTF-8, PowerShell decodifica con la de la
  consola (850). Con cualquiera de las dos que falte, los acentos llegan
  rotos al archivo: «Duraci├│n» el 10/11 y «Duraci¾n» en la BT4 del #35, el
  13/11. Al ir en la misma línea, no depende de haber preparado la consola.
- *Supersedido* (13/11): esta guía ponía `[Console]::OutputEncoding` una
  sola vez, en la preparación; no alcanzaba con Python 3.12 y dependía de
  correrla en la misma consola.
- **Llevar:** NUCLEO con el panel, cable T para llevar la misma señal a `A0`
  (`PA0`) y `A1` (`PA1`), multímetro, cable para la llave de rango (`D5` y
  `D6` a `GND`).

## 1. Montaje

- La misma señal del generador en `A0` y `A1`, masa del generador a `GND`.
- **Offset de 1,65 V.** Ajustar amplitud y offset **con la salida apagada**,
  y recién después conectar y encenderla: sin offset, el pin baja de
  −0,3 V, el mínimo absoluto (estado del 26/10, §3).
- Llave de rango: `D5` a `GND` (10 V), salvo donde se indique.
- **El visor:** `cd software\uart_adc_viewer; python app.py`, elegir
  `$puerto`, `921600` baud, **Conectar**. El visor y los scripts usan el
  mismo puerto: **nunca a la vez**. Cerrar el visor (o **Desconectar**) antes
  de correr un script.

## 2. El 3V3 y la amplitud del generador

Explica el −0,6 % común a V e I de las fotos del 26/10.

1. **3V3 de la NUCLEO:** multímetro en continua entre el pin `3V3` del
   conector Arduino (`CN6`) y `GND`, con el panel conectado y la placa
   corriendo. En la NUCLEO, `VDDA` sale del mismo 3V3. Anotar el valor.
2. **Amplitud del generador:** con la senoidal de 50 Hz, 2 Vpp y 1,65 V de
   offset ya conectada a los dos pines, multímetro en alterna entre la T y
   `GND`. Una senoidal de 2 Vpp da 0,7071 Vrms. Anotar el valor.

**Cómo leerlo.** El ST-LINK marcó 3,23 a 3,24 V de tensión de destino en la
PC de Francisco, pero esa lectura no es precisa: vale la del multímetro. El
firmware convierte con 3,3 V, y el código del ADC es `Vin/VDDA · 4095`, así
que **si `VDDA` está por debajo de 3,3 V las lecturas salen más altas, no más
bajas** (×3,3/`VDDA`). En ese caso el −0,6 % vendría del generador, y sería
mayor que 0,6 % (con 3,24 V, el generador tendría que dar un 2,4 % menos).
Con el 3V3 y la amplitud medidos, se separan las dos causas: lo que quede
después de corregir por 3,3/`VDDA` es del generador.

## 3. B4: pantalla y visor a la vez

Rango de 10 V (`D5`), 2 Vpp con 1,65 V de offset. En cada caso, esperar unos
5 s con la señal estable y, **en el mismo momento**, sacar una foto de la
pantalla y una captura del visor. Recorrer las tres páginas de la pantalla
con el pulsador externo, así se ven las 12 magnitudes. Desde el
[issue #33](https://github.com/ebelmonteutn/power-meter/issues/33) (en `main`
desde el 13/11) las páginas no se cambian con `B1`, que quedó sin uso.

| # | Señal | V | I | P ≈ S | FP | THD | Notas |
|---|---|---|---|---|---|---|---|
| 1 | Senoidal 50 Hz (la de B3) | 4,29 | 0,707 | 3,03 | 1,000 | ≈ 0 | `Rango: 10V` en blanco, `SAT` en guiones, `CAL:PEND` |
| 2 | Senoidal 30 Hz | 4,29 | 0,707 | 3,03 | 1,000 | ≈ 0 | f = 30,00 |
| 3 | Senoidal 100 Hz | 4,29 | 0,707 | 3,03 | 1,000 | ≈ 0 | f = 100,00 |
| 4 | Cuadrada 50 Hz | 6,06 | 1,000 | 6,06 | 1,000 | 47,2 % | THD en los dos canales |

Los valores son con la nominal del rango de 10 V (`10/1,65` V por volt en el
pin) y la corriente en identidad (1 A/V); con el −0,6 % del 26/10 salen un
poco más bajos (4,26, 0,703, 3,0). Q y D ≈ 0 en las senoidales.

**Criterio:** en los cuatro casos, las 12 magnitudes de la pantalla y del
visor coinciden en el último dígito que muestra la pantalla. Si en algún caso
el THD sale inválido, guiones en la pantalla y la bandera en el visor.

### 3.1 El smoke test en cada caso, y el cierre de ventana con senoidal

El visor y el smoke test usan el mismo puerto, así que no corren a la vez: en
cada caso, después de la foto y de la captura del visor, **Desconectar** el
visor y correr el smoke test **sin tocar el generador**. En el caso 4 la
corrida es la de la cuadrada del §4.

**Caso 1, el cierre de ventana con senoidal.** El cierre de ventana de
`process_adc_block` en Release se midió sólo con ruido, sin fundamental
válida: 5,7 ms, sin las dos RFFT de 2048, el THD ni los fasores. Con una
senoidal de 50 Hz tiene que dar más; la estimación era de 7 a 9 ms, por
debajo del período de bloque de 12,8 ms (*supersedida* el 13/11: con una
fundamental válida el cierre da 11,7 a 11,8 ms, medido con zumbido el
14/11 en el §0.5 de la
[hoja del laboratorio](2026-11-13-hoja-laboratorio.md))
([registro del 10/11, §4.3](https://github.com/ebelmonteutn/power-meter/blob/main/docs/status/2026-11-10-ensayos-en-casa-pr28-pr29-pr32.md#43-los-57-ms-del-cierre-contra-los-311-ms-de-la-p3),
en `main`). El `MSG_STATUS` guarda el mínimo y el máximo **desde el
arranque**, así que, para que salgan sólo con senoidal:

1. con la senoidal de 50 Hz ya aplicada, pulsar `RESET` (el negro de la
   NUCLEO) y esperar a que se dibuje la pantalla;
2. la foto y la captura del visor del caso 1;
3. **Desconectar** el visor y:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 60 --guardar-llegadas $cap\b4-1-senoidal-50hz.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b4-1-senoidal-50hz.txt
```

**Casos 2 y 3**, 30 s cada uno, con `b4-2-senoidal-30hz` y
`b4-3-senoidal-100hz` en los dos nombres:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\b4-2-senoidal-30hz.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b4-2-senoidal-30hz.txt
```

**Esperado en las tres corridas:**

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0` |
| `Estado del firmware` | cola llena, reinicios del ADC, huecos de adquisición y tramas descartadas por la UART en 0 |
| `process_adc_block`, cierre de ventana, en el caso 1 | el mínimo, el máximo y el último **por debajo de 12,8 ms**; unos 11,7 a 11,8 ms, con 1 ms de margen (máximo de 11,757 ms con zumbido en el §0.5 de la hoja, 14/11; los 7 a 9 ms que se esperaban quedan *supersedidos*, 13/11). Anotarlos: es el dato que falta |
| `process_adc_block`, bloques intermedios | de 1,56 a 1,58 ms con el #32, como con ruido: no dependen de la señal |
| `VOLTAGE_OVER_RANGE` | 0 |

En los casos 2 y 3 el mínimo y el máximo arrastran los del caso 1; el
último es el de la señal de ese caso.

## 4. La cuadrada de 2 Vpp con el script

La del 26/10 encendió el indicador de rango en rojo en una foto, en el rango
de 10 V, y el umbral no lo explica (estado del 26/10, §5). Se repite igual:
`D5` a `GND`, cuadrada de 50 Hz, 2 Vpp y 1,65 V de offset. **No tocar el
generador durante las dos corridas.** Cerrar el visor antes.

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\cuadrada-2vpp.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\cuadrada-2vpp.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 3 --waveform square --tag cuadrada_2vpp_d5 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\cuadrada-2vpp-acquire.txt
```

Esta corrida del smoke test es también la del caso 4 de B4 (§3.1).

- El smoke test informa en cuántas ventanas se encendió
  `VOLTAGE_OVER_RANGE` (bit 12). Con 2 Vpp reales tiene que ser 0.
- `acquire_signals.py` da el pico a pico real de `CH0`. El aviso empieza en
  2,217 Vpp en el pin.
- Mirar la pantalla durante la corrida: si el rango se pone en rojo, anotar
  cuándo.

**Si el bit 12 se enciende con 2 Vpp reales, hay un problema del firmware**
que la prueba de host (`check_square_over_range()`, en 1 V y en 10 V) no ve.
Si se enciende y el pico a pico real pasa de 2,22 V, es la amplitud del
generador.

## 5. B10: sobre-rango, retención y descarte

Senoidal de 50 Hz con 1,65 V de offset, `D5` a `GND`. Para dejar registro
del bit 12, correr el smoke test mientras tanto (sin el visor). Con 120 s
entran los tres pasos sin apuro:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\b10.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10.txt
```

1. **Cruce del umbral.** Subir a 3,2 Vpp. `Rango: 10V` pasa a rojo invertido
   si y sólo si V llega a 6,72, con `CLP` apagado. Con el −0,6 %, 3,2 Vpp se
   leen como 3,18 Vpp y el umbral (3,135 Vpp) se cruza por un 1,5 %. **No
   subir más:** con 3,3 Vpp el mínimo llega a 0 V y enciende `CLP`.
2. **Retención.** Bajar la señal (por ejemplo a 2 Vpp): el rojo sigue unos
   2 s y se apaga.
3. **Descarte al cambiar de rango.** Volver a 3,2 Vpp, bajar la señal y,
   antes de que pasen los 2 s, pasar el cable de `D5` a `D6`: el rojo se
   apaga al apoyar en `D6`. Pasarlo con la señal todavía alta **no** lo apaga
   y no es falla: en el banco la señal entra directo al pin y el umbral
   equivale a 1,108 Vrms en el pin en cualquier rango, así que el rango nuevo
   también está en sobre-rango (criterio del 21/10).

Anotar en cada paso qué mostró la pantalla y, al final, cuántas ventanas
informó el smoke test con `VOLTAGE_OVER_RANGE`.

## 6. Qué traer de vuelta

- Commit del firmware, PC y puerto.
- 3V3 y amplitud del generador medidos con el multímetro.
- Fotos de la pantalla y capturas del visor de los cuatro casos de B4.
- En `$cap` (`software\captures\laboratorio\`): las salidas y las llegadas
  de los smoke tests de B4, de la cuadrada y de B10, y el CSV y la salida de
  `acquire_signals.py`.
- Los tiempos del cierre de ventana con la senoidal de 50 Hz (caso 1 de B4).
- Lo que se vio en la pantalla en cada paso de B10.

---

## 7. Opcional: si se lleva el AFE

Según la tarea 8 del [plan de calibración](../superpowers/plans/2026-10-21-calibracion-por-rango.md#tarea-8-verificación-en-placa-sin-fluke).
Con el firmware de `main` y el registro vacío: la corriente sigue en
identidad, así que la pantalla y el visor muestran el RMS de alterna de
`PA1` en volts. Anotar fecha, posición de los presets (`R8` y `R10`, en
vueltas desde un tope) y `Vcc_3` medido con el multímetro.

- **Continuidad de `J15`.** Con el AFE **sin alimentación**, multímetro en
  continuidad entre cada pin de `J15` y la salida del canal de tensión que va
  a `PA0`. Anotar qué pin es: el protocolo de tensión manda medir en
  `J15.1`, pero en la netlist del 05/09 `J15.1` es `Vcc_3`.
- **M1: ganancia de `U11A`.** Pinza desconectada, generador en `J19`, 50 mV
  RMS senoidal a 50 Hz, **sin offset**. Medir la amplitud en `J19` con el
  multímetro. `G_U11 = V_PA1,ac / V_J19`. Esperado: ×13,0 da unos 0,65 V
  RMS en `PA1`, y ×0,963, unos 48 mV. **G de 11 a 16: sin rework. G de 0,8 a
  1,2: con rework a ganancia unitaria. Otro valor: parar y revisar el
  montaje.** La verificación con carga y pinza (adaptador separador de línea,
  nunca abrir un cable, no más de 5 A·vuelta) es opcional y no hace falta
  para este bloque.
- **M2: reposo de `PA0` con `R7` = 5k6.** AFE alimentado, bornera de tensión
  `J18` en cortocircuito, sin señal, en cada posición de la llave (`D2`,
  `D4`, `D5`, `D6` y `D7`). Leer la media de `CH0` en el visor
  (cuentas · 3,3/4095) y el multímetro en el pin `A0` de la NUCLEO. **Primero
  sin tocar los presets:** unos 1,52 V indican `R8` de 3k3, y unos 1,70 V,
  `R8` de 5k. Recién después se centra con `R8`. Límite: 1,65 ± 0,2475 V;
  meta: ±82,5 mV. Con los presets fijos, el generador en `J18` (50 Hz, cerca
  del 50 % del fondo de escala de 1 V o de 10 V) tiene que dar una lectura
  dentro de ±10 % de la nominal.
- **Foto de la etiqueta de la pinza**, legible, para confirmar que es la
  SCT-013-100 (100 A/1 V) y no la SCT-013-060 del diseño P0.
