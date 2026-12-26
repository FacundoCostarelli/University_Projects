# Guía: ensayos en casa del PR #29 (continuidad temporal, issue #12)

Tres ensayos en placa del [PR #29](https://github.com/ebelmonteutn/power-meter/pull/29),
para comparar con la B8 del 04/11
([registro, en el PR #19](../status/2026-11-04-ensayo-b8-tim2-detenido.md)).
Qué cambió y por qué: [estado del #12](../status/2026-11-05-continuidad-temporal-issue-12.md).

- **Qué se prueba:**
  1. Continuidad de 120 s en Release y en Debug, con el `MSG_STATUS` y el
     redibujado de páginas de B2.
  2. `TIM2` detenido en caliente, como en B8. Ahora el hueco tiene que verse.
  3. Descarte por cola llena, forzado con un parche que demora el lazo 60 ms.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341, como en B8. No hace falta
  señal ni AFE.
- **Duración:** unos 25 minutos.
- **Orden:** esta guía y la del #28 son independientes, y cada una graba su
  firmware.

## 0. Preparación

Todo se compila, se graba y se mide desde el worktree del #29, en la rama
`fix/continuidad-temporal`. El smoke test de esa rama es el que entiende el
`MSG_STATUS`. Las capturas van a la copia principal, en
`software\captures\pr29\`: esa carpeta no se versiona y no se borra al quitar
el worktree.

En la terminal 1, una sola vez:

```powershell
$puerto = "COM5"   # COM6 en la PC de Enzo
$wt = "C:\Users\usuario\Documents\power-meter-continuidad"
$smoke = "$wt\firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
$cap = "C:\Users\usuario\Documents\power-meter\software\captures\pr29"
$parche = "firmware\stm32-f446re-power-meter\tests\patches\forced_queue_drop.patch"
[Console]::OutputEncoding = [Text.Encoding]::UTF8
New-Item -ItemType Directory -Force $cap | Out-Null
Set-Location $wt
git pull
git status -sb
git log -1 --oneline
```

- `git status -sb` tiene que mostrar sólo
  `## fix/continuidad-temporal...origin/fix/continuidad-temporal`.
- `[Console]::OutputEncoding` en UTF-8, antes de cualquier `Tee-Object`: el
  smoke test escribe UTF-8 y, sin eso, PowerShell decodifica la tubería con la
  página de códigos de la consola y los acentos llegan rotos al archivo
  («Duraci├│n»). Pasó en las capturas del 10/11.
- Si aparece `M firmware/.../main.c`, quedó aplicado el parche del ensayo 3.
  Quitarlo con `git apply -R $parche`.
- En la PC de Enzo:
  - `$wt` es cualquier copia con la rama `fix/continuidad-temporal`;
  - `$cap` es la carpeta `software\captures\pr29` de su copia.
- Anotar lo que muestra `git log -1 --oneline`.

## 1. Grabar Release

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
- En la pantalla, `ADQ:INIT` unos 200 ms y después `ADQ:RUN`.

Anotar el hash. El ELF y el `.map` quedan en `$cap`, como los de B8.

## 2. Ensayo 1: continuidad de 120 s

En los comandos del smoke test, `2>&1 | ForEach-Object { "$_" }` lleva al
archivo también las líneas `DIAGNÓSTICO` y `trama inválida`, que salen por la
salida de error.

### 2a. Release, con el redibujado de B2

```powershell
python -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\continuidad-release.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\continuidad-release.txt
```

Entre los 30 y los 60 s, pulsar `B1` cada ~300 ms, como en B2. El resto del
tiempo, nada.

### 2b. Debug

```powershell
python tools/build_firmware.py --flash
python -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\continuidad-debug.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\continuidad-debug.txt
```

Sin pulsar nada. El ELF de Debug ya lo compiló el `--build` del paso 1. Esta
corrida mide el tiempo de `process_adc_block` en Debug (`-O0`); en la P3 no
quedó anotado en qué configuración se midió.

### Esperado en 2a y en 2b

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0 de` unas 600 |
| `MSG_STATUS válidas` | unas 120 |
| `Saltos de timestamp en MSG_SAMPLES sin tramas perdidas` | `0` |
| `Frecuencia de muestreo efectiva` | 10 kHz dentro de la incertidumbre o de la tolerancia, en `1 tramo(s) sin huecos`, como la B1 (9 999,85 ± 0,07 Hz) |
| `hueco(s) en las llegadas` | no aparece |
| `Estado del firmware` | `cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 0` |
| `process_adc_block, bloques que cierran ventana` | máximo por debajo de 12,8 ms. En Release, del orden de los 3,11 ms de la P3 |
| `DIAGNÓSTICO` | ninguno |

Si en Debug el máximo pasa de 12,8 ms sin `cola llena`, no es una falla, pero
hay que anotarlo: la cola de tres bloques lo absorbe, y el margen en Debug es
otro.

## 3. Ensayo 2: `TIM2` detenido

Es la B8 con el firmware del #29. En la terminal 1, volver a Release:

```powershell
python tools/build_firmware.py --flash-release
```

**Terminal 2:** definir `$cli`. `python tools/build_firmware.py --info`
muestra la ruta en cada PC. Con STM32CubeIDE instalado en `C:\ST`, alcanza
con:

```powershell
$cli = (Get-ChildItem "C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\*cubeprogrammer*\tools\bin\STM32_Programmer_CLI.exe" | Select-Object -Last 1).FullName
```

**Lectura previa,** antes de arrancar el smoke test, siempre en
`mode=HOTPLUG`, que conecta sin reiniciar ni detener el núcleo:

```powershell
& $cli -c port=SWD mode=HOTPLUG -r32 0x40000000 4
```

Tiene que leer `00000001` (sólo `CEN`). Si lee otra cosa, no seguir.

**Terminal 1:** arrancar el smoke test.

```powershell
python -u $smoke $puerto --seconds 60 --guardar-llegadas $cap\tim2-llegadas.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\tim2.txt
```

**Terminal 2:** a los 15 o 20 s, pegar de una vez un solo bloque de cinco
líneas (detener, leer, esperar, arrancar, leer):

```powershell
& $cli -c port=SWD mode=HOTPLUG -w32 0x40000000 0x00000000; Get-Date -Format "HH:mm:ss.fff"
& $cli -c port=SWD mode=HOTPLUG -r32 0x40000000 4
Start-Sleep 5
& $cli -c port=SWD mode=HOTPLUG -w32 0x40000000 0x00000001; Get-Date -Format "HH:mm:ss.fff"
& $cli -c port=SWD mode=HOTPLUG -r32 0x40000000 4
```

Anotar las dos horas y las dos lecturas (`00000000` y `00000001`).

### Esperado, contra la línea de base

| | B8 del 04/11 | Con el #29 |
|---|---|---|
| Saltos de secuencia | 0 | 0 |
| `ADC_DISCONTINUITY` | 0 ventanas | exactamente 1, la primera después del corte |
| Hueco en las llegadas | el smoke test no lo veía | `1 hueco(s) en las llegadas`, de unos 5,2 s |
| Salto de timestamp | no había: el timestamp era contiguo | 1, de unos `+5.2` s |
| Frecuencia de muestreo | 8836 Hz, con el corte adentro | 10 kHz, en `2 tramo(s) sin huecos` |
| Estado del firmware | no existía | `huecos de adquisición: 1`; `cola llena: 0`; `reinicios del ADC: 0` |

El smoke test termina con dos `DIAGNÓSTICO`. En este ensayo es lo esperado:

- el de muestras perdidas, por la ventana con `ADC_DISCONTINUITY`;
- `la adquisición se interrumpió sin saltar la secuencia: 1 hueco(s) en las
  llegadas, 1 salto(s) de timestamp`.

## 4. Ensayo 3: descarte forzado

`$parche` agrega en `USER CODE BEGIN 3` un `HAL_Delay(60)` que corre una sola
vez, a los 30 s del arranque. Durante esos 60 ms terminan 4 o 5 mitades del
DMA. La cola tiene tres bloques, así que el productor descarta 1 o 2 (3 si
justo había un bloque esperando).

**Aplicar el parche:**

```powershell
git apply --check $parche
git apply $parche
git diff --stat
```

**Esperado:**

- `git apply --check` no imprime nada.
- `git diff --stat` muestra `main.c | 14 ++++++++++++++`.

**Compilar, grabar y medir.** La segunda línea encadena la grabación y el
smoke test: el smoke test arranca apenas se reinicia la placa, y la demora de
los 30 s cae dentro de los 60 s de la corrida. No pulsar `B1`.

```powershell
python tools/build_firmware.py --build
python tools/build_firmware.py --flash-release; python -u $smoke $puerto --seconds 60 --guardar-llegadas $cap\descarte-llegadas.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\descarte.txt
```

**Quitar el parche y volver a grabar** el firmware sin él:

```powershell
git apply -R $parche
git status -sb
python tools/build_firmware.py --build
python tools/build_firmware.py --flash-release
```

`git status -sb` tiene que volver a mostrar sólo la línea de la rama.

### Esperado

| Línea de la salida | Esperado |
|---|---|
| `Estado del firmware` | `cola llena: 1` o `2` (3 si justo había un bloque esperando); `reinicios del ADC: 0`; `huecos de adquisición: 0`. TIM5 no ve un hueco porque el productor siguió fechando cada mitad, aun las descartadas |
| `Ventanas con ADC_DISCONTINUITY` | exactamente 1 |
| `Saltos de timestamp en MSG_SAMPLES sin tramas perdidas` | 1, de `+0.012800` s por bloque descartado (`+0.025600` s con dos) |
| `saltos de secuencia` | 0, o algún salto **limpio** |
| `hueco(s) en las llegadas` | no aparece: 60 ms quedan por debajo del umbral de 0,1 s |
| `Frecuencia de muestreo efectiva` | no cuenta en este ensayo |

- **Saltos limpios:** al vaciar la cola de golpe, la UART puede descartar
  una trama. Se cuenta en `tramas descartadas por la UART` y no es un hueco
  de la adquisición.
- **Frecuencia de muestreo:** los bloques descartados corren las llegadas
  12,8 o 25,6 ms, y el ajuste puede salir corrido unos cientos de ppm.

El smoke test termina con los diagnósticos de muestras perdidas y de
interrupción. En este ensayo es lo esperado.

## 5. Qué mirar en la pantalla

| Ensayo | Momento | Esperado |
|---|---|---|
| 1 | toda la corrida | `ADQ:RUN`. `PM` nunca se enciende, tampoco pulsando `B1` |
| 2 | con `TIM2` detenido, a ~1 s | `ADQ:----`, todos los valores en guiones y `Rango: ----` |
| 2 | al volver a arrancarlo | `ADQ:RUN` y números en menos de medio segundo, sin pasar por `ADQ:INIT`. `PM` encendido unos 2 s |
| 3 | a los ~30 s del arranque | `PM` encendido unos 2 s, y `ADQ` sigue en `RUN` |

## 6. Qué guardar y pegarme

En `$cap` quedan:

- **Pegarme el contenido de los cuatro `.txt`:** `continuidad-release.txt`,
  `continuidad-debug.txt`, `tim2.txt` y `descarte.txt`.
- **Los `.csv`:** no hace falta pegarlos. Sirven para repetir el análisis
  sin placa, por ejemplo con
  `python $smoke --analizar $cap\tim2-llegadas.csv`.
- **El ELF y el `.map` de Release** del paso 1.

**Pegarme además:**

- la línea de `git log -1 --oneline` del paso 0 y el hash del paso 1;
- del ensayo 2, las dos horas y las dos lecturas de `TIM2->CR1`;
- lo que se vio en la pantalla, si algo no coincide con la tabla del punto 5.
  Las fotos hacen falta sólo en ese caso.
