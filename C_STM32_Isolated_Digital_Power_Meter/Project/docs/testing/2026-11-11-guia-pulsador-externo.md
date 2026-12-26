# Guía: ensayos en casa del pulsador externo de cambio de página (issue #33)

Ensayos en placa del pulsador externo que reemplaza a `B1`
([issue #33](https://github.com/ebelmonteutn/power-meter/issues/33),
[PR #35](https://github.com/ebelmonteutn/power-meter/pull/35)). Qué cambió y
por qué: [estado](../status/2026-11-11-pulsador-externo-issue-33.md).
Cableado, diagrama y montaje:
[cableado del display, sección del pulsador](../hardware/tft-ili9341-cableado.md#pulsador-de-cambio-de-página-issue-33).

- **Qué se prueba:**
  1. que, sin pulsador, el pie avise `BOTON: CABLE`;
  2. cuáles son los terminales del pulsador, con el multímetro;
  3. BT1: pulsaciones normales, mantenidas y a medias; `B1` ya no hace nada;
  4. BT2: rebotes, con pulsaciones rápidas;
  5. BT3: cada cable desconectado y los dos cortos;
  6. BT4: B2 con el pulsador nuevo y el smoke test corriendo;
  7. BT5: arranque con el botón apretado y con un cable suelto.
- **Pulsador:** SYC PUL-MET-BLUZ-16, metálico de 16 mm, contactos de 8 A y
  anillo luminoso de 12/24 V. **El anillo queda sin conectar.**
- **Montaje:** NUCLEO-F446RE con el panel ILI9341, `D5` a `GND` (rango de
  10 V), sin señal ni AFE. El pulsador va **directo a la NUCLEO con tres
  cables y sólo los pull-up internos**: es el mismo circuito del montaje del
  proyecto, que no lleva componentes externos.
- **Duración:** unos 40 minutos.
- **Se llaman BT** para no chocar con la numeración B de las pruebas de la
  pantalla (B1 a B10 del plan, y B11 a B13 del #32).

## 0. Preparación

Todo se compila, se graba y se mide desde el worktree del #33, en la rama
`feat/pulsador-externo`. La rama tiene `main` mergeado desde el 12/11, con el
#29: su smoke test ve los huecos en las llegadas y entiende el `MSG_STATUS`,
que este firmware ya emite. Las capturas van a la copia principal, en
`software\captures\pulsador\`, que no se versiona.

```powershell
$puerto = "COM5"   # COM6 en la PC de Enzo
$wt = "C:\Users\usuario\Documents\power-meter-pulsador"
$smoke = "$wt\firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
$cap = "C:\Users\usuario\Documents\power-meter\software\captures\pulsador"
New-Item -ItemType Directory -Force $cap | Out-Null
Set-Location $wt
git pull
git status -sb
git log -1 --oneline
```

- `git status -sb` tiene que mostrar sólo
  `## feat/pulsador-externo...origin/feat/pulsador-externo`.
- **Acentos:** el comando de BT4 pone la consola en UTF-8 y corre Python con
  `-X utf8` en la misma línea. Hacen falta las dos cosas: Python 3.12
  escribe en la tubería con cp1252 y PowerShell decodifica con la página de
  la consola; con una sola, los acentos llegan rotos al archivo.
- *Supersedido* (13/11): la consola en UTF-8 iba acá, una sola vez. En la
  BT4 del 13/11 la salida quedó igual con los acentos rotos («Duraci¾n»).
- En la PC de Enzo:
  - `$wt` es cualquier copia con la rama `feat/pulsador-externo`; por
    ejemplo, `git worktree add ..\power-meter-pulsador feat/pulsador-externo`;
  - `$cap` es la carpeta `software\captures\pulsador` de su copia.
- Anotar lo que muestra `git log -1 --oneline`.

## 1. Grabar Release, sin el pulsador

Con **nada conectado en `D14` ni en `D15`**:

```powershell
python tools/build_firmware.py --build
python tools/build_firmware.py --flash-release
(Get-FileHash firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.elf).Hash
Copy-Item firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.elf, firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.map $cap
```

**Esperado:**

- El «Resumen por configuración» con Debug y Release en 0 errores y
  0 warnings.
- «FLASHEO Y VERIFICACIÓN EXITOSOS».
- En la pantalla, `ADQ:RUN` y `Rango: 10V`.
- A la derecha del pie, **`BOTON: CABLE` en rojo invertido**, a lo sumo
  medio segundo después de dibujarse la pantalla; antes puede verse un
  instante `Boton: pagina` en gris. Es lo esperado: sin
  pulsador, los dos pines quedan en alto por los pull-up internos, como con
  un cable cortado.

Anotar el hash.

## 2. Identificar los terminales del pulsador

Con el pulsador **suelto de todo**, sin ningún cable puesto, y el multímetro
en **continuidad** (el que suena). El pulsador tiene los terminales de los
contactos (C, NA y NC) y los dos del anillo luminoso. Si tienen marcas,
anotarlas: en inglés NA es **NO**, y la luz suele venir marcada con `+` y
`−` o con `X1` y `X2`. Igual se verifica con el multímetro, sin confiar en
las marcas.

**Paso a paso:**

1. Numerar los terminales con cinta (1, 2, 3…), en el orden que se quiera.
2. **Suelto:** probar todos los pares y anotar cuáles suenan. Tiene que sonar
   **un solo par: C y NC**.
3. **Apretado y mantenido:** probar todos los pares de nuevo. Tiene que sonar
   **un solo par: C y NA**.
4. **El común es el terminal que aparece en los dos pares.** El otro del par
   suelto es NC, y el otro del par apretado es NA.
5. **Los terminales que no sonaron con ningún otro, ni suelto ni apretado,
   son los del anillo luminoso.** Para confirmarlo, en el modo de diodo o de
   resistencia del multímetro, entre esos dos: pueden marcar algo o nada,
   pero lo que marquen **no cambia al apretar**, y con ningún contacto marcan
   cerca de 0 Ω. Marcarlos con cinta como «LUZ — NO CONECTAR».
6. **Cuerpo metálico:** contra cada terminal, sin continuidad. Si alguno
   sonara contra el cuerpo, no seguir: anotarlo y avisar.

Tabla para anotar (un par suena = ✔):

| Par | Suelto | Apretado |
|---|---|---|
| 1–2 | | |
| 1–3 | | |
| 1–4 | | |
| 1–5 | | |
| 2–3 | | |
| 2–4 | | |
| 2–5 | | |
| 3–4 | | |
| 3–5 | | |
| 4–5 | | |

**Esperado:** exactamente un ✔ en la columna «Suelto» y uno en «Apretado»,
con un terminal en común. Si suenan más pares, o ninguno, o el mismo par en
las dos columnas, no seguir: anotarlo y avisar. Si el pulsador tiene más de
cinco terminales, agregar las filas que falten.

## 3. Conectar el pulsador

Con tres cables, directo a los pines del conector **CN5**, el de diez pines
del lado derecho de la NUCLEO, de `D8` a `D15`. Para el ensayo sirven cables
Dupont; en el gabinete son tres cables de unos 20 cm, con holgura para abrir
la tapa. No hay componentes externos. La placa puede quedar encendida.

| Terminal | Pin | Dónde |
|---|---|---|
| NA | `D15` (`PB8`) | CN5 pin 10, el último del conector |
| NC | `D14` (`PB9`) | CN5 pin 9 |
| C | `GND` | CN5 pin 7, entre `D13` y `AREF` |
| luz (los dos) | **ninguno** | sin conectar |

```text
  CN5:  pin 10  D15  <-- NA
        pin  9  D14  <-- NC
        pin  8  AREF     (nada acá)
        pin  7  GND  <-- C
        pin  6  D13      (SCK de la pantalla, ya conectado)
```

- **Nada en `AREF` (pin 8):** es la referencia del ADC.
- **Los terminales de la luz, a ninguna parte:** ni a `D14`, ni a `D15`, ni
  a `3V3`, ni a `GND`. No hay 12 V en la placa.

**Esperado:** al terminar de conectar, el pie pasa de `BOTON: CABLE` en rojo
a **`Boton: pagina` en gris**, a lo sumo medio segundo después.

## 4. BT1: pulsaciones

| # | Qué hacer | Esperado |
|---|---|---|
| 1 | Pulsar y soltar, una vez por segundo, nueve veces | `Pag 1/3`, `2/3`, `3/3`, `1/3`… una página por pulsación; después de las nueve, la misma página del principio |
| 2 | Apretar y mantener 3 s | avanza **una** página al apretar y nada más mientras se mantiene, ni al soltar |
| 3 | Apretar a medias, sin llegar al clic | si el NC se abre pero el NA no llega a cerrar, no avanza. Si se mantiene así más de 0,25 s, el pie puede pasar a `BOTON: CABLE` hasta soltar: es el tránsito, que dura más de lo que dura en una pulsación normal. No es falla del firmware; anotar si pasa |
| 4 | Pulsar `B1`, el botón azul de la NUCLEO | **no pasa nada**: `B1` quedó sin uso |

En todo el ensayo el pie sigue en `Boton: pagina`, salvo en el caso 3.

**Si alguna pulsación no avanza la página** con el pie en gris, se anota
como dato: cuántas de cuántas, y en qué caso de la tabla. Lo mismo si el pie
pasa a `BOTON: CABLE` con los tres cables bien puestos, suelto o apretado:
anotar cuándo y cuánto dura. **El criterio de aprobación de BT1 no cambia:**
sigue siendo el de la tabla.

Las dos cosas tienen la misma causa posible. Con los pull-up internos pasan
unos 0,08 mA por el contacto, y los contactos de 8 A, de potencia, pueden no
conducir de forma intermitente con tan poca corriente: si falla el NA, la
pulsación se pierde; si falla el NC en reposo, el firmware ve los dos
contactos abiertos, como con un cable cortado. No es una falla del firmware.
El montaje del proyecto no lleva componentes externos: el pull-up de 4,7 kΩ
que lo evitaría queda como recomendación para una versión de producto
([cableado](../hardware/tft-ili9341-cableado.md#componentes-externos-recomendación-para-una-versión-de-producto)).

## 5. BT2: rebotes y pulsaciones rápidas

| # | Qué hacer | Esperado |
|---|---|---|
| 1 | Pulsar 12 veces a unas dos por segundo, contando | vuelve a la página del principio: ninguna pulsación se pierde ni cuenta doble |
| 2 | Pulsar lo más rápido posible durante unos 5 s | la página **nunca salta dos de una vez**. Puede saltear pulsaciones: entre dos aceptadas tienen que pasar 200 ms, como con `B1`, y cada cambio de página tarda unas decenas de milisegundos en dibujarse |
| 3 | Pulsaciones con golpe seco, de costado, o soltando de golpe | una página por pulsación |

Los rebotes de un contacto no cuentan: la pulsación cuenta cuando el NA cierra
con el NC abierto, y no se rearma hasta que el NC vuelve a cerrar. En el
ensayo eso se ve como una sola página por pulsación, aun con golpes secos.
Una pulsación que se pierde en el caso 1 es lo del final de BT1, no un
rebote: se anota igual, como dato.

## 6. BT3: cables desconectados y cortos

En cada caso, mirar el pie a la derecha. Con el pulsador en falla el pie
pasa a **rojo invertido**, en a lo sumo medio segundo, y el pulsador **no
cambia de página**. Al reponer el cable vuelve a `Boton: pagina` en gris, en
a lo sumo medio segundo, y la próxima pulsación avanza una página.

| # | Qué hacer | Esperado |
|---|---|---|
| 1 | Desconectar **NC** (`D14`) con el botón suelto | `BOTON: CABLE`. Pulsar: no cambia de página. Reconectar: `Boton: pagina` |
| 2 | Desconectar **C** (`GND`) con el botón suelto | `BOTON: CABLE`, igual que el 1 |
| 3 | Desconectar **NA** (`D15`) con el botón suelto | **nada cambia en el pie**: con el botón suelto los contactos quedan como en reposo |
| 4 | Con NA desconectado, pulsar y soltar rápido | no cambia de página y el pie sigue en gris |
| 5 | Con NA desconectado, apretar y mantener 1 s | `BOTON: CABLE` mientras se mantiene; al soltar, vuelve a `Boton: pagina`. Reconectar NA |
| 6 | Con un cable Dupont macho-macho, puentear **`D15` a `GND`** con el botón suelto (NA en corto) | `BOTON: CORTO`. Pulsar: no cambia de página. Quitar el puente: `Boton: pagina` |
| 7 | Puentear **`D14` a `GND`** (NC en corto), y con el puente puesto apretar y mantener 1 s | suelto, nada cambia; apretado, `BOTON: CORTO` mientras se mantiene y no cambia de página. Quitar el puente |
| 8 | Desconectar y reconectar NC varias veces seguidas, rápido, como un cable flojo | el pie puede alternar entre gris y rojo, pero la página **nunca** cambia sola |

Los puentes del 6 y el 7 van **de `D15` o `D14` a `GND`**, nunca a `3V3`
ni a `5V`, y sin tocar `AREF`.

## 7. BT4: B2 con el pulsador y el smoke test

Con el pulsador bien conectado y en la página 1:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\b2-pulsador.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b2-pulsador.txt
```

- **De 0 a 30 s:** nada.
- **De 30 a 60 s:** pulsar el pulsador externo cada ~300 ms, como en B2.
- **De 60 a 120 s:** nada.

`2>&1 | ForEach-Object { "$_" }` lleva al archivo también las líneas
`DIAGNÓSTICO` y `trama inválida`.

### Esperado

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0 de` unas 600 |
| `MSG_STATUS válidas` | unas 120 |
| `Saltos de timestamp en MSG_SAMPLES sin tramas perdidas` | `0` |
| `Frecuencia de muestreo efectiva` | 10 kHz dentro de la incertidumbre o de la tolerancia, en `1 tramo(s) sin huecos` |
| `hueco(s) en las llegadas` | no aparece |
| `Estado del firmware` | `cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 0` |
| `process_adc_block` | como en el #29 en Release: intermedios en 1,50 ms y cierre de ventana de 5,7 a 5,9 ms. El pulsador se lee fuera de `process_adc_block`, así que no tiene que cambiar |
| `DIAGNÓSTICO` | ninguno |

En la pantalla: `ADQ:RUN` toda la corrida, `PM` nunca se enciende y el pie en
`Boton: pagina`.

**Por qué no debería cambiar nada:** el pulsador se lee por sondeo, con un
acceso a `GPIOB->IDR` por vuelta del lazo, sin interrupciones. El cambio de
página es el mismo redibujado por etapas de B2.

## 8. BT5: arranque

| # | Qué hacer | Esperado |
|---|---|---|
| 1 | Con el botón apretado, pulsar `RESET` de la NUCLEO (el negro) y soltar el pulsador después de que aparezca la pantalla | arranca en `Pag 1/3` y **no** avanza al soltar; la pulsación siguiente sí avanza |
| 2 | Con NC desconectado, pulsar `RESET` | arranca con `BOTON: CABLE` en rojo, a lo sumo medio segundo después de dibujarse la pantalla. Reconectar: `Boton: pagina` |

## 9. Qué guardar y pegarme

En `$cap` quedan `b2-pulsador.txt`, `b2-pulsador.csv`, el ELF y el `.map`.

**Pegarme:**

- el contenido de `b2-pulsador.txt`;
- la línea de `git log -1 --oneline` del paso 0 y el hash del paso 1;
- la tabla del paso 2, con qué número de terminal resultó C, NA, NC y la
  luz, y las marcas que tenga el pulsador;
- de BT1, BT2, BT3 y BT5, sólo lo que **no** coincida con las tablas, con
  una foto del pie si se puede, y cuántas pulsaciones se perdieron, si se
  perdió alguna;
- el largo de los cables Dupont que se usaron.
