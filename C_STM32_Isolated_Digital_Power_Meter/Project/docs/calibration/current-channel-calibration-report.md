# Informe de Calibración en Banco: Canal de Corriente (`SCT013-100` + AFE R01)

- **Documento:** `docs/calibration/current-channel-calibration-report.md`
- **Fecha de ensayo:** 2026-11-30
- **Lugar:** Laboratorio de Medidas Electrónicas I — UTN FRBA (Sede Medrano)
- **Operadores:** Grupo 5 (Todos)
- **Protocolo de referencia:** [`protocolo-calibracion-canal-corriente.md`](protocolo-calibracion-canal-corriente.md)
- **Planilla fuente:** [`planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx`](planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx) (hoja `Corriente`)
- **Capturas asociadas:** 18 corridas (`P1` a `P6`: `0,5 A` a `8 A`, 3 repeticiones por punto) `capture_sine_calib_v_*a_r*` en `software/captures/laboratorio/`
- **Registro JSON generado:** [`datos/2026-11-30-r01.json`](datos/2026-11-30-r01.json)

---

## 1. Condiciones de Ensayo e Instrumental

| Parámetro / Equipo | Detalle registrado |
|---|---|
| **Sensor bajo ensayo** | Pinza transformadora de corriente `YHDC SCT013-100` (`100 A / 1 Vrms`, sensibilidad nominal `10 mV/A`) |
| **Hardware de acondicionamiento** | PCB AFE R01 (`J19` → `U11A`/`U11B` MCP6002 → `PA1` / `ADC2_IN1`) + NUCLEO-F446RE (puerto `COM10`) |
| **Configuración de espiras** | `N_V = 1` espira en `SCT013-100`; `N_F = 1` espira en sonda del Fluke |
| **Firmware grabado al ensayar** | Commit `2fd12dd253c199f6315c91e8732b2b67058c4d37` |
| **Referencia del ADC medida (`VREF`)** | `3,299 V` (trazabilidad; el firmware convierte cuentas con `3,3 V`) |
| **Temperatura ambiente** | `25 °C` |
| **Instrumento patrón** | Fluke 435 Series II — S/N `26093101` (última calibración `2013-11-18`) |

---

## 2. Identificación de la Etapa `U11A` (Hipótesis `×13,5` sin Rework)

El ensayo se ejecutó en el bloque `×13,5` sobre puntos de `0,5 A` a `8 A`:

- Con la pendiente medida `7,82912787 A/V` y la sensibilidad nominal de la pinza (`100 A / 1 Vrms`), la ganancia analógica efectiva de la cadena `U11A + U11B` resulta `100 / 7,82912787 ≈ 12,77 V/V` (coherente con la configuración sin rework `13,5 · 26/27` más tolerancias de componentes y de la pinza).
- Este valor cae dentro de la ventana de aceptación `×13,5` implementada en `calibration_table.c` y `tools/generate_calibration_data.py` (`[6,67; 8,46] A/V`), por lo que no requiere modificar las tolerancias del firmware.
- Con esta ganancia analógica, el fondo de escala sin recorte del ADC queda en torno a `8 A_rms` (resolución de ~`6,3 mA/LSB`).

---

## 3. Método de Cálculo de Coeficientes

Siguiendo [`protocolo-calibracion-canal-corriente.md`](protocolo-calibracion-canal-corriente.md) §7.1:

1. **Ganancia (`gain`):** pendiente de la regresión lineal ordinaria entre `I_ref` (columna `J` de la hoja `Corriente`) y la tensión AC medida en el pin `PA1` `I_captura` (columna `L`, convertida con `3,3 V`), sobre las 18 corridas `P1..P6`: `gain = 7,82912787 A/V` (verificación directa desde `ch1_raw.std · 3,3 / 4095`: `7,83053919 A/V`, diferencia `0,018 %`).
2. **Tensión de reposo (`V_reposo`):** promedio de `ch1_raw.mean · 3,3 / 4095` en las 18 corridas (`1,558638 V`; rango `1,55741..1,56068 V`), consistente con el reposo medido en vacío (`I = 0 A`) durante las 60 corridas de tensión (`1,558874 V`).
3. **Offset de traslación (`offset`):** `offset = -gain · V_reposo = -12,202778 A`, aplicando el contrato por muestra `i_cal = gain · v_pin + offset`.

---

## 4. Resultados del Ajuste y Resumen por Punto

