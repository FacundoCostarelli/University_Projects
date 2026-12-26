# Guía: ensayos en casa del PR #32 (armónicos en la página 3)

Ensayos en placa, sin generador, de la primera etapa del
[issue #31](https://github.com/ebelmonteutn/power-meter/issues/31)
([PR #32](https://github.com/ebelmonteutn/power-meter/pull/32)). Qué cambió y
por qué: [estado](../status/2026-11-05-armonicos-pagina-3.md).

- **Qué se prueba:**
  1. la página 3 con las entradas abiertas (B11 del plan de la pantalla);
  2. B2 con la página 3 (B12): el redibujado de las barras no le quita
     tramas a la telemetría;
  3. el tiempo de `process_adc_block` del `MSG_STATUS`, contra el del #29.
     El factor de cresta sigue el mínimo y el máximo de cada canal muestra
     por muestra, así que suma un poco a todos los bloques.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341 y `D5` a `GND` (rango de
  10 V). Sin señal ni AFE.
- **Duración:** unos 15 minutos.
- **Orden:** después de la guía del #29, porque el ensayo 2 compara con su
  captura `continuidad-release.txt`. Si todavía no se hizo, se puede correr
  igual y comparar después.

## 0. Preparación

Todo se compila, se graba y se mide desde el worktree del #32, en la rama
`feat/armonicos-pagina-3`. La rama tiene el #29 adentro, así que su smoke
test entiende el `MSG_STATUS`. Las capturas van a la copia principal, en
`software\captures\pr32\`, que no se versiona.

En la terminal, una sola vez:

```powershell
$puerto = "COM5"   # COM6 en la PC de Enzo
$wt = "C:\Users\usuario\Documents\power-meter-armonicos"
$smoke = "$wt\firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
$cap = "C:\Users\usuario\Documents\power-meter\software\captures\pr32"
$cap29 = "C:\Users\usuario\Documents\power-meter\software\captures\pr29"
[Console]::OutputEncoding = [Text.Encoding]::UTF8
New-Item -ItemType Directory -Force $cap | Out-Null
Set-Location $wt
git pull
git status -sb
git log -1 --oneline
```

- `git status -sb` tiene que mostrar sólo
  `## feat/armonicos-pagina-3...origin/feat/armonicos-pagina-3`.
- `[Console]::OutputEncoding` en UTF-8, antes de cualquier `Tee-Object`: el
  smoke test escribe UTF-8 y, sin eso, PowerShell decodifica la tubería con la
  página de códigos de la consola y los acentos llegan rotos al archivo
  («Duraci├│n»). Pasó en las capturas del 10/11.
- En la PC de Enzo:
  - `$wt` es una copia con la rama `feat/armonicos-pagina-3`; por ejemplo,
    `git worktree add ..\power-meter-armonicos feat/armonicos-pagina-3`;
  - `$cap` y `$cap29` son las carpetas de `software\captures` de su copia.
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
- En la pantalla, `ADQ:RUN` y `Rango: 10V`.

Anotar el hash.

## 2. Ensayo 1: la página 3 con las entradas abiertas (B11)

Nada conectado en `A0` ni en `A1`. Pulsar `B1` dos veces, hasta `Pag 3/3`.

| Campo | Esperado |
|---|---|
| THDu y THDi | guiones: el ruido de una entrada abierta no tiene una fundamental de 30 a 100 Hz |
| FP1 y su `ind`/`cap` | guiones |
| FC `V` | **con número**: es el factor de cresta del ruido de la entrada, y vale aunque no haya fundamental |
| FC `I` | **con número, o alternando con guiones**: sin calibración el canal de corriente queda en volts del pin, y el piso de 1 mV de RMS, debajo del cual el factor de cresta va a guiones, es poco más de 1 LSB, del orden del ruido de una entrada abierta. No es falla |
| Encabezado de la zona | `I`, `H-- -----%` y `esc ----` |
| Barras | ninguna barra: un guion gris corto a media altura en cada uno de los catorce lugares |
| Debajo del eje | los números `3 5 7 9 11 13 15` |

- **Si el zumbido de la red se cuela** con una fundamental válida, el THD,
  FP1 y las barras muestran números. No es falla: anotarlo y sacar una foto.
- **Después, sacar el cable de `D5`.** Con la llave sin posición válida todo
  pasa a guiones, también el factor de cresta, y `Rango: ----`. Volver a
  poner `D5` a `GND`.

Sacar una foto de la página 3 con `D5` puesto.

## 3. Ensayo 2: B2 con la página 3 y el tiempo de `process_adc_block` (B12)

Con la página 3 en pantalla:

```powershell
python -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\b2-pagina3.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\b2-pagina3.txt
```

`2>&1 | ForEach-Object { "$_" }` lleva al archivo también las líneas
`DIAGNÓSTICO` y `trama inválida`.

- **De 0 a 30 s:** nada, en la página 3.
- **De 30 a 60 s:** pulsar `B1` cada ~300 ms, como en B2. Cada vez que pasa
  por la página 3 se redibujan las barras, de a una por vuelta del lazo.
- **De 60 a 120 s:** dejarla en la página 3.

### Esperado

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0 de` unas 600 |
| `MSG_STATUS válidas` | unas 120 |
| `Saltos de timestamp ...` | `0` |
| `hueco(s) en las llegadas` | no aparece |
| `Estado del firmware` | `cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 0` |
| `DIAGNÓSTICO` | ninguno |

En la pantalla, `PM` nunca se enciende.

### El tiempo de `process_adc_block`, contra el #29

Las dos líneas `process_adc_block` del estado del firmware, comparadas con
las de la captura del #29:

```powershell
Select-String "process_adc_block" $cap\b2-pagina3.txt, $cap29\continuidad-release.txt
```

| Línea | Esperado contra el #29 |
|---|---|
| `bloques intermedios` | alrededor de **0,05 ms más** en el máximo y en el último |
| `bloques que cierran ventana` | lo mismo, unos 0,05 ms más, siempre muy por debajo de 12,8 ms |

**De dónde salen los 0,05 ms:** para el factor de cresta, cada par de
muestras actualiza el mínimo y el máximo de los dos canales, con los códigos
del ADC antes del retardo fraccionario. En el ELF de Release son 19
instrucciones por par, con cinco saltos tomados: unos 30 a 40 ciclos, y por
los 128 pares de un bloque, de 3800 a 5100 ciclos, 0,05 a 0,06 ms a 84 MHz.
Al cerrar la ventana, el factor de cresta es una cuenta, y los cocientes de
los armónicos y cos φ1 no llegan a 0,01 ms. Una diferencia de unas
centésimas de ms, en más o en menos, es la dispersión de la medición.

**Opcional, en Debug:** `python tools/build_firmware.py --flash` y la misma
corrida de 60 s sin pulsar nada, guardada como `$cap\debug.txt`.

- Comparar con `$cap29\continuidad-debug.txt`.
- En Debug el aumento es mayor, del orden de 0,2 ms en cada bloque: sin
  optimizar, el seguimiento del mínimo y el máximo es una función de 79
  instrucciones que se llama en cada par.
- El máximo de los bloques que cierran ventana tiene que seguir por debajo de
  12,8 ms.
- Después, volver a grabar Release con `--flash-release`.

## 4. Qué mirar en la pantalla

| Ensayo | Momento | Esperado |
|---|---|---|
| 1 | entradas abiertas, `D5` puesto | la tabla del punto 2 |
| 1 | sin `D5` | todo en guiones, también el factor de cresta, y `Rango: ----` |
| 2 | al entrar en la página 3 | primero los rótulos y los campos; las barras, o los guiones, aparecen enseguida, una tras otra |
| 2 | toda la corrida | `ADQ:RUN`. `PM` nunca se enciende, tampoco pulsando `B1` |

## 5. Qué guardar y pegarme

En `$cap` quedan `b2-pagina3.txt`, `b2-pagina3.csv`, el ELF y el `.map`, y
`debug.txt` si se hizo.

**Pegarme:**

- el contenido de `b2-pagina3.txt`, y el de `debug.txt` si se hizo;
- la salida del `Select-String` del punto 3;
- la línea de `git log -1 --oneline` del paso 0 y el hash del paso 1;
- la foto de la página 3 con las entradas abiertas;
- lo que se vio en la pantalla, si algo no coincide con las tablas.
