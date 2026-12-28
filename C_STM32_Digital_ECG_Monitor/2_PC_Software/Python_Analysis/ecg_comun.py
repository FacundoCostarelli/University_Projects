"""ESP: ecg_comun.py — Funciones y constantes compartidas por todos los scripts.
=========================================================================

No se ejecuta solo: lo importan los demás scripts. Contiene:

  * Los coeficientes de los filtros, IDÉNTICOS a los del firmware (ecg_dsp.c).
  * La lectura del registro CSV que graba el equipo en la microSD.
  * Un generador de ECG sintético (latidos conocidos + ruido) para pruebas.
  * La clasificación de los tramos del registro real de 249 s
    (limpio / sin ECG / artefacto) usada en la validación.

Uso desde otro script:
    from ecg_comun import cargar_registro, filtrar_pasabanda, FS
    t, ecg = cargar_registro()          # registro por defecto (datos/ECG_LOG.CSV)
    det = filtrar_pasabanda(ecg)        # señal de detección 5–15 Hz
ENG: Functions and constants shared by all the scripts. It is not run by itself.
It contains the filter coefficients, IDENTICAL to the firmware (ecg_dsp.c); the reading of the CSV
recorded on the microSD; a synthetic ECG generator (known beats + noise); and the classification of
the sections of the real 249 s recording (clean / no ECG / artefact) used in the validation.
Usage:
    from ecg_comun import cargar_registro, filtrar_pasabanda, FS
    t, ecg = cargar_registro()          # default recording (datos/ECG_LOG.CSV)
    det = filtrar_pasabanda(ecg)        # 5–15 Hz detection signal
"""
import os
import numpy as np
from scipy import signal

# --------------------------------------------------------------------------
# ESP: Constantes del equipo (ver ecg_config.h en el firmware)
# ENG: Constants of the equipment (see ecg_config.h in the firmware)
# --------------------------------------------------------------------------
FS = 250.0                  # ESP: frecuencia de trabajo [Hz] (2000 Hz / 8) # ENG: working rate [Hz] (2000 Hz / 8)
FS_ADC = 2000.0             # ESP: frecuencia de muestreo del ADC [Hz] # ENG: ADC sampling rate [Hz]
COUNTS_PER_MV = 1365.0      # ESP: calibración del AD8232: counts del ADC por mV en la piel # ENG: AD8232 calibration: ADC counts per mV on the skin

AQUI = os.path.dirname(os.path.abspath(__file__))
CSV_DEFECTO = os.path.join(AQUI, "datos", "ECG_LOG.CSV")
DIR_FIGURAS = os.path.join(AQUI, "figuras")
DIR_RESULTADOS = os.path.join(AQUI, "resultados")

# --------------------------------------------------------------------------
# ESP: Coeficientes de los filtros (copiados de ecg_dsp.c)
# Formato scipy: b = numerador, a = denominador con a[0] = 1.
# (CMSIS guarda {b0, b1, b2, -a1, -a2}: por eso los signos de a1 y a2 cambian.)
# ENG: Filter coefficients (copied from ecg_dsp.c). Scipy format: b = numerator, a = denominator
# with a[0] = 1. (CMSIS stores {b0, b1, b2, -a1, -a2}: that is why the signs of a1 and a2 change.)
# --------------------------------------------------------------------------
HP_B = [0.99115360, -1.98230719, 0.99115360]        # ESP: pasa-altos Butterworth 2º orden, 0,5 Hz # ENG: 2nd-order Butterworth high-pass, 0.5 Hz
HP_A = [1.0, -1.98222893, 0.98238545]

FIR_TAPS = 83                                       # ESP: pasa-bajos FIR, Hamming, fc = 43 Hz # ENG: FIR low-pass, Hamming, fc = 43 Hz
FIR_B = signal.firwin(FIR_TAPS, 43.0, window="hamming", fs=FS)

