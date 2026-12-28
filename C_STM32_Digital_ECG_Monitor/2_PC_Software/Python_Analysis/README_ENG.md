# Python Analysis of the ECG Monitor (TD II – UTN FRBA)

**English** | [Español](LEEME.md)

Scripts that generate the ECG, filter and validation figures of the report from
the real record saved by the device on the microSD. They are also used to analyze
new records and to try changes in the filters or in the detector **before**
flashing them on the board. The scripts print their messages in Spanish.

## 1. Installation (only once)

Python 3.10 or later is needed (https://www.python.org). In a console, inside
this folder:

```
pip install -r requirements.txt
```

This installs numpy, scipy, matplotlib and `ziglang` (a C compiler installed with
pip; it is only used to test the C code of the firmware on the PC).

## 2. Quick use

```
python generar_todo.py
```

It generates all the figures in `figuras/` and the validation table in
`resultados/validacion.txt` (it takes about one minute).

## 3. After each test with the board

Copy the file of the session from the microSD (`ECG_0001.CSV`, `ECG_0002.CSV`, …;
the number is `sd_file_num` in Live Expressions) and run:

```
python analizar_registro.py D:\ECG_0001.CSV --mostrar
python analizar_registro.py D:\ECG_0001.CSV --desde 30 --hasta 40
```

It reports the percentage of time with LEAD OFF, noise and clean signal, and the
median, minimum and maximum of the heart rate, R-R, QRS and R wave with a clean
signal. It also recomputes the heart rate on the PC with the same detector and
compares it with the one saved by the board: more than 90 % agreement means that
the firmware works like the model. The figure is saved in
`figuras/sesion_ECG_0001.png` and the summary in `resultados/sesion_ECG_0001.txt`.

| Option | Meaning |
|---|---|
| `--mostrar` | Show the figures on the screen, besides saving them |
| `--desde`, `--hasta` | Start and end of the zoomed part of the ECG, in seconds |
| `--csv` | Record to use |
| `--limpio`, `--ruido` | Clean segment and noisy segment, in seconds |

## 4. What each file does

| File | What it does | Figures of the report |
|---|---|---|
| `analizar_registro.py` | Summary and board vs. PC comparison of a new microSD session | — |
| `ecg_comun.py` | Filter coefficients (same as the firmware), CSV reading, synthetic ECG, segments of the record | — (used by the others) |
| `detector_ref.py` | QRS detector + SQI in Python (copy of `ecg_qrs.c`) and the previous detector | — |
| `graficos_filtros.py` | Frequency response of the filters, FIR coefficients and effect of the filtering | 8, 9, 10 |
| `graficos_ecg.py` | Real ECG with its waves, Pan-Tompkins stages, SQI template, full record before/after | 1, 11, 13, 14 |
| `correr_detector_c.py` | Compiles and runs on the PC the **same** `ecg_qrs.c` of the firmware | — |
| `validacion.py` | Table of results per segment (Table 7 of the report) and synthetic cases | Table 7 |
| `generar_todo.py` | Runs all of the above in order | all |
| `validacion_c/` | `harness.c` (test bench) and copies of `ecg_qrs.c/.h` and `ecg_config.h` | — |
| `datos/ECG_LOG.CSV` | Real 249 s record saved by the device | — |

Each script starts with an explanation and accepts `--help`:

```
python graficos_ecg.py --help
```

## 5. Examples

See the figures on the screen (besides saving them):

```
python graficos_filtros.py --mostrar
python graficos_ecg.py --mostrar
```

Analyze a new record from the microSD:

```
python graficos_ecg.py --csv D:/ECG_0003.CSV --limpio 30 45 --ruido 60 70
python correr_detector_c.py --csv D:/ECG_0003.CSV
```

`--limpio` is a segment (in seconds) where the signal looks good and `--ruido` one
where it does not; choose them by looking at the `ecg` column of the CSV in Excel or
with `--mostrar`. The new CSV also has the `sqi` column (1 = the device considered
the signal reliable).

To try another filter: change in `ecg_comun.py`, for example, `FIR_TAPS = 83` to
`FIR_TAPS = 61`, or the cutoff frequency of `firwin`, and run
`python graficos_filtros.py` again.

To try another parameter of the detector: change the constants at the beginning of
`detector_ref.py` (for example `CC_MIN = 0.66`) and run `python validacion.py` to see
how the table changes. If the change is useful, make the same change in
`Core/Src/ecg_qrs.c` and check it with `correr_detector_c.py`.

## 6. Notes

- The `adc` column (old format) or `ecg` column (new format) of the CSV is the ECG
  **already filtered** by the device, in ADC counts (1 mV ≈ 1365 counts).
- If this folder is inside the original project (`docs/analisis_python`),
  `correr_detector_c.py` takes the current version of `Core/Src/ecg_qrs.c`
  automatically. Without the project, it uses the copies in `validacion_c/`.
- The classification of segments (`TRAMOS` in `ecg_comun.py`) is only valid for the
  record `datos/ECG_LOG.CSV`; it was made by looking at the signal and the video of the test.
- Expected result of the validation: the previous detector shows a wrong heart rate
  78.6 % of the time in the segments without ECG; the current one, 0 %. The Python
  reference and the C code agree in 100 % of the samples.
