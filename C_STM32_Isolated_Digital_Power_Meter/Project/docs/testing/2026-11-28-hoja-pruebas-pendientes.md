# Hoja de pruebas pendientes: B10, el filtro RC, R10 y R8, y la calibración

Esta hoja reúne lo que quedó pendiente después de la visita del 19/11
([registro](../status/2026-11-19-ensayos-laboratorio.md), §11). Cada prueba
dice para qué sirve, qué issue cierra, qué material lleva, dónde se hace y
cuánto tarda, cómo se hace, qué se espera, qué hay que guardar y si va antes o
después de la entrega del 30/11.

- **El firmware sigue congelado hasta después de la entrega** (#16). Ninguna
  prueba de esta hoja graba firmware: se usa el que tiene la placa, el del
  19/11 (`main` en `db4e845`). Si se grabó otro, hay que anotar el commit.
- **El #41, el #30 y el filtro RC siguen siendo propuestas** hasta después de
  la entrega. La prueba del RC (§2) se hace en la protoboard y no deja nada
  cambiado.
- **La red de 220 V se usa sólo en el laboratorio,** con el separador, el
  variac y el fusible del protocolo (§4.2). En casa, ninguna prueba de esta
  hoja usa la red.

## Resumen

| § | Prueba | Qué cierra | Dónde y cuánto | Generador | Prioridad |
|---|---|---|---|---|---|
| 1 | B10 | los pasos 2 y 3 de B10 (PR #19) y el umbral ventana por ventana | casa, 20 a 30 min | con generador High-Z, o sin él | **hecha el 28/11:** aprobada (registro, §7.1) |
| 2 | El filtro RC en `A0` y `A1` | si el ruido de la AFE es plegado; el caso A nuevo para k (#41) | casa, 1 h | no | después; se puede adelantar (§2) |
| 3 | El ajuste de `R10` y `R8` | ganancia y reposo de la AFE antes del #8 | casa, de 1 a 1,5 h | no | después: es el primer paso de la calibración |
| 4 | La calibración | #8, #9, #10, #15 y #14 | laboratorio, dos visitas | sí | después |
| 5 | Otras | lo que falta del §10, la respuesta en frecuencia de la AFE, la etiqueta de la pinza | casa y laboratorio | según la prueba | después |

## Antes de empezar

En PowerShell, en la copia principal:

```powershell
$repo = "C:\Users\usuario\Documents\power-meter"
$cap = "$repo\software\captures\laboratorio"
$ev = "$repo\docs\audits\evidence\2026-11-19"
$puerto = "COM5"   # COM6 en la PC de Enzo
Set-Location $repo
```

- **Los acentos en las salidas guardadas:** como en la
  [hoja del laboratorio](2026-11-13-hoja-laboratorio.md#01-compilar-y-grabar),
  cada comando que guarda una salida empieza con `[Console]::OutputEncoding`
  en UTF-8 y corre Python con `-X utf8`. Copiar cada comando entero.
- **El visor y los scripts usan el mismo puerto,** así que nunca van a la vez.
- **Cada captura de `acquire_signals.py` tiene que terminar con `Gaps: 0`.**
  Si no, se repite: con muestras salteadas la ventana no se reproduce.

## 1. B10

**Hecha el 28/11 con generador (§1.1): aprobada, con una nota sobre `CLP`.**
El resultado está en el [§7.1 del registro](../status/2026-11-19-ensayos-laboratorio.md#71-repetición-del-2811-con-generador-aprobada).

### Para qué

El 19/11 B10 quedó parcial. El umbral cayó entre 3,1 y 3,2 Vpp, pero con
`CLP` encendido, y no quedó registrado qué mostró la pantalla en la retención
ni en el descarte (§7 del registro). Esta prueba hace los pasos 2 y 3, y
comprueba ventana por ventana el «si y sólo si» del paso 1 con `CLP`
apagado. No hay issue: la casilla de B10 del PR #19 quedó destildada, y el
resultado va en un PR nuevo.

**Por qué alcanza también sin generador:**

- **El sobre-rango no mira la forma de onda.** El firmware compara el RMS de
  alterna de cada ventana con 0,95 · V_FS/√2 del rango
  (`range_selector_is_over_range_calibrated()`). En el rango de 10 V son
  6,72 V en la pantalla y 1,108 Vrms en el pin.
- **La retención y el descarte son de la pantalla:**
  - el rojo sigue 2 s desde la última ventana con la bandera
    (`MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS`);
  - apoyar la llave en otro rango lo apaga (`anotar_sobre_rango()` en
    `medidas_adaptador.c`).
- **Basta una señal que pase el umbral sin llegar a `CLP`:** un escalón a
  mano entre 0,30 y 3,0 V, con tres resistencias. Una ventana con el escalón
  cerca de la mitad tiene hasta 1,35 Vrms de alterna en el pin, que son unos
  8,2 V en la pantalla.

**Hay dos variantes.** La principal, con un generador High-Z, es la
original: una senoidal que cruza el umbral (§1.1). La alternativa, sin
generador, usa un escalón a mano (§1.2). Lo que la alternativa no cubre es el
umbral en Vpp de una senoidal, que el 19/11 quedó acotado entre 3,1 y
3,2 Vpp. Si alcanza para tildar B10, lo decide Enzo.

**`CLP` puede encenderse igual con la senoidal:** con la media en 2048, entre
el pico de una senoidal en el umbral y `CLP` quedan unas 97 cuentas, y los
picos del ruido llegan a 130. Si pasa, anotarlo: no invalida la retención ni
el descarte, y la alternativa sin generador muestra el rojo con `CLP`
apagado.

### 1.1 Con generador High-Z

**Material:** la NUCLEO con el panel y el USB, el cable de la llave (`D5` a
`GND`), la protoboard con la fila de señal y la de masa, tres Dupont
macho-macho (`A0`, `A1` y `GND`), el generador en High-Z con un cable BNC a
cocodrilos, el multímetro y el teléfono. Sin la AFE y sin osciloscopio: el
ajuste fino se hace en cuentas, con el propio ADC.

**Los niveles dependen del 3V3,** porque los límites están en cuentas
([hoja del laboratorio](2026-11-13-hoja-laboratorio.md#b10-osciloscopio-obligatorio)).
Con k = 3V3 medido / 3,3:

| Nivel | En la pantalla del generador (High-Z) | Con 3V3 = 3,24 V | Multímetro en la fila de señal: continua | Multímetro: alterna | Para qué |
|---|---|---|---|---|---|
| bajo | 2 · k Vpp, offset 1,65 · k V | 1,96 Vpp, 1,62 V | 1,65 · k V ± 10 mV | 0,707 · k V ± 1 % | lejos del umbral |
| debajo del umbral | 3,0 · k Vpp, mismo offset | 2,95 Vpp | igual | 1,061 · k V | 4 % debajo: sin rojo |
| alto | 3,2 · k Vpp, mismo offset | 3,14 Vpp | igual | 1,131 · k V ± 1 % | 2 % arriba: rojo |

El umbral con senoidal es 3,134 · k Vpp (1,108 · k Vrms). En alterna sirve
cualquier multímetro, porque es senoidal; muchos miden desde 40 o 45 Hz.

**Antes de conectar `A0` y `A1`** (los Dupont desenchufados de la NUCLEO):

1. **El 3V3:** multímetro en continua entre `3V3` y `GND` de `CN6`, con la
   placa corriendo. Calcular k y los niveles de la tabla.
2. **El modo del generador:** poner en la pantalla la mitad del nivel bajo
   (1 · k Vpp y 0,825 · k V) y medir la continua en la fila de señal. Si da
   0,825 · k V, está en High-Z: pasar al nivel bajo. Si da el doble, está en
   50 Ω: pasarlo a High-Z y repetir.
3. **Los tres niveles,** uno por uno, con el multímetro en continua y en
   alterna, contra la tabla. Anotar los valores de pantalla que los cumplen,
   para tipearlos con el teclado durante la corrida, sin girar la perilla.
4. **Apagar la salida, enchufar `A0` y `A1`, y encenderla** en el nivel bajo.
5. **El ajuste fino en cuentas,** con el nivel alto y una captura de 3 s:

   ```powershell
   [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 3 --waveform sine --tag b10_ajuste --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10-ajuste.txt
   ```

   En «Rango crudo (cuentas)» de CH0, el objetivo es un mínimo de 50 a 80 y
   un máximo de 4015 a 4045. Si no, corregir de a 0,01 V: el offset mueve los
   dos, la amplitud los separa. Si el máximo llega a 4091, hay `CLP`: bajar.
   Volver al nivel bajo y esperar a que `Rango: 10V` vuelva a blanco.

**La corrida,** con el visor desconectado y el video con la pantalla del
generador en el cuadro:

```powershell
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 70 --waveform sine --tag b10_gen --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10-gen.txt
```

| Tiempo | En el generador | Esperado en la pantalla |
|---|---|---|
| 0 a 10 s | nivel bajo | `Rango: 10V` en blanco |
| 10 a 20 s | debajo del umbral | sin rojo; V cerca de 6,5 V |
| 20 a 25 s | alto | **cruce:** rojo; V de unos 6,85 V |
| 25 s | bajo | **retención:** V vuelve enseguida; el rojo (y `CLP`, si se encendió) sigue unos 2 s |
| 35 a 40 s | alto | rojo |
| 40 s | bajo y, **antes de 2 s**, el cable de `D5` a `D6` | **descarte:** el rojo se apaga al apoyar en `D6`. `CLP`, si estaba, sigue sus 2 s: el cambio de rango no lo descarta |
| 50 s | la llave de vuelta a `D5` | `Rango: 10V` en blanco |

Los V de la tabla suponen que el ajuste en cuentas compensa `VDDA`: lo que
manda es que la placa marque el umbral en 6,72 V.

Después, el umbral ventana por ventana:

```powershell
$b10 = (Get-ChildItem "$cap\capture_sine_b10_gen_*_power.csv" | Select-Object -Last 1).FullName
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 "$ev\verificar_sobre_rango.py" $b10 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10-gen-umbral.txt
```

**Esperado:** `Gaps: 0`; la bandera coincide con el umbral en todas las
ventanas; rojo en las del nivel alto y ninguno en las de debajo del umbral;
en el video, la retención de 1,6 a 2,5 s y el descarte al apoyar en `D6`.

**Guardar y pegarme:** el 3V3, los valores de pantalla de los tres niveles,
`b10-ajuste.txt`, `b10-gen-umbral.txt`, cuántas ventanas tuvieron `CLP`, y
del video, la retención y el descarte.

### 1.2 Alternativa sin generador

#### Material

- La NUCLEO-F446RE con el panel y el cable USB. El pulsador externo puede
  quedar puesto.
- El cable de la llave de rango, de `D5` a `GND`.
- La protoboard y cinco Dupont macho-macho: cuatro hasta la NUCLEO y uno
  para el toque.
- Tres resistencias de 1/4 W, de cualquier tolerancia: **1 kΩ, 10 kΩ y
  100 kΩ**.
- El multímetro, y el teléfono para filmar.
- **Sin generador, sin la AFE y sin la fuente de 9 V.**

#### Montaje

En la protoboard, cuatro filas: la de 3V3, la de masa, la de señal (S) y una
libre (T).

1. **La de 3V3:** un Dupont desde el `3V3` de `CN6` (pin 4). **No usar el
   `5V` de al lado** (pin 5).
2. **La de masa:** un Dupont desde un `GND` de `CN6` (pin 6 o 7).
3. **La de señal:** 10 kΩ de S a la masa y 100 kΩ de S al 3V3. Así S queda en
   0,30 V.
4. **El toque:** 1 kΩ del 3V3 a T, y el Dupont macho-macho con una punta en T
   y la otra suelta. Mientras la punta suelta toca la pata de la resistencia
   de 10 kΩ que está en S, S sube a 3,0 V; al soltarla, vuelve a 0,30 V.
5. **Antes de enchufar `A0` y `A1`, con el multímetro:** S en 0,30 V, y
   3,0 V con la punta apoyada. Si da otra cosa, revisar antes de seguir.
6. **De S, un Dupont a `A0` y otro a `A1`:** los dos canales con la misma
   señal, como en B4. Así `A1` no queda al aire, que podría encender `CLP`.

Las dos tensiones salen del 3V3, que en la NUCLEO es también `VDDA`, así que
en cuentas no dependen de cuánto valga: unas 372 en reposo y unas 3725 con la
punta apoyada. `CLP` empieza en 4 y en 4091. Si la punta toca la masa por
error, pasan 3,3 mA por el 1 kΩ: no le hace nada a la placa.

#### Procedimiento

1. **El 3V3:** con la placa corriendo, el multímetro en continua entre `3V3` y
   `GND` de `CN6`. Anotarlo. Es el paso 2 que faltó el 19/11, y dice cuánto
   vale `VDDA`.
2. **El montaje del apartado anterior,** con la medición antes de enchufar.
   En la página 1: `Rango: 10V` en blanco, V cerca de 0 y `CLP` apagado.
3. **El video:** con la pantalla y la mano en el cuadro. Decir cada paso en
   voz alta, así queda en el audio.
4. **La captura de 60 s,** con el visor desconectado:

   ```powershell
   [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 60 --waveform other --tag b10_casa --output-dir $cap 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10-casa.txt
   ```

5. **Mientras corre,** con el cronómetro del teléfono:

   | Tiempo | Qué hacer | Esperado en la pantalla |
   |---|---|---|
   | 0 a 10 s | nada | `Rango: 10V` en blanco, V cerca de 0, `CLP` apagado |
   | 10 a 15 s | tocar con la punta y soltar, dos o tres veces por segundo | `Rango: 10V` en rojo, **`CLP` apagado**; V salta, hasta unos 8 V |
   | 15 s | dejar de tocar | **retención:** V vuelve a cerca de 0 enseguida, y el rojo sigue unos 2 s y se apaga |
   | 25 a 30 s | tocar otra vez | rojo |
   | 30 s | dejar de tocar y, **antes de que pasen 2 s**, pasar el cable de la llave de `D5` a `D6` | **descarte:** el rojo se apaga al apoyar en `D6`, con `Rango: 100V` en blanco |
   | 40 a 45 s | en `D6`, tocar otra vez | rojo en `Rango: 100V`: el umbral en el pin es el mismo en cualquier rango. No es falla |
   | 45 s | dejar de tocar | el rojo se apaga a los 2 s |

6. **Al terminar,** la llave de vuelta a `D5`.
7. **El umbral, ventana por ventana:**

   ```powershell
   $b10 = (Get-ChildItem "$cap\capture_other_b10_casa_*_power.csv" | Select-Object -Last 1).FullName
   [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 "$ev\verificar_sobre_rango.py" $b10 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b10-casa-umbral.txt
   ```

   El script lee el `_power.csv` y compara, en cada ventana, la bandera
   `VOLTAGE_OVER_RANGE` con el V que mandó la placa contra el umbral del
   rango: 6,7175 V en 10 V y 67,175 V en 100 V. No cuenta las ventanas con
   `RANGE_UNSTABLE`, que son las del cable en el aire.

#### Lo esperado

- **En el video:**
  - el rojo con `CLP` apagado mientras se toca;
  - después del último toque, el rojo se apaga entre 1,6 y 2,5 s más tarde.
    Son los 2 s de retención, más hasta 0,2 s de la ventana y 0,25 s del
    refresco, o algo menos si la última ventana con escalón no pasó el
    umbral;
  - al apoyar en `D6`, el rojo se apaga en el refresco siguiente.
- **`b10-casa.txt`:** `Gaps: 0`.
- **`b10-casa-umbral.txt`:**
  - «la bandera coincide con «V llega al umbral» en todas las ventanas
    contadas»;
  - ventanas con la bandera en los dos rangos;
  - `VOLTAGE_CLIPPED (CLP): 0`.

**Si algo no da:**

- **El rojo no aparece al tocar:** mirar V. Si no pasa de 6,7 V, tocar más
  parejo, mitad del tiempo apoyado y mitad suelto. Si V pasa de 6,72 V y no
  hay rojo, es falla.
- **`CLP` se enciende:** revisar las resistencias. S no tiene que bajar de
  0,2 V ni pasar de 3,1 V.
- **La retención pasa de 2,5 s, o el cambio a `D6` no apaga el rojo:** es
  falla del firmware. Anotarla con el video.

#### Qué guardar y qué pegarme

- **En `$cap`:** `b10-casa.txt`, `b10-casa-umbral.txt` y los tres archivos
  `capture_other_b10_casa_*`.
- **En el teléfono:** el video.
- **Pegarme:**
  - el 3V3;
  - el contenido de `b10-casa-umbral.txt`;
  - del video, cuánto tardó el rojo en apagarse en la retención y si se
    apagó al apoyar en `D6`.

#### Prioridad

**Antes de la entrega.** Son unos 20 minutos, sin riesgo para la placa y sin
tocar el firmware. Deja B10 completo para la tabla de verificación del
paper, salvo el umbral con senoidal.

## 2. El filtro RC en `A0` y `A1`

### Para qué

Es la prueba directa del plegado (§8.4 del registro). Si el ruido que suma
la AFE está entre 0,1 y 1 MHz y el muestreo lo pliega, un pasabajos de 16 kHz
antes del ADC lo tiene que sacar casi entero.

- **Qué decide:** si se adopta el RC del #41. La captura con el RC es además
  el caso A nuevo para elegir k (#41).
- **No cierra ningún issue:** da el dato que el #41 espera.
- **No necesita generador:** es el caso A del §10 (la AFE alimentada, sin
  señal), antes y después del RC, con el mismo montaje.

### Material

- La NUCLEO con el panel, el USB, el pulsador externo y el cable de la llave
  (`D5` a `GND`).
- La AFE R01, **la fuente de 9 V** y el cable corto para poner en corto los
  bornes 4 y 1 de `J18`. La pinza, desenchufada de `J19`.
- La protoboard y los Dupont: los de las salidas de la AFE (`J15`), y unos
  cortos, de 10 cm o menos, hasta `A0`, `A1` y `GND`.
- **Dos resistencias de 1 kΩ, de película metálica, 1 %, 1/4 W.**
- **Dos capacitores de 10 nF, cerámicos C0G (NP0) o de poliéster (MKT), de
  5 % o mejor, de 50 V o más.** No sirven los X7R ni los Y5V: su capacidad
  cambia con la tensión y la temperatura, y el RC pasa a ser parte de la cadena
  que se calibra.
- **Dos de 22 nF del mismo tipo,** por si el ruido no baja lo suficiente.
- **Dos resistencias de 10 kΩ,** para el piso sin la AFE (opcional).
- Dos alambres cortos, para el montaje sin el RC.
- El multímetro.
- **Sin generador y sin el Fluke.**

### Dónde va

- **Del lado de la NUCLEO, no en la AFE:** entre el cable que viene de `J15` y
  el pin, lo más cerca posible del pin. Lo que capte el cable después del RC
  ya no se filtra.
- **La resistencia va en serie:** de la fila donde llega la salida de tensión
  de la AFE a otra fila, la filtrada, y de ahí un Dupont corto a `A0`. Lo
  mismo con la corriente y `A1`.
- **El capacitor, de la fila filtrada a la de masa.** La fila de masa va con
  su propio Dupont corto al `GND` de `CN6` (pin 6 o 7), el más cercano a `A0`,
  y a ella llega también la masa de la AFE (`GND2`).
- **La protoboard, pegada a los conectores `CN6` y `CN8` de la NUCLEO.**
- **No soldar nada sobre la NUCLEO.** Primero se prueba en la protoboard, con
  los mismos cables antes y después. La versión soldada, si se adopta, es la
  misma disposición en una plaquita perforada del lado de la NUCLEO. Dónde
  queda en definitiva lo decide Enzo.

```text
J15, tensión ───── fila V ──[ 1 kΩ ]── fila V filtrada ───── A0
                                              │
                                          [ 10 nF ]
                                              │
GND2 de la AFE ───────────────────────── fila de masa ────── GND de CN6
                                              │
                                          [ 10 nF ]
                                              │
J15, corriente ─── fila I ──[ 1 kΩ ]── fila I filtrada ───── A1
```

**Lo que cambia en la señal,** para el informe: el corte es
1/(2π · 1 kΩ · 10 nF) = 15,9 kHz.

- **A 50 Hz:** nada en amplitud (−0,0005 %) y 10 µs de retardo. Es el mismo en
  los dos canales, así que no cambia la fase entre V e I.
- **A 2 kHz, el armónico 40:** −0,8 %. Con 22 nF (7,2 kHz de corte), −3,6 %.
- **En continua:** la fuga del pin, de ±1 µA como máximo, da 1 mV en el
  1 kΩ, poco más de una cuenta.

### Procedimiento

1. **Montaje sin el RC:**
   - la AFE con la fuente de 9 V, los bornes 4 y 1 de `J18` en corto, `D5` a
     `GND` y la pinza desenchufada;
   - las salidas de `J15` a la protoboard, como en el dibujo, pero **con un
     alambre en el lugar de cada resistencia y sin capacitores**;
   - la página 1 en la pantalla y el visor desconectado;
   - anotar si la notebook está con el cargador o a batería, y dejarla igual
     en todas las capturas.
2. **Esperar 5 minutos** con la AFE encendida.
3. **Sin el RC,** dos capturas de 10 s:

   ```powershell
   $rc = "$cap\rc"; New-Item -ItemType Directory -Force $rc | Out-Null
   [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform other --tag rc_antes_p1 --output-dir $rc 2>&1 | ForEach-Object { "$_" } | Tee-Object $rc\rc-antes-p1-a.txt
   [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 10 --waveform other --tag rc_antes_p1 --output-dir $rc 2>&1 | ForEach-Object { "$_" } | Tee-Object $rc\rc-antes-p1-b.txt
   ```

4. **El caso E, opcional (2 minutos).** Es el del §10 que faltó, y dice si
   entra ruido por el cargador. Si la notebook está con el cargador,
   desenchufarlo y hacer una captura con la etiqueta `rc_antes_bateria_p1`. Si
   está a batería, al revés, con `rc_antes_cargador_p1`. Después, volver a
   dejarla como estaba.
5. **El piso sin la AFE, opcional (5 minutos):**
   - desenchufar de la protoboard los cables de `J15`;
   - poner los dos de 10 kΩ en serie entre la fila de 3V3 (un Dupont al `3V3`
     de `CN6`) y la de masa;
   - llevar el punto medio a las dos filas filtradas, las que van a `A0` y
     `A1`;
   - hacer una captura con la etiqueta `rc_piso_p1`.

   Es el ruido de la NUCLEO sola, con 1,65 V en los pines. Después, sacar el
   divisor y volver a enchufar la AFE.
6. **Con el RC:** cambiar cada alambre por una de 1 kΩ y poner los 10 nF de
   cada fila filtrada a la de masa. Con la AFE encendida no hay problema: son
   3,3 V. Sólo hay que cuidar de no unir una fila con la de 3V3. Hacer dos
   capturas, con la etiqueta `rc_10n_p1`.
7. **La comparación** (abajo). **Si la σ robusta no baja a la mitad,** cambiar
   los 10 nF por los de 22 nF y hacer dos capturas más, con `rc_22n_p1`.
8. **Al terminar,** sacar una foto de la protoboard y anotar cómo quedó, con
   el RC o sin él.

### Cómo se comparan las cuentas

```powershell
$c = foreach ($t in "rc_antes_p1", "rc_antes_bateria_p1", "rc_antes_cargador_p1", "rc_piso_p1", "rc_10n_p1", "rc_22n_p1") { Get-ChildItem "$rc\capture_other_${t}_*_samples.csv" | ForEach-Object FullName }
[Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 "$ev\comparar_ruido.py" $c 2>&1 | ForEach-Object { "$_" } | Tee-Object $rc\rc-comparacion.txt
```

`comparar_ruido.py` usa las definiciones de la tabla del §8.1 del registro:

- **la σ robusta:** la del residuo después de sacar el zumbido de 50 Hz y sus
  armónicos, sin las ráfagas;
- **la σ total:** con las ráfagas;
- **los picos:** las muestras a más de 6 σ robustas;
- **la correlación entre `A0` y `A1`.**

Las etiquetas que no existan se saltean. La primera captura (sin el RC) es la
referencia, y para las demás imprime el cociente de su σ contra la de ella.

| La σ robusta con el RC, contra sin el RC | Indica | Qué sigue |
|---|---|---|
| 0,5 o menos, en los dos canales | el ruido de la AFE era plegado, y el RC lo saca | adoptar el RC antes de calibrar (Enzo); `rc_10n` es el caso A nuevo para k |
| entre 0,5 y 0,8 | una parte era plegada, y otra está en la banda | repetir con 22 nF |
| 0,8 o más | no era plegado: está en la banda (0 a 5 kHz) o entra después del RC | no adoptarlo; revisar las masas y la fuente de 9 V |

- **Por qué 0,5:**
  - si todo el ruido que suma la AFE estuviera entre 0,1 y 1 MHz, el RC
    dejaría pasar un 5 % de su amplitud, y la σ robusta quedaría en la del
    piso, de unas 2 a 3 cuentas: un cociente de 0,3;
  - con 0,5, por lo menos tres cuartos de la potencia del ruido eran
    plegados.
- **La referencia:** sin el RC tendría que parecerse al caso A del 19/11: σ
  robusta de 8,2 en V y de 6,9 en I, σ total de unas 20 y correlación de 0,90.
  Si en casa da mucho menos, el ruido depende del lugar y la prueba dice
  menos: anotarlo.
- **Con plegado,** la σ robusta con el RC queda cerca de la del piso, y la
  correlación entre canales baja.
- **La media no tiene que moverse** más de 2 o 3 cuentas con el RC.
- **La σ total y los picos** cuentan también las ráfagas de la pantalla.
  Pueden bajar menos, porque entran también por la masa (§8.4 del registro).
- **El caso E:** las dos capturas sin el RC dicen cuánto varía el ruido de una
  captura a otra. Si la del otro estado de la notebook se aparta bastante más
  que eso, entra ruido por el cargador.

### Qué guardar y qué pegarme

- **En `$rc`:** las salidas `.txt`, los archivos `capture_other_rc_*` y
  `rc-comparacion.txt`.
- **La foto** de la protoboard con el RC, y si la notebook estaba con el
  cargador o a batería.
- **Pegarme:** `rc-comparacion.txt` y la foto.

### Prioridad

**Después de la entrega:** el 28/11 el RC quedó como propuesta hasta
entonces. Pero es reversible y no toca el firmware. Si Enzo y Francisco
quieren la prueba directa del plegado para el paper, es la única de esta hoja
que suma un dato nuevo, y se hace en una hora.

## 3. Ajuste de `R10` y `R8`

### Para qué

El 19/11 la AFE dio la ganancia baja, de 0,75 a 0,78 de la nominal, y el
reposo de `A0` en 1,79 a 1,84 V (§8.5 del registro). El registro de
calibración rechaza ganancias a más de ±10 % de la nominal y reposos fuera de
1,65 ± 0,2475 V: **sin este ajuste no se puede cargar la calibración de
tensión (#8).**

No cierra ningún issue. Es el paso 2 del
[protocolo de tensión](../calibration/protocolo-calibracion-canal-tension.md#paso-2-procedimiento-de-ajuste-de-los-presets-r10-y-r8-obligatorio),
con la ganancia medida, y la mitad de M2 de la
[tarea 8 del plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md#tarea-8-verificación-en-placa-sin-fluke):
el reposo con `R7` = 5k6.

### Lo que se sabe y lo que no

- **Cómo actúan** ([protocolo de tensión, §4](../calibration/protocolo-calibracion-canal-tension.md#4-gestión-y-calibración-de-los-presets-analógicos-de-la-placa-r01)):
  - **la ganancia va con `R9 + R10`:** `R9` es una fija de 7,5 kΩ, y `R10` un
    preset de 5 kΩ;
  - **el reposo va con el producto `(R7 + R8)(R9 + R10)`:** `R7` es de 5,6 kΩ
    desde el 24/10, y `R8` es de 3,3 kΩ según la BOM o de 5 kΩ según el
    diagnóstico del 17/10;
  - por eso **primero `R10`, para la ganancia, y después `R8`, para el
    reposo:** `R8` no mueve la ganancia.
- **Dónde están, no se sabe.** Enzo dijo el 24/10 que seguían como el 17/10,
  en el tope que baja `PA0`. Pero el reposo medido el 19/10 y el 19/11 (1,79
  a 1,84 V) no coincide con lo que predice ese tope (1,52 o 1,70 V).
- **Si `R10` sigue en ese tope, puede que girarlo no suba la ganancia.**
  - Según la fórmula del protocolo, `PA0` baja cuando sube el producto: por
    eso subir `R7` lo bajó. Entonces el tope que baja `PA0` es el de más
    resistencia, y ahí la ganancia ya es la máxima.
  - El diagnóstico del 17/10, en cambio, describe ese tope como el de 0 Ω.
  - Lo decide la medición: el procedimiento lo averigua primero. Si `R10` ya
    está en la ganancia máxima, hace falta cambiar `R9` (Enzo).
- **Son Bourns 3296W de 25 vueltas.** En los extremos no tienen tope duro: el
  tornillo sigue girando sin mover el cursor. Se nota porque la medición deja
  de cambiar.
- **La ganancia se mide en continua, con una pila.** La cadena del canal de
  tensión pasa la continua: el
  [diagnóstico del 17/10](../audits/2026-10-17-diagnostico-offset-level-shifter-r01.md)
  (§3.2) la sigue en continua desde la entrada hasta `PA0`. Si hubiera un
  acople de alterna, el paso 4 lo muestra. La confirmación a 50 Hz va en el
  laboratorio (§4.3).

### La meta

| Qué | Meta | Por qué |
|---|---|---|
| Ganancia, respecto de la nominal (0,165 V/V en 10 V, que son 204,75 cuentas por volt en el borne 4) | **de 0,92 a 0,94**, es decir, de 188 a 192 cuentas por volt | **0,91 o más,** para entrar en el ±10 % del registro. **Menos de 0,95,** para que el punto del 100 % del protocolo (P4) no recorte (pide cuentas entre 100 y 4000) y no encienda el sobre-rango, que salta al 95 % del margen |
| Reposo de `A0`, con el borne 4 en corto con el 1 | **2048 ± 12 cuentas** (protocolo, paso 2). Como mínimo, ±102 cuentas, la meta de ±82,5 mV; el límite del registro es ±307 | centrado, deja el mismo margen arriba y abajo |

- **La meta de la ganancia es una propuesta:** con la ganancia nominal (1,00),
  el P4 del protocolo recorta. Hay que confirmarla con Enzo.
- **Se mide en cuentas, no en volts:** el registro y el recorte trabajan en
  cuentas, con 3,3 V. Con el multímetro, el reposo centrado es la mitad del
  3V3 medido, y la ganancia en volts sale algo distinta si `VDDA` no es 3,3 V.

### Material

- La AFE R01 con la fuente de 9 V; la NUCLEO con el panel, el USB y el cable
  de la llave (`D5` a `GND`). La pinza, desenchufada.
- Los Dupont de la AFE a `A0`, `A1` y `GND`, con el RC o sin él, como vaya a
  quedar: en continua da igual.
- **Una pila AA de 1,5 V con dos cables:** un portapilas con cables, o los
  cables pegados con cinta. Además, el cable corto para el corto de los bornes
  4 y 1.
- **Un destornillador perillero,** para los presets.
- El multímetro.
- **Sin generador.**

**La pila va sólo en el borne 4,** el del rango de 10 V, con `D5`: 1,5 V son
el 15 % de su fondo de escala. **Nunca en el 5 (1 V) ni en el 6 (0,1 V):**
serían el 150 % y el 1500 % del suyo. La pila queda del lado de `J18`
(`GND1`), y **nada del lado de la NUCLEO se conecta a `J18`.**

### Procedimiento

1. **Antes de alimentar:** con la AFE apagada, anotar en qué pin de `J15` está
   cada Dupont, contando desde la marca del pin 1 de la serigrafía: la salida
   de tensión, la de corriente y la masa. El protocolo manda medir en
   `J15.1`, pero en la netlist `J15.1` es `Vcc_3`; con este dato se corrige.
2. **Montaje:**
   - la AFE con la fuente de 9 V, los bornes 4 y 1 de `J18` en corto, `D5` a
     `GND` y la pinza desenchufada;
   - las salidas de la AFE a `A0`, `A1` y `GND`, y el visor desconectado;
   - **esperar 10 minutos** con la AFE encendida, porque el IL300 y los
     operacionales derivan al calentarse.
3. **El 3V3,** con el multímetro, como en el §1.
4. **El estado inicial, sin tocar los presets** (M2). Tres capturas de 3 s:
   - **`afe_reposo_0`:** con el corto;
   - **`afe_pila_mas_0`:** con la pila, el + en el borne 4 y el − en el 1.
     Medir la pila con el multímetro en los bornes 4 y 1, conectada;
   - **`afe_pila_menos_0`:** con la pila al revés.

   ```powershell
   $aj = "$cap\ajuste-afe"; New-Item -ItemType Directory -Force $aj | Out-Null
   [Console]::OutputEncoding = [Text.Encoding]::UTF8; python -X utf8 -u software\acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag afe_reposo_0 --output-dir $aj 2>&1 | ForEach-Object { "$_" } | Tee-Object $aj\afe-reposo-0.txt
   ```

   Lo mismo con `afe_pila_mas_0` y `afe_pila_menos_0`, cambiando la etiqueta y
   el nombre del `.txt`. De cada una, la «Media cruda (cuentas)» de CH0, y la
   de CH1 para el registro. Con el reposo R, la pila directa P, la pila
   invertida N y la tensión de la pila Vp:

   - **ganancia, en cuentas por volt:** g = (P − N) / (2 · Vp);
   - **ganancia relativa:** g / 204,75;
   - **linealidad:** P − R y R − N tienen que diferir menos de un 2 %.

   **Esperado:**
   - el reposo, unas 2218 cuentas, como el 19/11;
   - la ganancia, unos 0,75, que son 154 cuentas por volt: con 1,5 V, P − N
     da unas 460.

   **Si la lectura con la pila salta y vuelve sola al reposo en unos
   segundos,** hay un acople de alterna. En ese caso la ganancia se mide con
   el generador en el laboratorio, y acá sólo se centra el reposo (paso 7).
5. **Para qué lado sube la ganancia.** Girar `R10` una vuelta en sentido
   horario y medir la ganancia. Alcanza con el corto y la pila directa:
   g ≈ (P − R) / Vp.
   - **Si subió,** el sentido horario la sube.
   - **Si bajó,** volver esa vuelta y seguir en antihorario.
   - **Si no cambió en dos vueltas,** `R10` está en el tope de ese lado:
     probar del otro.
   - **Si del lado que sube no hay recorrido,** `R10` ya está en la ganancia
     máxima: seguir con el paso 7 y ver la tabla de abajo.
6. **La ganancia a la meta.** Seguir girando `R10` hacia el lado que la sube,
   de a una vuelta, midiendo después de cada una, hasta llegar a 0,92 a 0,94.
   Cada vuelta son unos 200 Ω, del orden de 2 % de ganancia. Anotar cuántas
   vueltas y en qué sentido.
   - `R10` mueve también el reposo. **Si el reposo sale de 400 a 3700
     cuentas,** la pila ya no entra en el rango del ADC: centrarlo antes con
     `R8` (paso 7) y seguir.
7. **El reposo.** Con el corto, girar `R8` hasta que la media de CH0 quede en
   2048 ± 12 cuentas. Para ir más rápido, se puede usar el multímetro entre
   `A0` y `GND` de la NUCLEO: tiene que dar la mitad del 3V3 medido, ±10 mV.
   Confirmarlo con una captura de 3 s, `afe_reposo_1`.
8. **Otra vez la ganancia,** con las tres capturas: `afe_reposo_1`,
   `afe_pila_mas_1` y `afe_pila_menos_1`. `R8` no tendría que moverla más de un
   1 %; si se movió más, volver una vez al paso 6.
9. **No tocar más los presets.** Sacar una foto de los dos desde arriba y
   completar la tabla.

**Si un preset llega al tope:**

| Qué pasa | Indica | Qué sigue |
|---|---|---|
| `R10` llega al tope de ganancia máxima antes de 0,92 | `R9 + R10` no alcanza | Enzo cambia `R9` por una mayor, con la ganancia máxima medida. `R9` mueve también el reposo, así que después se centra otra vez con `R8` |
| `R8` llega a un tope antes de 2048 ± 102 | `R7 + R8` no alcanza | Enzo cambia `R7`; anotar el reposo al que se llegó |

### Qué guardar y qué pegarme

| Dato | Al empezar | Al terminar |
|---|---|---|
| 3V3, con el multímetro | | |
| La pila, conectada | | |
| `R10`: vueltas y sentido desde el inicio | — | |
| `R8`: vueltas y sentido desde el inicio | — | |
| Reposo de CH0, en cuentas, con el corto | | |
| Reposo de `A0`, con el multímetro | | |
| P y N, en cuentas | | |
| Ganancia, en cuentas por volt y relativa | | |
| Reposo de CH1, en cuentas | | |
| Pin de `J15` de cada salida | | — |

- **En `$aj`:** las capturas y sus `.txt`.
- **La foto** de los presets.
- **Pegarme:** la tabla y, si algún preset llegó al tope, en qué paso.

### Prioridad

**Después de la entrega, como primer paso de la calibración.** No hace falta
para el paper, y cambia el estado de la AFE que describe el registro del
19/11. No depende del firmware, y no importa si va antes o después del §2: en
continua el RC no cambia nada.

## 4. La calibración: #8, #9, #10, #15 y #14

Los protocolos de [tensión](../calibration/protocolo-calibracion-canal-tension.md),
[corriente](../calibration/protocolo-calibracion-canal-corriente.md) y
[fase](../calibration/protocolo-calibracion-desfase-angular.md) tienen las
planillas y los criterios. Acá van el orden, lo que hace falta antes y la
seguridad.

Todo es en el laboratorio. Hacen falta:

- el Fluke 435-II;
- un generador aislado y un multímetro de banco;
- el transformador separador con variac y fusible;
- cargas resistivas e inductivas;
- la autorización del laboratorio.

### 4.1 El orden

| # | Qué | Issue | Dónde | Hace falta antes |
|---|---|---|---|---|
| 0 | Decidir el RC e instalarlo soldado, si se adopta | #41 | casa | el §2 |
| 1 | `R10` y `R8`, y el pin de `J15` | #8 | casa | el §3 |
| 2 | M1, la ganancia de `U11A`, y la foto de la etiqueta de la pinza | #9 | laboratorio | generador |
| 3 | La respuesta en frecuencia de la AFE | #15 | laboratorio | 0 y 1 |
| 4 | Tensión, en las cinco escalas | #8 | laboratorio | 0 y 1 |
| 5 | Corriente | #9 | laboratorio | 0 y 2 |
| 6 | Fase, etapa A: el retardo con FP 1, en 220 V y en 100 V | #10 | laboratorio | 4 y 5 |
| 7 | Informes, el JSON del registro, el #40 y el firmware con los coeficientes | #8, #9, #10, #40 | casa | 4 a 6, y que termine el congelamiento |
| 8 | Fase, etapa B: con la compensación activa, a FP 0,5 | #10 | laboratorio | 7 |
| 9 | Validación por carga contra el Fluke | #15 | laboratorio | 7 y 8 |
| 10 | Adquisición sostenida con V e I reales | #14 | laboratorio | 7 |

Los pasos 2 a 6 van en la primera visita, y los 8 a 10 en la segunda.

**Por qué en este orden:**

- **El RC, `R10` y `R8` primero:** cambian la cadena, y un coeficiente medido
  antes deja de valer.
- **M1 antes de la corriente y de la fase,** porque decide el rango:
  - con ×13,5, hasta unos 8 A·vuelta;
  - con ×1, hasta 100 A·vuelta, con diez espiras.

  De eso depende cuántas espiras pasan por la pinza.
- **Tensión y corriente antes de la fase:** `fase_validada` exige `validado`
  en la escala y en el sensor (`docs/calibration/datos/README.md`).
- **La etapa B y el #15 necesitan el firmware con los coeficientes,**
  generado desde el JSON. La fase necesita además que corra el filtro de
  retardo, que cuesta de 1,1 a 1,4 ms contra los 0,93 ms de margen del cierre
  de ventana (#40). Todo eso es después del congelamiento.
- **El #14 al final, con el firmware definitivo:** el firmware va a cambiar
  (#41, #30, #40 y la calibración), y una corrida larga con el de hoy habría
  que repetirla.

### 4.2 Seguridad con 220 V y el Fluke 435-II

Esta lista junta el §3 del protocolo de tensión, el §2 del de fase y el #8,
más lo general. Hay que leerla antes de ir, y siguen mandando las reglas del
laboratorio.

1. **Sólo en el laboratorio, con autorización y con alguien del laboratorio
   presente.** En casa, nunca la red en `J18`.
2. **Nunca la red directa en `J18`.** Siempre por el transformador separador
   1:1, con el variac antes y un fusible rápido de 200 mA en serie con el vivo
   de la entrada.
3. **El separador no protege si se tocan los dos conductores,** y ningún
   disyuntor diferencial corta ese caso. Nada puede quedar al descubierto, ni
   en la bornera ni en las cargas.
4. **Antes de energizar, con todo apagado:**
   - **la aislación entre `GND1` (borne 1) y `GND2` (la masa de la NUCLEO):**
     el multímetro, en su rango más alto de resistencia, tiene que marcar
     fuera de rango (el protocolo pide más de 100 MΩ);
   - **el borne y la llave tienen que coincidir:** 220 V en el borne 2 con
     `D7`; 100 V en el borne 3 con `D6`. Nunca la red en los bornes 4, 5 o 6;
   - **el variac, en cero.**
5. **Conectar y desconectar siempre sin tensión:** el variac en cero y
   desenchufado. Recién con todo conectado, subir el variac despacio, mirando
   la pantalla y el Fluke.
6. **Con tensión:**
   - trabajar con una sola mano, sin anillos ni pulseras y con herramientas
     aisladas;
   - **no tocar el lado primario de la AFE:** la bornera `J18`, los
     resistores del divisor, el varistor `RV1`, los IL300 y los OP77 de ese
     lado, que están al potencial de la red.
7. **El osciloscopio:**
   - las masas de las puntas van sólo a `GND2`; nunca a `GND1` ni al borne 1;
   - el OWON del laboratorio tiene los canales aislados, pero uno de banco une
     las masas a tierra y saltearía la aislación;
   - para el lado de la red se usa el Fluke, no el osciloscopio.
8. **El Fluke 435-II:**
   - **las puntas y las pinzas,** las suyas, en buen estado y con la categoría
     marcada (CAT III o CAT IV). Las puntas de tensión van en paralelo con la
     entrada de la AFE, en los bornes del separador;
   - **la pinza que se use,** configurada en el Fluke con su rango;
   - **el rango mínimo de tensión y de corriente,** confirmado en su hoja de
     datos. Para las escalas de 0,1 y 1 V, y para corrientes de pocos
     amperes, puede no alcanzar: entonces la referencia es el multímetro de
     banco, o varias espiras por la pinza del Fluke.
9. **La corriente:**
   - las cargas van por un adaptador separador de línea o por un cable de
     ensayo preparado; **nunca se abre el cable de un aparato**;
   - la pinza, cerrada con su «clic»;
   - hasta tener M1, no más de 5 A·vuelta. Con ×13,5, no más de 8.
10. **Cortar en el acto** (criterios de los protocolos):
    - si se calientan los resistores del divisor, los OP77 o los convertidores;
    - si la continua de `A0` sale de 0,70 a 2,60 V (1,65 ± 0,95 V);
    - si actúa el varistor o el fusible;
    - si la pinza pasa de 50 °C, si hay olor a aislante o si zumba el núcleo.
11. **La notebook, a batería si se puede:** si fallara la aislación de la AFE,
    por el USB la PC quedaría conectada a la red.

### 4.3 Primera visita

- **M1, la ganancia de `U11A` (#9), unos 10 minutos:**
  - la pinza desconectada y el generador en `J19`, con un cable de ficha de
    3,5 mm (la punta es la señal y el cuerpo, el retorno);
  - 50 mV RMS, senoidal de 50 Hz, sin offset. Medir esa amplitud en `J19` con
    el multímetro;
  - con la corriente en identidad, la pantalla y el visor muestran el RMS de
    alterna de `PA1` en volts. `G_U11 = V_PA1,ac / V_J19`;
  - **G de 11 a 16:** sin rework (×13,5). **De 0,8 a 1,2:** con rework (×1).
    **Otro valor:** parar y revisar.
  - Sacar además la foto legible de la etiqueta de la pinza.
  - Si da ×13,5, mantenerla o retrabajar es una decisión de Enzo
    ([protocolo de corriente, §2.4](../calibration/protocolo-calibracion-canal-corriente.md#2-acondicionamiento-analógico-en-pcb-afe-r01)).
- **La respuesta en frecuencia de la AFE (#15), unos 30 minutos:**
  - el generador en `HiZ`, en el borne 4 de `J18`, con el rango de 10 V y
    10 Vpp;
  - senoidales de 50, 100, 250, 500, 750 y 1000 Hz;
  - en cada una, `acquire_signals.py` de 10 s para la ganancia, y el
    osciloscopio en la entrada y en `A0`, con disparo de flanco en CH1, para la
    fase (§10 del registro);
  - con el mismo montaje, la ganancia a 50 Hz confirma la del §3: tiene que
    coincidir con la de la pila dentro de un 2 %, que es lo que suman la
    amplitud del generador y el multímetro, y la lectura tiene que quedar
    dentro de ±10 % de la nominal (M2).
- **Tensión (#8), unas 2 horas.** Las cinco escalas, con los puntos de 0, 25,
  50, 75 y 100 % a 50 Hz (protocolo de tensión, §5 y §6):
  - **0,1, 1 y 10 V:** con el generador aislado, y el multímetro de banco
    donde el Fluke no llegue;
  - **100 y 220 V:** con el separador, el variac y el fusible, y el Fluke;
  - **en cada punto:** la referencia, y `acquire_signals.py --seconds 5
    --waveform sine` con una etiqueta por escala y punto;
  - **las repeticiones:** el protocolo no dice cuántas, y el #8 las pide. Se
    proponen tres por punto;
  - **los criterios:** R² ≥ 0,9995, error de 0,50 % como máximo, y en el P4,
    cuentas entre 100 y 4000.
- **Corriente (#9), alrededor de 1 hora,** con los puntos que fije M1:
  - **con ×13,5:** 0,5, 1, 2, 4, 6 y 8 A·vuelta;
  - **con ×1:** 0, 10, 25, 50, 75 y 100 A·vuelta, con diez espiras;
  - **la referencia:** la pinza del Fluke, abrazando las mismas espiras, o una
    sola con I_ref = N · I_Fluke;
  - **los criterios:** R² ≥ 0,999, error de 1 % como máximo y, sin corriente
    (P0), menos de 0,25 A;
  - **con ×1, el ruido del 19/11 no pasa el P0:** la σ total del caso A en
    `A1` (unos 17 mV) se leería como 1,7 A. Con ×1 hacen falta antes el RC u
    otra solución; con ×13,5 son 0,13 A.
- **Fase, etapa A (#10), unos 45 minutos:**
  - una carga resistiva de 500 a 1000 W;
  - V en la escala de 220 V (borne 2 con `D7`), por el separador y el fusible;
  - I por la pinza. **Con ×13,5, una sola espira,** que con esa carga son de
    2,3 a 4,5 A. Las diez espiras del protocolo suponen ×1, y con ×13,5
    recortarían;
  - cinco capturas, y anotar el `current_channel_delay_us` que imprime
    `acquire_signals.py`. El criterio es σ(Δt) ≤ 3 µs;
  - después, lo mismo en la escala de 100 V (borne 3 con `D6`), con el variac
    a unos 60 V. La corriente baja en la misma proporción: si hace falta, más
    espiras, sin pasar de 8 A·vuelta con ×13,5.
- **Con el generador, si hay tiempo:**
  - el caso D con el RC, si se adoptó;
  - el umbral de B10 con la senoidal centrada (§5).

### 4.4 Entre visitas, después del congelamiento

- **Los informes:**
  - `docs/calibration/voltage-channel-calibration-report.md`;
  - `docs/calibration/current-channel-calibration-report.md`;
  - `docs/calibration/phase-compensation-report.md`, por ahora con la etapa A.
- **El JSON** en `docs/calibration/datos/` (el formato está en su
  `README.md`). Con él se genera `calibration_data.c`, se compila en 0/0 y se
  graba.
- **El #40:** el margen de 0,93 ms del cierre de ventana, contra los 1,1 a
  1,4 ms del filtro de retardo. Sin resolverlo, la fase no se valida.
- **El #41 y el #30,** si se deciden.

### 4.5 Segunda visita

- **Fase, etapa B (#10):**
  - con el firmware de prueba con `fase_validada`;
  - con una carga resistiva y con inductivas de FP 0,8 y de FP 0,5;
  - **los criterios:** con FP 1, |e_P| ≤ 0,5 % y FP ≥ 0,998. Con FP 0,5,
    |e_P| ≤ 1 %, el error del FP de 0,010 como máximo y el de Q1 de 2 % como
    máximo.
- **Validación (#15):**
  - por carga: resistiva, inductiva y, si se quiere, una no lineal;
  - V, I, P, S, Q y FP contra el Fluke, con repeticiones;
  - el error por magnitud, la incertidumbre del Fluke y la combinada.
- **Adquisición sostenida (#14):**
  - con V e I reales a través de la AFE, con la pantalla y el visor;
  - el tiempo lo fija el #14. Se proponen 30 minutos con el smoke test
    (`--seconds 1800 --guardar-llegadas`);
  - el criterio es el de B1: 0 tramas inválidas, 0 saltos, 0
    `ADC_DISCONTINUITY` y los contadores del firmware en 0. El visor tiene que
    mostrar V, I y P.

### 4.6 Para resolver con Enzo antes de ir

1. **El P4 del protocolo de tensión, al 100 % del rango, recorta con la
   ganancia nominal.** O se ajusta la ganancia a 0,92–0,94, como propone el
   §3, o el P4 baja al 90 %.
2. **Las diez espiras del protocolo de fase suponen ×1.** Con ×13,5, va una
   sola.
3. **El rango mínimo del Fluke** contra las escalas de 0,1 y 1 V, cuyo P1 es
   de 17,7 mV y 0,177 V: ¿la referencia es el multímetro de banco?
4. **Con ×1, el ruido de la corriente no pasa el P0** sin el RC (§4.3).
5. **Las repeticiones por punto en tensión y en corriente:** se proponen tres.

## 5. Otras pruebas pendientes

| Prueba | Para qué | Dónde | Generador | Prioridad |
|---|---|---|---|---|
| La foto legible de la etiqueta de la pinza | #9: confirmar la SCT013-100 | casa, 1 minuto | no | antes del #9 |
| El pin de `J15` de cada salida | corregir el protocolo de tensión | casa, con el §3 | no | con el §3 |
| El caso E del §10 | si entra ruido por el cargador de la notebook | casa, con el §2 | no | con el §2 |
| El caso B' del §10: 10 Vpp sin la punta en `A0` | si la punta del osciloscopio suma ruido | laboratorio | sí | después |
| Los pasos 4 y 6 del osciloscopio: `A1`, y `A0` contra el reloj SPI en `D13` | de dónde salen las ráfagas de 4 Hz. No necesita señal: están también en el caso A | donde haya un osciloscopio de dos canales | no | después |
| El caso D con el RC | el RC con señal | laboratorio | sí | con el §4.3 |
| B10 con senoidal, con la media en 2048 | el umbral en Vpp sin `CLP`. Con el ajuste de la [hoja del laboratorio](2026-11-13-hoja-laboratorio.md#b10-osciloscopio-obligatorio) | laboratorio | sí | opcional |
| Las fotos de B4 a 50 Hz (páginas 2 y 3) y de B13 con la senoidal de 50 Hz | completar el registro de B4 y de B13, que ya están aprobados | laboratorio | sí | opcional |
