# Validación de adquisición sostenida de tensión y corriente en NUCLEO-F446RE (#14)

Registro del ensayo de adquisición sostenida con la placa `NUCLEO-F446RE`, la AFE R01 *as-built*, la pinza `SCT-013-100`, el panel TFT `ILI9341` y el visor UART en PC (`COM10`). Cierra el issue de GitHub `#14` y la tarea de ClickUp `86e3unaq9`.

## 1. Identificación y condiciones del ensayo

| Parámetro | Valor / detalle |
|---|---|
| **Fecha** | 2026-12-01 |
| **Seguimiento** | GitHub `#14` · ClickUp `86e3unaq9` |
| **Firmware (`main`)** | Commit `ae515f8` (incluye registro de calibración R01 [`datos/2026-11-30-r01.json`](../calibration/datos/2026-11-30-r01.json) y PR `#59` / `#41`) |
| **Compilación oficial** | `python tools/build_firmware.py --build` — Debug y Release con **0 errores y 0 warnings** |
| **Artefacto grabado** | `Release/stm32-f446re-power-meter.elf` (`119 412` B; `75,80 KB` en flash), `SHA-256: 77027B74204E806B84A7A0822118D74E3A78D553458B01F87D29A2A2AE993D52` |
| **Flasheo y verificación** | `STM32_Programmer_CLI.exe` (`SWD`, `4000 KHz`, verificación OK + software reset previo al ensayo) |
| **Placa MCU** | `NUCLEO-F446RE`, ST-LINK SN `0668FF505487525067192440`, `VDDA ≈ 3,25 V`, HSE Bypass `8 MHz` → `SYSCLK = 84,0 MHz` |
| **Hardware analógico** | AFE R01 *as-built* + pinza `SCT-013-100` (calibración `100A_1V`, ×13,5) |
| **Interfaz local y PC** | Panel TFT `ILI9341` + pulsador externo (`PB8`/`PB9`), puerto serie `COM10` a `921 600` bps |
| **Señal y carga física** | Transformador `220 V → 9 V rms` (`50 Hz`) en `J18` (escala `100 V`, `range_id = 4`, compensación de fase `−42,29 µs` activa) alimentando **2 lámparas** con **4 espiras** del conductor de carga por la pinza `SCT-013-100` |

> **Nota sobre la señal y las 4 espiras:** la lectura directa del canal de corriente corresponde a amperios·vuelta en la ventana de la pinza (`Irms-AC ≈ 1,48 A` equivalen a ~`0,37 A` por espira en las lámparas; `P ≈ 12,75 W` equivalentes con las 4 espiras).

---

## 2. Verificación previa post-flasheo (5 s)

Inmediatamente después del reset por flasheo se ejecutó una corrida corta de 5 s (`board_smoke_test.py COM10 --seconds 5`) para confirmar contadores en cero e integridad del arranque:

- **Duración:** `4,98 s` (`uptime` final `9,4 s`, `626` bloques adquiridos).
- **Tramas:** `387` `MSG_SAMPLES`, `25` `MSG_POWER_MEASUREMENTS`, `5` `MSG_STATUS`; `0` tramas inválidas, `0` saltos de secuencia, `0` `ADC_DISCONTINUITY`, `0` saltos de timestamp.
- **Base de tiempo:** `10 000,54 ± 7,12 Hz (k = 2)` (`+53,5 ppm`, dentro de la incertidumbre).
- **Contadores internos:** `cola llena = 0`, `reinicios del ADC = 0`, `huecos de adquisición = 0`, `tramas descartadas por la UART = 0`.
- **Medición activa:** `Vrms-AC = 8,646 V`, `Irms-AC = 1,478 A`, `P = 12,75 W`, `PF = 0,9981`, `f = 50,018 Hz`, `flags = 0x80000420` (`CALIBRATION_IDENTITY = 0`, `PHASE_UNCALIBRATED = 0`, `FUNDAMENTAL_INVALID = 0`).

---

## 3. Corrida sostenida de 30 minutos (`1800 s`, `board_smoke_test.py`)

### 3.1 Continuidad, transporte e integridad

| Métrica | Resultado medido | Criterio / esperado |
|---|---|---|
| Duración medida | `1800,11 s` (`uptime` final `1846,2 s`) | 1800 s continuos |
| `MSG_SAMPLES` válidas | `140 622` (~`18,00 × 10⁶` muestras/canal) | ~`140 634` |
| `MSG_POWER_MEASUREMENTS` v2 válidas | `9 000` | ~`9 001` |
| `MSG_STATUS` válidas | `1 794` | ~1 cada ~1 s |
| Tramas inválidas | `0` | `0` |
| Saltos de secuencia (pegados a inválida / limpios) | `0` (`0` / `0`) | `0` |
| Tramas faltantes | `0` (secuencia desenvuelta `0` a `151 415`, >2 vueltas de 16 bits) | `0` |
| Ventanas con `ADC_DISCONTINUITY` | `0` de `9 000` | `0` |
| Saltos de timestamp sin tramas perdidas | `0` (`0,000000 s`) | `0` |
| `bloques adquiridos` (`MSG_STATUS`) | `144 121` | Continuo desde reset |
| `cola llena` (`queue_overruns`) | `0` | `0` |
| `reinicios del ADC` (`adc_restarts`) | `0` | `0` |
| `huecos de adquisición` (`time_gaps`) | `0` | `0` |
| `tramas descartadas por la UART` | `0` | `0` |

