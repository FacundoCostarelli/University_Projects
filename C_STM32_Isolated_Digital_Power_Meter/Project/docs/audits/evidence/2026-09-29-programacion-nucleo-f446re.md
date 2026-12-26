# Programación y smoke test de la NUCLEO-F446RE

**Fecha:** 29 de septiembre de 2026  
**Firmware:** `firmware/stm32-f446re-power-meter/Debug/stm32-f446re-power-meter.elf`  
**Commit del árbol:** `74a9f3840a0584c9a877e791051097c1f7531ba1`  
**SHA-256 del ELF:** `700880EC434BFEC492167C9FD77C7813148E5BCF547E080CA6DD45C9A8A536EC`

## Programador y placa

La programación se realizó en Windows con STM32CubeProgrammer **v2.22.0**,
instalado junto con STM32CubeIDE 2.1.1. La conexión se hizo por el canal
ST-LINK/SWD; `COM6` corresponde al puerto serie virtual y no al programador.

Resultado de la detección:

| Campo | Resultado |
|---|---|
| Placa | NUCLEO-F446RE |
| MCU | STM32F446xx, Cortex-M4 |
| Device ID | `0x421` |
| ST-LINK | `V2J47M34` |
| Número de serie ST-LINK | `066EFF485270535067114715` |
| Tensión detectada | 3,25 V |
| Frecuencia SWD | 4000 kHz |
| Modo de conexión | Under Reset |
| Memoria NVM | 512 KiB |

## Escritura y verificación

Comando utilizado:

```powershell
STM32_Programmer_CLI.exe -c port=SWD freq=4000 mode=UR `
  -w firmware\stm32-f446re-power-meter\Debug\stm32-f446re-power-meter.elf 0x08000000 -v -rst
```

El programador borró los sectores internos 0–3, escribió 60,00 KiB,
completó la descarga y confirmó:

```text
Download verified successfully
MCU Reset
Software reset is performed
```

## Smoke test UART

Después del reset se abrió `COM6` a 921600 baudios durante 5 segundos:

```powershell
python firmware\stm32-f446re-power-meter\tests\board_smoke_test.py COM6 `
  --seconds 5 --baud 921600
```

Resultado:

| Medición | Resultado |
|---|---:|
| `MSG_SAMPLES` válidas | 395 |
| `MSG_POWER_MEASUREMENTS` válidas | 25 |
| Saltos de secuencia | 0 |
| Tramas inválidas | 1 |
| Canal V/CH0, mínimo–máximo | 1127–1335 cuentas |
| Canal I/CH1, mínimo–máximo | 1008–1283 cuentas |

La única trama inválida fue `trama COBS truncada`, observada al comienzo de
la captura. Es compatible con abrir el puerto cuando ya había una trama en
transmisión; no se observaron saltos de secuencia durante el resto de la
captura.

La última medición recibida fue:

```text
Vrms=0.654906
Irms=0.721002
Vrms-AC=0.0195737
Irms-AC=0.0284645
Vdc=-0.654615
Idc=-0.720439
Hz=2423.97
P=0.000313296
S=0.000557156
PF=0.562312
THD-V=0
THD-I=0
flags=0x80000078
```

## Alcance y límites

Esta evidencia demuestra que el firmware compilado pudo programarse en la
NUCLEO-F446RE y que transmitió tramas sintácticamente válidas por UART. No
demuestra calibración, frecuencia física correcta, funcionamiento del AFE R01,
ausencia de clipping, exactitud de potencia o conformidad metrológica.

Los valores observados no deben interpretarse como mediciones físicas finales:
el firmware todavía usa calibración provisional y la entrada estaba sin una
señal patrón documentada. La validación con señales conocidas, cargas
definidas y Fluke 435-II permanece pendiente.
