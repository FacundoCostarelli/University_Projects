# Informe de Calibración del Desfasaje Angular V-I (escala 100 V, AFE R01)

- **Fecha de ensayo:** 2026-11-30 (Etapa A) y 2026-12-03 20:30 UTC-3 (Etapa B) — Laboratorio Medrano, UTN FRBA (Grupo 5)
- **Protocolo:** [`protocolo-calibracion-desfase-angular.md`](protocolo-calibracion-desfase-angular.md)
- **Planilla fuente:** [`planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx`](planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx) (hojas `Fase A` y `Potencia`)
- **Capturas Etapa A:** `capture_sine_calibracion_fase_base_fp2..fp6_*` en `software/captures/laboratorio/`
- **Evidencia multimedia Etapa B:** [`../testing/evidencia-banco/README.md`](../testing/evidencia-banco/README.md) (`01-carga-inductiva-amoladora/`, `02-carga-inductiva-bomba-vacio/`, `03-carga-capacitiva/`)
- **Registro JSON:** [`datos/2026-11-30-r01.json`](datos/2026-11-30-r01.json)

## 1. Etapa A: retardo con carga resistiva (FP = 1), escala de 100 V

La escala de 220 V no existe en la placa (`R15` sin montar), por lo que sólo se calibra la de 100 V. Cinco capturas consecutivas de `acquire_signals.py`:

| Captura | `current_channel_delay_us` [µs] | Desfase [°] | Correlación |
|---|---:|---:|---:|
| fp2 | -43.461 | 0,8061 | 0,999469 |
| fp3 | -43.535 | 0,8076 | 0,999471 |
| fp4 | -42.311 | 0,7816 | 0,999483 |
| fp5 | -40.996 | 0,7669 | 0,999480 |
| fp6 | -41.147 | 0,7667 | 0,999478 |

- **Retardo medio a cargar:** `phase_delay_us = -42,290 µs` (la corriente **adelanta** a la tensión unos 0,79° a 50 Hz).
- **Repetibilidad:** `σ = 1,215 µs` (criterio `≤ 3,0 µs`: cumple); incertidumbre de la media `0,543 µs`.
- **Límite del registro:** `|d| ≤ 500 µs`: cumple.

> [!NOTE]
> En la planilla original del 30/11, la celda `Fase A!C8` (`fp4`) repetía `-40,996` (de `fp5`) en lugar de `-42,311` (`fp4_summary.json`). Ese valor ya quedó corregido a `-42,311` en la planilla única consolidada (`J6 = -42,290 µs`, `K6 = 1,215 µs`, `L6 = 0,543 µs`).

## 2. Etapa B: validación con cargas reales (2026-12-03 20:30 UTC-3)

**Ejecutada con las cargas reales disponibles en banco.** Se ensayó en Laboratorio Medrano con el mismo Fluke 435-II (`S/N 26093101`, modo `230 V 50 Hz 3Ø WYE`, `N_V = N_F = 1`) y autotransformador `EL TOROIDE` sobre tres cargas reales: amoladora Davonis en vacío (`FP ≈ 0,99 cap`), bomba de vacío Dixter 2809 (`FP ≈ 0,77 ind`) y capacitor de `1500 µF` (`FP ≈ 0,20–0,30 cap` en `100 V` y `10 V`), registrando las pantallas en fotos y videos de [`docs/testing/evidencia-banco/`](../testing/evidencia-banco/README.md).

