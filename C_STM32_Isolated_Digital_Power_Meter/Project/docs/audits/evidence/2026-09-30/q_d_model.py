"""Modelo reproducible del cálculo de Q1, N y D del firmware.

Evidencia del hallazgo F06, auditoría 2026-09-28. Replica en float32 el
algoritmo de `signal_tools.c` (proyección Hann en f1 con oscilador
recursivo renormalizado) y lo compara con valores analíticos de
`docs/references/definiciones_potencias_IEEE1459.md`:

    Q1 = V1*I1*sin(phi1)          (§2.1)
    N  = sqrt(max(0, S^2 - P^2))  (§2.3)
    D  = sqrt(max(0, N^2 - Q1^2)) (§2.2)

No usa el firmware ni datos adquiridos: no acredita validación metrológica.

English: reproducible model of the firmware's Q1, N and D calculation. It copies
the `signal_tools.c` algorithm in float32 and compares it with analytical values.
It uses neither the firmware nor acquired data: it is not a metrological validation.
"""
import numpy as np

SAMPLE_RATE_HZ = 10000.0
WINDOW_SAMPLES = 2000
F32 = np.float32


def _advance(cosine, sine, step_cosine, step_sine):
    """Oscilador en cuadratura con renormalización, como oscillator_advance().

    Quadrature oscillator with renormalization.
    """
    next_cosine = F32(cosine * step_cosine - sine * step_sine)
    next_sine = F32(sine * step_cosine + cosine * step_sine)
    correction = F32(F32(0.5) * (F32(3.0) - (next_cosine * next_cosine + next_sine * next_sine)))
    return F32(next_cosine * correction), F32(next_sine * correction)


def fundamental_phasors(voltage, current, fundamental_hz):
    """Réplica float32 de fundamental_phasors_estimate(); devuelve fasores RMS.

    float32 copy; returns RMS phasors.
    """
    count = len(voltage)
    step = F32(2.0 * np.pi) * F32(fundamental_hz) / F32(SAMPLE_RATE_HZ)
    window_step = F32(2.0 * np.pi) / F32(count - 1)
    sc, ss = F32(np.cos(step)), F32(np.sin(step))
    wc, ws = F32(np.cos(window_step)), F32(np.sin(window_step))
    oc, os_, hc, hs = F32(1.0), F32(0.0), F32(1.0), F32(0.0)
    sums = [F32(0.0)] * 4
    for n in range(count):
        window = F32(F32(0.5) * (F32(1.0) - hc))
        weighted_cosine = F32(window * oc)
        weighted_sine = F32(window * os_)
        sums[0] = F32(sums[0] + voltage[n] * weighted_cosine)
        sums[1] = F32(sums[1] + voltage[n] * weighted_sine)
        sums[2] = F32(sums[2] + current[n] * weighted_cosine)
        sums[3] = F32(sums[3] + current[n] * weighted_sine)
        oc, os_ = _advance(oc, os_, sc, ss)
        hc, hs = _advance(hc, hs, wc, ws)
    scale = F32(np.sqrt(2.0)) / F32(0.5 * (count - 1))
    return (complex(sums[0] * scale, -sums[1] * scale),
            complex(sums[2] * scale, -sums[3] * scale))


def powers(voltage, current, fundamental_hz):
    """Calcula P, S, N, Q1 y D como el firmware (señales ya sin DC).

    Computes them like the firmware (DC already removed).
    """
    voltage = voltage.astype(F32)
    current = current.astype(F32)
    active = F32(np.dot(voltage, current) / F32(len(voltage)))
    apparent = F32(np.sqrt(np.mean(voltage**2)) * np.sqrt(np.mean(current**2)))
    nonactive = np.sqrt(max(0.0, apparent**2 - active**2))
    v1, i1 = fundamental_phasors(voltage, current, fundamental_hz)
    q1 = (v1 * i1.conjugate()).imag
    distortion = np.sqrt(max(0.0, nonactive**2 - q1**2))
    return dict(P=active, S=apparent, N=nonactive, Q1=q1, D=distortion,
                V1=abs(v1), I1=abs(i1))