BP_B = [0.110874, 0.0, -0.110874]                   # ESP: pasa-banda 5–15 Hz (solo detección) # ENG: 5–15 Hz band-pass (detection only)
BP_A = [1.0, -1.736345, 0.778251]

# ESP: Alternativa IIR anterior (ECG_LP_FIR = 0 en el firmware)
# ENG: Previous IIR alternative (ECG_LP_FIR = 0 in the firmware)
NOTCH_B = [0.9438954, -0.5833578, 0.9438954]        # ESP: notch 50 Hz, Q = 8 # ENG: 50 Hz notch, Q = 8
NOTCH_A = [1.0, -0.5833578, 0.8877909]
LP1_B, LP1_A = [0.130380, 0.260760, 0.130380], [1.0, -0.602063, 0.123563]   # ESP: Butterworth 4º orden, # ENG: 4th-order Butterworth,
LP2_B, LP2_A = [0.175407, 0.350814, 0.175407], [1.0, -0.809946, 0.511573]   # 40 Hz (2 biquads)

# --------------------------------------------------------------------------
# ESP: Tramos del registro real datos/ECG_LOG.CSV, clasificados mirando la señal y
# el video de la prueba. (inicio [s], fin [s], tipo)
#   "limpio"   : ECG claro, FC real ≈ 68 lpm
#   "sin_ecg"  : contacto intermitente, solo ruido
#   "artefacto": movimiento / presión sobre los electrodos
# Si se analiza otro registro hay que armar su propia lista.
# ENG: Sections of the real recording datos/ECG_LOG.CSV, classified by looking at the signal and the
# video of the test. (start [s], end [s], type). "limpio": clear ECG, real heart rate ≈ 68 bpm;
# "sin_ecg": intermittent contact, only noise; "artefacto": movement / pressure on the electrodes.
# Another recording needs its own list.
# --------------------------------------------------------------------------
TRAMOS = [(60, 78, "limpio"), (143, 150.5, "limpio"), (242.6, 247.8, "limpio"),
          (84, 88, "sin_ecg"), (96, 100, "sin_ecg"), (105, 130, "sin_ecg"),
          (160, 168, "sin_ecg"), (190, 222, "sin_ecg"),
          (25, 34, "artefacto"), (88, 96, "artefacto"), (170, 182, "artefacto")]
FC_REAL_RANGO = (55, 85)   # ESP: en el registro real, una FC fuera de este rango es errónea # ENG: in the real recording, a heart rate outside this range is wrong


def cargar_registro(ruta=None):
    """ESP: Lee un CSV grabado por el equipo.

    Acepta los dos formatos que tuvo el firmware:
      * viejo: muestra,adc,bpm,rr_ms,qrs_ms,r_mv
      * nuevo: muestra,ecg,bpm,rr_ms,qrs_ms,r_mv,sqi
    La columna adc / ecg es el ECG YA FILTRADO por el equipo, en counts.

    Devuelve (t, ecg): tiempo en segundos y ECG en counts (float).
    ENG: Reads a CSV recorded by the equipment.
    It accepts both firmware formats: old (muestra,adc,bpm,rr_ms,qrs_ms,r_mv) and new
    (muestra,ecg,bpm,rr_ms,qrs_ms,r_mv,sqi). The adc / ecg column is the ECG ALREADY FILTERED by the
    equipment, in counts.
    Returns (t, ecg): time in seconds and ECG in counts (float).
    """
    ruta = ruta or CSV_DEFECTO
    d = np.genfromtxt(ruta, delimiter=",", names=True)
    col = "ecg" if "ecg" in d.dtype.names else "adc"
    ecg = d[col].astype(float)
    t = np.arange(len(ecg)) / FS
    return t, ecg


def filtrar_pasabanda(ecg):
    """ESP: Pasa-banda 5–15 Hz del camino de detección (igual que el firmware).
    ENG: 5–15 Hz band-pass of the detection path (same as the firmware).
    """
    return signal.lfilter(BP_B, BP_A, ecg)


