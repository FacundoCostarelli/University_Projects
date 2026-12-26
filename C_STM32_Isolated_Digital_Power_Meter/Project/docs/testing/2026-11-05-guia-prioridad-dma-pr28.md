# Guía: ensayo en casa del PR #28 (prioridad del DMA del ADC)

Ensayo en placa del [PR #28](https://github.com/ebelmonteutn/power-meter/pull/28):
`DMA2_Stream0`, el stream del ADC, pasa de prioridad alta a muy alta.

- **Qué se prueba:**
  1. que el registro del stream tenga la prioridad nueva;
  2. que con la pantalla redibujando no se pierda nada, como en B1 y B2.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341. No hace falta señal ni
  AFE.
- **Duración:** unos 10 minutos.
- **Orden:** esta guía y la del #29 son independientes, y cada una graba su
  firmware.

## 0. Preparación

- **Firmware:** se compila y se graba desde la copia principal, en la rama
  `fix/prioridad-dma-adc`.
- **Smoke test:** el del worktree del #29, que ve los huecos en las llegadas
  y entiende el `MSG_STATUS`. Este firmware no emite `MSG_STATUS`, así que la
  salida dice `MSG_STATUS válidas: 0`, y eso no es falla.
- **Capturas:** en `software\captures\pr28\`, que no se versiona.

```powershell
$puerto = "COM5"   # COM6 en la PC de Enzo
$repo = "C:\Users\usuario\Documents\power-meter"
$smoke = "C:\Users\usuario\Documents\power-meter-continuidad\firmware\stm32-f446re-power-meter\tests\board_smoke_test.py"
$cap = "$repo\software\captures\pr28"
$cli = (Get-ChildItem "C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\*cubeprogrammer*\tools\bin\STM32_Programmer_CLI.exe" | Select-Object -Last 1).FullName
New-Item -ItemType Directory -Force $cap | Out-Null
git -C C:\Users\usuario\Documents\power-meter-continuidad pull
Set-Location $repo
git switch fix/prioridad-dma-adc
git pull
git status -sb
git log -1 --oneline
```

- `git status -sb` tiene que mostrar sólo
  `## fix/prioridad-dma-adc...origin/fix/prioridad-dma-adc`.
- Si `git switch` no cambia de rama por cambios locales, no seguir.
- En la PC de Enzo:
  - `$repo` es su copia;
  - `$smoke` es el smoke test de cualquier copia con la rama
    `fix/continuidad-temporal`;
  - `$cli` es la ruta que da `python tools/build_firmware.py --info`.
- Anotar lo que muestra `git log -1 --oneline`.

## 1. Antes, opcional: el valor sin el #28

Si la placa tiene grabado un firmware sin el #28 (el de `main` o el del #29),
leer el registro antes de grabar:

```powershell
& $cli -c port=SWD mode=HOTPLUG -r32 0x40026410 4
```

Tiene que dar `0002551F`.

## 2. Grabar Release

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

Anotar el hash.

## 3. El registro

Leerlo con la placa corriendo, en `mode=HOTPLUG`, que conecta sin reiniciar
ni detener el núcleo:

```powershell
& $cli -c port=SWD mode=HOTPLUG -r32 0x40026410 4
```

`0x40026410` es `DMA2_S0CR`, el registro de configuración del stream del ADC.

| Firmware | Valor | `PL` (bits 17:16) |
|---|---|---|
| Con el #28 | `0003551F` | `11`: muy alta |
| Sin el #28 | `0002551F` | `10`: alta |

El resto del registro es igual en los dos:

- canal 0, transferencia de palabra a palabra, `MINC`, modo circular y de
  periférico a memoria;
- las interrupciones de transferencia completa, media transferencia, error y
  error directo;
- `EN`.

## 4. Smoke test de 120 s con la pantalla redibujando

```powershell
python -u $smoke $puerto --seconds 120 --guardar-llegadas $cap\llegadas.csv 2>&1 | ForEach-Object { "$_" } | Tee-Object $cap\smoke.txt
```

`2>&1 | ForEach-Object { "$_" }` lleva al archivo también las líneas
`DIAGNÓSTICO` y `trama inválida`, que salen por la salida de error.

Entre los 30 y los 60 s, pulsar `B1` cada ~300 ms, como en B2. El resto del
tiempo, nada.

### Esperado

| Línea de la salida | Esperado |
|---|---|
| `Tramas inválidas` | `0; saltos de secuencia: 0; tramas faltantes: 0` |
| `Ventanas con ADC_DISCONTINUITY` | `0 de` unas 600 |
| `MSG_STATUS válidas` | `0`: este firmware no lo emite |
| `Saltos de timestamp en MSG_SAMPLES sin tramas perdidas` | `0`. Con este firmware el timestamp es contiguo por construcción, así que esta línea no prueba nada |
| `Frecuencia de muestreo efectiva` | 10 kHz dentro de la incertidumbre o de la tolerancia, en `1 tramo(s) sin huecos` |
| `hueco(s) en las llegadas` | no aparece |
| `DIAGNÓSTICO` | ninguno |

En la pantalla: `ADQ:RUN` toda la corrida. `PM` nunca se enciende, tampoco
pulsando `B1`.

## 5. Qué guardar y pegarme

En `$cap` quedan `smoke.txt`, `llegadas.csv`, y el ELF y el `.map` de
Release.

Pegarme:

- el contenido de `smoke.txt`;
- la línea de la lectura del registro del paso 3, y la del paso 1 si se hizo;
- la línea de `git log -1 --oneline` del paso 0 y el hash del paso 2;
- lo que se vio en la pantalla, si algo no coincide.
