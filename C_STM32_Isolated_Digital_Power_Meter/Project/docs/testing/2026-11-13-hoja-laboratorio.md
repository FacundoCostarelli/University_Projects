# Hoja del laboratorio: B4, cuadrada de 2 Vpp, B13 y B10

Todo lo de la visita al laboratorio en una hoja, en el orden en que se hace.
Se arma sobre las guías vigentes, que tienen el detalle y el porqué de cada
criterio:

- [guía de B4, B10 y la cuadrada](2026-11-05-guia-laboratorio-b4-b10.md)
  (PR #19), con el smoke test en cada caso de B4 y el cierre de ventana con
  senoidal;
- [guía de los armónicos, B13](2026-11-05-guia-armonicos-laboratorio.md)
  (PR #32, en `main`).

**`main` tiene el #32, el #36 y el #35 desde el 13/11:** un solo firmware
con los armónicos y el pulsador externo, verificado antes en casa (§0), y el
smoke test que separa la demora del transporte. Las páginas se cambian con
**el pulsador externo**; donde una guía diga todavía «pulsar `B1`», es el
pulsador.

El bloque opcional del AFE (§7 de la guía de B4, con M1 y M2) queda fuera de
esta hoja. El diagnóstico de la AFE por lo que mostró la página 3 el 17/11
está en el [§10](#10-diagnóstico-con-la-afe).

**El generador del laboratorio tiene salida High-Z** (18/11), como suponían
las guías, y la hoja está escrita para ese caso. **La medición en la
protoboard antes de enchufar `A0` y `A1` sigue siendo obligatoria**
([el generador en High-Z](#el-generador-en-high-z-medido-en-la-protoboard)).
Si ese generador no está, se usa el
[respaldo de 50 Ω](#respaldo-el-generador-de-50-ω) (16/11).

**La visita pasa de las dos horas.** Qué es imprescindible y qué se deja si
se acaba el tiempo está en [Orden y tiempos](#orden-y-tiempos) (18/11).

**Resultados de la visita del 19/11:** en el
[registro de los ensayos del laboratorio](../status/2026-11-19-ensayos-laboratorio.md).
B4, la cuadrada, el cierre de ventana y B13, aprobados; B10, parcial; el §10,
hecho en parte. Lo que quedó pendiente, con el procedimiento, está en la
[hoja de pruebas pendientes](2026-11-28-hoja-pruebas-pendientes.md) (28/11).

## 0. Paso previo, en casa: compilar, grabar y verificar la combinación

Con el #32 y el #35 en `main`, unos días antes del laboratorio. Es la
primera vez que los armónicos de la página 3 y el pulsador externo corren
juntos en la placa: se verifican la página 3, el cambio de página con el
pulsador y un B2 de 60 s con el smoke test. Unos 35 minutos.

**Sin generador:** con las entradas abiertas, la página 3 muestra la
presentación sin fundamental, la de B11 del 10/11. Las barras con armónicos
reales son B13, en el laboratorio.

**Montaje:** NUCLEO-F446RE con el panel, el pulsador en CN5 (NA a `D15`, NC
a `D14` y C a `GND`, pin 7), `D5` a `GND` (rango de 10 V) y nada en `A0`
ni en `A1`.

### 0.1 Compilar y grabar

En la copia principal:

```powershell
$repo = "C:\Users\usuario\Documents\power-meter"
$cap = "$repo\software\captures\laboratorio"
$smoke = "$repo\firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
$puerto = "COM5"   # COM6 en la PC de Enzo
New-Item -ItemType Directory -Force $cap | Out-Null
Set-Location $repo
gh pr list --state merged --limit 10
git status -sb
git switch main
git pull
git log -1 --oneline
python tools/build_firmware.py --build
python tools/build_firmware.py --flash-release
(Get-FileHash firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.elf).Hash
Copy-Item firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.elf, firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.map $cap
```

- **Qué commit grabar:** el `HEAD` de `main` con los merges del #32 y del
  #35; `gh pr list` tiene que mostrar los dos como mergeados. El 13/11,
  después de los merges, era `db4e845`. Si después entró algo más a `main`,
  sirve igual: se graba el `HEAD` del día y se anota.
- **`git status -sb`** tiene que estar limpio antes del `git switch main`.
- **Esperado:** el «Resumen por configuración» con Debug y Release en 0
  errores y 0 warnings, y «FLASHEO Y VERIFICACIÓN EXITOSOS».
- **Anotar:** `git log -1 --oneline` y el hash.
- **En la PC de Enzo:** `$repo` es su copia y `$puerto`, `COM6`.

**Este firmware es el que va al laboratorio,** y allá no se compila ni se
graba nada. Si entra a `main` algo que toque el firmware, se recompila y se
repite este paso.

**Acentos en las salidas guardadas:** cada comando que guarda una salida
empieza, en la misma línea, con `[Console]::OutputEncoding` en UTF-8 y corre
Python con `-X utf8`. Hacen falta las dos cosas: Python 3.12 escribe en la
tubería con cp1252, y PowerShell decodifica con la página de la consola.
Copiar cada comando entero, sin separar la primera parte.

### 0.2 El pulsador y la página 3

1. Después de grabar: `ADQ:RUN`, `Rango: 10V`, `Pag 1/3` y, a la derecha
   del pie, `Boton: pagina` en gris.
2. Pulsar el pulsador externo seis veces, una por segundo: `2/3`, `3/3`,
   `1/3`, `2/3`, `3/3` y `1/3`, una página por pulsación. Pulsar `B1`: no
   pasa nada.
3. Ir hasta `Pag 3/3` y comparar con la tabla. Sacar una foto.

| Campo | Esperado |
|---|---|
| THDu y THDi | guiones |
| FP1 y su `ind`/`cap` | guiones |
| FC `V` | con número; el 10/11 dio 3,09 |
| FC `I` | con número, o alternando con guiones; el 10/11 dio 2,54 |
| Encabezado de la zona | `I`, `H-- -----%` y `esc ----` |
| Barras | ninguna: un guion gris corto en cada uno de los catorce lugares |
| Debajo del eje | `3 5 7 9 11 13 15` |
| Pie | `Rango: 10V` y `Boton: pagina`, sin textos encimados |

Si el zumbido de la red se cuela con una fundamental válida, el THD, FP1 y
las barras muestran números: no es falla, anotarlo con la foto.

### 0.3 Smoke test de 60 s con B2

Con la página 3 en pantalla:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 60 --guardar-llegadas $cap\casa-b2-combinacion.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\casa-b2-combinacion.txt
```

- **De 0 a 15 s:** nada, en la página 3.
- **De 15 a 40 s:** pulsar el pulsador externo cada ~300 ms. Cada vez que
  pasa por la página 3 se redibujan las barras.
- **De 40 a 60 s:** volver a la página 3 y dejarla.

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0 de` unas 300 |
| `MSG_STATUS válidas` | unas 60 |
| `Saltos de timestamp en MSG_SAMPLES sin tramas perdidas` | `0` |
| `Frecuencia de muestreo efectiva` | 10 kHz dentro de la incertidumbre o de la tolerancia, en `1 tramo(s) sin huecos` |
| `hueco(s) en las llegadas` | no aparece |
| `Estado del firmware` | cola llena, reinicios del ADC, huecos de adquisición y tramas descartadas por la UART en 0 |
| `process_adc_block`, bloques intermedios | de 1,56 a 1,58 ms, como el #32 solo (1,563 a 1,572 ms el 10/11): el pulsador se lee fuera de `process_adc_block` y no suma |
| `process_adc_block`, cierre de ventana | último y mínimo de 5,6 a 6,0 ms, como el #32 solo (5,699 a 5,957 ms) y el #35 solo (5,644 a 5,825 ms); con ruido, sin fundamental. El máximo es desde el arranque: si en el 0.2 el zumbido dio una fundamental válida, llega a unos 11,6 a 11,8 ms (§0.5, confirmado el 14/11) |
| `DIAGNÓSTICO` | ninguno |

En la pantalla: `ADQ:RUN` toda la corrida, `PM` nunca se enciende, el pie
en `Boton: pagina` y, al terminar en la página 3, los catorce guiones sin
restos de otra página.

### 0.4 Qué pegarme

- `git log -1 --oneline` y el hash del 0.1;
- el contenido de `casa-b2-combinacion.txt`;
- la foto de la página 3;
- lo que no coincida con las tablas del 0.2 y del 0.3.

Si algo no coincide, avisarme antes de ir: puede convenir llevar otro
firmware, como dice el §9.

### 0.5 El cierre con fundamental válida, con zumbido en `A0`

**Por qué.** El 0.3 del 13/11 dio el último y el mínimo del cierre en
5,731 y 5,705 ms, como se esperaba, pero el máximo en **11,583 ms**. El
`MSG_STATUS` guarda el máximo desde el arranque (837,8 s en esa corrida),
así que pudo salir del 0.2, con la placa en la mano y las entradas al aire.
Los contadores de cola llena, huecos y descartes de la UART también son
desde el arranque, y siguieron en 0: ese cierre no hizo perder nada.

**La explicación probable.** Las dos RFFT de 2048, los armónicos, el THD y
los fasores de la fundamental corren sólo si la frecuencia estimada de V cae
entre 30 y 100 Hz (`validated_fundamental_hz()` en `signal_processor.c`); el
mínimo de 1 mV de la fundamental se mira después, sobre el resultado de la
RFFT. Con las entradas al aire, la frecuencia por cruces da cualquier valor
(520,8 Hz en la última ventana del 0.3) y ese camino no corre; basta que el
zumbido de 50 Hz domine una ventana para que corra entero. Esa ventana
costaría 11,583 − 5,73 = 5,85 ms más. Con lo que cuesta una pasada sobre
2000 muestras en el cierre con ruido, unos 0,2 ms en `-Os`, las dos RFFT,
los dos productos por la Hann y los fasores (2000 iteraciones con dos
osciladores) dan de 5 a 6 ms: cuadra. La estimación anterior, de 1,5 a 3 ms
más y un cierre de 7 a 9 ms, era baja (*supersedida*, 13/11).

**Confirmarlo en casa, sin generador, unos 5 minutos:**

1. Pulsar `RESET` sin tocar nada, con las entradas al aire, y pasar a la
   página 1 con el pulsador.
2. Smoke test de 30 s, sin tocar la placa:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\casa-cierre-ruido.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\casa-cierre-ruido.txt
```

3. Un cable de unos 20 cm en `A0`, con la otra punta suelta. Tocar primero
   el `GND` de la NUCLEO, y después sostener la punta suelta entre los
   dedos. La página 1 tiene que mostrar una frecuencia cerca de 50 Hz; si
   no, acercar la mano a un cable de 220 V o a una zapatilla.
4. Sosteniendo el cable, smoke test de 30 s:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\casa-cierre-zumbido.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\casa-cierre-zumbido.txt
```

| Corrida | Esperado |
|---|---|
| `casa-cierre-ruido` | cierre: último, mínimo y máximo de 5,6 a 6,0 ms |
| `casa-cierre-zumbido` | cierre: último de unos 11,6 ms y máximo **por debajo de 12,8 ms**; `VOLTAGE_THD_INVALID` en menos ventanas que el total; cola llena, huecos y descartes de la UART en 0 |

`VOLTAGE_CLIPPED` y `CURRENT_THD_INVALID` pueden aparecer con el zumbido: no
importan acá. Si el máximo de `casa-cierre-ruido` ya da unos 11,6 ms, el
zumbido valida ventanas sin tocar nada; sirve igual, y lo que confirma es
`casa-cierre-zumbido`. Si en `casa-cierre-zumbido` la frecuencia está cerca
de 50 Hz y el último sigue en unos 5,7 ms, la explicación no es esta:
avisarme antes de ir.

Pegarme las dos salidas.

#### Resultado del 14/11: confirmado

Las dos corridas, en el mismo arranque y en orden, con las salidas en
`software/captures/laboratorio/`:

| Línea de la salida | `casa-cierre-ruido` | `casa-cierre-zumbido` |
|---|---|---|
| Condición | tras `RESET`, sin tocar la placa | el cable en `A0`, sostenido; 50,02 Hz en la página 1 |
| `FUNDAMENTAL_INVALID` | 149 de 149 | **0 de 150** |
| `VOLTAGE_THD_INVALID` | 149 | 0 |
| `process_adc_block`, cierre: último / mínimo / máximo | 5,834 / 5,725 / 5,971 ms | **11,713** / 5,712 / **11,757** ms |
| `process_adc_block`, intermedios: último / mínimo / máximo | 1,565 / 1,563 / 1,570 ms | 1,565 / 1,555 / 1,573 ms |
| `Tramas inválidas`, saltos, `ADC_DISCONTINUITY` | 0 | 0 |
| Cola llena, reinicios del ADC, huecos, descartes de la UART | 0 | 0 |
| `V/CH0` | 1109 a 1430 | 324 a 3270, sin `VOLTAGE_CLIPPED` |
| Fin de la corrida, desde el arranque | 50,5 s | 164,7 s |

- **Sin fundamental, el cierre no pasa de 6 ms**, ni siquiera en el máximo,
  que tras el `RESET` ya no arrastra el 0.2: los 11,583 ms del 0.3 salieron
  de ahí.
- **Con fundamental válida en todas las ventanas, el cierre da 11,7 a
  11,8 ms.** El mínimo de 5,712 ms del zumbido es de las ventanas con ruido
  de la primera corrida: es el mismo arranque.
- La ruta de la fundamental cuesta 11,757 − 5,971 ≈ 5,8 ms, como se
  estimó. **El margen contra los 12,8 ms queda en 1,04 ms**, no en los
  1,2 ms que se esperaban con 11,6 ms.
- Los intermedios no cambian con la señal.
- Ese margen es el punto de partida del #40: el filtro de retardo
  fraccionario, que entra cuando se calibre la fase (#10), corre en cada
  bloque y se estima en 1,1 a 1,4 ms más. En el laboratorio no corre: el
  registro de calibración está vacío.

## Orden y tiempos

| # | Qué | Dónde | Tiempo | Prioridad |
|---|---|---|---|---|
| 0 | Paso previo: compilar, grabar y verificar la combinación | casa, unos días antes | 35 min, más 5 del §0.5 | hecho en casa |
| 1 | Montaje, el generador en High-Z y la medición en la protoboard | laboratorio | 15 min | imprescindible |
| 2 | 3V3 de la NUCLEO y amplitud del generador | laboratorio | 5 min | imprescindible |
| 3 | B4, con el smoke test en cada caso y el cierre de ventana con senoidal | laboratorio | 25 min | imprescindible |
| 4 | La cuadrada de 2 Vpp con el script, que es también el caso 4 de B4 | laboratorio | 5 min | imprescindible |
| 5 | B13, armónicos de la página 3 | laboratorio | 20 min, más 10 del opcional | si hay tiempo: ver el punto de control |
| 6 | B10, sobre-rango, retención y descarte, con el ajuste fino del nivel alto | laboratorio | 15 min | imprescindible |
| 10 | Diagnóstico con la AFE: primero sin ella y después con ella | laboratorio | 45 min | el mínimo, unos 25 min, es imprescindible |
| 7 | Cierre: copiar y revisar | laboratorio | 5 min | imprescindible |

**Con todo, unos 145 minutos en el laboratorio; lo imprescindible, unos
95:** los pasos 1 a 4, B10, el mínimo del §10 y el cierre.

- **Por qué B10 y el §10 van antes que B13.** B10 y los pasos del §10.4
  necesitan el osciloscopio del laboratorio, y el firmware queda congelado
  hasta tener el §10: el caso A da el ruido para elegir el umbral de la
  corriente, y la comparación con y sin la AFE dice si hace falta el
  pasabajos (#41). B13 no necesita osciloscopio, porque el multímetro alcanza
  para la medición en la protoboard: se puede hacer después, con cualquier
  generador que tenga cuadrada y triangular.
- **Punto de control, al terminar el paso 4:** si quedan menos de 75 minutos
  de laboratorio, saltear B13 y seguir con B10. Si al final sobra tiempo, B13
  va antes del cierre, de vuelta en el montaje directo: unos 5 minutos más
  para volver a medir el generador en la protoboard.
- **Si se acaba el tiempo, se deja en este orden:**
  1. el opcional de B13 (5.5);
  2. del §10, los casos C y E y los pasos 3, 4 y 7 del osciloscopio;
  3. B13 entero;
  4. del §10, el caso H y los pasos 1, 5 y 6 del osciloscopio.
- **Lo imprescindible no se deja:** los pasos 1 a 4, B10, el cierre y, del
  §10, los casos F, G, B, B', D y A y el paso 2 del osciloscopio.

El orden aprovecha cada señal: la cuadrada de B4 sigue sin tocar el
generador en el script y en B13, y B10, que sube la amplitud cerca del límite
y mueve la llave de rango, va después. El §10 arranca con el montaje de B10,
sin la AFE, y lo cambia una sola vez, para pasar a la AFE. El cierre (§7)
queda para el final.

## Qué llevar

- NUCLEO-F446RE con el panel ILI9341, y el cable USB.
- **El pulsador externo con sus tres cables**, conectado a CN5: NA a `D15`,
  NC a `D14` y C a `GND` (pin 7); la luz sin conectar
  ([cableado](https://github.com/ebelmonteutn/power-meter/blob/main/docs/hardware/tft-ili9341-cableado.md#pulsador-de-cambio-de-página-issue-33)).
- **El cable para la llave de rango:** `D5` a `GND` (10 V), y pasarlo a `D6`
  en B10.
- **La protoboard y los Dupont** (el «cable T» de las guías): la señal del
  generador a una fila (la fila de señal) y la masa a otra (la fila de
  masa); de la fila de señal, un Dupont a `A0` (`PA0`) y otro a `A1`
  (`PA1`); de la de masa, uno a `GND`. Si hay, un cable BNC a cocodrilos;
  si no, pedirlo en el laboratorio.
- **El multímetro.** En el laboratorio, pedir **el generador con salida
  High-Z** y **un osciloscopio**: es el preferido para la medición en la
  protoboard, y obligatorio en B10
  ([B10, osciloscopio obligatorio](#b10-osciloscopio-obligatorio)) y en el
  §10.4.
- La notebook con el repositorio, y el teléfono para las fotos de la
  pantalla.
- **Para el §10:** la AFE R01 con su fuente, un cable corto para poner en corto
  los bornes 4 y 1 de `J18`, y los Dupont de las salidas de la AFE a `A0`,
  `A1` y `GND`.

## Configuración del generador

**El generador va en High-Z:** así, lo que dice su pantalla es lo que llega
al pin. Aun así, **lo que manda es lo medido en el pin.** En todos los
ensayos, el pin recibe la señal sobre **1,65 V de continua**: 2 Vpp van de
0,65 a 2,65 V. Amplitud y offset se miden **con los Dupont desenchufados de
`A0` y `A1`**, en la fila de señal de la protoboard, como dice el apartado
siguiente; recién después se enchufan. Sin offset, el pin baja de −0,3 V, el
mínimo absoluto.

Las amplitudes de la tabla son **en el pin**, y en High-Z son también lo que
se pone en la pantalla. Con el [respaldo de 50 Ω](#respaldo-el-generador-de-50-ω),
en la pantalla va la mitad.

| Paso | Forma | Frecuencia | Amplitud en el pin | Otros |
|---|---|---|---|---|
| 1 y 2 | senoidal | 50 Hz | 2 Vpp | — |
| 3, caso 1 | senoidal | 50 Hz | 2 Vpp | `RESET` de la NUCLEO con la señal aplicada |
| 3, caso 2 | senoidal | 30 Hz | 2 Vpp | — |
| 3, caso 3 | senoidal | 100 Hz | 2 Vpp | — |
| 3, caso 4, y 4 | cuadrada | 50 Hz | 2 Vpp | ciclo de trabajo de 50 %; **no tocar el generador** hasta terminar el paso 4 |
| 5.1 | cuadrada | 50 Hz | 2 Vpp | la misma del paso 4 |
| 5.2 | triangular | 50 Hz | 2 Vpp | simetría de 50 % |
| 5.3 | senoidal | 50 Hz | 2 Vpp | — |
| 5.4 | senoidal | 120 Hz | 2 Vpp | — |
| 5.5, opcional | senoidal con un armónico | 50 Hz | fundamental de 2 Vpp | sólo el 5.º al 15 % (−16,5 dBc), después sólo el 7.º al 14,3 % (−16,9 dBc) |
| 6 | senoidal | 50 Hz | 3,2 Vpp, 2 Vpp, 3,2 Vpp y 2 Vpp | **no pasar de 3,2 Vpp**, y ver [B10, osciloscopio obligatorio](#b10-osciloscopio-obligatorio): el límite real es el 3V3 medido en el paso 2 |

## El generador en High-Z, medido en la protoboard

El generador del laboratorio tiene salida High-Z (18/11). En ese modo, lo
que dice su pantalla es lo que llega al pin, que es de alta impedancia como
el osciloscopio y el multímetro. **La medición en la protoboard antes de
enchufar es obligatoria igual.** Si ese generador no está, el
[respaldo de 50 Ω](#respaldo-el-generador-de-50-ω) dice qué cambia; la
medición es la misma.

### Por qué medir igual

- **Muchos generadores vuelven a 50 Ω al apagarlos y prenderlos.** En ese
  modo, el pin recibe **el doble** de lo que dice la pantalla, y también el
  doble del offset: con 2 Vpp y 1,65 V en la pantalla llegan 4 Vpp sobre
  3,3 V, de 1,3 a 5,3 V. El ADC satura en `VDDA`, enciende `CLP` y se pierde
  toda la medición ([qué cambia entre High-Z y 50 Ω](#qué-cambia-entre-high-z-y-50-ω)).
- `PA0` y `PA1` son `FT` (DS10693 Rev 11, tabla 10), con un máximo absoluto
  de VDD + 4,0 V (tabla 13). Así, un error del doble probablemente no rompe
  el pin en el momento. Pero la hoja de datos no dice que esa tolerancia
  valga con el pin como entrada analógica, y **no hay que probarlo.**
- La unidad de la amplitud, la atenuación de la punta y el cableado también
  se confirman sólo midiendo.

### Poner el generador en High-Z

- Suele estar en un menú **Utility** (o Utilidades), **Output** u **Output
  Setup**, o en el botón del canal (`CH1`), en un ítem **Load**, **Output
  Load** o **Impedance**. El valor es **High-Z** (o «HighZ», «Hi-Z», «INF»,
  «Infinite»); el otro suele ser **50 Ω**. Algunos aceptan una carga
  cualquiera.
- Muchos muestran el modo en la pantalla, junto al canal.
- **Revisarlo cada vez que se enciende:** muchos vuelven a 50 Ω.
- **La unidad de amplitud tiene que ser Vpp,** no Vrms ni dBm.
- **Si no tiene la opción,** o el generador es otro, seguir con el
  [respaldo](#respaldo-el-generador-de-50-ω).

### La medición en la protoboard, antes de enchufar

**Instrumento:** el osciloscopio, preferido; si no hay, el multímetro.

- **Osciloscopio:** acoplamiento en **DC**, porque en AC el offset no se ve.
  La atenuación del canal tiene que coincidir con la de la punta (×1 o ×10):
  con la punta en ×10 y el canal en ×1, todo se lee diez veces menor. Leer
  el mínimo, el máximo, el Vpp y el valor medio.
- **Multímetro:** en continua da el offset. En alterna da el valor eficaz
  sin la continua, y lo que lee con la cuadrada y la triangular depende de
  si es True RMS (ver las tablas). Muchos multímetros miden alterna desde
  40 o 45 Hz: ajustar con 50 Hz.
- **La masa de la punta, sólo a la fila de masa.** El generador y el
  osciloscopio comparten la tierra del enchufe.

**Pasos:**

1. **Los Dupont desenchufados** de `A0` y `A1`. El de `GND` puede quedar.
   La salida del generador, apagada.
2. **Senoidal de 50 Hz y amplitud baja:** en la pantalla, **1 Vpp y
   0,825 V** de offset, la mitad de lo que tiene que llegar. Así, si el
   generador quedó en 50 Ω, el pin recibe lo justo y no el doble.
3. **Encender la salida y medir** en la fila de señal:
   - **1 Vpp sobre 0,83 V** (de 0,33 a 1,33 V): está en High-Z. Poner
     **2 Vpp y 1,65 V** en la pantalla y medir otra vez: de 0,65 a 2,65 V.
   - **2 Vpp sobre 1,65 V** (de 0,65 a 2,65 V): la pantalla supone 50 Ω.
     Apagar la salida, pasarlo a High-Z y volver al paso 2. Si no se puede,
     seguir con el [respaldo](#respaldo-el-generador-de-50-ω): ya está en el
     valor correcto.
   - **Otra cosa:** no seguir. Revisar la unidad (Vpp), la atenuación de la
     punta, los botones de atenuación y el cableado.
4. **Ajuste fino** a lo que pide la tabla del ensayo. El osciloscopio tiene
   de 2 a 3 % de error vertical: alcanza para la forma, el mínimo, el máximo
   y un error del doble. Para el ajuste fino, el multímetro, si hay: la
   continua de 1,63 a 1,67 V y la alterna dentro de ±1 % de la tabla.
5. **Anotar en el [registro](#registro-del-generador) los valores de pantalla
   que dan eso en el pin.** Durante el ensayo, **tipearlos con el teclado**,
   no girar la perilla: un dígito equivocado salta diez veces.
6. **Apagar la salida, enchufar los Dupont en `A0` y `A1` y encenderla.** El
   osciloscopio puede quedar en la fila de señal durante todo el ensayo; en
   B10 tiene que quedar.
7. **Al cambiar la forma o la frecuencia,** volver a mirar el Vpp y el
   offset. En los generadores digitales la amplitud en Vpp se conserva al
   cambiar la forma, pero no hay que darlo por hecho.

**La confirmación del propio ADC.** El smoke test informa `V/CH0: min=… max=…`
en cuentas, que son `Vpin/VDDA · 4095`. Con 2 Vpp sobre 1,65 V y
`VDDA` = 3,3 V, unas **807 y 3288**, más o menos unas decenas por el ruido.
Si el máximo llega a 4091 o más, hay `CLP`: el pin recibe de más.

### Lo que tiene que llegar al pin, por ensayo

En las tablas, **el pin** (mínimo, máximo, Vpp y continua) y las dos lecturas
de alterna del multímetro: **True RMS** y **de promedio** (la mayoría de los
baratos, calibrados para senoidal). A la derecha, qué poner en la pantalla
del generador en High-Z; con el [respaldo de 50 Ω](#respaldo-el-generador-de-50-ω),
va la mitad. El ajuste fino es siempre por medición.

**B4 (paso 3, casos 1 a 3) y los pasos 1 y 2:**

| Caso | Forma | Mín | Máx | Vpp | Continua | Alterna, True RMS | Alterna, de promedio | Pantalla del generador |
|---|---|---|---|---|---|---|---|---|
| 1, 2, 3 | senoidal 50, 30 y 100 Hz | 0,65 V | 2,65 V | 2,00 V | 1,65 V | 0,707 V | 0,707 V | 2 Vpp, 1,65 V |

**La cuadrada (paso 3, caso 4, y paso 4):**

| Caso | Forma | Mín | Máx | Vpp | Continua | Alterna, True RMS | Alterna, de promedio | Pantalla del generador |
|---|---|---|---|---|---|---|---|---|
| 4 | cuadrada 50 Hz, 50 % | 0,65 V | 2,65 V | 2,00 V | 1,65 V | 1,000 V | 1,11 V | 2 Vpp, 1,65 V |

En el paso 4 importa el pico a pico real: el aviso de sobre-rango empieza en
2,217 Vpp de cuadrada. Con el osciloscopio, anotar el Vpp medido.

**B13 (paso 5):**

| Caso | Forma | Mín | Máx | Vpp | Continua | Alterna, True RMS | Alterna, de promedio | Pantalla del generador |
|---|---|---|---|---|---|---|---|---|
| 5.1 | cuadrada 50 Hz | 0,65 V | 2,65 V | 2,00 V | 1,65 V | 1,000 V | 1,11 V | 2 Vpp, 1,65 V |
| 5.2 | triangular 50 Hz | 0,65 V | 2,65 V | 2,00 V | 1,65 V | 0,577 V | 0,555 V | 2 Vpp, 1,65 V |
| 5.3 y 5.4 | senoidal 50 y 120 Hz | 0,65 V | 2,65 V | 2,00 V | 1,65 V | 0,707 V | 0,707 V | 2 Vpp, 1,65 V |
| 5.5 | 5.º al 15 % | desde 0,50 V | hasta 2,80 V | hasta 2,30 V | 1,65 V | 0,715 V | no sirve | fundamental de 2 Vpp, 1,65 V |
| 5.5 | 7.º al 14,3 % | desde 0,51 V | hasta 2,79 V | hasta 2,29 V | 1,65 V | 0,714 V | no sirve | fundamental de 2 Vpp, 1,65 V |

- **En el 5.5 el Vpp total depende de la fase del armónico.** El peor caso
  sigue dentro de 0 a 3,3 V.
- **Si el generador define la amplitud como el Vpp total y no el de la
  fundamental,** la fundamental queda algo más chica. Lo que mira B13 es el
  porcentaje, que no cambia.

**B10 (paso 6):**

| Nivel | Forma | Mín | Máx | Vpp | Continua | Alterna, True RMS | Alterna, de promedio | Pantalla del generador |
|---|---|---|---|---|---|---|---|---|
| alto | senoidal 50 Hz | 0,05 V | 3,25 V | 3,20 V | 1,65 V | 1,131 V | 1,131 V | 3,2 Vpp, 1,65 V |
| bajo | senoidal 50 Hz | 0,65 V | 2,65 V | 2,00 V | 1,65 V | 0,707 V | 0,707 V | 2 Vpp, 1,65 V |

### B10, osciloscopio obligatorio

- **El nivel alto ya queda casi en el límite:** 3,2 Vpp sobre 1,65 V van de
  0,05 a 3,25 V.
- **Con un error del doble, lo supera de lejos:** 6,4 Vpp sobre 3,3 V, de
  0,1 a 6,5 V.
- **El ajuste del nivel alto es angosto por los dos lados.** Los dos
  límites están fijos en cuentas del ADC, que mide contra `VDDA`:
  - **Arriba, `CLP`** se enciende desde el código 4091
    (`MEASUREMENT_WINDOW_CLIP_HIGH_CODE`) y, abajo, desde el 4. En volts
    eso es `VDDA`, no 3,3 V, y en la NUCLEO `VDDA` es el 3V3 que se mide en
    el paso 2. El ST-LINK marcó 3,23 a 3,24 V en la PC de Francisco: con
    eso, los 3,25 V del máximo ya encienden `CLP`.
  - **El umbral de sobre-rango** equivale a 1,108 Vrms con la conversión
    nominal de 3,3 V: **3889 cuentas pico a pico** de senoidal (3,134 Vpp con
    `VDDA` = 3,3 V). 3,2 Vpp lo pasan por sólo un 2 %.
- **El objetivo, en cuentas:** `V/CH0` con **mínimo de 50 a 80 y máximo de
  4015 a 4045**. Así quedan por lo menos 46 cuentas hasta `CLP` y un 1 % sobre
  el umbral. Con `VDDA` = 3,3 V son los 3,2 Vpp sobre 1,65 V de la tabla.
  Con `VDDA` más bajo hacen falta menos volts: offset = la mitad del 3V3
  medido y Vpp = 3,2 × 3V3/3,3. Con 3,24 V, **3,14 Vpp sobre 1,62 V**.
- **Cómo ajustarlo:**
  1. Con el osciloscopio y los Dupont desenchufados, llevarlo cerca del
     objetivo en volts. Eso descarta un error del doble.
  2. Si hay multímetro: la continua en la mitad del 3V3 medido, ±10 mV, y la
     alterna en 1,131 × 3V3/3,3 Vrms, ±1 %.
  3. Enchufar los Dupont y correr un smoke test corto, que guarda su salida:

     ```powershell
     [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 5 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10-ajuste.txt
     ```

     Leer `V/CH0: min=… max=…`. Si queda fuera del objetivo, corregir de a
     0,01 V (el offset mueve los dos, la amplitud los separa) y repetir.
     Anotar en el registro los valores de pantalla que lo cumplen.
  4. Volver al nivel bajo y esperar a que `Rango: 10V` vuelva a blanco
     antes de arrancar el smoke test de B10.
- **El osciloscopio queda en la fila de señal durante toda la corrida.**
  Antes de cada subida, el valor de pantalla del nivel alto ya tiene que
  estar anotado, para tipearlo.
- **Si `CLP` se enciende,** apagar la salida y volver a ajustar.

### Los scripts no configuran el generador

Ningún comando de la hoja controla el generador: no hay SCPI ni VISA en el
repositorio. El `--waveform square` de `acquire_signals.py` (paso 4) sólo
etiqueta la captura y elige el análisis. El smoke test sólo lee la UART. No
hay nada que adaptar para el modo de carga: el generador se ajusta a mano,
con este apartado.

### Registro del generador

Completarlo en el laboratorio y pegármelo con el resto (§8). Así el registro
dice qué hubo realmente en el pin, no lo que mostró la pantalla.

| Dato | Valor |
|---|---|
| Generador: marca y modelo | |
| ¿Tiene opción de carga? Dónde | |
| Modo usado: High-Z, 50 Ω o sin opción | |
| Osciloscopio: marca, modelo y atenuación de la punta | |
| Multímetro: marca, modelo, ¿True RMS? | |
| 3V3 medido en el paso 2 | |

| Paso | Señal | Pantalla del generador: amplitud y offset | En el pin: mín, máx y Vpp (osciloscopio) | En el pin: continua y alterna (multímetro) | `V/CH0` del smoke test: mín y máx |
|---|---|---|---|---|---|
| 1 a 3, casos 1 a 3 | senoidal 50, 30 y 100 Hz | | | | |
| 3, caso 4, y 4 | cuadrada 50 Hz | | | | |
| 5.1 | cuadrada 50 Hz | | | | — |
| 5.2 | triangular 50 Hz | | | | — |
| 5.3 y 5.4 | senoidal 50 y 120 Hz | | | | — |
| 5.5 | 5.º y 7.º armónico | | | | — |
| 6, nivel alto | senoidal 50 Hz | | | | |
| 6, nivel bajo | senoidal 50 Hz | | | | |

## 1. Montaje y verificación del generador

En el laboratorio, abrir PowerShell y volver a definir las variables, que no
quedan de casa:

```powershell
$repo = "C:\Users\usuario\Documents\power-meter"
$cap = "$repo\software\captures\laboratorio"
$smoke = "$repo\firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
$puerto = "COM5"   # COM6 en la PC de Enzo
Set-Location $repo
```

1. NUCLEO con el panel, el pulsador en CN5 y el cable de rango de `D5` a
   `GND`. Conectar el USB: `ADQ:RUN`, `Rango: 10V` y `Boton: pagina`.
2. **El generador en High-Z, con los Dupont desenchufados de `A0` y `A1`:**
   hacer [la medición](#la-medición-en-la-protoboard-antes-de-enchufar) hasta
   que la fila de señal reciba la senoidal de 50 Hz de 2 Vpp sobre 1,65 V: de
   0,65 a 2,65 V con el osciloscopio; 1,65 V en continua y 0,707 V en alterna
   con el multímetro. Empezar con 1 Vpp y 0,825 V en la pantalla: si llega el
   doble, el generador quedó en 50 Ω. Completar el
   [registro](#registro-del-generador): modelo, modo de carga y valores de
   pantalla.
3. Apagar la salida, enchufar los Dupont en `A0` y `A1` (la masa ya en
   `GND`) y encenderla. El osciloscopio puede quedar en la fila de señal.
4. **El visor,** en su propia ventana, así la consola queda libre para los
   scripts:

   ```powershell
   Start-Process python -ArgumentList "app.py" -WorkingDirectory "$repo\software\uart_adc_viewer"
   ```

   Elegir `$puerto`, `921600` baud, **Conectar**. El visor y los scripts
   usan el mismo puerto: **nunca a la vez**; **Desconectar** antes de cada
   script.

## 2. El 3V3 y la amplitud del generador

1. **3V3:** multímetro en continua entre `3V3` de `CN6` y `GND`, con la
   placa corriendo. Anotar.
2. **Amplitud:** en alterna, entre la fila de señal, ya enchufada a `A0` y
   `A1`, y `GND`. 2 Vpp son 0,7071 Vrms. Anotar.

Explican el −0,6 % común a V e I del 26/10: si `VDDA` está debajo de 3,3 V,
las lecturas salen **más altas** (×3,3/`VDDA`); lo que quede después de
corregir por eso es del generador ([guía, §2](2026-11-05-guia-laboratorio-b4-b10.md#2-el-3v3-y-la-amplitud-del-generador)).

## 3. B4: pantalla y visor, con el smoke test en cada caso

Rango de 10 V. En cada caso, con la señal estable unos 5 s: **en el mismo
momento**, una foto de la pantalla y una captura del visor, en las tres
páginas, avanzando con **el pulsador externo**. Después, **Desconectar** el
visor y correr el smoke test **sin tocar el generador**.

| # | Señal | V | I | P ≈ S | FP | THD | Notas |
|---|---|---|---|---|---|---|---|
| 1 | Senoidal 50 Hz | 4,29 | 0,707 | 3,03 | 1,000 | ≈ 0 | `Rango: 10V` en blanco, `SAT` en guiones, `CAL:PEND` |
| 2 | Senoidal 30 Hz | 4,29 | 0,707 | 3,03 | 1,000 | ≈ 0 | f = 30,00 |
| 3 | Senoidal 100 Hz | 4,29 | 0,707 | 3,03 | 1,000 | ≈ 0 | f = 100,00 |
| 4 | Cuadrada 50 Hz | 6,06 | 1,000 | 6,06 | 1,000 | 47,2 % | THD en los dos canales |

Con el −0,6 % del 26/10 salen un poco más bajos (4,26, 0,703, 3,0). Q y
D ≈ 0 en las senoidales.

**Criterio:** en los cuatro casos, las 12 magnitudes de la pantalla y del
visor coinciden en el último dígito que muestra la pantalla. Con el #32 la
página 3 suma cos φ1, el factor de cresta y las barras de los armónicos: el
visor todavía no los muestra, así que no entran en B4; se verifican en B13.

**Caso 1, el cierre de ventana con senoidal.** El `MSG_STATUS` guarda el
mínimo y el máximo desde el arranque, así que primero, con la senoidal de
50 Hz ya aplicada, pulsar **`RESET`** (el botón negro de la NUCLEO) y esperar
a que se dibuje la pantalla. Recién después, la foto, el visor y:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 60 --guardar-llegadas $cap\b4-1-senoidal-50hz.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b4-1-senoidal-50hz.txt
```

**Casos 2 y 3**, 30 s cada uno:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\b4-2-senoidal-30hz.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b4-2-senoidal-30hz.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\b4-3-senoidal-100hz.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b4-3-senoidal-100hz.txt
```

El segundo comando es del caso 3: correrlo recién con la senoidal de 100 Hz.

**Caso 4:** la foto y el visor con la cuadrada, y seguir con el paso 4 sin
tocar el generador.

**Esperado en las corridas:**

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0` |
| `Estado del firmware` | cola llena, reinicios del ADC, huecos de adquisición y tramas descartadas por la UART en 0 |
| `process_adc_block`, cierre de ventana, caso 1 | mínimo, máximo y último **por debajo de 12,8 ms**; unos 11,7 a 11,8 ms, como el zumbido del §0.5 (último 11,713 y máximo 11,757 ms, 14/11), contra 5,7 ms con ruido: queda 1 ms de margen. La estimación de 7 a 9 ms queda *supersedida* (13/11), y los 11,6 ms con 1,2 ms de margen, ajustados con el §0.5 (14/11). **Es el dato que falta** |
| `process_adc_block`, bloques intermedios | de 1,56 a 1,58 ms, como en el 0.3: no dependen de la señal |
| `VOLTAGE_OVER_RANGE` | 0 |
| `DIAGNÓSTICO` | ninguno; uno de «demora del transporte» no hace fallar la corrida (#36) |

En los casos 2 y 3 el mínimo y el máximo arrastran los del caso 1; el
último es el de la señal de cada caso.

**Si el cierre del caso 1 pasa de 12,8 ms** con cola llena y descartes de la
UART en 0, no se perdió nada: el bloque siguiente espera en la cola, que
tiene 3 lugares, y un bloque se pierde recién si uno tarda más de 38,4 ms
([registro del 10/11, §4.1](https://github.com/ebelmonteutn/power-meter/blob/main/docs/status/2026-11-10-ensayos-en-casa-pr28-pr29-pr32.md#41-margen-de-la-cola-de-bloques-en-debug)).
Anotarlo y seguir con la visita: los 12,8 ms son el margen de diseño, no el
límite de pérdida.

## 4. La cuadrada de 2 Vpp con el script

La misma cuadrada, **sin tocar el generador**, con el visor desconectado.
Mirar la pantalla durante las dos corridas: si `Rango: 10V` se pone en rojo,
anotar cuándo.

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 30 --guardar-llegadas $cap\cuadrada-2vpp.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\cuadrada-2vpp.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 3 --waveform square --tag cuadrada_2vpp_d5 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\cuadrada-2vpp-acquire.txt
```

**Esperado:** `VOLTAGE_OVER_RANGE` en 0 ventanas, y el pico a pico real de
`CH0` por debajo de 2,217 Vpp, donde empieza el aviso. Si el bit 12 se
enciende con 2 Vpp reales, es un problema del firmware; si se enciende y el
pico a pico pasa de 2,22 V, es la amplitud del generador.

## 5. B13: armónicos de la página 3

**Si hay tiempo:** si al terminar el paso 4 quedan menos de 75 minutos de
laboratorio, saltear este paso y seguir con el 6
([Orden y tiempos](#orden-y-tiempos)).

Con **el pulsador externo**, hasta `Pag 3/3`. El firmware es el mismo: no
se graba nada. Al cambiar de forma o de frecuencia, mirar el Vpp y el offset
en el osciloscopio, contra [la tabla de B13](#lo-que-tiene-que-llegar-al-pin-por-ensayo),
y anotarlos en el registro. Como la señal es la misma en los dos canales, FP1 da 1.000
con `---` en `ind`/`cap`, y el factor de cresta de V y el de I son iguales.

| # | Señal | Armónico mayor | Escala | THDi | FC `V` e `I` |
|---|---|---|---|---|---|
| 5.1 | Cuadrada 50 Hz | `H3   33.3%`, de 33.2 a 33.4 | `esc  50%` | 47.1 o 47.2 | 1.00 a 1.05 |
| 5.2 | Triangular 50 Hz | `H3   11.1%`, ±0,1 | `esc  20%` | 12.1 | 1.71 a 1.75 |
| 5.3 | Senoidal 50 Hz | unas décimas de %, casi siempre H2 o H3 | `esc   5%` | unas décimas de % | 1.41 o 1.42 |
| 5.4 | Senoidal 120 Hz | `H-- -----%` | `esc ----` | guiones, también THDu y FP1 | 1.41 o 1.42 |
| 5.5 | Opcional: 5.º al 15 % | `H5   15.0%`, ±0,1 | `esc  20%` | — | — |
| 5.5 | Opcional: 7.º al 14,3 % | `H7   14.3%`, ±0,1 | `esc  20%` | — | — |

**Barras:**

- **Cuadrada:** impares que bajan como 1/h; en la escala de 50 %, H3 de 43
  píxeles, H5 de 26, H7 de 18, H9 de 14, H11 de 12, H13 de 10 y H15 de 9,
  ±1. Los pares, de 0 o 1 píxel (hasta 0,8 % es normal), y se mueven.
- **Triangular:** bajan como 1/h²; en la escala de 20 %, H3 de 36 píxeles,
  H5 de 13, H7 de 6 o 7, H9 de 4, H11 de 3, H13 de 2 y H15 de 1, ±1. Los
  pares, al ras.
- **Senoidal:** al ras, o de pocos píxeles.
- **120 Hz:** un guion gris en cada lugar, ninguna barra. Al volver a 50 Hz,
  las barras reaparecen enseguida.

Para el opcional, un solo armónico por vez, y **no usar 20 %**, que queda en
el borde de la escala. Detalle de la escala y de las barras en la
[guía de B13](https://github.com/ebelmonteutn/power-meter/blob/main/docs/testing/2026-11-05-guia-armonicos-laboratorio.md).

## 6. B10: sobre-rango, retención y descarte

Senoidal de 50 Hz, 2 Vpp en el pin, `D5` a `GND`, visor desconectado.
**Antes de empezar, el ajuste del nivel alto** de
[B10, osciloscopio obligatorio](#b10-osciloscopio-obligatorio), con el
osciloscopio en la fila de señal. «3,2 Vpp» y «2 Vpp» son, abajo, los
niveles alto y bajo **en el pin**: tipear los valores de pantalla anotados en
el registro. Arrancar el smoke test y hacer los tres pasos mientras corre:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\b10.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10.txt
```

1. **Cruce del umbral.** Subir a 3,2 Vpp: `Rango: 10V` pasa a rojo
   invertido si y sólo si V llega a 6,72, con `CLP` apagado.
2. **Retención.** Bajar a 2 Vpp: el rojo sigue unos 2 s y se apaga.
3. **Descarte al cambiar de rango.** Volver a 3,2 Vpp, bajar a 2 Vpp y,
   antes de que pasen los 2 s, pasar el cable de `D5` a `D6`: el rojo se
   apaga al apoyar en `D6`. Pasarlo con la señal todavía alta **no** lo apaga
   y no es falla: el umbral equivale a 1,108 Vrms en el pin en cualquier
   rango.

Anotar qué mostró la pantalla en cada paso y cuántas ventanas informó el
smoke test con `VOLTAGE_OVER_RANGE`.

**Después de B10, el [§10](#10-diagnóstico-con-la-afe),** que arranca con
este mismo montaje. El §7 y el §8 van al final.

## 7. Antes de desarmar

Al final de la visita, después del §10.

- Apagar la salida del generador antes de desenchufar los Dupont.
- Revisar que el registro del generador esté completo.
- Revisar que en `$cap` estén los archivos de la lista de abajo.

## 8. Qué guardar y qué pegarme

**Queda en `$cap`** (`software\captures\laboratorio\`, que no se versiona):

| Paso | Archivos |
|---|---|
| 0 | `stm32-f446re-power-meter.elf` y `.map`, `casa-b2-combinacion.txt` y `.csv` |
| 3 | `b4-1-senoidal-50hz.txt` y `.csv`, `b4-2-senoidal-30hz.txt` y `.csv`, `b4-3-senoidal-100hz.txt` y `.csv` |
| 4 | `cuadrada-2vpp.txt` y `.csv`, `cuadrada-2vpp-acquire.txt` y el `capture_square_cuadrada_2vpp_d5_*` de `acquire_signals.py` |
| 6 | `b10-ajuste.txt`, `b10.txt` y `b10.csv` |

**En el teléfono:** las fotos de la pantalla de B4 (las tres páginas de cada
caso), las capturas del visor de B4 y las fotos de la página 3 de B13, mejor
con el display del generador a la vista.

**Pegarme:**

- la PC y el puerto, y si el firmware no es el del paso 0, el
  `git log -1 --oneline` y el hash nuevos;
- el [registro del generador](#registro-del-generador) completo: modelo,
  modo de carga, instrumentos, y por ensayo los valores de pantalla y lo
  medido en el pin;
- del paso 2, el 3V3 y la amplitud;
- del generador, además: ciclo de trabajo de la cuadrada, si tiene modo de
  armónicos y si expresa el armónico en % o en dBc;
- de B10, el contenido de `b10-ajuste.txt`;
- el contenido de `b4-1-senoidal-50hz.txt`, `b4-2-senoidal-30hz.txt`,
  `b4-3-senoidal-100hz.txt`, `cuadrada-2vpp.txt`,
  `cuadrada-2vpp-acquire.txt` y `b10.txt`;
- de B4, sólo lo que **no** coincida entre la pantalla y el visor, con la
  foto y la captura;
- de la cuadrada, si el rango se puso en rojo y cuándo;
- de B13, por caso: armónico mayor, escala, THDi, FC y FP1, y las fotos;
- de B10, qué mostró la pantalla en cada paso;
- si en algún momento el pie pasó a `BOTON: CABLE` o `BOTON: CORTO`, o una
  pulsación no avanzó la página;
- del §10, lo que pide el §10.6;
- qué se dejó por falta de tiempo, si se dejó algo.

## 9. Si la combinación falla en casa

El #32, el #36 y el #35 entraron a `main` el 13/11 (`62e8804`, `c8095b2` y
`19f21dd`), así que la hoja se usa tal cual, con un solo firmware. La
versión anterior de esta sección decía qué cambiaba si faltaba alguno de los
tres merges; queda en la historia del archivo (`20141fa`).

Si el §0 sale mal, avisarme antes de ir, con la salida guardada y la foto.
Según qué falle, hay dos salidas:

| Falla | Qué se lleva |
|---|---|
| el pulsador, con el cableado revisado | el firmware de `c8095b2`, `main` con el #32 y el #36 y antes del #35: las páginas se cambian con `B1`, el botón azul de la NUCLEO, y el pulsador no se lleva |
| la página 3 o el B2 de 60 s | los dos firmwares de la [guía de B13, §0 y §1](2026-11-05-guia-armonicos-laboratorio.md#0-antes-de-salir-los-dos-firmwares-ya-compilados), con `main` antes del #32 para B4, la cuadrada y B10 |

## 10. Diagnóstico con la AFE

Después de B10 y antes del §7. Unos 45 minutos; **el mínimo, unos 25, es
imprescindible:** los casos F, G, B, B', D y A y el paso 2 del osciloscopio.
El caso A da el ruido para elegir el umbral de la corriente, y la comparación
con y sin la AFE dice si hace falta el pasabajos (#41). El firmware es el
mismo del §0: no se graba nada.

**Se empieza sin la AFE** (§10.2), con el montaje de B10, y después se pasa a
la AFE (§10.3 a §10.5): así el montaje cambia una sola vez.

| Parte | Mínimo, imprescindible | Si hay tiempo | Lo primero que se deja |
|---|---|---|---|
| §10.2, sin la AFE | F y G | H | — |
| §10.4, osciloscopio | paso 2 | pasos 1, 5 y 6 | pasos 3, 4 y 7 |
| §10.5, capturas con la AFE | B, B', D y A | — | C y E |

### 10.1 Por qué

El 17/11 se probó con `main` grabado, la AFE en el canal de tensión, una
senoidal de 50 Hz del generador en su entrada y el sensor de corriente sin
cable. Las fotos son `afe-foto1.jpeg` a `afe-foto3.jpeg`, en
`software\captures\laboratorio\` (no se versiona). La página 3 mostró:

| | Foto 1, sólo `A0` en la AFE | Foto 2 | Foto 3 |
|---|---|---|---|
| THDu | 0,5 % | 50,0 % | 0,7 % |
| THDi | 130,7 % | 631,8 % | guiones |
| FP1 | 0,745 | −0,498 | guiones |
| FC de V | 1,77 | 1,93 | 1,84 |
| FC de I | 3,18 | 7,33 | 7,62 |
| Barras de I | escala de 100 %, H2 en 47,5 % | varias en rojo, H13 en 189,9 % | guiones |

Además, el THDu pasó a veces a guiones o a 300–400 %, y la f de la página 1
varió entre 40 y 90 Hz. No se anotaron la amplitud del generador, el borne
ni el selector de rango.

**Lo que dice el código** (18/11, con una réplica del estimador y del THD
del firmware en la PC):

- **La f** sale de contar los cruces ascendentes por cero de V en la ventana
  de 2000 muestras. El detector se rearma recién cuando la señal baja del
  −15 % de su RMS (`frequency_estimate()` en `signal_tools.c`). El ruido
  sólo puede sumar cruces, así que corre la f para arriba. La pantalla la
  muestra entre 30 y 100 Hz; fuera de ese rango, guiones.
- **El THDu** busca la fundamental en el bin de esa f, ±2 bins (±9,8 Hz). Si
  la f se corre más de unos 10 Hz, la fundamental cae donde no hay señal, y
  el THDu da de 50 a 600 %.
- **El THDi, las barras y FP1** sólo exigen alrededor de 1 mV en la
  fundamental de I: poco más de una cuenta del ADC, sin calibrar.
  - Con ruido solo, el THD da unos √39 ≈ 620 %: 660 % de mediana en la
    simulación, y 631,8 % en la foto 2.
  - En el 94 % de las ventanas algún armónico pasa del 100 %.
- **FC de V de 1,77 con THDu de 0,5 % en la misma ventana** (foto 1): un
  ruido parejo que diera ese FC daría un THDu de 5 % o más. Lo que cuadra son
  pocos picos aislados por ventana, de un 30 a un 50 % de la amplitud.
- **FC de I de 7,3 y 7,6 sin corriente:** picos de unas siete veces el
  ruido. Aparecen al enchufar `A1` en la AFE: con `A1` al aire daba 3,18.

**Hipótesis a separar:**

1. **La señal en `A0` era chica:** 2 Vpp en el rango de 10 V son 0,33 Vpp en
   el pin. O el generador estaba en el borne de otro rango.
2. **Hay picos en las salidas de la AFE:** de sus convertidores aislados, de
   la fuente de 24 V o de las masas.
3. **Los picos vienen de la NUCLEO y la pantalla:** la página 3 redibuja las
   barras en cada refresco, así que el SPI no para.
4. **Hay un lazo de masa** entre el generador, la PC y el osciloscopio.

### 10.2 Sin la AFE, con el montaje de B10

Al terminar B10: el cable de rango de vuelta a `D5` (`Rango: 10V`), y el
generador sigue en la fila de señal, **con 1,65 V de offset**. Cada amplitud
nueva se mide en la protoboard antes de enchufar
([la medición](#la-medición-en-la-protoboard-antes-de-enchufar)).

| Caso | Señal en el pin | Página | Etiqueta | Prioridad |
|---|---|---|---|---|
| F | 2 Vpp sobre 1,65 V: el nivel bajo de B10, sin tocar el generador | 1 | `diag_directo_2vpp_p1` | mínimo |
| G | 0,33 Vpp sobre 1,65 V, de 1,49 a 1,82 V, y 0,117 V en alterna: lo que la AFE entrega en `A0` con 2 Vpp en la bornera del rango de 10 V | 1 | `diag_directo_chica_p1` | mínimo |
| H | la del caso G | 3 | `diag_directo_chica_p3` | si hay tiempo |

- **G contra D:** casi la misma amplitud en el pin, sin la AFE y con ella. La
  amplitud real de D sale de su captura.
- **H contra G:** el efecto de la pantalla.

Con el visor desconectado. Antes de cada captura, la página indicada con el
pulsador externo y una foto de las páginas 1 y 3. Un comando por caso, de
10 s, cada uno con su señal:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_directo_2vpp_p1 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-directo-2vpp-p1.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_directo_chica_p1 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-directo-chica-p1.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_directo_chica_p3 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-directo-chica-p3.txt
```

### 10.3 Montaje con la AFE y qué anotar

**La placa es la R01:** su serigrafía dice «ISOLATED AFE - R01», 05/09/2026,
y tiene los presets `R8` y `R10` (confirmado el 18/11). Coincide con el
registro del hardware: la R01 es la fabricada, y la R02 es una copia del
diseño que no se fabricó
([`IL300_Isolated_AFE_R02.md`](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02.md)).

Antes de cambiar el montaje, apagar la salida del generador y desenchufar de
`A0` y `A1` los Dupont de la fila de señal.

**Conexiones, en el rango de 10 V:**

- **Generador:** el vivo al borne 4 de `J18` (`Vin_10V`) y la masa al borne
  1 (`GND1`).
- **Selector:** `D5` a `GND`, con `Rango: 10V` en la pantalla. **El borne y el
  selector tienen que coincidir** ([protocolo de tensión, paso 3](../calibration/protocolo-calibracion-canal-tension.md#paso-3-mapeo-de-conexiones-por-escala)).
- **Salidas de la AFE:** la de tensión a `A0`, la de corriente a `A1`, y su
  masa (`GND2`) a `GND` de la NUCLEO.
- **`R8` y `R10`:** no tocarlos.

**El generador:**

- **Senoidal de 50 Hz, sin offset:** la AFE monta la señal sobre su reposo.
- **Amplitud en la bornera:** 10 Vpp, la mitad del fondo de escala de 10 V
  de pico, y 2 Vpp.
- **En High-Z, la pantalla dice lo que llega a la bornera,** porque la
  entrada del rango de 10 V es de casi 1 MΩ. Medirla igual en la bornera, en
  alterna con el multímetro: 3,54 V con 10 Vpp y 0,707 V con 2 Vpp. Con el
  [respaldo de 50 Ω](#respaldo-el-generador-de-50-ω), en la pantalla va la
  mitad: 5 Vpp y 1 Vpp.
- **Con la AFE, el pin está protegido:** la salida del canal no puede pasar
  de su alimentación de 3,3 V. Un error del doble sólo hace recortar el
  canal.

**Registro:**

| Dato | Valor |
|---|---|
| Fuente de la AFE: de laboratorio o adaptador, y su tensión | |
| `R8` y `R10`: si se movieron desde el 16/11, y las vueltas, si se anotaron | |
| Borne de `J18` y pin del selector | |
| Sensor de corriente: en `J19` sin cable, o desenchufado | |
| Generador: modelo y modo de carga | |
| Alterna medida en la bornera, con 10 Vpp y con 2 Vpp | |
| Notebook: con cargador o a batería | |
| Osciloscopio: modelo, punta (×1 o ×10) y atenuación del canal | |

### 10.4 Osciloscopio en `A0` y `A1`

**La masa de la punta va a un `GND` de la NUCLEO.**

- **Corrección del 28/11:** el osciloscopio del laboratorio, un OWON
  HDS1022M-I, tiene los canales aislados entre sí y de la tierra del enchufe.
  Con él, la punta **no** une los dos lados de la AFE.
- La advertencia original vale para un osciloscopio de banco con las masas a
  tierra:
  - el generador y el osciloscopio comparten la tierra del enchufe, y el
    generador está en el borne 1;
  - con la punta puesta, los dos lados de la AFE quedan unidos por la tierra,
    salteando la aislación;
  - con el generador no hay riesgo, **pero nunca así con la red en la
    bornera.**
- **Lo que vale con cualquier osciloscopio:** el cable de masa de la punta
  forma un lazo que puede captar ruido radiado. Por eso, de las capturas del
  §10.5, sólo B va con la punta.

Con los 10 Vpp, salvo el paso 5:

| # | Punto y ajuste | Qué anotar | Prioridad |
|---|---|---|---|
| 1 | `A0` en DC, 0,5 V/div, 5 ms/div | Vpp, valor medio y frecuencia que mide el osciloscopio. Lo nominal son 1,65 Vpp sobre el reposo | si hay tiempo |
| 2 | `A0` en AC, de 10 a 20 mV/div, 5 ms/div, con detección de picos (*Peak Detect*) si la tiene | si hay agujas sobre la senoidal, de qué alto y cada cuánto | mínimo |
| 3 | `A0` sobre una aguja: AC, disparo normal en la aguja, 10 µs/div y después 1 µs/div | ancho de la aguja, si oscila y a qué frecuencia | se deja primero |
| 4 | `A1`: en DC, el reposo; en AC, como en los pasos 2 y 3 | lo mismo que en `A0` | se deja primero |
| 5 | Sin señal, después de la captura A del §10.5: `A0` y `A1` en AC, 10 mV/div | el ruido de fondo, pico a pico | si hay tiempo |
| 6 | Si tiene dos canales: CH1 en `A0` y CH2 en `D13` (`PA5`, el reloj SPI de la pantalla, que también hace titilar el LED verde `LD2`), con disparo en la aguja de `A0` | si las agujas coinciden con las ráfagas del SPI, en la página 1 y en la 3 | si hay tiempo |
| 7 | Si tiene FFT: `A0` en AC, hasta 10 kHz y hasta 1 MHz | los picos: 50 Hz y sus armónicos, y la conmutación de los convertidores | se deja primero |

Sacar una foto de la pantalla del osciloscopio en cada paso.

### 10.5 Capturas con la AFE

Con el visor desconectado. Antes de cada captura, la página indicada con el
pulsador externo y una foto de las páginas 1 y 3. Si es otra sesión,
definir antes las variables del §1.

**En este orden,** que cambia el generador lo menos posible. **La punta del
osciloscopio, sólo en B:** desde B', sin la punta, que es como va a medir el
instrumento.

| Caso | Señal en `J18` | Página | Etiqueta | Prioridad |
|---|---|---|---|---|
| B | 10 Vpp, con la punta en `A0` | 1 | `diag_afe_10vpp_p1` | mínimo |
| B' | 10 Vpp, sin la punta | 1 | `diag_afe_10vpp_p1_sin_punta` | mínimo |
| C | 10 Vpp | 3 | `diag_afe_10vpp_p3` | se deja primero |
| E | 10 Vpp, con la notebook a batería | 1 | `diag_afe_10vpp_p1_bateria` | se deja primero |
| D | 2 Vpp | 1 | `diag_afe_2vpp_p1` | mínimo |
| A | sin señal: el generador desconectado y el borne 4 en corto con el 1 | 1 | `diag_afe_sin_senal_p1` | mínimo |

Un comando por caso, de 10 s, cada uno con su señal:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_afe_10vpp_p1 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-afe-10vpp-p1.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_afe_10vpp_p1_sin_punta --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-afe-10vpp-p1-sin-punta.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_afe_10vpp_p3 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-afe-10vpp-p3.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_afe_10vpp_p1_bateria --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-afe-10vpp-p1-bateria.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform sine --tag diag_afe_2vpp_p1 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-afe-2vpp-p1.txt
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform other --tag diag_afe_sin_senal_p1 --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\diag-afe-sin-senal-p1.txt
```

### 10.6 Qué guardar y qué pegarme

- **Por caso, en `$cap`:** el `.txt` y los tres archivos de
  `acquire_signals.py`: `capture_*_diag_*_samples.csv`, `_power.csv` y
  `_summary.json`.
- **En cada `.txt`, `Gaps: 0`:** si no, repetir el caso, porque con
  muestras faltantes no se puede reproducir la ventana.
- **El registro del §10.3,** las fotos del osciloscopio y las de las páginas
  1 y 3 de cada caso.

Con eso reproduzco el estimador del firmware ventana por ventana, lo comparo
con la f y el THD que mandó la placa en `_power.csv`, y miro el espectro, el
ruido en cuentas y los picos.

### 10.7 Cómo se lee

| Si… | Indica |
|---|---|
| en B' la f queda en 50,00 y el FC de V entre 1,41 y 1,45, y en D no | la AFE anda: el 17/11 la señal en el pin era chica |
| A y B' tienen agujas, y G no | vienen de la AFE: sus convertidores, la fuente o las masas |
| G y H también tienen agujas, más en H, y coinciden con el SPI (paso 6 del §10.4) | vienen de la NUCLEO y la pantalla, no de la AFE |
| B y B' difieren, o B' y E | entra ruido por la punta del osciloscopio (B y B'): con canales aislados, ruido radiado en el cable de masa, y con uno de banco, además, un lazo por la tierra. O hay un lazo de masa por el cargador de la notebook (B' y E) |
| la f baja de 50 Hz en algún caso | no es ruido sumado, que sólo agrega cruces: puede haber una componente lenta, o un tono plegado mayor que la senoidal. Se ve en el espectro |

## Respaldo: el generador de 50 Ω

Sólo si el generador con High-Z no está disponible, o el que hay no tiene
esa opción (16/11). **La medición en la protoboard antes de enchufar es la
misma, y es obligatoria igual**
([la medición](#la-medición-en-la-protoboard-antes-de-enchufar)); lo que
cambia es qué se pone en la pantalla.

### Qué cambia entre High-Z y 50 Ω

- **Casi todos los generadores tienen 50 Ω de salida:** por dentro son una
  fuente con una resistencia de 50 Ω en serie. Eso no se cambia.
- **Lo que cambia es qué carga supone la pantalla.** Con una carga de 50 Ω,
  la mitad de la tensión cae en la resistencia interna y la otra mitad en la
  carga.
  - **Modo 50 Ω** (el de fábrica en muchos): la pantalla muestra lo que
    llegaría a una carga de 50 Ω, la mitad de la tensión interna.
  - **Modo High-Z:** muestra la tensión interna, la que llega a una carga de
    alta impedancia.
- **El pin de la NUCLEO es de alta impedancia,** como el osciloscopio y el
  multímetro: recibe la tensión interna entera. Con la pantalla en modo
  50 Ω, **el pin recibe el doble de lo que dice la pantalla, y también el
  doble del offset.**

| La pantalla dice 2 Vpp y 1,65 V de offset | Lo que llega al pin |
|---|---|
| en modo High-Z | 2 Vpp sobre 1,65 V: de 0,65 a 2,65 V, lo correcto |
| en modo 50 Ω | 4 Vpp sobre 3,3 V: de 1,3 a 5,3 V. El ADC satura en `VDDA`, enciende `CLP` y se pierde toda la medición |

### El ajuste con la pantalla en 50 Ω

- **En el paso 3 de la medición,** con 1 Vpp y 0,825 V en la pantalla el pin
  recibe 2 Vpp sobre 1,65 V: ya está en el valor correcto.
- **En la pantalla va la mitad** de la amplitud y del offset:

| En el pin, o en la bornera de la AFE | En la pantalla, en 50 Ω |
|---|---|
| 2 Vpp sobre 1,65 V: los pasos 1 a 5 (salvo el 5.5), el nivel bajo de B10 y el caso F | 1 Vpp y 0,825 V |
| fundamental de 2 Vpp sobre 1,65 V: el 5.5 | fundamental de 1 Vpp y 0,825 V |
| 3,2 Vpp sobre 1,65 V: el nivel alto de B10 | 1,6 Vpp y 0,825 V, y el ajuste fino en cuentas |
| 0,33 Vpp sobre 1,65 V: el caso G | 0,165 Vpp y 0,825 V |
| 10 Vpp y 2 Vpp en la bornera de la AFE, sin offset | 5 Vpp y 1 Vpp |

- **La resistencia interna tiene su tolerancia:** la mitad es aproximada, y el
  ajuste fino es por medición, como en High-Z.
- **Si la opción de carga no existe,** por ejemplo en un generador analógico
  de perillas sin número de amplitud, no suponer nada: el ajuste por medición
  vale igual. En los analógicos, el offset suele activarse tirando de su
  perilla, y puede haber botones de atenuación (−20 dB, −40 dB).
- **En el registro,** el modo usado: 50 Ω o sin opción.

### Una carga de 50 Ω en la protoboard: descartada

La idea: una resistencia de 50 Ω en paralelo, de la fila de señal a la de
masa, para que la pantalla en modo 50 Ω diga lo que llega al pin. Funciona,
pero no conviene:

- **El generador lo aguanta:** 50 Ω es su carga nominal. Para 3,2 Vpp sobre
  1,65 V en la carga, la tensión interna tiene que llegar a 6,5 V de pico. Es
  65 mA, dentro de lo que dan los generadores de banco (es usual ±5 V sobre
  50 Ω). Igual habría que confirmarlo en el modelo.
- **La resistencia disipa poco, pero continuo:** el offset solo son 33 mA.
  Con (Vdc² + Vef²)/50 Ω: 64 mW con la senoidal de 2 Vpp, 74 mW con la
  cuadrada y 80 mW en el nivel alto de B10. Alcanza una de 1/4 W. En E24 no
  hay 50 Ω: 51 Ω, o dos de 100 Ω en paralelo.
- **La medición no cambia:** el pin ve 25 Ω de fuente en lugar de 50 Ω, que
  para el ADC es mejor o igual.
- **Por qué se descarta:**
  - **La pantalla tampoco diría la verdad con la exactitud que hace falta.**
    El error es la suma de la tolerancia de la resistencia y la de la
    salida del generador, del 1 al 3 %. Es más que el ajuste de B10 y que
    el −0,6 % que se quiere explicar en el paso 2: **habría que medir
    igual.**
  - **Agrega una falla silenciosa:** si la resistencia se afloja en la
    protoboard, el pin recibe el doble y la pantalla no lo muestra. Es
    justo el error que se quiere evitar, y en B10 es el peor.
  - **Al revés,** con la pantalla en High-Z y la carga puesta, el pin recibe
    la mitad: sin riesgo, pero el ensayo queda mal.
