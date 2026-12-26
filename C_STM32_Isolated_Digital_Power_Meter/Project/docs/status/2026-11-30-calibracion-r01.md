# Estado de la calibración R01 — 30/11/2026

Ensayo de banco en Medrano con la AFE R01 *as-built*, el Fluke 435-II y el UT-61E. El registro compilado quedó cargado desde [`datos/2026-11-30-r01.json`](../calibration/datos/2026-11-30-r01.json) y grabado en la NUCLEO-F446RE con el ELF Release.

| Bloque | Informe | Resultado | Estado |
|---|---|---|---|
| Tensión `0V1`, `1V`, `10V`, `100V` | [informe](../calibration/voltage-channel-calibration-report.md) | `R² ≥ 0,99993` en las cuatro; `100 V` cumple todos los criterios (`\|e\| ≤ 0,238 %`). `0,1 V` sin la fila 25 (atípico); en `1 V` y `10 V` el residuo llega a 2,07 % y 0,76 % | Validado con salvedades. `220V` sin montar (`R15`) |
| Corriente `100A_1V` (`×13,5`) | [informe](../calibration/current-channel-calibration-report.md) | `7,829 A/V`, `R² = 0,99961`, residual máximo `0,087 A`, reposo `1,559 V` | Validado. Tope sin recorte ≈ 8,6 A rms (límite del ADC) |
| Fase `100V` | [informe](../calibration/phase-compensation-report.md) | `−42,29 µs` (`σ = 1,215 µs`); Etapa B (03/12 20:30 UTC-3): `\|E_n(P)\| ≤ 0,06`, `\|E_n(FP)\| ≤ 0,39` (`100 V`, res. Fluke `10 W`, `N_F = 1`) | Etapa A cumple. Etapa B cerrada con las cargas disponibles en [planilla única](../calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx) (no fue posible ensayar carga inductiva a `FP ≈ 0,5` en banco) |

## Decisiones y cambios de código

- Tolerancia de ganancia de tensión del registro ampliada de ±10 % a ±40 % (`VOLTAGE_GAIN_TOLERANCE`), por `R9 = 8,2 kΩ` y los divisores `1/11`, `1/111` y `1/1111`. La de corriente sigue en ±10 %.
- `fase_validada = true` en `100V` se cargó **sin** Etapa B, por decisión del responsable del ensayo. Si la Etapa B no cumple `|e_P| ≤ 1 %` a FP 0,5, hay que volver a `false`, regenerar y grabar.
- Hay que grabar siempre el ELF **Release**: el Debug (`-O0`) no alcanza a procesar cada bloque, desborda la cola y enciende `PM`.
- Las 5 copias anteriores de la planilla quedaron consolidadas en [`planilla-calibracion-vatimetro-fluke-435II.xlsx`](../calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx), corrigiendo `#REF!` en la fila 26 de `Tensión` y `C8 = −42,311 µs` en `Fase A`, e incorporando los datos de la Etapa B del 03/12/2026 20:30 UTC-3 en `Equipos` (Visita 2), `Parámetros incertidumbre` (`r_P,F = 10 W`), `Potencia` y `Resumen`. No fue posible realizar el ensayo inductivo a `FP ≈ 0,5` con `N_F` multiplicado por disponibilidad de cargas en el laboratorio (#10, #15).

## Pendientes

- Ensayo sostenido con AFE + TFT + visor (#14). *(Completado el 01/12/2026; ver [informe](2026-12-01-validacion-adquisicion-sostenida-issue-14.md).)*
- Margen de tiempo del filtro fraccionario con la fase activa: la ventana ronda el período del bloque (#40).
- Tope de corriente de 8 A rms: llegar a 10 A rms exige rework de `U11A` (menor ganancia y reposo en 1,65 V) y recalibrar.
