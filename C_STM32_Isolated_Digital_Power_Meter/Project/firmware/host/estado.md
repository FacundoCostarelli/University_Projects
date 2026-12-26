# Estado de `firmware/host/` — actualizado al 2026-12-01

El directorio `firmware/host/` funciona ahora como **arnés y demostración en host Linux/WSL** enlazado directamente contra las fuentes vigentes de [`firmware/stm32-f446re-power-meter/Core/`](../stm32-f446re-power-meter/Core/) y CMSIS-DSP (issue [#60](https://github.com/ebelmonteutn/power-meter/issues/60)), reemplazando la copia duplicada histórica y sus stubs obsoletos.

## Qué compila y ejecuta

- [`Makefile`](Makefile): compila `main.c` enlazando directamente `signal_tools.c`, `signal_processor.c`, `range_selector.c`, `fractional_delay.c`, `calibration_record.c`, `calibration_table.c`, `calibration_data.c` y los módulos CMSIS-DSP usados por el firmware ARM (`-std=c11 -Wall -Wextra -O2`).
- [`main.c`](main.c): carga el registro de calibración R01 compilado (`100V` / `100A_1V`, con retardo fraccionario activo), sintetiza en bloques de 128 muestras a `10 kS/s` una carga no lineal de `50 Hz` (`50 Vrms`, `4 Arms` a `30°` inductivo + `15 %` de 3.er armónico), ejecuta `SignalProcessor` y verifica las magnitudes IEEE Std 1459-2010 (`P`, `S`, `Q1`, `N`, `D`, `FP`, `FP1`, `THD_I`, `h3/h1` y `FC`).

## Comandos en Linux / WSL

```bash
cd firmware/host
make          # Compila bin/app sin warnings
make run      # Ejecuta ./bin/app
make test     # Corre las 16 suites unitarias C de host (tools/build_firmware.py --test)
make clean    # Elimina build/ y bin/
```

La especificación arquitectónica original de migración a CMSIS-DSP se conserva en [`dsp.md`](dsp.md).
