"""¿El ruido depende del nivel instantáneo de la señal?

Si viene de la referencia del ADC (VDDA = VREF+ en la NUCLEO), el error de
cada muestra es proporcional al código: ΔVref · código / VREF. Si se suma en
el pin (cables, masa de la AFE), no depende del nivel.

English: does the noise depend on the instantaneous signal level? If it comes from
the ADC reference, the error is proportional to the code; if it is added at the
pin (cables, AFE ground), it does not depend on the level.
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analisis_s10 import CAPS, coarse_f, fit, load, refine_f  # noqa: E402

caps = {k: t for k, t, _ in CAPS}
for key in ("F1", "F2", "G", "C", "D1"):
    ch0, ch1 = load(caps[key])
    x = ch0
    f0, _ = coarse_f(x)
    f = refine_f(x, f0)
    r, amps, dc = fit(x, f)
    level = x - r
    edges = np.quantile(level, [0, 0.1, 0.3, 0.5, 0.7, 0.9, 1.0])
    parts = []
    for lo, hi in zip(edges[:-1], edges[1:]):
        sel = (level >= lo) & (level <= hi)
        rr = r[sel]
        mad = 1.4826 * np.median(np.abs(rr - np.median(rr)))
        out = np.mean(np.abs(rr) > 25) * 100
        parts.append(f"{(lo + hi) / 2:6.0f}: σr {mad:5.2f}, >25 {out:4.1f} %")
    print(f"{key} V/CH0 (código medio → σ robusta y % de muestras con |r| > 25 cuentas)")
    for p in parts:
        print("   ", p)