def synthetic(fundamental_hz, phase, voltage_harmonics=(), current_harmonics=(),
              voltage_rms=230.0, current_rms=5.0, noise_rms=0.0, seed=1):
    """v e i con armónicos [(h, rms, fase)]; phase = theta_v1 - theta_i1.

    v and i with harmonics [(h, rms, phase)].
    """
    t = np.arange(WINDOW_SAMPLES) / SAMPLE_RATE_HZ
    w = 2.0 * np.pi * fundamental_hz * t
    v = np.sqrt(2) * voltage_rms * np.cos(w)
    i = np.sqrt(2) * current_rms * np.cos(w - phase)
    for h, rms, angle in voltage_harmonics:
        v += np.sqrt(2) * rms * np.cos(h * w + angle)
    for h, rms, angle in current_harmonics:
        i += np.sqrt(2) * rms * np.cos(h * w + angle)
    if noise_rms > 0.0:
        rng = np.random.default_rng(seed)
        v += rng.normal(0.0, noise_rms * voltage_rms, WINDOW_SAMPLES)
        i += rng.normal(0.0, noise_rms * current_rms, WINDOW_SAMPLES)
    return v - v.mean(), i - i.mean()


def expected(phase, voltage_harmonics=(), current_harmonics=(),
             voltage_rms=230.0, current_rms=5.0):
    """Valores analíticos de Q1 y D para ventanas de ciclos completos.

    Analytical Q1 and D for whole-cycle windows.
    """
    vh = {h: (r, a) for h, r, a in voltage_harmonics}
    ih = {h: (r, a) for h, r, a in current_harmonics}
    v2 = voltage_rms**2 + sum(r**2 for r, _ in vh.values())
    i2 = current_rms**2 + sum(r**2 for r, _ in ih.values())
    p = voltage_rms * current_rms * np.cos(phase)
    for h in set(vh) & set(ih):
        p += vh[h][0] * ih[h][0] * np.cos(vh[h][1] - ih[h][1])
    q1 = voltage_rms * current_rms * np.sin(phase)
    d = np.sqrt(max(0.0, v2 * i2 - p**2 - q1**2))
    return q1, d


CASES = [
    # nombre, f1, fase, armónicos V, armónicos I, ruido relativo / name, f1, phase, V harmonics, I harmonics, relative noise
    ("resistiva", 50.0, 0.0, (), (), 0.0),
    ("inductiva_+30", 50.0, np.pi / 6, (), (), 0.0),
    ("capacitiva_-30", 50.0, -np.pi / 6, (), (), 0.0),
    ("inductiva_fuera_bin_51.3", 51.3, np.pi / 6, (), (), 0.0),
    ("capacitiva_fuera_bin_48.3", 48.3, -np.pi / 6, (), (), 0.0),
    ("rectificador_I3_I5", 50.0, np.pi / 6, (), ((3, 1.5, 0.0), (5, 1.0, 0.0)), 0.0),
    ("rectificador_99Hz", 99.0, 0.2, (), ((3, 1.5, 0.0), (5, 1.0, 0.0)), 0.0),
    ("rectificador_30.5Hz", 30.5, -0.2, (), ((3, 1.5, 0.0), (5, 1.0, 0.0)), 0.0),
    ("V_e_I_distorsionadas", 50.0, np.pi / 6,
     ((3, 6.9, 0.0), (5, 4.6, 0.0)), ((3, 1.5, -1.0), (5, 1.0, 0.5)), 0.0),
    ("inductiva_ruido_0.1%", 50.0, np.pi / 6, (), (), 1.0e-3),
]


def run_validation():
    """Devuelve filas (caso, calculado, esperado) y verifica tolerancias.

    Returns (case, computed, expected) rows and checks tolerances.
    """
    rows = []
    for name, f1, phase, vh, ih, noise in CASES:
        v, i = synthetic(f1, phase, vh, ih, noise_rms=noise)
        got = powers(v, i, f1)
        q1, d = expected(phase, vh, ih)
        scale = 230.0 * 5.0
        rows.append((name, f1, got, q1, d))
        assert abs(got["Q1"] - q1) < 2.0e-3 * scale, name
        assert abs(got["N"] ** 2 - got["Q1"] ** 2 - got["D"] ** 2) < 1.0e-3 * scale**2 or got["D"] == 0.0
    return rows


def main():
    print("Modelo Q1/N/D (float32), S = 230 V x 5 A = 1150 VA")
    print(f"{'caso':30s} {'f1':>6s} {'P':>9s} {'N':>8s} {'Q1':>9s} {'Q1_real':>9s} "
          f"{'err_Q1%S':>9s} {'D':>8s} {'D_real':>8s} {'err_D%S':>8s}")
    for name, f1, got, q1, d in run_validation():
        print(f"{name:30s} {f1:6.1f} {got['P']:9.3f} {got['N']:8.3f} {got['Q1']:9.3f} "
              f"{q1:9.3f} {100 * (got['Q1'] - q1) / 1150:9.4f} {got['D']:8.3f} "
              f"{d:8.3f} {100 * (got['D'] - d) / 1150:8.4f}")


if __name__ == "__main__":
    main()
