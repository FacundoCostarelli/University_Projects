"""Modelo reproducible del estimador THD y de una referencia agrupada.

Evidencia del hallazgo F08, auditoría 2026-09-28. No demuestra conformidad
IEC: compara el algoritmo vigente con una agrupación de 5 Hz/7 bins para
hacer visibles las diferencias de resolución, agrupación e interarmónicos.

English: reproducible model of the THD estimator and of a grouped reference.
It does not prove IEC compliance: it compares the current algorithm with a
5 Hz/7-bin grouping to show resolution, grouping and interharmonic differences.
"""
import numpy as np

SAMPLE_RATE_HZ = 10000.0
WINDOW_SAMPLES = 2000
FFT_SIZE = 2048
HARMONIC_COUNT = 5
IEC_BIN_HZ = 5.0


def estimate(signal, fundamental_hz):
    """Devuelve amplitudes estimadas de los armónicos 1..HARMONIC_COUNT.

    Returns estimated amplitudes of harmonics 1..HARMONIC_COUNT.
    """
    n = np.arange(WINDOW_SAMPLES)
    window = 0.5 * (1.0 - np.cos(2.0 * np.pi * n / (WINDOW_SAMPLES - 1)))
    window_sum = 0.5 * (WINDOW_SAMPLES - 1)
    spectrum = np.fft.rfft(signal * window, FFT_SIZE)
    amplitudes = []
    for harmonic in range(1, HARMONIC_COUNT + 1):
        center = int(harmonic * fundamental_hz * FFT_SIZE / SAMPLE_RATE_HZ + 0.5)
        bins = range(max(1, center - 1), center + 2)
        energy = sum(abs(spectrum[k]) ** 2 for k in bins)
        amplitudes.append(2.0 / window_sum * np.sqrt(energy))
    return np.array(amplitudes)


def grouped_rms(signal, frequency_hz):
    """Calcula RMS de una agrupación de bins de 5 Hz con bordes a media energía.

    RMS of a group of 5 Hz bins with half-energy edges.
    """
    n = np.arange(WINDOW_SAMPLES)
    weights = np.ones(7)
    weights[[0, -1]] = 0.5
    energy = 0.0
    for offset, weight in zip(range(-3, 4), weights):
        bin_frequency = frequency_hz + offset * IEC_BIN_HZ
        phase = 2.0 * np.pi * bin_frequency * n / SAMPLE_RATE_HZ
        cosine = np.dot(signal, np.cos(phase))
        sine = np.dot(signal, np.sin(phase))
        amplitude_squared = (cosine * cosine + sine * sine) * 4.0 / WINDOW_SAMPLES**2
        energy += weight * amplitude_squared
    return np.sqrt(energy)


def run_validation():
    """Devuelve casos deterministas para el informe de F08.

    Returns deterministic cases for the F08 report.
    """
    n = np.arange(WINDOW_SAMPLES)
    cases = []
    for fundamental_hz in (48.3, 51.3):
        phase = 2.0 * np.pi * fundamental_hz * n / SAMPLE_RATE_HZ
        signal = np.sin(phase) + 0.1 * np.sin(3 * phase) + 0.05 * np.sin(5 * phase)
        amplitudes = estimate(signal, fundamental_hz)
        thd = np.sqrt((amplitudes[1:] ** 2).sum()) / amplitudes[0]
        assert abs(thd - np.hypot(0.1, 0.05)) < 0.001
        cases.append(("fuera_de_bin", fundamental_hz, thd, np.nan))

    phase = 2.0 * np.pi * 50.0 * n / SAMPLE_RATE_HZ
    harmonic_signal = np.sin(phase) + 0.1 * np.sin(3 * phase)
    grouped_harmonic = grouped_rms(harmonic_signal, 150.0)
    assert abs(grouped_harmonic - 0.1) < 0.001
    cases.append(("armonico_3", 50.0, grouped_harmonic, 0.1))

    interharmonic_signal = np.sin(phase) + 0.1 * np.sin(
        2.0 * np.pi * 75.0 * n / SAMPLE_RATE_HZ
    )
    amplitudes = estimate(interharmonic_signal, 50.0)
    thd = np.sqrt((amplitudes[1:] ** 2).sum()) / amplitudes[0]
    grouped_interharmonic = grouped_rms(interharmonic_signal, 75.0)
    assert thd < 0.01
    assert abs(grouped_interharmonic - 0.1) < 0.001
    cases.append(("interarmonico", 50.0, thd, grouped_interharmonic))
    return cases


def main():
    n = np.arange(WINDOW_SAMPLES)
    expected_thd = np.hypot(0.1, 0.05)
    for fundamental_hz in (50.0, 48.828125, 51.3, 30.0, 97.0):
        phase = 2.0 * np.pi * fundamental_hz * n / SAMPLE_RATE_HZ
        signal = np.sin(phase) + 0.1 * np.sin(3 * phase) + 0.05 * np.sin(5 * phase)
        amplitudes = estimate(signal, fundamental_hz)
        thd = np.sqrt((amplitudes[1:] ** 2).sum()) / amplitudes[0]
        print(f"f1={fundamental_hz:8.3f} A1={amplitudes[0]:.4f} (real 1.0000) "
              f"A3={amplitudes[2]:.4f} (real 0.1000) THD={thd * 100:.3f}% "
              f"(real {expected_thd * 100:.3f}%)")
    print("\nCasos de validación F08")
    for name, fundamental_hz, value, reference in run_validation():
        if name == "interarmonico":
            print(f"{name}: f1={fundamental_hz:.1f} Hz "
                  f"THD_firmware={value * 100:.3f}% "
                  f"grupo_75Hz={reference:.4f}")
        elif name == "armonico_3":
            print(f"{name}: f1={fundamental_hz:.1f} Hz "
                  f"grupo_3={value:.4f} (real 0.1000)")
        else:
            print(f"{name}: f1={fundamental_hz:.1f} Hz "
                  f"THD_firmware={value * 100:.3f}%")


if __name__ == "__main__":
    main()