| Ensayo (hoja `Potencia`) | Escala | `P_Fluke` [W] | `P_vat` [W] | `e_P` [%] | `FP_Fluke` | `FP_vat` | `e_FP` | `\|E_n(P)\|` | `\|E_n(FP)\|` | Evidencia |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| Amoladora en vacío (Rep. 1) | `100 V` | `250` | `254,12` | `+1,65 %` | `0,995` | `0,997` | `+0,002` | `0,03` | `0,21` | `08_breve_video_amoladora.mp4` |
| Amoladora en vacío (Rep. 2) | `100 V` | `260` | `264,5` | `+1,73 %` | `0,985` | `0,988` | `+0,003` | `0,04` | `0,31` | `09_video_completo_parametros_amoladora.mp4` |
| Bomba de vacío Dixter 2809 | `100 V` | `200` | `206,6` | `+3,30 %` | `0,77` | `0,775` | `+0,005` | `0,06` | `0,39` | `13_video_completo_parametros_bomba_vacio.mp4` |
| Capacitor 1500 µF (Rep. 1) | `100 V` | — | `4,192` | — | `0,30` | `0,299` | `-0,001` | — | `0,05` | `20_parametros_vatimetro_pt3.jpeg` |
| Capacitor 1500 µF (Rep. 2) | `100 V` | — | `22,548` | — | `—` *(cos φ=0,22)* | `0,203` | — | — | — | `21_parametros_vatimetro_pt4.jpeg` |
| Capacitor 1500 µF (Rep. 1–4) | `10 V` *(sin comp.)* | `0–10` | `0,756..5,225` | — | `0,26..0,28` | `0,239..0,246` | `-0,021..-0,040` | `0,04` | `1,08..2,07` | `15..17`, `19` (`03-carga-capacitiva/`) |

### Salvedades y conclusiones de la Etapa B (03/12/2026)

1. **Resolución del Fluke (`10 W / 10 VA / 10 var`) y `N_F = 1`:** en modo `230 V 50 Hz 3Ø WYE` la potencia del patrón cuantiza de a `10 W` (con `10` cuentas de exactitud en `U_ref`, dando `U_ref(P) ≈ 118 W`) y se usó `N_F = 1` espira (corriente en el Fluke `4,6–6,6 A`, muy por debajo de los `≥ 60 A` recomendados para la `i430-Flex`). Por ello, aunque `|E_n(P)| ≤ 0,06` y `|E_n(FP)| ≤ 0,39` en todas las tomas de `100 V` (cumplen `|E_n| ≤ 1`), los porcentajes directos `e_P = +1,65 %`..`+3,30 %` están dominados por la cuantización de `10 W` y el rango de corriente del patrón, no permitiendo decidir por sí solos el criterio nominal `|e_P| ≤ 0,50 %`.
2. **Verificación de la compensación de fase (`100 V` vs. `10 V`):** a bajo factor de potencia capacitivo (`FP ≈ 0,28–0,30`, muy sensible al desfasaje), en el rango `100 V` (compensación activa `-42,29 µs`) el desvío fue `e_FP = -0,001` (`|E_n(FP)| = 0,05`), mientras que en `10 V` (`PHASE_UNCALIBRATED`) cayó a `e_FP = -0,021`..`-0,040` (`|E_n(FP)| = 1,08..2,07`), confirmando el efecto correctivo del retardo fraccionario.
3. **Alcance de banco (`FP ≈ 0,5` inductivo no disponible):** no fue posible ensayar una carga inductiva de `FP ≈ 0,5` ni multiplicar `N_F` con el instrumental y las cargas disponibles en el laboratorio, por lo que el criterio numérico `|e_P| ≤ 1,0 %` a `FP = 0,5` queda documentado como no verificado por limitación de banco. En su lugar, quedaron registrados el contraste inductivo a `FP ≈ 0,77` y la verificación a bajo factor de potencia capacitivo (`FP ≈ 0,28–0,30`, donde $\tan\varphi \approx 3,2$ supera en sensibilidad angular a `FP = 0,5`).

## 3. Estado cargado en el firmware

Por decisión del responsable del ensayo, el JSON del 30/11 lleva `phase_delay_us = -42.290` con `fase_validada = true` en `100V`, para aplicar la compensación. Esto no acredita por sí solo el cierre del criterio `|e_P| ≤ 1 %` a `FP = 0,5` ni la compensación en armónicas (el retardo corrige la fundamental a 50 Hz).
