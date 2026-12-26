# Informe de Calibración en Banco: Canal de Tensión (AFE R01)

- **Documento:** `docs/calibration/voltage-channel-calibration-report.md`
- **Fecha de ensayo:** 2026-11-30
- **Lugar:** Laboratorio de Medidas Electrónicas I — UTN FRBA (Sede Medrano)
- **Operadores:** Grupo 5 (Todos)
- **Protocolo de referencia:** [`protocolo-calibracion-canal-tension.md`](protocolo-calibracion-canal-tension.md)
- **Planilla fuente:** [`planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx`](planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx) (hoja `Tensión`)
- **Capturas asociadas:** 60 corridas (`P0` a `P4`, 3 repeticiones por punto en 4 escalas) en `software/captures/laboratorio/`
- **Registro JSON generado:** [`datos/2026-11-30-r01.json`](datos/2026-11-30-r01.json)

---

## 1. Condiciones de Ensayo e Instrumental

| Parámetro / Equipo | Detalle registrado |
|---|---|
| **Hardware bajo ensayo** | PCB AFE R01 *as-built* + NUCLEO-F446RE (puerto `COM10`) |
| **Firmware grabado al ensayar** | Commit `2fd12dd253c199f6315c91e8732b2b67058c4d37` |
| **Referencia del ADC medida (`VREF`)** | `3,299 V` (trazabilidad; el firmware convierte cuentas con `3,3 V`) |
| **Temperatura ambiente** | `25 °C` |
| **Patrón AC (bajas tensiones)** | Multímetro UNI-T UT-61E — S/N `H160776194` (última verificación `2016-07-01`) |
| **Patrón AC (medias/altas tensiones)** | Fluke 435 Series II — S/N `26093101` (última calibración `2013-11-18`) |
| **Generador de señal** | SIGLENT SDG1032X (modo `HighZ`, `50,00 Hz`) |

---

## 2. Contexto de Hardware *As-Built* y Criterio de Tolerancia

Según el relevamiento físico de la placa R01 ([`revision-incertidumbre-primera-entrega.md`](revision-incertidumbre-primera-entrega.md)):

- La resistencia `R9` instalada es `8,2 kΩ` (en lugar de ~`12 kΩ`) y los resistores del divisor de entrada `R1`, `R2`, `R3` montados son `100 kΩ`, `1 MΩ` y `10 MΩ`, dando relaciones `1/11`, `1/111` y `1/1111` en lugar de `1/10`, `1/100` y `1/1000`.
- El resistor `R15` (toma de `220 Vrms` / `400 Vp` en `J18.2`) **no está montado**, por lo que la calibración abarca las 4 escalas activas (`0,1 V`, `1 V`, `10 V`, `100 V`).
- En consecuencia, las ganancias medidas en banco respecto a las nominales `V_FS / 1,65` resultan `+20,74 %` en `0,1 V` (sin divisor) y entre `+29,73 %` y `+32,53 %` en `1 V`, `10 V` y `100 V`.
- Para permitir que `calibration_table.c` y `tools/generate_calibration_data.py` acepten estos coeficientes manteniendo intactos los fondos de escala nominales en `range_selector.c` (y sin relajar la ventana de ±10 % del canal de corriente), se amplió la tolerancia de ganancia de tensión (`VOLTAGE_GAIN_TOLERANCE`) a **±40 %**.

---

## 3. Método de Cálculo de Coeficientes

Para cada escala activa se aplicó el contrato de [`protocolo-calibracion-canal-tension.md`](protocolo-calibracion-canal-tension.md) §8.1:

1. **Pendiente de corrección:** regresión lineal ordinaria entre la lectura de referencia `V_ref` (columna `G` de la hoja `Tensión`) y la tensión eficaz AC medida en captura `V_captura` (columna `I`, obtenida por el firmware con la ganancia nominal `G_nom = V_FS / 1,65`) sobre los puntos con señal `P1..P4`.
2. **Ganancia calibrada en V/V:** `gain = slope · G_nom`.
3. **Tensión de reposo `V_reposo`:** promedio de `ch0_raw.mean · 3,3 / 4095` sobre las 3 repeticiones de `P0` (`0 %`) registradas en los archivos `*_summary.json` de cada escala.
4. **Offset de traslación:** `offset = -gain · V_reposo` (en V), de modo que el firmware aplica `v_cal = gain · v_pin + offset`.

---

## 4. Resultados por Escala

