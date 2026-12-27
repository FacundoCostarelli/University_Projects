"""Verifica el umbral de sobre-rango ventana por ventana, sin generador.

Es la cuenta del B10 en casa de la hoja de pruebas pendientes
(docs/testing/2026-11-28-hoja-pruebas-pendientes.md). Lee el _power.csv de
acquire_signals.py y compara, en cada ventana, la bandera
VOLTAGE_OVER_RANGE (bit 12) con el RMS de alterna de V que mandó la placa.

El umbral es el de range_selector_is_over_range_calibrated() con la
calibración nominal, que es la que usa el firmware mientras el registro de
calibración está vacío: 0,95 · V_FS / √2, con el reposo en 1,65 V. En el
rango de 10 V son 6,7175 V, los 6,72 V de la hoja del laboratorio.

Uso, desde esta carpeta:

    python -X utf8 verificar_sobre_rango.py <captura>

<captura> es la ruta del _power.csv, o la misma ruta sin el _power.csv
final.

English: checks the over-range threshold window by window, without a generator. It
compares the VOLTAGE_OVER_RANGE flag (bit 12) in _power.csv with the AC RMS of V.
Threshold with nominal calibration: 0.95 · V_FS / √2. Usage, from this folder:

    python -X utf8 verificar_sobre_rango.py <capture>
"""
import csv
import math
import os
import sys

SUFIJO = "_power.csv"
FONDO_DE_ESCALA = {1: 0.10, 2: 1.0, 3: 10.0, 4: 100.0, 5: 400.0}   # V de pico, range_selector.h / peak V
NOMBRE_RANGO = {1: "0,1 V", 2: "1 V", 3: "10 V", 4: "100 V", 5: "220 V"}
FRACCION = 0.95            # RANGE_OVER_RANGE_FRACTION
BIT_V_CLIP = 1 << 0        # MEAS_FLAG_VOLTAGE_CLIPPED
BIT_RANGO_INESTABLE = 1 << 11
BIT_SOBRE_RANGO = 1 << 12  # MEAS_FLAG_VOLTAGE_OVER_RANGE
BORDE_V = 1e-3             # ventanas a menos de 1 mV del umbral: redondeo, no se cuentan / windows within 1 mV of the threshold: rounding, not counted
MOSTRAR = 5


def umbral(rango):
    return FRACCION * FONDO_DE_ESCALA[rango] / math.sqrt(2.0)


def main(ruta):
    if not ruta.endswith(SUFIJO):
        ruta += SUFIJO
    if not os.path.isfile(ruta):
        raise SystemExit(f"No existe {ruta}")
    with open(ruta, encoding="utf-8") as archivo:
        filas = list(csv.DictReader(archivo))

    por_rango = {}
    excluidas = 0
    for fila in filas:
        banderas = int(fila["flags"])
        rango = int(fila["voltage_range_id"])
        if rango not in FONDO_DE_ESCALA or banderas & BIT_RANGO_INESTABLE:
            excluidas += 1
            continue
        v = float(fila["voltage_ac_rms_v"])
        por_rango.setdefault(rango, []).append(
            (int(fila["sequence"]), v, bool(banderas & BIT_SOBRE_RANGO), bool(banderas & BIT_V_CLIP)))

    print(f"Captura: {os.path.basename(ruta)}")
    print(f"Ventanas: {len(filas)}; sin contar, por posición inválida o RANGE_UNSTABLE: {excluidas}")
    sin_diferencias = True
    for rango, ventanas in sorted(por_rango.items()):
        u = umbral(rango)
        sobre = [w for w in ventanas if w[2]]
        arriba = [w for w in ventanas if w[1] >= u + BORDE_V]
        borde = [w for w in ventanas if abs(w[1] - u) < BORDE_V]
        falta = [w for w in ventanas if w[1] >= u + BORDE_V and not w[2]]
        sobra = [w for w in ventanas if w[1] < u - BORDE_V and w[2]]
        recorte = [w for w in ventanas if w[3]]
        print()
        print(f"## Rango de {NOMBRE_RANGO[rango]}: umbral {u:.4f} V")
        print(f"- ventanas: {len(ventanas)}; V de {min(w[1] for w in ventanas):.3f} "
              f"a {max(w[1] for w in ventanas):.3f} V")
        print(f"- con VOLTAGE_OVER_RANGE: {len(sobre)}; con V sobre el umbral: {len(arriba)}; "
              f"a menos de 1 mV del umbral, sin contar: {len(borde)}")
        print(f"- con VOLTAGE_CLIPPED (CLP): {len(recorte)}")
        print(f"- V sobre el umbral sin la bandera: {len(falta)}")
        for w in falta[:MOSTRAR]:
            print(f"    secuencia {w[0]}: V = {w[1]:.4f} V")
        print(f"- bandera con V debajo del umbral: {len(sobra)}")
        for w in sobra[:MOSTRAR]:
            print(f"    secuencia {w[0]}: V = {w[1]:.4f} V")
        if falta or sobra:
            sin_diferencias = False
    print()
    if sin_diferencias:
        print("Resultado: la bandera coincide con «V llega al umbral» en todas las ventanas contadas.")
    else:
        print("Resultado: hay ventanas en que la bandera no coincide con el umbral; ver arriba.")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])