### 3.2 Base de tiempo y reproducibilidad offline

- **En vivo (`sostenida-1800s.txt`):** `9999,65 ± 0,00 Hz (k = 2)` sobre `18 493` lecturas en `1799,9506 s` (`140 616` bloques × 128 muestras en `1` tramo continuo sin huecos).
- **Desvío respecto a `10 000 Hz`:** `-0,35 Hz` (`-35,3 ppm`), mayor que la incertidumbre estadística pero **dentro de la tolerancia `±100 ppm`** de los relojes de referencia PC / ST-LINK (no se declara error de escala; equivale a `-0,0018 Hz` sobre `50,00 Hz`, por debajo del último dígito mostrado).
- **Reanálisis offline (`board_smoke_test.py --analizar` sobre `sostenida-1800s-llegadas.csv`):** reprodujo exactamente `9999,65 ± 0,00 Hz (k = 2)`, `-0,35 Hz` (`-35,3 ppm`), `18 493` lecturas, `140 616` bloques en `1` tramo sin huecos.

### 3.3 Perfilado de ejecución DWT (`SYSCLK = 84,0 MHz`)

| Clase de bloque | Mínimo | Último | Máximo | Período de bloque |
|---|---|---|---|---|
| Bloques intermedios (`process_adc_block`) | `1,689 ms` | `3,407 ms` | `3,419 ms` | `12,8 ms` |
| Bloques de cierre de ventana (`process_adc_block`) | `14,150 ms` | `14,260 ms` | `14,488 ms` | `12,8 ms` |

- Con la compensación FIR de retardo fraccionario activa (`100 V`), la RFFT de armónicos y el pasabajos continuo de `150 Hz` activos (peor caso de carga de CPU del firmware vigente), el bloque de cierre supera el período de `12,8 ms` en hasta `1,688 ms`.
- Ese exceso fue absorbido íntegramente por la cola de bloques sin pérdida alguna (`queue_overruns = 0` en `144 121` bloques; `14,488 ms + 3,419 ms = 17,907 ms < 25,6 ms` al sumar el bloque intermedio siguiente). La optimización del FIR fraccionario para recuperar margen por debajo de `12,8 ms` permanece abierta bajo el issue `#40`.

### 3.4 Banderas de estado y extremos crudos ADC (`9 000` ventanas)

- **Banderas en `0` de `9 000`:** `ADC_DISCONTINUITY`, `VOLTAGE_CLIPPED`, `CURRENT_CLIPPED`, `CALIBRATION_IDENTITY`, `PHASE_UNCALIBRATED`, `CURRENT_THD_INVALID`, `FUNDAMENTAL_INVALID`, `RANGE_UNSTABLE`, `VOLTAGE_OVER_RANGE`, `CLOCK_HSI_FALLBACK`.
- **`VOLTAGE_THD_INVALID: 9 000` e `INVALID: 9 000` (`flags = 0x80000420`):** comportamiento esperado por la regla de umbral relativo introducida en `#41` (`SIGNAL_THD_MIN_FS_RATIO = 10 %` FS, histéresis `12,5 %` FS). En escala calibrada de `100 V`, la tensión aplicada (~`8,65 Vrms`) queda por debajo de ese umbral para `THD-V`, mientras que frecuencia, `FP1`, `Q1`, `D` (`2 % / 2,5 %` FS) y `THD-I` (`1,48 A > 0,93 A`) operan válidos en el `100 %` de las ventanas (`9 000 / 9 000`).
- **Extremos crudos ADC:**
  - `V/CH0`: mínimo `1869` (`453,19 s`), máximo `2590` (`1451,10 s`), media `2215,85` cuentas.
  - `I/CH1`: mínimo `1458` (`1681,49 s`), máximo `2458` (`1451,10 s`), media `1937,97` cuentas.

---

## 4. Captura simultánea corta (`10 s`) y estabilidad ventana a ventana

Inmediatamente después de la corrida de 30 minutos se capturaron `10,04 s` con `acquire_signals.py` (`--waveform sine --tag validacion_sostenida_14`):

- **Continuidad y decodificación:** `100 224` muestras por canal (`783` bloques), `50` tramas `MSG_POWER_MEASUREMENTS` v2, `Gaps: 0`, `sequence_gaps: 0`, `lost_frames: 0`, `decoder_errors: 0`.
- **Simultaneidad cruda (en cuentas ADC):** `CH0` `1925..2540` (media `2215,06`), `CH1` `1516..2406` (media `1937,94`), correlación de Pearson `r = 0,998650`.
- **Contadores firmware al cierre (`uptime = 1916,37 s`, `149 606` bloques):** `queue_overruns = 0`, `adc_restarts = 0`, `time_gaps = 0`, `telemetry_dropped_frames = 0`.
- **Estadística de las `50` ventanas (`flags = 0x80000420`, `range_id = 4` en `50/50`):**

