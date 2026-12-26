# Datos de calibración del registro compilado

Cada calibración aprobada en banco se versiona acá como un JSON. A partir
de él, `tools/generate_calibration_data.py` genera
`firmware/stm32-f446re-power-meter/Core/Src/calibration_data.c`, que el firmware carga
al arrancar ([plan de calibración por rango](../../superpowers/plans/2026-10-21-calibracion-por-rango.md),
D5). Mientras no haya backend de Flash (F05), recalibrar es regenerar,
compilar y grabar. El commit que agrega el JSON es la trazabilidad.

**Ningún valor entra acá sin su informe.** Los registros de ejemplo de las
pruebas viven en `firmware/stm32-f446re-power-meter/tests/fixtures/` y se llaman
`ejemplo`.

## Formato

```json
{
  "informe": [
    "docs/calibration/voltage-channel-calibration-report.md",
    "docs/calibration/current-channel-calibration-report.md",
    "docs/calibration/phase-compensation-report.md"
  ],
  "fecha": "AAAA-MM-DD",
  "current_range_id": 1,
  "reference_voltage": 3.3,
  "tension": {
    "10V":  {"gain": 0.0, "offset": 0.0, "validado": true},
    "220V": {"gain": 0.0, "offset": 0.0, "validado": true,
             "phase_delay_us": 0.0, "fase_validada": true}
  },
  "corriente": {
    "100A_1V": {"gain": 0.0, "offset": 0.0, "validado": true}
  }
}
```

Los ceros son lugares a completar, no valores.

| Campo | Qué es |
|---|---|
| `informe` | Ruta del informe desde la raíz del repositorio, o lista de rutas: un JSON lleva tensión, corriente y fase, y cada parte tiene su informe (issues #8, #9 y #10). Si hay algún slot validado, todos los archivos tienen que existir. |
| `fecha` | Fecha del ensayo. |
| `origen` | Opcional; en los fixtures dice «ejemplo de prueba, no medido». |
| `current_range_id` | Sensor instalado: `1` o `"100A_1V"` (SCT013-100), `2` (60 A), `3` (50 A), `4` (30 A). |
| `reference_voltage` | Referencia del ADC medida al calibrar, en V (3,0 a 3,6). **Es sólo trazabilidad:** el firmware pasa de cuentas a volts siempre con 3,3 V, así que `gain` y `offset` se calculan con 3,3 V. |
| `tension.<escala>` | `0V1`, `1V`, `10V`, `100V` o `220V`. |
| `corriente.<sensor>` | `100A_1V`, `60A_1V`, `50A_1V` o `30A_1V`. |
| `gain` | Tensión en V/V; corriente en A/V. Se aplica por muestra sobre la tensión del pin: `x = gain · v_pin + offset`. |
| `offset` | `−gain · V_reposo`, en V o A. |
| `validado` | `true` sólo si el informe aprueba ese slot con los criterios del protocolo. Con `true`, `gain` y `offset` son obligatorios. Sólo se admiten `true` y `false`. |
| `phase_delay_us` | Retardo de la corriente respecto de la tensión en esa toma, en µs; positivo si la corriente llega tarde. Es el `current_channel_delay_us` que imprime `acquire_signals.py`. |
| `fase_validada` | Sólo en `100V` y `220V`; exige `validado` en la misma escala y en el sensor `current_range_id`, y `phase_delay_us` medido. |

Los slots ausentes van con la nominal y sin validar. Un campo o una sección
desconocidos (por ejemplo `corrientes`) se rechazan, para que un error de
tipeo no deje una calibración afuera sin aviso.

## Límites que aplica el generador

Son los mismos de `calibration_table.c`: un JSON que el firmware
rechazaría se rechaza antes de compilar.

- Ganancia de tensión validada: ±40 % de la nominal `V_FS/1,65` (ampliada desde ±10 % para cubrir la placa R01 *as-built* con `R9 = 8,2 kΩ` y divisores `1/11`, `1/111`, `1/1111`).
- Ganancia de corriente validada: 6,67–8,46 A/V (×13,5) o 90,0–114,2 A/V
  (×1) para el sensor de 100 A, escaladas para los otros. La identidad se
  rechaza. Después de la medición M1 queda una sola ventana.
- Reposo implícito `−offset/gain`: 1,65 V ± 0,2475 V, en los dos canales.
- `|phase_delay_us|` ≤ 500 µs con la fase validada.

## Uso

```bash
python tools/generate_calibration_data.py docs/calibration/datos/<archivo>.json --salida firmware/stm32-f446re-power-meter/Core/Src/calibration_data.c
python tools/build_firmware.py --build
python tools/build_firmware.py --flash
```

## Calibraciones

| Fecha | JSON | Informe | Escalas y sensor validados |
|---|---|---|---|
| 2026-11-30 | [`2026-11-30-r01.json`](2026-11-30-r01.json) | [`voltage-channel-calibration-report.md`](../voltage-channel-calibration-report.md), [`current-channel-calibration-report.md`](../current-channel-calibration-report.md), [`phase-compensation-report.md`](../phase-compensation-report.md) | Tensión `0V1`, `1V`, `10V`, `100V`, corriente `100A_1V` y fase en `100V` (−42,29 µs; Etapa B pendiente; `220V` sin montar) |
