"""Compara el ruido que ve el ADC entre capturas de acquire_signals.py.

Es la cuenta de la prueba del filtro RC en A0 y A1 de la hoja de pruebas
pendientes (docs/testing/2026-11-28-hoja-pruebas-pendientes.md): el caso A
del §10 (la AFE alimentada, sin señal) antes y después del RC.

Usa las definiciones de analisis_s10.py y de la tabla del §8.1 del registro
del 19/11:

- el residuo es lo que queda después de ajustar la continua, la fundamental
  (o el zumbido de 50 Hz, si no hay señal) y 40 armónicos;
- la σ robusta es 1,4826 veces la mediana del desvío absoluto del residuo,
  y no la mueven las ráfagas de la pantalla;
- los picos son las muestras del residuo a más de 6 σ robustas.

Uso, desde esta carpeta:

    python -X utf8 comparar_ruido.py <captura> [<captura> ...]

Cada <captura> es la ruta de un _samples.csv de acquire_signals.py, o la
misma ruta sin el _samples.csv final. La primera es la referencia: para las
demás se imprime el cociente de su σ contra la de la primera.

English: compares the ADC noise between acquire_signals.py captures, for example
before and after the RC filter on A0 and A1. The residual is what remains after
fitting DC, the fundamental and 40 harmonics; robust σ is 1.4826 times the median
absolute deviation; spikes exceed 6 robust σ. Usage, from this folder:

    python -X utf8 comparar_ruido.py <capture> [<capture> ...]

The first capture is the reference for the σ ratios.
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analisis_s10 as base  # noqa: E402  (las mismas definiciones del 19/11) / same definitions as 19/11

SUFIJO = "_samples.csv"
UMBRAL_SENAL = 200        # el de analisis_s10.py: pico sobre la mediana del espectro / same as analisis_s10.py: peak over the spectrum median
PICO_SIGMAS = 6
MAD_A_SIGMA = 1.4826


def cargar(ruta):
    """Devuelve el nombre de la captura y las cuentas de CH0 y CH1.

    Returns the capture name and the CH0 and CH1 counts.
    """
    if not ruta.endswith(SUFIJO):
        ruta += SUFIJO
    if not os.path.isfile(ruta):
        raise SystemExit(f"No existe {ruta}")
    datos = np.loadtxt(ruta, delimiter=",", skiprows=1, usecols=(0, 2, 3))
    indices = datos[:, 0].astype(np.int64)
    if not np.all(np.diff(indices) == 1):
        raise SystemExit(f"{ruta}: hay muestras salteadas (Gaps distinto de 0); repetir la captura")
    return os.path.basename(ruta)[: -len(SUFIJO)], datos[:, 1], datos[:, 2]


def ruido(x):
    """Métricas del residuo de un canal, en cuentas.

    Residual metrics of one channel, in counts.
    """
    f0, relacion = base.coarse_f(x)
    hay_senal = relacion > UMBRAL_SENAL
    f_ajuste = base.refine_f(x, f0) if hay_senal else 50.0
    residuo, amplitudes, continua = base.fit(x, f_ajuste)
    robusta = MAD_A_SIGMA * np.median(np.abs(residuo - np.median(residuo)))
    return dict(
        media=continua,
        fundamental=amplitudes[0] if hay_senal else None,
        robusta=robusta,
        total=residuo.std(),
        pp=residuo.max() - residuo.min(),
        picos=int(np.sum(np.abs(residuo) > PICO_SIGMAS * robusta)),
        residuo=residuo,
    )


def main(rutas):
    capturas = []
    for ruta in rutas:
        nombre, ch0, ch1 = cargar(ruta)
        capturas.append((nombre, len(ch0), ruido(ch0), ruido(ch1)))

    print("## Ruido en cuentas del ADC (una cuenta son 0,81 mV con 3,3 V)")
    print()
    print("| # | Captura | Canal | Muestras | Media | Fundamental, pico | σ robusta | σ total | Pico a pico | Picos > 6 σ | Correlación entre canales |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for numero, (nombre, n, v, i) in enumerate(capturas, start=1):
        correlacion = np.corrcoef(v["residuo"], i["residuo"])[0, 1]
        for canal, c in (("V/CH0", v), ("I/CH1", i)):
            fundamental = f"{c['fundamental']:.1f}" if c["fundamental"] is not None else "—"
            print(f"| {numero} | {nombre} | {canal} | {n} | {c['media']:.1f} | {fundamental} | "
                  f"{c['robusta']:.2f} | {c['total']:.2f} | {c['pp']:.0f} | {c['picos']} | "
                  f"{correlacion:.2f} |")
    if len(capturas) < 2:
        return

    referencia = capturas[0]
    print()
    print(f"## Contra la captura 1 ({referencia[0]})")
    print()
    print("| # | Canal | σ robusta: cociente | σ total: cociente | Media: diferencia, en cuentas |")
    print("|---|---|---|---|---|")
    for numero, (nombre, n, v, i) in enumerate(capturas[1:], start=2):
        for canal, c, r in (("V/CH0", v, referencia[2]), ("I/CH1", i, referencia[3])):
            print(f"| {numero} | {canal} | {c['robusta'] / r['robusta']:.2f} | "
                  f"{c['total'] / r['total']:.2f} | {c['media'] - r['media']:+.1f} |")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