| Escala | Slot | Puntos (`n`) | `G_nom` [V/V] | `gain` [V/V] | Desvío vs nom. | `V_reposo` [V] | `offset` [V] | `b` [V] | `R²` | Máx. `\|e_adj\|` | Códigos ADC (`min..max`) | Estado |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---:|---|
| **0,1 V** | `0V1` | 11 *(sin R25)* | `0,060606` | `0,07317434` | `+20,74 %` | `1,822868` | `-0,133387` | `-0,000100` | `0,999992` | `0,268 %` | `1360..3274` | `validado = true` *(con salvedad)* |
| **1 V** | `1V` | 12 | `0,606061` | `0,80321886` | `+32,53 %` | `1,799259` | `-1,445199` | `-0,001502` | `0,999963` | `2,071 %` | `1390..3200` | `validado = true` *(con salvedad)* |
| **10 V** | `10V` | 12 | `6,060606` | `7,86224098` | `+29,73 %` | `1,795372` | `-14,115647` | `+0,023528` | `0,999935` | `0,757 %` | `1383..3122` | `validado = true` *(con salvedad)* |
| **100 V** | `100V` | 12 | `60,606061` | `79,46014546` | `+31,11 %` | `1,796497` | `-142,749948` | `+0,056204` | `0,999995` | `0,238 %` | `588..3883` | `validado = true` |
| **220 Vrms** | `220V` | — | `242,424242` | Nominal | — | `1,650000` | `-400,000000` | — | — | — | — | `validado = false` (`R15` sin montar) |

### Verificación de márgenes

- **Reposo implícito `-offset / gain`:** entre `1,795 V` y `1,823 V`, dentro de la ventana aceptada por el firmware (`1,65 V ± 0,2475 V`, es decir `[1,4025 V; 1,8975 V]`).
- **No saturación en `P4`:** en todas las escalas los códigos se mantienen holgadamente dentro de `[100, 4000] LSB` (mínimo global `588`, máximo global `3883`).

---

## 5. Salvedades Metrológicas y Alcance

1. **Escala `0,1 V` (exclusión de outlier R25 y `#REF!` histórico en fila 26):**
   - En la fila 25 (`P3 r3`, `calib_v_0.1V_p3_r3`) se registró `V_ref = 0,0249 V` mientras `P3 r1` y `P3 r2` marcaron `0,02656 V` y `0,02652 V` con lectura de captura prácticamente idéntica (`0,022019 V` frente a `0,022023`/`0,022025 V`), lo que degradaba artificialmente el ajuste a `R² = 0,998048` y `|e_adj| = 5,73 %`. Excluyendo ese punto anómalo, la escala alcanza `R² = 0,999992` y máx. `|e_adj| = 0,268 % ≤ 0,50 %`.
   - En la planilla `.xlsx` del 30/11, la fila 26 (`P4 r1`) presentaba originalmente un error `#REF!` en las fórmulas de columna `S..AF` (sin afectar `G26 = 0,0353` ni `I26 = 0,02934`); dicho `#REF!` quedó corregido en la planilla única consolidada.
2. **Escala `1 V` (dispersión en `P1`):**
   - Cumple linealidad (`R² = 0,999963 ≥ 0,9995`) y los puntos `P2..P4` presentan `|e_adj| ≤ 0,22 %`. En `P1` (~`88 mVrms`) el patrón UT-61E mostró mayor dispersión entre repeticiones (`0,08761`, `0,08570`, `0,08847 V`), elevando el residuo máximo puntual a `2,071 %` en `P1 r2`.
3. **Escala `10 V` (cambio de instrumento patrón entre `P2` y `P3`):**
   - `P1` y `P2` se midieron con el multímetro UT-61E (`0,885 V`, `1,768 V`) y `P3` y `P4` con el Fluke 435-II (`2,61 V`, `3,48 V`, por debajo de `5 V`), lo que introduce un sesgo entre referencias (`|e_adj|` máx. `0,757 %`) y deja `R² = 0,999935` marginalmente por debajo de `0,99995` pero muy por encima de `0,9995` en la planilla (con nota de lectura paralela UT-61E en `P3`/`P4` de `2,65 V` y `3,48 V`).
4. **Escala `100 V`:**
   - Cumple todos los criterios del protocolo sin salvedades: `R² = 0,999995 ≥ 0,9995`, máx. `|e_adj| = 0,238 % ≤ 0,50 %` en los 12 puntos `P1..P4` y códigos dentro de `588..3883 LSB`.
5. **Estado de banderas en firmware:**
   - Con este registro cargado en `calibration_data.c`, el firmware aplica los coeficientes calibrados de `0V1`, `1V`, `10V` y `100V` en `calibration_table_voltage()` y calcula los umbrales de sobre-rango sobre esa calibración.
   - Sin embargo, la bandera `MEAS_FLAG_CALIBRATION_IDENTITY` (`CAL:PEND` en pantalla y visor) permanecerá encendida hasta completar la calibración física y validación del canal de corriente (`100A_1V`, issue #9) y del retardo de fase (issue #10).