| Parámetro | Valor obtenido | Criterio del protocolo | Estado |
|---|---:|---|---|
| **Slot / Sensor** | `100A_1V` (`ID = 1`) | Bloque `×13,5` | Validado |
| **`gain`** | `7,82912787 A/V` | `[6,67; 8,46] A/V` | Cumple |
| **`V_reposo`** | `1,558638 V` | `1,65 V ± 0,2475 V` (`[1,4025; 1,8975] V`) | Cumple |
| **`offset`** | `-12,202778 A` | `-gain · V_reposo` | Cumple |
| **Ordenada del ajuste (`b`)** | `-0,094356 A` | Métrica de calidad | — |
| **Linealidad (`R²`)** | `0,999614` | `≥ 0,9990` | Cumple |
| **Residual máximo (`max \|r_i\|`)** | `0,0870 A` | `≤ 1,00 A` | Cumple |
| **Piso de ruido en vacío (`I = 0 A`, 60 corridas)** | `0,0712 A_rms` (`0,009089 V_rms`) | `< 0,25 A_rms` | Cumple |
| **Códigos ADC (`ch1_raw`, todas las corridas)** | `50..3907 LSB` | Sin recorte en `0..4095` | Cumple (ver §5) |

| Punto | `I_nom` [A] | `I_ref` Fluke [A] (`r1..r3`) | `V_pin,ac` (`col L`) [Vrms] | `I_ajustada = m·L + b` [A] | `\|r_i\|` máx. [A] | Máx. `\|e_adj\|` [%] | Códigos ADC (`min..max`) |
|---|---:|---:|---:|---:|---:|---:|:---:|
| **P1** | `0,5` | `0,5 / 0,6 / 0,5` | `0,08234..0,08280` | `0,550..0,554` | `0,0508` | `10,17 %` | `1688..2251` |
| **P2** | `1,0` | `1,1 / 1,2 / 1,1` | `0,15417..0,15451` | `1,113..1,115` | `0,0870` | `7,25 %` | `1533..2380` |
| **P3** | `2,0` | `2,1 / 2,2 / 2,1` | `0,28296..0,28521` | `2,121..2,139` | `0,0790` | `3,59 %` | `1290..2627` |
| **P4** | `4,0` | `4,0 / 4,0 / 4,0` | `0,51878..0,52022` | `3,967..3,979` | `0,0328` | `0,82 %` | `929..3016` |
| **P5** | `6,0` | `6,1 / 6,1 / 6,1` | `0,79934..0,80019` | `6,164..6,170` | `0,0704` | `1,15 %` | `435..3519` |
| **P6** | `8,0` | `8,0 / 8,0 / 7,9` | `1,02482..1,02526` | `7,929..7,933` | `0,0695` | `0,87 %` | `50..3907` |

---

## 5. Salvedades Metrológicas y Estado de Banderas

1. **Resolución del Fluke en bajas corrientes (`N_F = 1`):**
   - Al ensayar `P1..P3` (`0,5..2 A`) con `N_F = 1` espira en la sonda patrón, el Fluke 435-II presenta pasos de cuantización de `0,1 A` (`±0,05 A`), que por sí solos explican variaciones relativas de hasta `±10 %` en `0,5 A` (`|e_adj| = 10,17 %`). En el rango alto (`P4..P6`, `4..8 A`), el error del ajuste se mantiene entre `0,37 %` y `1,15 %` (`P4` y `P6` `≤ 1,00 %`) y el residual absoluto nunca supera `0,087 A`.
2. **Margen inferior en `P6` (`8 A`):**
   - En `8 A`, el código mínimo alcanzado es `50 LSB` (y el máximo `3907 LSB`), sin saturar el ADC (`0..4095`), aunque ligeramente por debajo del margen preventivo de `> 100 LSB` debido a que el reposo está en `1,559 V` en lugar de `1,650 V`. En `P5` (`6 A`), todos los códigos quedan holgadamente dentro de `435..3519 LSB`.
3. **Estado de banderas en firmware:**
   - Al validar `100A_1V` junto con las 4 escalas activas de tensión (`0V1`, `1V`, `10V`, `100V`), `calibration_table_flags()` **apaga `MEAS_FLAG_CALIBRATION_IDENTITY` (`CAL:OK`) en esas 4 escalas**.
   - Permanecen encendidas `MEAS_FLAG_PHASE_UNCALIBRATED` y `MEAS_FLAG_INVALID` hasta completar la calibración del retardo angular en `100 V` (issue #10). En `220 V` (`R15` sin montar) también permanece encendida `MEAS_FLAG_CALIBRATION_IDENTITY`.
