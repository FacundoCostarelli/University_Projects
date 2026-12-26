# Guía de laboratorio: armónicos de la página 3 (PR #32), con B4 y B10

Ensayo con el generador de la primera etapa del
[issue #31](https://github.com/ebelmonteutn/power-meter/issues/31)
([PR #32](https://github.com/ebelmonteutn/power-meter/pull/32)): B13 del plan
de la pantalla. Se hace en la misma visita que B4 y B10, con el mismo montaje
y sin AFE.

Documentación relacionada:
[estado del #31](../status/2026-11-05-armonicos-pagina-3.md) ·
[guía de B4 y B10](2026-11-05-guia-laboratorio-b4-b10.md) ·
[error medido en host](../../firmware/stm32-f446re-power-meter/tests/test_harmonic_accuracy.c)

La guía de B4 y B10 llega a `main` con el
[PR #19](https://github.com/ebelmonteutn/power-meter/pull/19); hasta entonces
el enlace de arriba no abre desde esta rama, y está
[en la rama del #19](https://github.com/ebelmonteutn/power-meter/blob/feat/b4-b8-b10/docs/testing/2026-11-05-guia-laboratorio-b4-b10.md).

- **Qué se prueba:** cuadrada, triangular y senoidal de 50 Hz, y una señal
  de 120 Hz:
  - el armónico mayor y la escala, con número;
  - la forma de las barras;
  - los guiones cuando el THD no vale.
- **Orden en el laboratorio:**
  1. B4 y B10 con el firmware de `main`, como dice su guía;
  2. grabar el del #32;
  3. esta guía, sin cambiar el montaje.
- **Duración:** unos 20 minutos, más la grabación.

**Desde el 13/11 el #32 y el #35 están en `main`** (`62e8804` y `19f21dd`):
hay un solo firmware, que se compila y se graba en casa según el §0 de la
[hoja del laboratorio](2026-11-13-hoja-laboratorio.md), y la hoja manda el
orden de la visita. Con ese firmware las páginas se cambian con el pulsador
externo ([issue #33](https://github.com/ebelmonteutn/power-meter/issues/33)); `B1` quedó sin uso. Los §0 y §1 de
esta guía, con los dos firmwares, quedan supersedidos: sólo valen si el §0
de la hoja sale mal y se vuelve a ese plan (§9 de la hoja). En ese caso el
firmware del #32, que no tiene el pulsador, cambia de página con `B1`, como
dice el §1.

**Lo que la pantalla muestra con número es sólo el armónico mayor.** Los
demás se ven como barras: en la escala de 50 % cada píxel es 0,8 %, así que
el ±0,1 en el último dígito se verifica sobre el mayor, que es el H3 de la
cuadrada y de la triangular. El H5 y el H7 con número salen:

- con el modo de armónicos del generador, si lo tiene (punto 7);
- si no, en la segunda etapa del #31, con el visor.

## 0. Antes de salir: los dos firmwares, ya compilados

*Supersedido el 13/11 por el §0 de la hoja del laboratorio: ver la nota del
principio.*

En el laboratorio no hace falta compilar: se graba cada ELF por su ruta.

```powershell
$lab = "C:\Users\usuario\Documents\power-meter\software\captures\laboratorio"
New-Item -ItemType Directory -Force $lab | Out-Null

# main, para B4 y B10
Set-Location C:\Users\usuario\Documents\power-meter
git switch main
git pull
git log -1 --oneline
python tools/build_firmware.py --build
Copy-Item firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.elf $lab\main-release.elf

# PR #32, para esta guía
Set-Location C:\Users\usuario\Documents\power-meter-armonicos
git pull
git log -1 --oneline
python tools/build_firmware.py --build
Copy-Item firmware\stm32-f446re-power-meter\Release\stm32-f446re-power-meter.elf $lab\pr32-release.elf

Get-FileHash $lab\*.elf
```

- **Antes del `git switch main`:** `git status -sb` tiene que estar limpio.
- **Acentos en las salidas guardadas:** esta guía no guarda salidas de
  scripts; las de B4 y B10 se guardan como dice su guía. Cada comando que
  guarda una salida empieza, en la misma línea, con
  `[Console]::OutputEncoding` en UTF-8 y corre Python con `-X utf8`. Hacen
  falta las dos cosas: Python 3.12 escribe en la tubería con cp1252, y
  PowerShell decodifica con la página de la consola; con una sola, los
  acentos llegan rotos al archivo.
- *Supersedido* (13/11): esta guía ponía `[Console]::OutputEncoding` una
  sola vez, en la preparación; no alcanzaba con Python 3.12 y dependía de
  correrla en la misma consola.
- **Anotar:** los dos `git log -1 --oneline` y los dos hashes.
- **En la PC de Enzo:** las rutas de sus copias.
- **Llevar además:** lo de la guía de B4 y B10 (NUCLEO con el panel, cable T
  para `A0` y `A1`, multímetro, cable para la llave de rango) y algo para
  sacar fotos de la pantalla.

## 1. Grabar el firmware del #32 en el laboratorio

*Supersedido el 13/11: con un solo firmware no se graba nada en el
laboratorio. Ver la nota del principio.*

Después de B4 y B10, sin desarmar nada:

```powershell
$cli = (Get-ChildItem "C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\*cubeprogrammer*\tools\bin\STM32_Programmer_CLI.exe" | Select-Object -Last 1).FullName
& $cli -c port=SWD -w $lab\pr32-release.elf -v -rst
```

Esperado: `Download verified successfully`. En la pantalla, `ADQ:RUN` y
`Rango: 10V`. Pulsar `B1` hasta `Pag 3/3`.

## 2. Montaje

El mismo de B4: la misma señal del generador en `A0` y `A1`, masa a `GND`,
**1,65 V de offset ajustados con la salida apagada**, y `D5` a `GND` (rango de
10 V).

Como es la misma señal en los dos canales:

- FP1 da 1,000: tensión y corriente en fase;
- su `ind`/`cap` va en guiones, porque la fase no está calibrada;
- el factor de cresta de V y el de I son iguales.

## 3. Cuadrada: 50 Hz, 2 Vpp, ciclo de trabajo de 50 %

| Campo | Esperado | En host |
|---|---|---|
| Armónico mayor | `H3   33.3%`, con ±0,1: de 33.2 a 33.4 | 33,3234 a 33,3503 |
| Escala | `esc  50%` | — |
| THDi | 47.1 o 47.2 | 47,06 a 47,21 |
| FC `V` y `I` | 1.00 a 1.05: lo que pase de 1.00 es el sobrepico de los flancos del generador | 1,0005 |
| FP1 | 1.000, con `---` | — |

**Barras:**

- **Impares:** bajan como 1/h. En la escala de 50 %, H3 de 43 píxeles, H5
  de 26, H7 de 18, H9 de 14, H11 de 12, H13 de 10 y H15 de 9, cada una con
  ±1 píxel; es decir, el H5 un 60 % del H3 y el H7 un 43 %.
- **Pares:** de 0 o 1 píxel. Hasta **0,8 % es normal**: los flancos de la
  cuadrada caen en instantes de muestreo, de a 100 µs, y medio paso de
  asimetría en un período de 200 muestras da π·0,0025 = 0,79 % en cada par.
  Además se mueven, porque el generador no está sincronizado con la placa. A
  eso se suma el ciclo de trabajo del generador.

**Si el H3 se ve 33.4:** está dentro del ±0,1. En host llega a 33,3503 en el
extremo del barrido de frecuencia.

## 4. Triangular: 50 Hz, 2 Vpp

| Campo | Esperado | En host |
|---|---|---|
| Armónico mayor | `H3   11.1%`, con ±0,1 | 11,1056 a 11,1191 |
| Escala | `esc  20%` | — |
| THDi | 12.1 | 12,11 a 12,13 |
| FC `V` y `I` | 1.71 a 1.75 (√3 = 1,732) | — |

**Barras:** bajan como 1/h². En la escala de 20 %, H3 de 36 píxeles, H5 de
13, H7 de 6 o 7, H9 de 4, H11 de 3, H13 de 2 y H15 de 1, cada una con
±1 píxel. Los pares, al ras.

## 5. Senoidal: 50 Hz, 2 Vpp

| Campo | Esperado |
|---|---|
| Armónico mayor | unas décimas de % como mucho, casi siempre el H2 o el H3: es la distorsión del generador y del ADC (en host, con una senoidal perfecta, el piso es 0,06 a 0,09 % en el H2) |
| Escala | `esc   5%` |
| THDi | unas décimas de % |
| FC `V` y `I` | 1.41 o 1.42 (√2 = 1,414) |
| Barras | al ras, o de pocos píxeles |

## 6. Senoidal de 120 Hz

Fuera de 30 a 100 Hz no hay fundamental válida.

| Campo | Esperado |
|---|---|
| THDu y THDi | guiones |
| Armónico mayor y escala | `H-- -----%` y `esc ----` |
| Barras | un guion gris en cada lugar, ninguna barra |
| FP1 | guiones |
| FC `V` y `I` | 1.41 o 1.42: el factor de cresta no depende de la fundamental |

Al volver a 50 Hz, las barras reaparecen enseguida.

## 7. Opcional: H5 y H7 con número

Sólo si el generador permite sumar armónicos a la fundamental; en algunos
modelos se llama «Harmonic». Fundamental de 50 Hz y 2 Vpp, con un solo
armónico agregado por vez:

| Armónico agregado | Esperado |
|---|---|
| sólo el 5.º, al 15 % | `H5   15.0%`, ±0,1, en `esc  20%` |
| sólo el 7.º, al 14,3 % | `H7   14.3%`, ±0,1, en `esc  20%` |

**No usar 20 %:** queda justo en el borde de la escala de 20 %, y con el
±0,1 un `20.1` la sube a 50 %.

**La escala depende de la señal anterior.** Sube en el acto, pero baja sólo
cuando el mayor entra con un 20 % de holgura en el paso más chico durante
1,25 s. Viniendo de la senoidal, en el orden de esta guía, el H5 al 15 % la
sube a 20 % en el acto. Viniendo de la cuadrada, la baja de 50 % a 20 % al
cabo de 1,25 s: 15 % y 14,3 % entran con holgura en el 20 %, cuyo tope para
bajar es 16 %.

Anotar si el generador expresa el armónico en % de la fundamental o en dBc:
15 % son −16,5 dBc y 14,3 % son −16,9 dBc.

## 8. Qué traer de vuelta

- **Fotos de la página 3:** con la cuadrada, la triangular, la senoidal y la
  de 120 Hz, y con el punto 7 si se hizo. Mejor con el display del generador
  a la vista.
- **Lecturas:** de cada caso, el armónico mayor, la escala, el THDi, el FC y
  el FP1.
- **Generador:** modelo, ciclo de trabajo de la cuadrada y si tiene modo de
  armónicos.
- **Firmware:** los dos `git log -1 --oneline` y los hashes del paso 0.

**La respuesta del AFE en los armónicos altos no está medida.** Este ensayo
pone el generador directo en el pin: valida el ADC y el cálculo, no la
cadena analógica (§6 del #31).
