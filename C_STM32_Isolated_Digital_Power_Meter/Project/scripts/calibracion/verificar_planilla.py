"""ESP: Recalcula la planilla de calibración y busca errores de fórmula.

Uso, desde la raíz del repositorio:

    python -X utf8 scripts/calibracion/verificar_planilla.py [--con-datos]

Sin argumentos recalcula la planilla generada, vacía. Con --con-datos carga
datos de prueba en una copia temporal (nunca en la planilla versionada),
la recalcula y compara tres valores con la cuenta hecha a mano en Python.

Requiere openpyxl y formulas (un motor de cálculo de Excel en Python), porque
LibreOffice no está en todas las PC.
ENG: Recalculates the calibration spreadsheet and looks for formula errors.
Run it from the repository root: python -X utf8 scripts/calibracion/verificar_planilla.py
[--con-datos]
Without arguments it recalculates the empty spreadsheet. With --con-datos it loads test data into a
temporary copy, recalculates it and compares three values with the calculation done in Python. It
needs openpyxl and formulas (an Excel engine in Python).
"""
import argparse
import math
import os
import shutil
import statistics
import sys
import tempfile

import formulas
from openpyxl import load_workbook

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import generar_planilla as gen  # noqa: E402

ERRORES = ("#DIV/0!", "#VALUE!", "#NAME?", "#N/A", "#NUM!", "#REF!", "#NULL!")


def recalcular(ruta):
    modelo = formulas.ExcelModel().loads(ruta).finish()
    resultado = modelo.calculate()
    valores = {}
    for clave, valor in resultado.items():
        dato = getattr(valor, "value", valor)
        try:
            dato = dato[0][0]
        except (TypeError, IndexError, KeyError):
            pass
        valores[clave.upper().replace("'", "")] = dato
    return valores


def leer(valores, hoja, celda):
    nombre = os.path.basename(RUTA_ACTUAL).upper()
    return valores.get(f"[{nombre}]{hoja.upper()}!{celda.upper()}")


def errores(valores):
    return sorted(k for k, v in valores.items() if isinstance(v, str) and v in ERRORES
                  or type(v).__name__ in ("XlError",) or str(v).startswith("#"))


def cargar_datos(ruta):
    """ESP: Datos de prueba: 10 V completo, Corriente ×13,5 completo, Fase A y una carga.
    ENG: Test data: complete 10 V, complete ×13.5 current, Phase A and one load.
    """
    wb = load_workbook(ruta)
    t = wb["Tensión"]
    inicio = 14 + 2 * 15  # ESP: la escala de 10 V es la tercera # ENG: the 10 V range is the third one
    ganancia = 0.93
    for k in range(15):
        r = inicio + k
        frac = dict(gen.PUNTOS_V)[t[f"B{r}"].value]
        rep = t[f"E{r}"].value
        ref = frac * 10 / math.sqrt(2) * (1 + 0.0004 * (rep - 2))
        t[f"G{r}"] = round(ref, 4)
        t[f"I{r}"] = round(ref * ganancia + 0.0007 * (rep - 2), 4)
        t[f"H{r}"] = t[f"I{r}"].value
    c = wb["Corriente"]
    for k in range(18):
        r = 12 + k
        amperes, rep = c[f"C{r}"].value, c[f"D{r}"].value
        c[f"G{r}"] = 10
        c[f"H{r}"] = round(amperes * 10 * (1 + 0.001 * (rep - 2)), 3)
        c[f"L{r}"] = round(amperes * 0.13 * (1 + 0.002 * (rep - 2)), 5)
        c[f"K{r}"] = c[f"L{r}"].value
    f = wb["Fase A"]
    for k, d in enumerate((141.0, 143.5, 142.2, 140.9, 142.8)):
        f[f"C{6 + k}"] = d
    p = wb["Potencia"]
    for k in range(3):
        r = 14 + k
        valores = dict(D=221.0, E=4.50, F=994.5, G=994.6, H=5.0, I=1.000, J=1.000, K=50.0,
                       N=220.8 + 0.1 * k, O=4.51, P=995.8 + 0.6 * k, Q=995.9, R=4.0, S=0.999,
                       T=1.000, U="ind", V=50.0)
        for col, v in valores.items():
            p[f"{col}{r}"] = v
    wb.save(ruta)
    return inicio


