"""Análisis de las capturas del laboratorio del 19/11 (§10 y la cuadrada).

Para cada captura: el ruido que ve el ADC (residuo después de ajustar la
fundamental y 40 armónicos), su espectro, los picos, y una réplica del
estimador de f, del THD y del FC del firmware, ventana por ventana, contra
lo que mandó la placa en _power.csv.

English: analysis of the 19/11 laboratory captures. For each one: ADC noise
(residual after fitting the fundamental and 40 harmonics), its spectrum, its
spikes, and a copy of the firmware's f, THD and CF estimator, window by window,
against the values sent by the board in _power.csv.
"""
import csv
import os
import sys

import numpy as np
from scipy.signal import welch

# Las capturas no se versionan: por defecto, software/captures/laboratorio del
# repositorio, o la carpeta de la variable de entorno CAPTURAS_LABORATORIO.
# Captures are not versioned: by default, software/captures/laboratorio of the
# repository, or the folder in the CAPTURAS_LABORATORIO variable.
DIR = os.environ.get("CAPTURAS_LABORATORIO", os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "..",
    "software", "captures", "laboratorio"))
FS = 10000.0
N = 2000
NFFT = 2048
HYST = 0.15
RADIUS = 2
HMAX = 40
VREF = 3.3
FULL = 4095.0
V_GAIN_10V = 10.0 / 1.65          # nominal del rango de 10 V / nominal of the 10 V range
COUNT_V = VREF / FULL

CAPS = [
    ("F1", "capture_sine_diag_directo_2vpp_p1_20261119_192313", "directo, 2 Vpp, p1"),
    ("F2", "capture_sine_diag_directo_2vpp_p1_20261119_192328", "directo, 2 Vpp, p1"),
    ("G", "capture_sine_diag_directo_chica_p1_20261119_192358", "directo, 0,33 Vpp, p1"),
    ("H", "capture_sine_diag_directo_chica_p3_20261119_192431", "directo, 0,33 Vpp, p3"),
    ("C", "capture_sine_diag_afe_10vpp_p3_20261119_204059", "AFE, 10 Vpp, p3"),
    ("D1", "capture_sine_diag_afe_2vpp_p1_20261119_204153", "AFE, 2 Vpp, p1"),
    ("D2", "capture_sine_diag_afe_2vpp_p1_20261119_204209", "AFE, 2 Vpp, p1"),
    ("A", "capture_other_diag_afe_sin_senal_p1_20261119_204304", "AFE, sin señal, p1"),
    ("Q1", "capture_square_cuadrada_2vpp_d5_20261119_185358", "directo, cuadrada 2 Vpp"),
    ("Q2", "capture_square_cuadrada_2vpp_d5_20261119_185906", "directo, cuadrada 2 Vpp"),
]

FLAGS = {0: "V_CLIP", 1: "I_CLIP", 2: "ADC_DISC", 5: "V_THD_INV", 6: "I_THD_INV",
         7: "FUND_INV", 11: "RANGE_UNST", 12: "V_OVER", 13: "HSI"}


def load(tag):
    data = np.loadtxt(os.path.join(DIR, tag + "_samples.csv"), delimiter=",",
                      skiprows=1, usecols=(0, 2, 3))
    idx = data[:, 0].astype(np.int64)
    assert np.all(np.diff(idx) == 1), "muestras no consecutivas"
    return data[:, 1], data[:, 2]


def harmonic_matrix(n, f, hmax=HMAX):
    t = np.arange(n) / FS
    cols = [np.ones(n)]
    for h in range(1, hmax + 1):
        if h * f >= FS / 2:
            break
        cols.append(np.cos(2 * np.pi * h * f * t))
        cols.append(np.sin(2 * np.pi * h * f * t))
    return np.column_stack(cols)


def refine_f(x, f0):
    best = None
    for f in np.linspace(f0 - 0.05, f0 + 0.05, 101):
        m = harmonic_matrix(len(x), f, 1)
        coef, res, *_ = np.linalg.lstsq(m, x, rcond=None)
        r = np.sum((x - m @ coef) ** 2)
        if best is None or r < best[1]:
            best = (f, r)
    return best[0]


