# Calibración de ejemplo — no es una medición

Este archivo existe sólo para que `tools/generate_calibration_data.py` acepte
el JSON de ejemplo `calibracion_ejemplo.json`: el generador exige que el
informe al que apunta un JSON con slots validados exista en el repositorio
(D7 del [plan de calibración por rango](../../../../docs/superpowers/plans/2026-10-21-calibracion-por-rango.md)).

**Ningún valor de `calibracion_ejemplo.json` proviene de un ensayo.**

- Las tensiones llevan la nominal de cada escala (`V_FS/1,65`, offset `−V_FS`).
- El sensor de 100 A lleva 7,5 A/V con reposo de 1,65 V, un número redondo
  dentro de la ventana de la hipótesis ×13,5 de `U11A`.
- El retardo de 100 µs en 100 V es el de la prueba P3 de placa (tarea 8 del
  plan), con la misma señal en `PA0` y `PA1`.

El fixture `calibration_record_ejemplo.h` se genera a partir del JSON con

```
python tools/generate_calibration_data.py firmware/stm32-f446re-power-meter/tests/fixtures/calibracion_ejemplo.json --salida firmware/stm32-f446re-power-meter/tests/fixtures/calibration_record_ejemplo.h
```

y lo usan las pruebas de host: `test_calibration_table.c` lo carga para
comprobar que Python y C serializan igual. **No se graba en la placa como si
fuera una calibración real.**