def main():
    global RUTA_ACTUAL
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--con-datos", action="store_true")
    args = parser.parse_args()
    tmp = tempfile.mkdtemp()
    RUTA_ACTUAL = os.path.join(tmp, "planilla_prueba.xlsx")
    gen.construir().save(RUTA_ACTUAL)
    inicio = cargar_datos(RUTA_ACTUAL) if args.con_datos else None
    valores = recalcular(RUTA_ACTUAL)
    malos = errores(valores)
    print(f"Celdas recalculadas: {len(valores)}; con error de fórmula: {len(malos)}")
    for k in malos[:30]:
        print("  ", k, valores[k])
    if not args.con_datos:
        shutil.rmtree(tmp, ignore_errors=True)
        return 1 if malos else 0

    # ESP: 1) Tensión, primera repetición de P4 de 10 V: E_n contra la cuenta a mano,
    #    con los parámetros leídos de la planilla
    # ENG: 1) Voltage, first repetition of P4 at 10 V: E_n against the hand calculation, with the
    # parameters read from the spreadsheet
    r = inicio + 12
    wb = load_workbook(RUTA_ACTUAL)
    t, par = wb["Tensión"], wb["Parámetros incertidumbre"]

    def p(clave):
        return par[f"C{gen.FILA[clave]}"].value or 0.0
    filas = [r, r + 1, r + 2]
    h = [t[f"H{x}"].value for x in filas]
    g, i = t[f"G{r}"].value, t[f"I{r}"].value
    s3 = math.sqrt(3)
    u_a = statistics.stdev(h) / s3
    u_rel = math.sqrt((p("lin_k3") / s3) ** 2 + (p("dk3") * p("dT") / s3) ** 2
                      + (p("tcr") * math.sqrt(p("n_res")) * p("dT") * 1e-4 / s3) ** 2
                      + (p("tc_r10") * p("w_r10") * p("dT") * 1e-4 / s3) ** 2
                      + (p("est_r10") * p("w_r10") / s3) ** 2 + (p("dvdda") / s3) ** 2
                      + p("ucal_v") ** 2 + (p("frec") / s3) ** 2) / 100
    inl = (p("inl") / s3) / (i / (10 / 1.65) * math.sqrt(2) * p("nfs") / p("vref_fw"))
    res = 0.001 if abs(h[0]) < 10 else 0.01
    u_b = math.sqrt((u_rel * h[0]) ** 2 + (inl * h[0]) ** 2 + (res / (2 * s3)) ** 2)
    assert t[f"F{r}"].value == "Fluke"
    u_ref = p("fl_v_pct") / 100 * p("fl_vnom") / s3
    u_c = math.sqrt(u_a ** 2 + u_b ** 2)
    nu = min(p("nu_max"), u_c ** 4 / (u_a ** 4 / 2))
    from scipy.stats import t as student
    k = student.ppf(1 - p("alpha") / 2, int(nu))
    e_n = (h[0] - g) / math.sqrt((k * u_c) ** 2 + (p("k_ref") * u_ref) ** 2)
    calc = leer(valores, "Tensión", f"Z{r}")
    print(f"Tensión Z{r} (E_n): planilla {float(calc):.6f}, a mano {e_n:.6f}")

    # ESP: 2) Resumen, pendiente del ajuste de 10 V
    # ENG: 2) Summary, slope of the 10 V fit
    gs = [t[f"G{x}"].value for x in range(inicio + 3, inicio + 15)]
    xs = [t[f"I{x}"].value for x in range(inicio + 3, inicio + 15)]
    mx, my = statistics.mean(xs), statistics.mean(gs)
    m = sum((a - mx) * (b - my) for a, b in zip(xs, gs)) / sum((a - mx) ** 2 for a in xs)
    print(f"Resumen C8 (pendiente de 10 V): planilla {float(leer(valores, 'Resumen', 'C8')):.6f}, "
          f"a mano {m:.6f}")

    # ESP: 3) Fase A: u de la media de 220 V
    # ENG: 3) Phase A: u of the 220 V mean
    d = [141.0, 143.5, 142.2, 140.9, 142.8]
    print(f"Fase A L6: planilla {float(leer(valores, 'Fase A', 'L6')):.4f}, "
          f"a mano {statistics.stdev(d) / math.sqrt(5):.4f}")
    shutil.rmtree(tmp, ignore_errors=True)
    return 1 if malos else 0


if __name__ == "__main__":
    sys.exit(main())