def fit(x, f):
    m = harmonic_matrix(len(x), f)
    coef, *_ = np.linalg.lstsq(m, x, rcond=None)
    amps = np.hypot(coef[1::2], coef[2::2])
    return x - m @ coef, amps, coef[0]


def coarse_f(x):
    xw = (x - x.mean()) * np.hanning(len(x))
    spec = np.abs(np.fft.rfft(xw, 8 * len(x)))
    freqs = np.fft.rfftfreq(8 * len(x), 1 / FS)
    band = (freqs > 20) & (freqs < 200)
    return freqs[band][np.argmax(spec[band])], spec[band].max() / np.median(spec[band])


def crossings(v):
    v = v - v.mean()
    rms = np.sqrt(np.mean(v * v))
    if rms < 1e-3:
        return np.array([])
    h = HYST * rms
    armed = v[0] <= 0
    pos = []
    for i in range(1, len(v)):
        if armed and v[i - 1] <= 0 and v[i] > 0:
            pos.append((i - 1) + (-v[i - 1] / (v[i] - v[i - 1])))
            armed = False
        elif (not armed) and v[i] <= -h:
            armed = True
    return np.array(pos)


def freq(pos):
    if len(pos) < 2 or not pos[-1] > pos[0]:
        return 0.0
    f = (len(pos) - 1) * FS / (pos[-1] - pos[0])
    return f if f <= FS / 2 else 0.0


def regular(pos, tol=0.05):
    if len(pos) < 3:
        return False
    d = np.diff(pos)
    return (d.max() - d.min()) <= tol * d.mean()


HANN = 0.5 * (1 - np.cos(2 * np.pi * np.arange(N) / (N - 1)))
WSUM = 0.5 * (N - 1)


