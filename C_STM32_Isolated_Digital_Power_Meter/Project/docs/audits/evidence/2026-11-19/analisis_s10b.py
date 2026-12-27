"""Segunda pasada sobre las capturas del 19/11.

1. Forma del ruido: si los picos duran una sola muestra (más cortos que los
   100 µs entre muestras) y si el ruido de fondo está correlacionado de una
   muestra a la siguiente. Un evento más corto que el período de muestreo
   sólo puede entrar a la banda de 0 a 5 kHz plegado.
2. Periodicidad de los picos: el espectro del indicador de pico.
3. El piso del THD con la f correcta (la del ajuste), como si el estimador
   no fallara: lo que queda es sólo el ruido en los grupos de armónicos.
4. Umbral de corriente: una corriente senoidal sintética de amplitud k del
   fondo de escala sumada al ruido real del canal I con la AFE (A, C, D1,
   D2: el sensor estaba sin cable), por el mismo cálculo del firmware.

English: second pass over the 19/11 captures: 1. noise shape (spike length and
sample-to-sample correlation); 2. spike periodicity; 3. THD floor with the
correct f; 4. current threshold, with a synthetic sine added to the real noise
of channel I.
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analisis_s10 import (CAPS, COUNT_V, FS, N, fit, harmonics, load,  # noqa: E402
                          refine_f, coarse_f)

FULL_SCALE_PEAK_V = 1.65


def spikes(r):
    mad = 1.4826 * np.median(np.abs(r - np.median(r)))
    z = np.abs(r) / mad
    idx = np.where(z > 6)[0]
    idx = idx[(idx > 0) & (idx < len(r) - 1)]
    if len(idx) == 0:
        return mad, 0, float("nan"), float("nan")
    isolated = np.mean((np.abs(r[idx - 1]) < 3 * mad) & (np.abs(r[idx + 1]) < 3 * mad))
    neigh = np.median(np.maximum(np.abs(r[idx - 1]), np.abs(r[idx + 1])) / np.abs(r[idx]))
    return mad, len(idx), isolated, neigh


def lag1(r):
    mad = 1.4826 * np.median(np.abs(r - np.median(r)))
    c = np.clip(r, -4 * mad, 4 * mad)
    c = c - c.mean()
    return np.sum(c[1:] * c[:-1]) / np.sum(c * c)


def spike_lines(r):
    mad = 1.4826 * np.median(np.abs(r - np.median(r)))
    ind = (np.abs(r) > 6 * mad).astype(float)
    ind -= ind.mean()
    spec = np.abs(np.fft.rfft(ind * np.hanning(len(ind)))) ** 2
    fr = np.fft.rfftfreq(len(ind), 1 / FS)
    sel = fr > 2
    floor = np.median(spec[sel])
    top = np.argsort(np.where(sel, spec, 0))[::-1][:3]
    return [(round(float(fr[i]), 2), round(float(spec[i] / floor), 1)) for i in top]


def thd_true_f(x_counts, f):
    out = []
    for w in range(len(x_counts) // N):
        v = x_counts[w * N:(w + 1) * N] * COUNT_V
        h = harmonics(v - v.mean(), f)
        out.append(np.sqrt(np.sum(h[1:] ** 2)) / h[0])
    return np.array(out)


def main():
    caps = {k: (t, d) for k, t, d in CAPS}
    print("## Forma del ruido (residuo), en cuentas")
    print("| Caso | Canal | σ robusta | picos > 6σ | aislados (vecinos < 3σ) | vecino/pico, mediana | autocorrelación a 1 muestra, sin picos | líneas del indicador de pico (Hz, veces el piso) |")
    print("|---|---|---|---|---|---|---|---|")
    resid = {}
    for key in ("F2", "G", "H", "C", "D1", "D2", "A"):
        tag = caps[key][0]
        ch0, ch1 = load(tag)
        for name, x in (("V/CH0", ch0), ("I/CH1", ch1)):
            f0, ratio = coarse_f(x)
            f_fit = refine_f(x, f0) if ratio > 200 else 50.0
            r, amps, dc = fit(x, f_fit)
            resid[(key, name)] = (r, f_fit, x)
            mad, n, iso, neigh = spikes(r)
            print(f"| {key} | {name} | {mad:.2f} | {n} | {iso * 100:.0f} % | {neigh:.2f} | {lag1(r):.2f} | {spike_lines(r)} |")
    print()
    print("## THDu con la f correcta (la del ajuste), por ventana")
    for key in ("F2", "G", "H", "C", "D1", "D2"):
        r, f_fit, x = resid[(key, "V/CH0")]
        t = thd_true_f(x, f_fit)
        print(f"  {key}: mediana {np.median(t) * 100:.2f} %, p95 {np.percentile(t, 95) * 100:.2f} %, máx {t.max() * 100:.2f} %")
    print()
    print("## Corriente sintética sobre el ruido real del canal I con la AFE (A, C, D1, D2)")
    noise = np.concatenate([resid[(k, "I/CH1")][2] for k in ("A", "C", "D1", "D2")])
    noise = noise * COUNT_V
    nwin = len(noise) // N
    rng = np.random.default_rng(19)
    print("| k (pico de I1 / 1,65 V) | THDi mediana | THDi p95 | error de FP1 = cos φ, p95 (con φ = 0) | error de fase p95 | ventanas sin corriente que pasarían |")
    print("|---|---|---|---|---|---|")
    i1_noise = []
    for w in range(nwin):
        seg = noise[w * N:(w + 1) * N]
        i1_noise.append(harmonics(seg - seg.mean(), 50.0)[0])
    i1_noise = np.array(i1_noise)
    t = np.arange(N) / FS
    for k in (0.005, 0.01, 0.02, 0.05, 0.10, 0.20, 0.30):
        amp = k * FULL_SCALE_PEAK_V
        thd, perr, ferr = [], [], []
        for w in range(nwin):
            ph = rng.uniform(0, 2 * np.pi)
            seg = noise[w * N:(w + 1) * N]
            x = seg - seg.mean() + amp * np.sin(2 * np.pi * 50 * t + ph)
            h = harmonics(x, 50.0)
            thd.append(np.sqrt(np.sum(h[1:] ** 2)) / h[0])
            # fase de la fundamental contra la referencia limpia / fundamental phase against the clean reference
            ref = np.fft.rfft(np.concatenate([np.sin(2 * np.pi * 50 * t + ph) * np.hanning(N), np.zeros(48)]))
            got = np.fft.rfft(np.concatenate([x * np.hanning(N), np.zeros(48)]))
            b = int(50 * 2048 / FS + 0.5)
            dphi = np.angle(got[b] / ref[b])
            ferr.append(abs(np.degrees(dphi)))
            perr.append(1 - np.cos(dphi))
        thd, perr, ferr = map(np.array, (thd, perr, ferr))
        passing = np.mean(i1_noise >= amp) * 100
        print(f"| {k * 100:.1f} % | {np.median(thd) * 100:.1f} % | {np.percentile(thd, 95) * 100:.1f} % | "
              f"{np.percentile(perr, 95):.4f} | {np.percentile(ferr, 95):.2f}° | {passing:.0f} % de {nwin} |")
    print(f"  I1 de ruido solo (pico): mediana {np.median(i1_noise) * 1e3:.2f} mV, p99 "
          f"{np.percentile(i1_noise, 99) * 1e3:.2f} mV, máx {i1_noise.max() * 1e3:.2f} mV = "
          f"{i1_noise.max() / FULL_SCALE_PEAK_V * 100:.2f} % del fondo de escala, en {nwin} ventanas")


if __name__ == "__main__":
    main()