def cadena_filtros(x_crudo):
    """ESP: Filtrado de pantalla del firmware: pasa-altos 0,5 Hz + FIR 43 Hz.

    x_crudo: señal a 250 Hz en counts, ya sin la continua de 2048.
    Devuelve (despues_del_pasaaltos, ecg_filtrado). El FIR retrasa 41 muestras.
    ENG: Display filtering of the firmware: 0.5 Hz high-pass + 43 Hz FIR.
    x_crudo: signal at 250 Hz in counts, already without the 2048 DC level.
    Returns (after_high_pass, filtered_ecg). The FIR delays 41 samples.
    """
    hp = signal.lfilter(HP_B, HP_A, x_crudo)
    return hp, signal.lfilter(FIR_B, 1.0, hp)


def ecg_sintetico(segundos=90, fc=65, R=340, T=110, ruido=15, modulacion=0.5, semilla=3,
                  caidas=0.0, artefactos=0):
    """ESP: ECG sintético a 250 Hz con latidos en posiciones conocidas.

    Cada latido es una suma de gaussianas (P, Q, R, S, T). Se agregan:
    arritmia sinusal respiratoria (±6 %), modulación respiratoria de la
    amplitud de la R (modulacion), 50 Hz de 150 counts, deriva de línea de base
    de 0,3 Hz, ruido blanco, latidos "caídos" al 30 % (caidas = probabilidad) y
    artefactos grandes.

    Devuelve (t, x, tiempos_de_R): x en counts, SIN filtrar.
    ENG: Synthetic ECG at 250 Hz with beats at known positions.
    Each beat is a sum of Gaussians (P, Q, R, S, T). It adds respiratory sinus arrhythmia (±6 %),
    respiratory modulation of the R amplitude (modulacion), 50 Hz of 150 counts, 0.3 Hz baseline
    wander, white noise, beats "dropped" to 30 % (caidas = probability) and large artefacts.
    Returns (t, x, R_times): x in counts, NOT filtered.
    """
    t = np.arange(0, segundos, 1 / FS)
    rng = np.random.default_rng(semilla)
    x = np.zeros_like(t)
    latidos = []
    tb = 0.3
    g = lambda a, m, s: a * np.exp(-((t - m) / s) ** 2 / 2)
    while tb < segundos:
        a = R * (1 + modulacion * np.sin(2 * np.pi * 0.25 * tb))
        if rng.random() < caidas:
            a *= 0.3
        x += (g(0.08 * R, tb - 0.17, 0.025) + g(-0.1 * a, tb - 0.025, 0.010) + g(a, tb, 0.011)
              + g(-0.25 * a, tb + 0.025, 0.010) + g(T, tb + 0.28, 0.05))
        latidos.append(tb)
        tb += 60 / fc * (1 + 0.06 * np.sin(2 * np.pi * 0.25 * tb))
    x += ruido * rng.standard_normal(t.size) + 150 * np.sin(2 * np.pi * 50.3 * t) + 80 * np.sin(2 * np.pi * 0.3 * t)
    for _ in range(artefactos):
        c = rng.uniform(10, segundos - 5)
        x += 600 * np.exp(-((t - c) / 0.15) ** 2)
    return t, x, np.array(latidos)


# ESP: Casos sintéticos de la validación (sección 7.6 del informe)
# ENG: Synthetic cases of the validation (section 7.6 of the report)
CASOS_SINTETICOS = [dict(modulacion=0.0), dict(modulacion=0.5), dict(modulacion=0.6, caidas=0.1),
                    dict(modulacion=0.4, artefactos=4), dict(modulacion=0.6, caidas=0.15, ruido=25),
                    dict(modulacion=0.3, T=250, ruido=20), dict(modulacion=0.5, fc=110, T=150),
                    dict(modulacion=0.5, fc=45)]


def asegurar_carpetas():
    os.makedirs(DIR_FIGURAS, exist_ok=True)
    os.makedirs(DIR_RESULTADOS, exist_ok=True)