def harmonics(x, f1):
    spec = np.fft.rfft(np.concatenate([x * HANN, np.zeros(NFFT - N)]))
    out = []
    for h in range(1, HMAX + 1):
        if h * f1 >= FS / 2:
            break
        c = int(h * f1 * NFFT / FS + 0.5)
        lo = c - RADIUS if c > RADIUS + 1 else 1
        hi = min(c + RADIUS, NFFT // 2 - 1)
        out.append(2.0 / WSUM * np.sqrt(np.sum(np.abs(spec[lo:hi + 1]) ** 2)))
    return np.array(out)


def butter2(fc):
    k = np.tan(np.pi * fc / FS)
    q = 1 / np.sqrt(2)
    n = 1 / (1 + k / q + k * k)
    return (np.array([k * k * n, 2 * k * k * n, k * k * n]),
            np.array([1.0, 2 * (k * k - 1) * n, (1 - k / q + k * k) * n]))


def lfilter_cont(x, b, a):
    y = np.empty_like(x)
    x1 = x2 = y1 = y2 = x[0]
    for i, xi in enumerate(x):
        yi = b[0] * xi + b[1] * x1 + b[2] * x2 - a[1] * y1 - a[2] * y2
        x2, x1, y2, y1 = x1, xi, y1, yi
        y[i] = yi
    return y


def board(tag):
    rows = list(csv.DictReader(open(os.path.join(DIR, tag + "_power.csv"), encoding="utf-8")))
    f = np.array([float(r["frequency_hz"]) for r in rows])
    thd = np.array([float(r["voltage_thd"]) for r in rows])
    thdi = np.array([float(r["current_thd"]) for r in rows])
    fl = np.array([int(r["flags"]) for r in rows])
    counts = {name: int(np.sum((fl >> bit) & 1)) for bit, name in FLAGS.items()}
    return f, thd, thdi, fl, counts


def band_fraction(fr, psd, lo, hi):
    sel = (fr >= lo) & (fr < hi)
    return np.sum(psd[sel]) / np.sum(psd[(fr >= 5) & (fr < 5000)])


def main():
    b150, a150 = butter2(150.0)
    out = {}
    for key, tag, desc in CAPS:
        ch0, ch1 = load(tag)
        res_ch = {}
        for name, x in (("V/CH0", ch0), ("I/CH1", ch1)):
            f0, peak_ratio = coarse_f(x)
            has_signal = peak_ratio > 200
            f_fit = refine_f(x, f0) if has_signal else 50.0
            r, amps, dc = fit(x, f_fit)
            sigma = r.std()
            mad = 1.4826 * np.median(np.abs(r - np.median(r)))
            fr, psd = welch(r, fs=FS, nperseg=4000)
            sel = (fr > 5) & (fr < 4995)
            flat = np.exp(np.mean(np.log(psd[sel]))) / np.mean(psd[sel])
            floor = np.median(psd[sel])
            top = np.argsort(np.where(sel, psd, 0))[::-1][:4]
            res_ch[name] = dict(
                f=f_fit if has_signal else None, dc=dc, a1=amps[0] if has_signal else 0.0,
                thd_fit=(np.sqrt(np.sum(amps[1:] ** 2)) / amps[0]) if has_signal else None,
                sigma=sigma, mad=mad, pp=r.max() - r.min(), kurt=np.mean((r / sigma) ** 4),
                n6=int(np.sum(np.abs(r) > 6 * mad)), maxz=np.max(np.abs(r)) / mad,
                flat=flat, low=band_fraction(fr, psd, 5, 500),
                tones=[(round(float(fr[i]), 1), round(float(psd[i] / floor), 1)) for i in top],
                resid=r)
        # réplica del firmware, ventana por ventana, sobre V / firmware copy, window by window, on V
        nwin = len(ch0) // N
        v_pin = ch0 * COUNT_V
        i_pin = ch1 * COUNT_V
        v_lp = lfilter_cont(v_pin - v_pin[:N].mean(), b150, a150)
        rows = []
        for w in range(nwin):
            sl = slice(w * N, (w + 1) * N)
            vv = v_pin[sl]
            ii = i_pin[sl]
            p = crossings(vv)
            f_est = freq(p)
            ok = regular(p)
            pl = crossings(v_lp[sl])
            f_lp = freq(pl)
            ok_lp = regular(pl)
            valid = 29.95 <= f_est <= 100.05
            thd = None
            thdi = None
            i1 = None
            if valid:
                hv = harmonics((vv - vv.mean()) * V_GAIN_10V, f_est)
                hi_ = harmonics(ii - ii.mean(), f_est)
                thd = np.sqrt(np.sum(hv[1:] ** 2)) / hv[0]
                thdi = np.sqrt(np.sum(hi_[1:] ** 2)) / hi_[0]
            h50 = harmonics(ii - ii.mean(), 50.0)
            v50 = harmonics(vv - vv.mean(), 50.0)
            dv = vv - vv.mean()
            di = ii - ii.mean()
            rows.append(dict(f=f_est, ok=ok, f_lp=f_lp, ok_lp=ok_lp, thd=thd, thdi=thdi,
                             fcv=np.max(np.abs(dv)) / np.sqrt(np.mean(dv * dv)),
                             fci=np.max(np.abs(di)) / np.sqrt(np.mean(di * di)),
                             i1_noise=h50[0], i_groups=h50[1:], v1_noise=v50[0],
                             v_groups=v50[1:]))
        bf, bthd, bthdi, bfl, bcounts = board(tag)
        out[key] = dict(desc=desc, ch=res_ch, rows=rows, board=(bf, bthd, bthdi, bfl, bcounts),
                        n=len(ch0))
    return out


def report(out):
    print("## Ruido que ve el ADC (residuo después de la fundamental y 40 armónicos), en cuentas")
    print("| Caso | Montaje | Canal | f ajustada (Hz) | Media | Fundamental, pico | THD del ajuste | σ | σ robusta | pp | curtosis | > 6σ | máx/σ | planitud | 5–500 Hz |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for key, d in out.items():
        for name, c in d["ch"].items():
            f = f"{c['f']:.3f}" if c["f"] else "—"
            thd = f"{c['thd_fit'] * 100:.2f} %" if c["thd_fit"] is not None else "—"
            print(f"| {key} | {d['desc']} | {name} | {f} | {c['dc']:.1f} | {c['a1']:.1f} | {thd} | "
                  f"{c['sigma']:.2f} | {c['mad']:.2f} | {c['pp']:.0f} | {c['kurt']:.1f} | {c['n6']} | "
                  f"{c['maxz']:.1f} | {c['flat']:.2f} | {c['low'] * 100:.0f} % |")
    print()
    print("Tonos más altos del residuo (Hz, veces el piso):")
    for key, d in out.items():
        for name, c in d["ch"].items():
            print(f"  {key} {name}: {c['tones']}")
    print()
    print("## Réplica del firmware por ventana de 2000 muestras, contra la placa")
    print("| Caso | Ventanas | f hoy: en 49,9–50,1 | en 30–100 | mediana | regularidad 5 %: válidas | válidas con error > 0,05 Hz | pasabajos 150 Hz + regularidad: válidas | error máx. | THDu mediana | FC V mediana | FC I mediana | Placa: f en 30–100 | Placa: f mediana | Placa: THDu mediana | Placa: banderas |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for key, d in out.items():
        rows = d["rows"]
        f = np.array([r["f"] for r in rows])
        ok = np.array([r["ok"] for r in rows])
        flp = np.array([r["f_lp"] for r in rows])
        oklp = np.array([r["ok_lp"] for r in rows])
        nominal = d["ch"]["V/CH0"]["f"] or 50.0
        bad_ok = np.sum(ok & (np.abs(f - nominal) > 0.05))
        err_lp = np.max(np.abs(flp[oklp] - nominal)) if oklp.any() else float("nan")
        thd = [r["thd"] for r in rows if r["thd"] is not None]
        fcv = np.median([r["fcv"] for r in rows])
        fci = np.median([r["fci"] for r in rows])
        bf, bthd, bthdi, bfl, bcounts = d["board"]
        bvalid = (bf >= 30) & (bf <= 100)
        bthd_valid = bthd[((bfl >> 5) & 1) == 0]
        flags = ", ".join(f"{k} {v}" for k, v in bcounts.items() if v)
        print(f"| {key} | {len(rows)} | {np.mean(np.abs(f - 50) <= 0.1) * 100:.0f} % | "
              f"{np.mean((f >= 30) & (f <= 100)) * 100:.0f} % | {np.median(f):.2f} | "
              f"{np.mean(ok) * 100:.0f} % | {bad_ok} | {np.mean(oklp) * 100:.0f} % | {err_lp:.3f} | "
              f"{(np.median(thd) * 100 if thd else float('nan')):.2f} % | {fcv:.2f} | {fci:.2f} | "
              f"{np.mean(bvalid) * 100:.0f} % de {len(bf)} | {np.median(bf):.2f} | "
              f"{(np.median(bthd_valid) * 100 if len(bthd_valid) else float('nan')):.2f} % | {flags or '—'} |")
    print()
    a = out["A"]["rows"]
    i1 = np.array([r["i1_noise"] for r in a])
    v1 = np.array([r["v1_noise"] for r in a])
    ig = np.concatenate([r["i_groups"] for r in a])
    vg = np.concatenate([r["v_groups"] for r in a])
    print("## Caso A, sin señal: la «fundamental» de 50 Hz que da el ruido, por ventana (pico, en V del pin)")
    for name, arr, grp in (("I/CH1", i1, ig), ("V/CH0", v1, vg)):
        print(f"  {name}: mediana {np.median(arr) * 1e3:.2f} mV, p99 {np.percentile(arr, 99) * 1e3:.2f} mV, "
              f"máx {arr.max() * 1e3:.2f} mV en {len(arr)} ventanas; ruido por grupo de armónico: "
              f"mediana {np.median(grp) * 1e3:.2f} mV, rms {np.sqrt(np.mean(grp ** 2)) * 1e3:.2f} mV; "
              f"en fracción del fondo de escala (1,65 V de pico): máx {arr.max() / 1.65 * 100:.3f} %")
    ra = out["A"]["ch"]["V/CH0"]["resid"]
    rb = out["A"]["ch"]["I/CH1"]["resid"]
    print(f"  correlación del ruido entre V/CH0 e I/CH1 en A: {np.corrcoef(ra, rb)[0, 1]:.3f}")
    for key in ("D1", "G", "F1"):
        ra = out[key]["ch"]["V/CH0"]["resid"]
        rb = out[key]["ch"]["I/CH1"]["resid"]
        print(f"  correlación del ruido entre canales en {key}: {np.corrcoef(ra, rb)[0, 1]:.3f}")


if __name__ == "__main__":
    report(main())
