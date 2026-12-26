# Guía: B8 con `TIM2` detenido en caliente

Cómo se corrió B8 el 04/11/2026 ([registro](../status/2026-11-04-ensayo-b8-tim2-detenido.md)).
Sirve para repetirla y, con el firmware del #12, para compararla con esa
línea de base.

- **Qué se prueba:** sin mediciones nuevas, a los 1000 ms la pantalla muestra
  `ADQ:----`, todos los campos en guiones y `Rango: ----`; al reanudar,
  vuelven los números.
- **Por qué `TIM2` y no el depurador:** con el núcleo detenido no avanza
  `HAL_GetTick()` ni se refresca la pantalla. Poniendo en 0 el bit `CEN` de
  `TIM2->CR1` (`0x40000000`) se detiene sólo el disparo del ADC; el núcleo
  sigue corriendo.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341. No hace falta señal ni
  AFE.

## 0. Puerto y programador

El puerto del ST-LINK cambia de PC: **`COM5` en la de Francisco y `COM6` en
la de Enzo**. Se ve en el Administrador de dispositivos («STMicroelectronics
STLink Virtual COM Port») o con
`python -m serial.tools.list_ports -v`. En los comandos de abajo va como
`$puerto`.

## 1. Grabar el firmware

Desde la raíz del repositorio, con el firmware que se quiere probar:

```powershell
python tools/build_firmware.py --build
python tools/build_firmware.py --flash-release
```

## 2. Terminal 1: el smoke test

```powershell
$puerto = "COM5"   # COM6 en la PC de Enzo
[Console]::OutputEncoding = [Text.Encoding]::UTF8
New-Item -ItemType Directory -Force software\captures\b8-tim2 | Out-Null
```

La segunda línea evita que `Tee-Object` guarde los acentos rotos: Python
escribe UTF-8 y PowerShell, sin eso, decodifica la tubería con la página de
códigos de la consola («Duraci├│n»).

**Todavía no lo arranques:** primero va la lectura previa de la terminal 2.

```powershell
python firmware\stm32-f446re-power-meter\tests\board_smoke_test.py $puerto --seconds 60 --guardar-llegadas software\captures\b8-tim2\llegadas.csv | Tee-Object software\captures\b8-tim2\smoke.txt
```

## 3. Terminal 2: `TIM2`

Definir `$cli` en esta terminal. `python tools/build_firmware.py --info`
muestra la ruta de `STM32_Programmer_CLI.exe` en cada PC; con STM32CubeIDE
instalado en `C:\ST`, alcanza con:

```powershell
$cli = (Get-ChildItem "C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\*cubeprogrammer*\tools\bin\STM32_Programmer_CLI.exe" | Select-Object -Last 1).FullName
```

**Lectura previa, antes de arrancar el smoke test.** Siempre en
`mode=HOTPLUG`, que conecta sin reiniciar ni detener el núcleo:

```powershell
& $cli -c port=SWD mode=HOTPLUG -r32 0x40000000 4
```

Tiene que leer `00000001` (sólo `CEN`). Si lee otra cosa, no seguir: el
bloque de abajo restituye `00000001`, y habría que escribir el valor leído.

**Arrancar el smoke test en la terminal 1** y esperar unos 15 a 20 s.
Después, en la terminal 2, **un solo bloque de cinco líneas** (detener, leer,
esperar, arrancar, leer), pegado de una vez:

```powershell
& $cli -c port=SWD mode=HOTPLUG -w32 0x40000000 0x00000000; Get-Date -Format "HH:mm:ss.fff"
& $cli -c port=SWD mode=HOTPLUG -r32 0x40000000 4
Start-Sleep 5
& $cli -c port=SWD mode=HOTPLUG -w32 0x40000000 0x00000001; Get-Date -Format "HH:mm:ss.fff"
& $cli -c port=SWD mode=HOTPLUG -r32 0x40000000 4
```

Anotar las dos horas y las dos lecturas (`00000000` y `00000001`).

## 4. Qué mirar en la pantalla

| Momento | Esperado |
|---|---|
| Con `TIM2` detenido, a ~1 s | `ADQ:----`, todos los valores en guiones y `Rango: ----` |
| Al volver a arrancarlo | `ADQ:RUN` y números en menos de medio segundo; no aparece `ADQ:INIT` |
| `PM` | firmware hasta el 04/11: apagado. Con el #12: encendido unos 2 s al reanudar |

## 5. El corte en las llegadas

Cuando termine el smoke test, en cualquiera de las dos terminales:

```powershell
python -c "import csv;r=[x for x in csv.DictReader(open(r'software\captures\b8-tim2\llegadas.csv')) if x['llegada_s']];g=max(range(1,len(r)),key=lambda i:float(r[i]['llegada_s'])-float(r[i-1]['llegada_s']));print('corte de %.2f s entre las secuencias %s y %s'%(float(r[g]['llegada_s'])-float(r[g-1]['llegada_s']),r[g-1]['secuencia'],r[g]['secuencia']))"
```

El 04/11 dio `corte de 5.26 s entre las secuencias 1626 y 1627`.

## 6. Qué comparar con la línea de base

| | Firmware del 04/11 | Con el #12 |
|---|---|---|
| Saltos de secuencia | 0 | 0 |
| `ADC_DISCONTINUITY` | 0 ventanas | 1 ventana, la que arranca después del corte |
| Hueco en las llegadas | el smoke test no lo ve: «1 tramo sin huecos» | lo informa aunque la secuencia no salte |
| Frecuencia de muestreo | 8836 Hz, con el corte adentro | 10 kHz dentro de la incertidumbre, sin el corte |
| Timestamp de `MSG_SAMPLES` | contiguo a través del corte | salta lo que estuvo detenido `TIM2` |