| Magnitud | Mínimo | Media | Máximo | Desvío estándar |
|---|---|---|---|---|
| `Vrms-AC` (V) | `8,6068` | `8,6441` | `8,6813` | `0,0164` |
| `Irms-AC` (A·vuelta) | `1,4744` | `1,4777` | `1,4822` | `0,0018` |
| `Vdc` (V) | `-0,9498` | `-0,9085` | `-0,8725` | `0,0180` |
| `Idc` (A·vuelta) | `+0,0206` | `+0,0246` | `+0,0282` | `0,0018` |
| `f` (Hz) | `49,979` | `50,004` | `50,034` | `0,013` |
| `P` (W equiv.) | `12,677` | `12,748` | `12,839` | `0,039` |
| `S` (VA equiv.) | `12,698` | `12,773` | `12,865` | `0,039` |
| `PF` | `0,99760` | `0,99809` | `0,99851` | `0,00021` |
| `THD-I` (%) | `3,666` | `4,110` | `4,622` | `0,205` |
| `Q1` (var equiv.) | `-0,3642` | `-0,3337` | `-0,3083` | `0,0137` |
| `N` (var equiv.) | `0,6931` | `0,7889` | `0,8849` | `0,0438` |
| `D` (var equiv.) | `0,6079` | `0,7145` | `0,8227` | `0,0483` |

> **Alcance metrológico:** este ensayo valida la integración, estabilidad temporal y continuidad sostenida del sistema completo (`#14`). La verificación de exactitud de potencia activa contra patrón `Fluke 435-II` y la Etapa B de compensación de fase a `FP 0,5` permanecen trazadas en `#10` y `#15`.

---

## 5. Verificación del visor PC y del panel TFT físico

- **Autochequeo del visor (`app.py --self-test`):** aprobado (`exit code 0`).
- **Visor PC en vivo (`COM10` @ `921 600` bps):** conectado tras la captura sin errores ni tramas truncadas, mostrando `V`, `I`, `P`, `S`, `FP` y `f` coherentes con la telemetría y el panel TFT.
- **Panel TFT físico `ILI9341`:** verificado durante toda la corrida de 30 minutos y al cierre en estado `ADQ:RUN`, sin indicador `PM` (sin pérdidas/overruns), rango `100V`, lecturas coherentes con el visor PC y navegación correcta entre páginas `1/3`, `2/3` y `3/3` con el pulsador externo.

---

## 6. Cumplimiento de criterios de aceptación (#14 / `86e3unaq9`)

| Criterio | Estado | Evidencia |
|---|---|---|
| El ensayo se ejecuta durante el tiempo definido sin fallos no explicados | **Cumplido** | `1800,11 s` continuos en `COM10`, `exit code 0`, `0` tramas inválidas |
| No hay overruns no justificados | **Cumplido** | `queue_overruns = 0`, `adc_restarts = 0`, `time_gaps = 0` en `144 121` bloques |
| Las tramas descartadas son detectables | **Cumplido** | Secuencia continua verificada (`0` saltos) + contadores `MSG_STATUS` (`telemetry_dropped_frames = 0`) |
| La tasa de muestreo y los timestamps son coherentes | **Cumplido** | `fs = 9999,65 ± 0,00 Hz` (`-35,3 ppm`, dentro de `±100 ppm`), `0` saltos de timestamp, reproducido con `--analizar` |
| El visor muestra correctamente tensión, corriente y potencia | **Cumplido** | `--self-test` (`exit code 0`) + lectura en vivo en `COM10` coherente con `acquire_signals.py` (`50` ventanas estables) |
| El TFT funciona con el panel físico conectado | **Cumplido** | `ADQ:RUN`, sin `PM`, rango `100V`, páginas `1/3`–`3/3` y valores coherentes confirmados en placa |
| Se conserva un informe con datos y evidencias del ensayo | **Cumplido** | Este informe versionado + artefactos y capturas en carpeta local de evidencias |

---

## 7. Evidencias locales (no versionadas en git)

Guardadas en `software/captures/validacion-sostenida-2026-12-01/` (excluida por `.gitignore`):

- `stm32-f446re-power-meter.elf` (`119 412` B) y `stm32-f446re-power-meter.map` (`321 036` B)
- `sostenida-1800s.txt` (`4 608` B), `sostenida-1800s-llegadas.csv` (`3 436 501` B) y `sostenida-1800s-reanalisis.txt` (`1 094` B)
- `acquire-10s.txt` (`128 632` B), `capture_sine_validacion_sostenida_14_20261201_161338_samples.csv` (`4 599 706` B), `capture_sine_validacion_sostenida_14_20261201_161338_power.csv` (`15 365` B) y `capture_sine_validacion_sostenida_14_20261201_161338_summary.json` (`1 744` B)
- `viewer-selftest.txt`
