"""ESP: Genera la planilla de calibración del vatímetro contra el Fluke 435-II.

Uso, desde la raíz del repositorio:

    python -X utf8 scripts/calibracion/generar_planilla.py [--salida RUTA]

Por defecto escribe
docs/calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx.
Requiere openpyxl.

Convenciones de la planilla:

- Arial en todas las celdas;
- amarillo con texto azul: datos a completar;
- gris: fórmulas, que no se tocan;
- una fila de ejemplo por hoja, en gris y cursiva, fuera de los rangos del
  resumen;
- «Sí» y «No» con formato condicional.

Todas las cuentas son fórmulas de Excel, sin funciones de Excel 365 (nada de
XLOOKUP, LET ni FILTER). El presupuesto de incertidumbre y sus fuentes están
en docs/calibration/revision-incertidumbre-primera-entrega.md.

La planilla se reconstruyó el 28/11/2026 desde la descripción de la planilla
anterior, que no estaba en el repositorio. La escala de 380 V (borne 2 de
J18) no está: R15 no está montada.
ENG: Generates the calibration spreadsheet of the power meter against the Fluke 435-II.
Run it from the repository root: python -X utf8 scripts/calibracion/generar_planilla.py [--salida
PATH]
The default output is docs/calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx. It
needs openpyxl.
Yellow cells with blue text are data to fill in, grey ones are formulas, and each sheet has an
example row in grey italics outside the summary ranges. All the calculations are plain Excel
formulas, without Excel 365 functions. The uncertainty budget is in
docs/calibration/revision-incertidumbre-primera-entrega.md. The 380 V range is not included: R15 is
not mounted.
"""
import argparse
import os

from openpyxl import Workbook
from openpyxl.formatting.rule import CellIsRule
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter
from openpyxl.worksheet.datavalidation import DataValidation

RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SALIDA = os.path.join(RAIZ, "docs", "calibration", "planillas",
                      "planilla-calibracion-vatimetro-fluke-435II.xlsx")

HOJA_PAR = "Parámetros incertidumbre"
FUENTE = "Arial"
AMARILLO = PatternFill("solid", fgColor="FFF2CC")
GRIS = PatternFill("solid", fgColor="E7E6E6")
ENCABEZADO = PatternFill("solid", fgColor="BDD7EE")
VERDE = PatternFill("solid", fgColor="C6EFCE")
ROJO = PatternFill("solid", fgColor="FFC7CE")
BORDE = Border(*(Side(style="thin", color="A6A6A6"),) * 4)

ESCALAS = [  # ESP: nombre, V_FS de pico (netlist de la R01), borne y llave # ENG: name, peak V_FS (netlist of R01), terminal and switch
    ("0,1 V", 0.1, "J18.6 (Vin_0.1V), D2"),
    ("1 V", 1.0, "J18.5 (Vin_1V), D4"),
    ("10 V", 10.0, "J18.4 (Vin_10V), D5"),
    ("100 V", 100.0, "J18.3 (Vin_100V), D6"),
]
PUNTOS_V = [("P0", 0.0), ("P1", 0.25), ("P2", 0.5), ("P3", 0.75), ("P4", 1.0)]
UMBRAL_FLUKE_V = 5.0   # ESP: desde acá el Fluke (V_nom = 50 V) es mejor que el UT-61E # ENG: from here on the Fluke (V_nom = 50 V) is better than the UT-61E
REPETICIONES = 3
CORRIENTE = [  # ESP: bloque, espiras por la SCT por defecto, puntos (nombre, A·vuelta) # ENG: block, default turns through the CT, points (name, A·turn)
    ("×13,5", 1, [("P1", 0.5), ("P2", 1), ("P3", 2), ("P4", 4), ("P5", 6), ("P6", 8)]),
    ("×1", 10, [("P0", 0), ("P1", 10), ("P2", 25), ("P3", 50), ("P4", 75), ("P5", 100)]),
]
CARGAS = ["FP 1", "FP 0,8", "FP 0,5"]
ESCALAS_P = ["100 V"]
ESCALA_FASE = "100 V"

FLUKE = "Fluke 430 Series II, docs/datasheets/Fluke_430-II_Series_Datasheet.pdf"
UT61 = "UNI-T UT61, docs/datasheets/UNI-T_UT61A-E_Manual_EN.pdf, p. 48 (UT61E, 45 Hz a 1 kHz)"
R3 = "SQRT(3)"

# ESP: Parámetros: clave, nombre, símbolo, valor, unidad, distribución, divisor, fuente, estado.
# Una tupla de un solo elemento es el título de una sección.
# ENG: Parameters: key, name, symbol, value, unit, distribution, divisor, source, state. A tuple
# with one element is the title of a section.
PARAMETROS = [
    ("Referencia: Fluke 435-II",),
    ("fl_v_pct", "Fluke: exactitud en tensión", "a_V,F", 0.1, "% de V_nom", "rectangular", R3,
     f"{FLUKE}, p. 5: ±0,1 % de la tensión nominal; nota ****, p. 9: con V_nom de 50 a 500 V",
     "dato"),
    ("fl_vnom", "Fluke: tensión nominal configurada", "V_nom", 50, "V", "—", None,
     "Configuración del Fluke: 50 V es la menor con la que vale el ±0,1 %", "dato de la visita"),
    ("fl_i_pct", "Fluke: exactitud en corriente, sin la pinza", "a_I,F", 0.5, "% de la lectura",
     "rectangular", R3, f"{FLUKE}, p. 5: i430-Flex 10x, ±0,5 % ±5 cuentas", "dato"),
    ("fl_i_cnt", "Fluke: cuentas en corriente", "n_I,F", 5, "cuentas", "rectangular", None,
     f"{FLUKE}, p. 5", "dato"),
    ("fl_i_res", "Fluke: resolución de corriente (i430-Flex 10x)", "r_I,F", 0.1, "A", "—", None,
     f"{FLUKE}, p. 5: 0,5 A a 600 A, 0,1 A", "dato"),
    ("fl_i_min", "Fluke: corriente mínima (i430-Flex 10x)", "I_min,F", 0.5, "A", "—", None,
     f"{FLUKE}, p. 5", "dato"),
    ("fl_i_max", "Fluke: corriente máxima (i430-Flex 10x)", "I_max,F", 600, "A", "—", None,
     f"{FLUKE}, p. 5", "dato"),
    ("fl_pz_lin", "Pinza i430-Flex: corriente desde la que vale la linealidad", "I_lin,F", 60, "A",
     "—", None, f"{FLUKE}, p. 10: linealidad ±0,2 % del 10 al 100 % del rango (600 A)", "dato"),
    ("fl_pz_pct", "Pinza i430-Flex: exactitud", "a_pinza,F", 1, "% de la lectura", "rectangular",
     R3, f"{FLUKE}, p. 10: ±1 % de la lectura a 25 °C y 50 Hz", "dato"),
    ("fl_pz_pos", "Pinza i430-Flex: sensibilidad a la posición", "a_pos,F", 2, "% de la lectura",
     "rectangular", R3, f"{FLUKE}, p. 10: ±2 % de la lectura, máximo", "dato; centrar el conductor"),
    ("fl_pz_fase", "Pinza i430-Flex: error de fase", "φ_pinza,F", 1, "°", "rectangular", R3,
     f"{FLUKE}, p. 10: ±1° de 45 a 65 Hz", "dato"),
    ("fl_p_pct", "Fluke: exactitud en P, S y Q", "a_P,F", 1, "% de la lectura", "rectangular", R3,
     f"{FLUKE}, p. 5: ±1 % ±10 cuentas", "dato"),
    ("fl_p_cnt", "Fluke: cuentas en P", "n_P,F", 10, "cuentas", "rectangular", None,
     f"{FLUKE}, p. 5", "dato"),
    ("fl_p_res", "Fluke: resolución de P en el rango usado", "r_P,F", 0.1, "W", "—", None,
     f"{FLUKE}, p. 5: de 0,1 W a 1 MW según el rango", "a confirmar en la pantalla"),
    ("fl_fp_pct", "Fluke: exactitud en FP y DPF", "a_FP,F", 0.1, "% de la lectura", "rectangular",
     R3, f"{FLUKE}, p. 5: ±0,1 % en condiciones nominales de carga", "dato"),
    ("Referencia: multímetro UNI-T UT-61E (tensión alterna)",),
    ("ut_dig", "UT-61E: dígitos que se suman", "n_M", 10, "dígitos", "rectangular", None, UT61,
     "dato"),
    ("ut_r1_pct", "UT-61E, rango de 220 mV: exactitud", "a_M", 1.0, "% de la lectura",
     "rectangular", None, UT61, "dato"),
    ("ut_r1_res", "UT-61E, rango de 220 mV: resolución", "r_M", 0.00001, "V", "—", None, UT61,
     "dato"),
    ("ut_r2_pct", "UT-61E, rango de 2,2 V: exactitud", "a_M", 0.8, "% de la lectura",
     "rectangular", None, UT61, "dato"),
    ("ut_r2_res", "UT-61E, rango de 2,2 V: resolución", "r_M", 0.0001, "V", "—", None, UT61, "dato"),
    ("ut_r3_pct", "UT-61E, rango de 22 V: exactitud", "a_M", 0.8, "% de la lectura",
     "rectangular", None, UT61, "dato"),
    ("ut_r3_res", "UT-61E, rango de 22 V: resolución", "r_M", 0.001, "V", "—", None, UT61, "dato"),
    ("ut_r4_pct", "UT-61E, rango de 220 V: exactitud", "a_M", 0.8, "% de la lectura",
     "rectangular", None, UT61, "dato"),
    ("ut_r4_res", "UT-61E, rango de 220 V: resolución", "r_M", 0.01, "V", "—", None, UT61, "dato"),
    ("k_ref", "k de la referencia, para U_ref", "k_ref", 2, "—", "—", None, "GUM: U = k·u", "dato"),
    ("Vatímetro: tensión",),
    ("lin_k3", "No linealidad del IL300 (U3, IL300-D)", "lin_K3", 0.25, "%", "rectangular", R3,
     "Vishay IL300, 83622 Rev 2.8, p. 2: ΔK3 ±0,25 % (I_F de 2 a 10 mA); la hoja no da máximo",
     "típico usado como cota; la AN50 da ±0,01 % en servo"),
    ("dk3", "Deriva de K3 con la temperatura", "ΔK3/ΔT", 0.15, "%/°C", "rectangular", R3,
     "Vishay IL300, 83622 Rev 2.8, p. 2: ±0,15 %/°C máximo (±0,005 típico), de 0 a 75 °C", "dato"),
    ("dT", "ΔT entre la calibración y el uso", "ΔT", 5, "°C", "—", None,
     "Supuesto de la revisión", "a completar"),
    ("tcr", "TCR de las resistencias 0805", "TCR", 100, "ppm/°C", "rectangular", R3,
     "Valor de catálogo de película gruesa 0805; la hoja del fabricante no está en el repositorio",
     "a confirmar"),
    ("n_res", "Resistencias fijas que fijan la ganancia de tensión", "n_R", 6, "—", "—", None,
     "R4, la de la escala, R6, R9, R_F1 y R_G1, sin correlación (en 0,1 V son 4)", "dato"),
    ("tc_r10", "Coeficiente de temperatura de R10 (Bourns 3296W)", "TC_R10", 100, "ppm/°C",
     "rectangular", R3, "Bourns 3296, docs/datasheets/Bourns_3296_Datasheet.pdf, p. 1: ±100 ppm/°C",
     "dato"),
    ("est_r10", "Estabilidad del ajuste de R10 (Bourns 3296W)", "est_R10", 1, "% de R", "rectangular",
     R3, "Bourns 3296, p. 1: vibración 20 G y choque 100 G, 1 % TR", "dato; cota conservadora"),
    ("w_r10", "Peso de R10 en la ganancia: R10/(R9 + R10)", "w_R10", 0.38, "—", "—", None,
     "R9 = 8,2 kΩ (código 822) y R10 de unos 5 kΩ", "a confirmar con la posición de R10"),
    ("dvdda", "Deriva de VDDA entre la calibración y el uso", "dVDDA", None, "%", "rectangular", R3,
     "Medir el 3V3 en cada visita (Equipos)", "a completar"),
    ("inl", "INL del ADC", "INL", 3, "LSB", "rectangular", R3,
     "ST DS10693 Rev 11, tabla 76, p. 142: ±3 LSB máx. a 30 MHz (el ADC corre a 21 MHz)", "dato"),
    ("vref_fw", "Referencia del firmware para pasar de cuentas a volts", "V_ref,fw", 3.3, "V", "—",
     None, "docs/calibration/datos/README.md", "dato"),
    ("nfs", "Cuentas a fondo de escala del ADC", "N_FS", 4095, "cuentas", "—", None,
     "ADC de 12 bits", "dato"),
    ("frec", "Respuesta en frecuencia de 49,5 a 50,5 Hz", "frec", 0.001, "%", "rectangular", R3,
     "Sallen-Key (4,95 kHz, Q 0,73) y RC de 1,6 MHz: cálculo de la revisión", "dato"),
    ("ucal_v", "u relativa de la referencia en la calibración de tensión", "u_cal,V", 0.041, "%",
     "normal", None, "Fluke con V_nom = 50 V en el P4 de 100 V: 0,05 V/√3/70,7 V. Con el UT-61E, la suya",
     "a completar"),
    ("Vatímetro: corriente",),
    ("lin_sct", "No linealidad de la SCT013-100, o el residuo máximo del #9", "lin_SCT", 0.2, "%",
     "rectangular", R3,
     "docs/datasheets/YHDC_SCT013-100_salida-corriente_ALLDATASHEET.pdf: linealidad ≤ 0,2 %. "
     "La de salida en tensión es clase 1 (YHDC_SCT013_familia-salida-tension_poweruc.pdf)",
     "cota en el rango nominal; reemplazar por el residuo del #9"),
    ("n_res_i", "Resistencias fijas que fijan la ganancia de U11", "n_R,I", 2, "—", "—", None,
     "R_F2 y R_G2", "dato"),
    ("g_u11", "Ganancia de U11", "G_U11", 13.0, "V/V", "—", None,
     "docs/reports/Documentacion_Preliminar_PCB_R01.docx: Vout_ADC_1 = 13·V_SCT + 1,65 V",
     "a confirmar con M1"),
    ("s_sct", "Sensibilidad de la pinza", "S", 0.01, "V/A", "—", None,
     "YHDC SCT013-100: 100 A / 1 V", "dato"),
    ("ucal_i", "u relativa de la referencia en la calibración de corriente", "u_cal,I", 1.45, "%",
     "normal", None, "Fluke e i430-Flex con I_F = 80 A: (0,5 %+5 cuentas, 1 % y 2 %)/√3",
     "a completar"),
    ("Fase y potencia",),
    ("udt", "u(Δt) del retardo calibrado", "u(Δt)", None, "µs", "normal", None,
     "Hoja Fase A: σ/√n de las cinco capturas", "de los datos"),
    ("f", "Frecuencia", "f", 50, "Hz", "—", None, "Red", "dato"),
    ("dphi_sct", "Variación de fase de la SCT013-100 en el rango usado", "Δφ_SCT", None, "°",
     "rectangular", R3,
     "Ninguna de las dos hojas de YHDC la da. Clase 1 (IEC 61869-2): ±60′ en I_n y ±180′ al 5 %",
     "a medir en el #10, a varias corrientes"),
    ("r_fp", "Resolución del FP en la pantalla", "r_FP", 0.001, "—", "rectangular", "(2*SQRT(3))",
     "tft_pantallas.c: 3 decimales", "dato"),
    ("Cobertura y criterio",),
    ("alpha", "α para k (p = 95,45 %)", "α", 0.0455, "—", "—", None, "GUM G.3.4", "dato"),
    ("nu_max", "ν máximo para TINV", "ν_max", 10000, "—", "—", None, "Tipo B con ν = ∞", "dato"),
    ("en_crit", "Criterio de E_n", "|E_n| máx.", 1, "—", "—", None, "ISO/IEC 17043", "dato"),
    ("Combinados (fórmulas)",),
]
FILA = {}          # ESP: clave del parámetro -> fila # ENG: parameter key -> row
FILA_INICIAL = 5


def _asignar_filas():
    r = FILA_INICIAL
    for p in PARAMETROS:
        if len(p) > 1:
            FILA[p[0]] = r
        r += 1
    for clave in ("u_rv", "u_ri", "u_phi"):
        FILA[clave] = r
        r += 1


_asignar_filas()


def P(clave):
    """ESP: Referencia absoluta al valor de un parámetro.
    ENG: Absolute reference to the value of a parameter.
    """
    return f"'{HOJA_PAR}'!$C${FILA[clave]}"


def C(clave):
    """ESP: Celda del parámetro, para los textos.
    ENG: Cell of the parameter, for the texts.
    """
    return f"C{FILA[clave]}"


# ESP: ---------------------------------------------------------------- estilos
# ENG: styles

def fuente(negrita=False, cursiva=False, azul=False, tam=10):
    return Font(name=FUENTE, bold=negrita, italic=cursiva, size=tam,
                color="0000FF" if azul else "000000")


def celda(ws, ref, valor=None, tipo="texto", negrita=False, formato=None):
    """ESP: Escribe una celda con el estilo de su tipo.

    tipo: «dato» (amarillo, azul), «formula» (gris), «encabezado»,
    «ejemplo» (gris, cursiva) o «texto».
    ENG: Writes a cell with the style of its type: «dato» (data: yellow, blue), «formula» (grey),
    «encabezado» (header), «ejemplo» (example: grey, italics) or «texto» (text).
    """
    c = ws[ref]
    if valor is not None:
        c.value = valor
    if tipo == "dato":
        c.fill, c.font = AMARILLO, fuente(azul=True)
    elif tipo == "formula":
        c.fill, c.font = GRIS, fuente()
    elif tipo == "encabezado":
        c.fill, c.font = ENCABEZADO, fuente(negrita=True)
        c.alignment = Alignment(wrap_text=True, vertical="center", horizontal="center")
    elif tipo == "ejemplo":
        c.fill, c.font = GRIS, fuente(cursiva=True)
    else:
        c.font = fuente(negrita=negrita)
    if tipo in ("dato", "formula", "encabezado", "ejemplo"):
        c.border = BORDE
    if formato:
        c.number_format = formato
    return c


def titulo(ws, texto, nota=None):
    celda(ws, "A1", texto).font = fuente(negrita=True, tam=13)
    if nota:
        celda(ws, "A2", nota).font = fuente(cursiva=True)


def anchos(ws, anchos_por_columna):
    for col, ancho in anchos_por_columna.items():
        ws.column_dimensions[col].width = ancho


def si_no(ws, rango):
    ws.conditional_formatting.add(rango, CellIsRule(operator="equal", formula=['"Sí"'], fill=VERDE))
    ws.conditional_formatting.add(rango, CellIsRule(operator="equal", formula=['"No"'], fill=ROJO))


def fila(ws, r, columnas, ejemplo=False):
    """ESP: columnas: lista de (letra, valor, tipo, formato).
    ENG: columnas: list of (letter, value, type, format).
    """
    for letra, valor, tipo, formato in columnas:
        celda(ws, f"{letra}{r}", valor, "ejemplo" if ejemplo else tipo, formato=formato)


# ESP: --------------------------------------------------------- Instrucciones
# ENG: Instructions

def hoja_instrucciones(wb):
    ws = wb.active
    ws.title = "Instrucciones"
    titulo(ws, "Planilla de calibración del vatímetro contra el Fluke 435-II",
           "Generada por scripts/calibracion/generar_planilla.py. No editar la estructura a mano: "
           "cambiar el script y volver a generarla.")
    lineas = [
        ("Leyenda", True),
        ("Amarillo con texto azul: datos a completar.", False),
        ("Gris: fórmulas. No se tocan.", False),
        ("Gris en cursiva: fila de ejemplo. Está fuera de los rangos del resumen.", False),
        ("«Sí» en verde y «No» en rojo: cumple o no cumple el criterio.", False),
        ("", False),
        ("Escalas", True),
        ("Son cuatro: 0,1, 1, 10 y 100 V de pico. El borne 2 de J18 (380 V) está abierto: R15 no está montada.", False),
        ("La red de 220 V no entra en ninguna escala: se trabaja con el variac por debajo de 70 V eficaces, en la de 100 V.", False),
        ("", False),
        ("Cómo usar el Fluke 435-II", True),
        (f"Configurar V_nom = 50 V y 50 Hz. Con V_nom de 50 a 500 V la exactitud es ±0,1 % de V_nom ({C('fl_v_pct')} y {C('fl_vnom')}).", False),
        ("Debajo de 5 V la referencia es el UT-61E: el ±0,05 V del Fluke pesa más que su ±0,8 %.", False),
        ("Pinza i430-Flex en 10x: pasar N_F espiras para que la corriente del Fluke sea de 60 A o más, donde vale su linealidad, y centrar el conductor (±2 % por posición).", False),
        ("La referencia de corriente es I_F · N_V / N_F. Las puntas de tensión van en paralelo con la entrada de la AFE, en los bornes del separador.", False),
        ("Seguridad: docs/testing/2026-11-28-hoja-pruebas-pendientes.md, §4.2.", False),
        ("", False),
        ("Cómo cargar las capturas", True),
        ("Tensión, columna I: el promedio de voltage_ac_rms_v del _power.csv de acquire_signals.py, en V, con la conversión nominal.", False),
        ("Corriente, columna L: el promedio de current_ac_rms_a del _power.csv. Con la corriente en identidad son los volts del pin.", False),
        ("La pendiente del ajuste de la hoja Resumen, por la nominal V_FS/1,65, es el gain del JSON del registro (docs/calibration/datos/README.md).", False),
        ("", False),
        ("Incertidumbre: qué completar", True),
        (f"1. «{HOJA_PAR}»: las celdas amarillas con estado «a completar», «a confirmar» o «a medir».", False),
        (f"   - {C('fl_vnom')}: la V_nom que se configure en el Fluke; {C('fl_p_res')}: la resolución de P que muestre.", False),
        (f"   - {C('dT')}: ΔT entre la calibración y el uso; {C('dvdda')}: la deriva del 3V3 entre visitas (hoja Equipos).", False),
        (f"   - {C('tcr')}: el TCR de las resistencias 0805, si se encuentra la hoja; {C('w_r10')}: R10/(R9 + R10) cuando se sepa la posición de R10.", False),
        (f"   - {C('ucal_v')} y {C('ucal_i')}: la incertidumbre de la referencia con que se calibró cada canal.", False),
        (f"   - {C('lin_sct')}: después del #9, el residuo máximo relativo del ajuste de corriente.", False),
        (f"   - {C('g_u11')}: la ganancia de U11 que dé M1; {C('dphi_sct')}: la variación de fase de la pinza medida en el #10.", False),
        ("2. Una celda vacía cuenta como cero: ese aporte no está sumado.", False),
        ("3. En cada punto van tres repeticiones. u_A es la desviación de las tres dividida por raíz de 3.", False),
        ("4. k sale de los grados de libertad efectivos (Welch-Satterthwaite, GUM G.4): con mucho tipo A y n = 3, k llega a 4,53.", False),
        ("5. E_n = (x_vat − x_ref) / √(U_vat² + U_ref²). Cumple si |E_n| ≤ 1. Con el firmware sin calibrar mide el error de la conversión nominal, que es grande por diseño.", False),
        ("6. Presupuesto, fuentes y supuestos: docs/calibration/revision-incertidumbre-primera-entrega.md.", False),
    ]
    for i, (texto, negrita) in enumerate(lineas, start=4):
        celda(ws, f"A{i}", texto, negrita=negrita)
    base = 4 + len(lineas) + 1
    for k, (texto, tipo) in enumerate((("Dato a completar", "dato"), ("Fórmula", "formula"),
                                       ("Fila de ejemplo", "ejemplo"))):
        celda(ws, f"A{base + k}", texto, tipo)
    anchos(ws, {"A": 150})


# ESP: --------------------------------------------------------------- Equipos
# ENG: Equipment

def hoja_equipos(wb):
    ws = wb.create_sheet("Equipos")
    titulo(ws, "Equipos y condiciones, por visita")
    celda(ws, "A4", "Dato", "encabezado")
    for j, visita in enumerate(("Visita 1", "Visita 2", "Visita 3")):
        celda(ws, f"{get_column_letter(2 + j)}4", visita, "encabezado")
    datos = [
        "Fecha", "Lugar", "Operadores", "Fluke 435-II: número de serie",
        "Fluke 435-II: fecha de la última calibración", "Pinza del Fluke: modelo, rango y N_F",
        "Multímetro UT-61E: número de serie", "Multímetro: fecha de la última verificación",
        "Generador: marca, modelo y modo de carga", "Separador, variac y fusible: datos",
        "NUCLEO: puerto COM", "NUCLEO: 3V3 medido (V)", "AFE: posición de R10 y R8",
        "AFE: valor de R9 medido", "Pinza SCT013-100: ganancia de U11 (M1)",
        "Firmware: commit grabado", "Temperatura ambiente (°C)", "Observaciones",
    ]
    for i, texto in enumerate(datos, start=5):
        celda(ws, f"A{i}", texto, negrita=True)
        for j in range(3):
            celda(ws, f"{get_column_letter(2 + j)}{i}", None, "dato")
    anchos(ws, {"A": 44, "B": 28, "C": 28, "D": 28})


# ESP: ------------------------------------------------ Parámetros incertidumbre
# ENG: Uncertainty parameters

def hoja_parametros(wb):
    ws = wb.create_sheet(HOJA_PAR)
    titulo(ws, "Parámetros fijos del presupuesto de incertidumbre",
           "Fuentes: docs/calibration/revision-incertidumbre-primera-entrega.md. "
           "Una celda vacía cuenta como cero (aporte no sumado).")
    encabezados = ["Parámetro", "Símbolo", "Valor", "Unidad", "Distribución", "Divisor",
                   "u (misma unidad)", "Fuente", "Estado"]
    for j, texto in enumerate(encabezados):
        celda(ws, f"{get_column_letter(1 + j)}4", texto, "encabezado")
    r = FILA_INICIAL
    for p in PARAMETROS:
        if len(p) == 1:
            celda(ws, f"A{r}", p[0], negrita=True)
            r += 1
            continue
        clave, nombre, simbolo, valor, unidad, distrib, divisor, fuente_, estado = p
        celda(ws, f"A{r}", nombre)
        celda(ws, f"B{r}", simbolo)
        if clave == "udt":
            celda(ws, f"C{r}", "=IF('Fase A'!L6=\"\",0,'Fase A'!L6)", "formula", formato="0.00")
        else:
            celda(ws, f"C{r}", valor, "dato")
        celda(ws, f"D{r}", unidad)
        celda(ws, f"E{r}", distrib)
        if divisor:
            celda(ws, f"F{r}", f"={divisor}", "formula", formato="0.000")
            celda(ws, f"G{r}", f'=IF(C{r}="","",C{r}/F{r})', "formula", formato="0.0000")
        celda(ws, f"H{r}", fuente_)
        celda(ws, f"I{r}", estado)
        r += 1

    def c(clave):
        return f"C{FILA[clave]}"
    combinados = {
        "u_rv": ("u_r tensión, aporte fijo", "u_r,V",
                 f"=SQRT(({c('lin_k3')}/SQRT(3))^2+({c('dk3')}*{c('dT')}/SQRT(3))^2"
                 f"+({c('tcr')}*SQRT({c('n_res')})*{c('dT')}*1E-4/SQRT(3))^2"
                 f"+({c('tc_r10')}*{c('w_r10')}*{c('dT')}*1E-4/SQRT(3))^2"
                 f"+({c('est_r10')}*{c('w_r10')}/SQRT(3))^2+({c('dvdda')}/SQRT(3))^2"
                 f"+{c('ucal_v')}^2+({c('frec')}/SQRT(3))^2)", "%"),
        "u_ri": ("u_r corriente, aporte fijo", "u_r,I",
                 f"=SQRT(({c('lin_sct')}/SQRT(3))^2"
                 f"+({c('tcr')}*SQRT({c('n_res_i')})*{c('dT')}*1E-4/SQRT(3))^2"
                 f"+({c('dvdda')}/SQRT(3))^2+{c('ucal_i')}^2+({c('frec')}/SQRT(3))^2)", "%"),
        "u_phi": ("u(φ) entre canales", "u(φ)",
                  f"=SQRT((2*PI()*{c('f')}*{c('udt')}*1E-6)^2"
                  f"+({c('dphi_sct')}*PI()/180/SQRT(3))^2)", "rad"),
    }
    for clave, (nombre, simbolo, formula, unidad) in combinados.items():
        r = FILA[clave]
        celda(ws, f"A{r}", nombre)
        celda(ws, f"B{r}", simbolo)
        celda(ws, f"C{r}", formula, "formula", formato="0.0000")
        celda(ws, f"D{r}", unidad)
        celda(ws, f"H{r}", "GUM: suma cuadrática de los aportes de arriba, cada uno dividido por su divisor")
    anchos(ws, {"A": 56, "B": 12, "C": 11, "D": 15, "E": 12, "F": 9, "G": 14, "H": 95, "I": 40})
    ws.freeze_panes = "A5"


# ESP: ----------------------------------------------------------------- Tensión
# ENG: Voltage

def u_ref_ut61(r, col="G"):
    """ESP: u del UT-61E para la lectura de la celda col{r}, con el rango automático.
    ENG: u of the UT-61E for the reading in cell col{r}, with automatic range.
    """
    g = f"{col}{r}"

    def por_rango(sufijo):
        return (f"IF({g}<0.22,{P('ut_r1_' + sufijo)},IF({g}<2.2,{P('ut_r2_' + sufijo)},"
                f"IF({g}<22,{P('ut_r3_' + sufijo)},{P('ut_r4_' + sufijo)})))")
    return f"({por_rango('pct')}/100*{g}+{P('ut_dig')}*{por_rango('res')})/SQRT(3)"


def hoja_tension(wb):
    ws = wb.create_sheet("Tensión")
    titulo(ws, "Calibración del canal de tensión, por escala",
           "Protocolo: docs/calibration/protocolo-calibracion-canal-tension.md. "
           "4 escalas × 5 puntos × 3 repeticiones. La de 380 V no está montada.")
    for j, texto in enumerate(["Escala", "V_FS de pico (V)", "V_FS eficaz (V)", "Borne y llave"]):
        celda(ws, f"{'ABCD'[j]}4", texto, "encabezado")
    for i, (nombre, vfs, borne) in enumerate(ESCALAS, start=5):
        celda(ws, f"A{i}", nombre, negrita=True)
        celda(ws, f"B{i}", vfs, "dato")
        celda(ws, f"C{i}", f"=B{i}/SQRT(2)", "formula", formato="0.000")
        celda(ws, f"D{i}", borne)
    celda(ws, "F4", "Punto", "encabezado")
    celda(ws, "G4", "% del FS", "encabezado")
    for i, (punto, frac) in enumerate(PUNTOS_V, start=5):
        celda(ws, f"F{i}", punto, negrita=True)
        celda(ws, f"G{i}", frac, "dato", formato="0%")
    celda(ws, "H5", "Error relativo máx.", negrita=True)
    celda(ws, "I5", 0.005, "dato", formato="0.00%")
    celda(ws, "H7", "R² mín.", negrita=True)
    celda(ws, "I7", 0.9995, "dato", formato="0.0000")
    celda(ws, "H9", "Criterio |E_n|", negrita=True)
    celda(ws, "I9", f"={P('en_crit')}", "formula")
    celda(ws, "K4", "Divisor de J18 (netlist): 1, 1/10, 1/100 y 1/1000. El borne 2 está abierto (R15 sin montar).")
    celda(ws, "K5", "Instrumento por defecto: el Fluke (V_nom = 50 V) desde 5 V; debajo, el UT-61E.")

    encabezados = {
        "A": "Escala", "B": "Punto", "C": "% FS", "D": "V objetivo (V)", "E": "Repetición",
        "F": "Instrumento de referencia", "G": "V referencia (V)", "H": "V pantalla (V)",
        "I": "V captura (V)", "J": "Etiqueta", "K": "Error absoluto (V)", "L": "Error relativo",
        "M": "|Error|", "N": "Cumple", "O": "Observaciones", "P": "n", "Q": "s (V)",
        "R": "u_A (V)", "S": "u_B vatímetro (V)", "T": "u referencia (V)", "U": "u_c (V)",
        "V": "ν_eff", "W": "k", "X": "U vatímetro (V)", "Y": "U referencia (V)", "Z": "E_n",
        "AA": "|E_n|", "AB": "Cumple E_n", "AC": "V ajustada (V)", "AD": "Error del ajuste",
        "AE": "|Error del ajuste|", "AF": "Cumple el ajuste",
    }
    for letra, texto in encabezados.items():
        celda(ws, f"{letra}12", texto, "encabezado")

    def formulas(r, p0, p1, b0, b1):
        """ESP: Fórmulas de la fila r. p0..p1: filas del punto; b0..b1: filas del ajuste.
        ENG: Formulas of row r. p0..p1: rows of the point; b0..b1: rows of the fit.
        """
        esc = f"MATCH(A{r},$A$5:$A$8,0)"
        vfs = f"INDEX($B$5:$B$8,{esc})"
        inl = (f"IF(N(I{r})>0,({P('inl')}/SQRT(3))/(I{r}/({vfs}/1.65)*SQRT(2)"
               f"*{P('nfs')}/{P('vref_fw')}),0)")
        res = f"IF(ABS(H{r})<10,0.001,IF(ABS(H{r})<100,0.01,0.1))"
        hr, gr, ir = f"H{p0}:H{p1}", f"G{b0}:G{b1}", f"I{b0}:I{b1}"
        return [
            ("C", f"=INDEX($G$5:$G$9,MATCH(B{r},$F$5:$F$9,0))", "formula", "0%"),
            ("D", f"=C{r}*INDEX($C$5:$C$8,{esc})", "formula", "0.000"),
            ("K", f'=IF(OR(G{r}="",H{r}=""),"",H{r}-G{r})', "formula", "0.0000"),
            ("L", f'=IF(K{r}="","",IF(G{r}=0,"",K{r}/G{r}))', "formula", "0.00%"),
            ("M", f'=IF(L{r}="","",ABS(L{r}))', "formula", "0.00%"),
            ("N", f'=IF(M{r}="","",IF(M{r}<=$I$5,"Sí","No"))', "formula", None),
            ("P", f"=COUNT({hr})", "formula", "0"),
            ("Q", f'=IF(P{r}>1,STDEV({hr}),"")', "formula", "0.0000"),
            ("R", f"=IF(P{r}>1,Q{r}/SQRT(P{r}),0)", "formula", "0.0000"),
            ("S", f'=IF(H{r}="","",SQRT(({P("u_rv")}/100*H{r})^2+({inl}*H{r})^2'
                  f'+({res}/(2*SQRT(3)))^2))', "formula", "0.0000"),
            ("T", f'=IF(G{r}="","",IF(F{r}="Fluke",{P("fl_v_pct")}/100*{P("fl_vnom")}/SQRT(3),'
                  f'{u_ref_ut61(r)}))', "formula", "0.0000"),
            ("U", f'=IF(S{r}="","",SQRT(R{r}^2+S{r}^2))', "formula", "0.0000"),
            ("V", f'=IF(U{r}="","",IF(R{r}=0,{P("nu_max")},MIN({P("nu_max")},'
                  f'U{r}^4/(R{r}^4/(P{r}-1)))))', "formula", "0"),
            ("W", f'=IF(V{r}="","",TINV({P("alpha")},V{r}))', "formula", "0.00"),
            ("X", f'=IF(W{r}="","",W{r}*U{r})', "formula", "0.0000"),
            ("Y", f'=IF(T{r}="","",{P("k_ref")}*T{r})', "formula", "0.0000"),
            ("Z", f'=IF(OR(X{r}="",Y{r}="",K{r}=""),"",IF(SQRT(X{r}^2+Y{r}^2)=0,"",'
                  f'K{r}/SQRT(X{r}^2+Y{r}^2)))', "formula", "0.00"),
            ("AA", f'=IF(Z{r}="","",ABS(Z{r}))', "formula", "0.00"),
            ("AB", f'=IF(AA{r}="","",IF(AA{r}<=$I$9,"Sí","No"))', "formula", None),
            ("AC", f'=IF(OR(I{r}="",COUNT({gr})<2,COUNT({ir})<2),"",'
                   f'SLOPE({gr},{ir})*I{r}+INTERCEPT({gr},{ir}))', "formula", "0.0000"),
            ("AD", f'=IF(OR(AC{r}="",G{r}="",G{r}=0),"",(AC{r}-G{r})/G{r})', "formula", "0.00%"),
            ("AE", f'=IF(AD{r}="","",ABS(AD{r}))', "formula", "0.00%"),
            ("AF", f'=IF(AE{r}="","",IF(AE{r}<=$I$5,"Sí","No"))', "formula", None),
        ]

    ejemplo = [("A", "10 V", "dato", None), ("B", "P2", "dato", None), ("E", 1, "dato", None),
               ("F", "Multímetro", "dato", None), ("G", 3.512, "dato", None),
               ("H", 3.509, "dato", None), ("I", 3.509, "dato", None),
               ("J", "calib_v_10V_p2_r1", "dato", None), ("O", "Ejemplo, no medido", "dato", None)]
    fila(ws, 13, ejemplo + formulas(13, 13, 13, 13, 13), ejemplo=True)

    r = 14
    bloques = {}
    for nombre, vfs, _ in ESCALAS:
        inicio = r
        b0 = inicio + REPETICIONES  # ESP: P1..P4: el ajuste no usa P0 # ENG: P1..P4: the fit does not use P0
        b1 = inicio + REPETICIONES * len(PUNTOS_V) - 1
        for punto, frac in PUNTOS_V:
            p0, p1 = r, r + REPETICIONES - 1
            instrumento = "Fluke" if frac * vfs / 2 ** 0.5 >= UMBRAL_FLUKE_V else "Multímetro"
            for rep in range(1, REPETICIONES + 1):
                datos = [("A", nombre, "texto", None), ("B", punto, "texto", None),
                         ("E", rep, "texto", None), ("F", instrumento, "dato", None),
                         ("G", None, "dato", "0.0000"), ("H", None, "dato", "0.0000"),
                         ("I", None, "dato", "0.0000"), ("J", None, "dato", None),
                         ("O", None, "dato", None)]
                fila(ws, r, datos + formulas(r, p0, p1, b0, b1))
                r += 1
        bloques[nombre] = (inicio, r - 1, b0, b1)
    dv = DataValidation(type="list", formula1='"Fluke,Multímetro"', allow_blank=True)
    ws.add_data_validation(dv)
    dv.add(f"F13:F{r - 1}")
    for col in ("N", "AB", "AF"):
        si_no(ws, f"{col}13:{col}{r - 1}")
    anchos(ws, {get_column_letter(c): 12 for c in range(1, 33)})
    anchos(ws, {"D": 30, "F": 16, "J": 20, "K": 14, "O": 22})
    ws.freeze_panes = "C13"
    return bloques


# ESP: --------------------------------------------------------------- Corriente
# ENG: Current

def hoja_corriente(wb):
    ws = wb.create_sheet("Corriente")
    titulo(ws, "Calibración del canal de corriente (SCT013-100 y U11)",
           "Protocolo: docs/calibration/protocolo-calibracion-canal-corriente.md. "
           "El bloque lo decide M1: ×13,5 sin rework, ×1 con rework.")
    criterios = [("Error relativo máx.", 0.01, "0.00%"), ("R² mín.", 0.999, "0.0000"),
                 ("Piso en P0 (A)", 0.25, "0.00")]
    for i, (texto, valor, formato) in enumerate(criterios, start=4):
        celda(ws, f"A{i}", texto, negrita=True)
        celda(ws, f"B{i}", valor, "dato", formato=formato)
    celda(ws, "A7", "Criterio |E_n|", negrita=True)
    celda(ws, "B7", f"={P('en_crit')}", "formula")
    celda(ws, "D4", "N_F: espiras por la pinza del Fluke, para que I Fluke sea de 60 A o más.")

    encabezados = {
        "A": "Bloque", "B": "Punto", "C": "A·vuelta objetivo", "D": "Repetición",
        "E": "N_V (espiras por la SCT)", "F": "I en el cable, objetivo (A)",
        "G": "N_F (espiras por la pinza del Fluke)", "H": "I Fluke (A)", "I": "Fluke en rango",
        "J": "I referencia = I_F·N_V/N_F (A)", "K": "I pantalla", "L": "I captura (V del pin)",
        "M": "Error absoluto (A)", "N": "Error relativo", "O": "|Error|", "P": "Cumple",
        "Q": "n", "R": "s", "S": "u_A", "T": "u_B vatímetro", "U": "u referencia (A)",
        "V": "u_c", "W": "ν_eff", "X": "k", "Y": "U vatímetro", "Z": "U referencia (A)",
        "AA": "E_n", "AB": "|E_n|", "AC": "Cumple E_n", "AD": "I ajustada (A)",
        "AE": "Error del ajuste", "AF": "|Error del ajuste|", "AG": "Cumple el ajuste",
    }
    for letra, texto in encabezados.items():
        celda(ws, f"{letra}10", texto, "encabezado")

    def formulas(r, p0, p1, b0, b1):
        inl = f"IF(N(L{r})>0,({P('inl')}/SQRT(3))/(L{r}*SQRT(2)*{P('nfs')}/{P('vref_fw')}),0)"
        res = f"IF(ABS(K{r})<10,0.001,IF(ABS(K{r})<100,0.01,0.1))"
        kr, jr, lr = f"K{p0}:K{p1}", f"J{b0}:J{b1}", f"L{b0}:L{b1}"
        u_ref = (f"SQRT(({P('fl_i_pct')}/100*H{r}+{P('fl_i_cnt')}*{P('fl_i_res')})^2"
                 f"+({P('fl_pz_pct')}/100*H{r})^2+({P('fl_pz_pos')}/100*H{r})^2)/SQRT(3)*E{r}/G{r}")
        return [
            ("F", f'=IF(OR(C{r}="",E{r}="",E{r}=0),"",C{r}/E{r})', "formula", "0.000"),
            ("I", f'=IF(H{r}="","",IF(AND(H{r}>={P("fl_i_min")},H{r}<={P("fl_i_max")}),"Sí","No"))',
             "formula", None),
            ("J", f'=IF(OR(H{r}="",G{r}="",G{r}=0),"",H{r}*E{r}/G{r})', "formula", "0.0000"),
            ("M", f'=IF(OR(J{r}="",K{r}=""),"",K{r}-J{r})', "formula", "0.0000"),
            ("N", f'=IF(M{r}="","",IF(J{r}=0,"",M{r}/J{r}))', "formula", "0.00%"),
            ("O", f'=IF(N{r}="","",ABS(N{r}))', "formula", "0.00%"),
            ("P", f'=IF(C{r}=0,IF(K{r}="","",IF(K{r}<=$B$6,"Sí","No")),'
                  f'IF(O{r}="","",IF(O{r}<=$B$4,"Sí","No")))', "formula", None),
            ("Q", f"=COUNT({kr})", "formula", "0"),
            ("R", f'=IF(Q{r}>1,STDEV({kr}),"")', "formula", "0.0000"),
            ("S", f"=IF(Q{r}>1,R{r}/SQRT(Q{r}),0)", "formula", "0.0000"),
            ("T", f'=IF(K{r}="","",SQRT(({P("u_ri")}/100*K{r})^2+({inl}*K{r})^2'
                  f'+({res}/(2*SQRT(3)))^2))', "formula", "0.0000"),
            ("U", f'=IF(J{r}="","",{u_ref})', "formula", "0.0000"),
            ("V", f'=IF(T{r}="","",SQRT(S{r}^2+T{r}^2))', "formula", "0.0000"),
            ("W", f'=IF(V{r}="","",IF(S{r}=0,{P("nu_max")},MIN({P("nu_max")},'
                  f'V{r}^4/(S{r}^4/(Q{r}-1)))))', "formula", "0"),
            ("X", f'=IF(W{r}="","",TINV({P("alpha")},W{r}))', "formula", "0.00"),
            ("Y", f'=IF(X{r}="","",X{r}*V{r})', "formula", "0.0000"),
            ("Z", f'=IF(U{r}="","",{P("k_ref")}*U{r})', "formula", "0.0000"),
            ("AA", f'=IF(OR(Y{r}="",Z{r}="",M{r}=""),"",IF(SQRT(Y{r}^2+Z{r}^2)=0,"",'
                   f'M{r}/SQRT(Y{r}^2+Z{r}^2)))', "formula", "0.00"),
            ("AB", f'=IF(AA{r}="","",ABS(AA{r}))', "formula", "0.00"),
            ("AC", f'=IF(AB{r}="","",IF(AB{r}<=$B$7,"Sí","No"))', "formula", None),
            ("AD", f'=IF(OR(L{r}="",COUNT({jr})<2,COUNT({lr})<2),"",'
                   f'SLOPE({jr},{lr})*L{r}+INTERCEPT({jr},{lr}))', "formula", "0.0000"),
            ("AE", f'=IF(OR(AD{r}="",J{r}="",J{r}=0),"",(AD{r}-J{r})/J{r})', "formula", "0.00%"),
            ("AF", f'=IF(AE{r}="","",ABS(AE{r}))', "formula", "0.00%"),
            ("AG", f'=IF(AF{r}="","",IF(AF{r}<=$B$4,"Sí","No"))', "formula", None),
        ]

    ejemplo = [("A", "×13,5", "dato", None), ("B", "P4", "dato", None), ("C", 4, "dato", None),
               ("D", 1, "dato", None), ("E", 1, "dato", None), ("G", 20, "dato", None),
               ("H", 80.2, "dato", None), ("K", 0.522, "dato", None), ("L", 0.522, "dato", None)]
    fila(ws, 11, ejemplo + formulas(11, 11, 11, 11, 11), ejemplo=True)

    r = 12
    bloques = {}
    for nombre, espiras, puntos in CORRIENTE:
        inicio = r
        primero_con_corriente = inicio + (REPETICIONES if puntos[0][1] == 0 else 0)
        fin = inicio + REPETICIONES * len(puntos) - 1
        for punto, amperes in puntos:
            p0, p1 = r, r + REPETICIONES - 1
            for rep in range(1, REPETICIONES + 1):
                datos = [("A", nombre, "texto", None), ("B", punto, "texto", None),
                         ("C", amperes, "texto", None), ("D", rep, "texto", None),
                         ("E", espiras, "dato", None), ("G", 1, "dato", None),
                         ("H", None, "dato", "0.000"), ("K", None, "dato", "0.0000"),
                         ("L", None, "dato", "0.0000")]
                fila(ws, r, datos + formulas(r, p0, p1, primero_con_corriente, fin))
                r += 1
        bloques[nombre] = (inicio, fin, primero_con_corriente, fin)
    for col in ("I", "P", "AC", "AG"):
        si_no(ws, f"{col}11:{col}{r - 1}")
    anchos(ws, {get_column_letter(c): 12 for c in range(1, 34)})
    ws.freeze_panes = "C11"
    return bloques


# ESP: ----------------------------------------------------------------- Fase A
# ENG: Phase A

def hoja_fase(wb):
    ws = wb.create_sheet("Fase A")
    titulo(ws, "Fase, etapa A: el retardo entre canales con FP 1, en la escala de 100 V",
           "Protocolo: docs/calibration/protocolo-calibracion-desfase-angular.md, §2.1. "
           "La escala de 220 V del protocolo no existe en la placa (R15 sin montar).")
    for j, texto in enumerate(["Escala", "Captura", "current_channel_delay_us (µs)",
                               "Etiqueta", "Observaciones"]):
        celda(ws, f"{'ABCDE'[j]}4", texto, "encabezado")
    fila(ws, 5, [("A", ESCALA_FASE, "dato", None), ("B", 1, "dato", None),
                 ("C", 142.3, "dato", None), ("D", "calibracion_fase_base_fp1", "dato", None),
                 ("E", "Ejemplo, no medido", "dato", None)], ejemplo=True)
    for i in range(5):
        fila(ws, 6 + i, [("A", ESCALA_FASE, "texto", None), ("B", i + 1, "texto", None),
                         ("C", None, "dato", "0.0"), ("D", None, "dato", None),
                         ("E", None, "dato", None)])
    for j, texto in enumerate(["Escala", "n", "Media (µs)", "σ (µs)", "u de la media (µs)",
                               "Cumple σ ≤ máx."]):
        celda(ws, f"{'HIJKLM'[j]}5", texto, "encabezado")
    celda(ws, "H6", ESCALA_FASE, negrita=True)
    celda(ws, "I6", "=COUNT(C6:C10)", "formula", formato="0")
    celda(ws, "J6", '=IF(I6=0,"",AVERAGE(C6:C10))', "formula", formato="0.0")
    celda(ws, "K6", '=IF(I6<2,"",STDEV(C6:C10))', "formula", formato="0.00")
    celda(ws, "L6", '=IF(K6="","",K6/SQRT(I6))', "formula", formato="0.00")
    celda(ws, "M6", '=IF(K6="","",IF(K6<=$I$9,"Sí","No"))', "formula")
    celda(ws, "H9", "σ máx. (µs)", negrita=True)
    celda(ws, "I9", 3, "dato")
    si_no(ws, "M6:M6")
    anchos(ws, {"A": 10, "B": 9, "C": 16, "D": 28, "E": 22, "H": 10, "I": 8, "J": 12, "K": 10,
                "L": 14, "M": 16})


# ESP: --------------------------------------------------------------- Potencia
# ENG: Power

def hoja_potencia(wb):
    ws = wb.create_sheet("Potencia")
    titulo(ws, "Validación de potencia, Q1 y FP contra el Fluke (#10 etapa B y #15)",
           "Protocolo de fase, §2.2 y §4.1. En la escala de 100 V, con el variac debajo de 70 V. "
           "Q1 del vatímetro contra el var del Fluke: a confirmar que sea la reactiva fundamental.")
    for j, texto in enumerate(["Carga", "|eP| máx.", "FP mín.", "|eFP| máx.", "|eQ1| máx."]):
        celda(ws, f"{'ABCDE'[j]}5", texto, "encabezado")
    criterios = [("FP 1", 0.005, 0.998, None, None), ("FP 0,8", None, None, None, None),
                 ("FP 0,5", 0.01, None, 0.010, 0.02), ("No lineal", None, None, None, None)]
    for i, (carga, ep, fpmin, efp, eq) in enumerate(criterios, start=6):
        celda(ws, f"A{i}", carga, negrita=True)
        for letra, valor, formato in (("B", ep, "0.00%"), ("C", fpmin, "0.000"),
                                      ("D", efp, "0.000"), ("E", eq, "0.00%")):
            celda(ws, f"{letra}{i}", valor, "dato", formato=formato)
    celda(ws, "G5", "Criterio |E_n|", "encabezado")
    celda(ws, "G6", f"={P('en_crit')}", "formula")

    encabezados = {
        "A": "Escala", "B": "Carga", "C": "Repetición",
        "D": "V Fluke (V)", "E": "I Fluke (A)", "F": "P Fluke (W)", "G": "S Fluke (VA)",
        "H": "Q Fluke (var)", "I": "FP Fluke", "J": "DPF Fluke", "K": "f Fluke (Hz)",
        "L": "N_V", "M": "N_F",
        "N": "V (V)", "O": "I (A)", "P": "P (W)", "Q": "S (VA)", "R": "Q1 (var)", "S": "FP",
        "T": "cos φ1", "U": "ind/cap", "V": "f (Hz)",
        "W": "eV", "X": "eI", "Y": "eP", "Z": "eS", "AA": "eQ1", "AB": "eFP (abs.)",
        "AC": "e cos φ1 (abs.)", "AD": "Cumple",
        "AE": "n", "AF": "u_A(P) (W)", "AG": "u_B(P) (W)", "AH": "u ref(P) (W)", "AI": "u_c(P) (W)",
        "AJ": "ν_eff", "AK": "k", "AL": "U(P) vatímetro (W)", "AM": "U(P) referencia (W)",
        "AN": "E_n(P)", "AO": "|E_n(P)|", "AP": "Cumple E_n(P)",
        "AQ": "u(FP) vatímetro", "AR": "U(FP) vatímetro, k = 2", "AS": "U(FP) referencia",
        "AT": "E_n(FP)", "AU": "Cumple E_n(FP)",
    }
    for letra, texto in encabezados.items():
        celda(ws, f"{letra}12", texto, "encabezado")
    ws["D11"].value, ws["N11"].value, ws["W11"].value = "Fluke 435-II", "Vatímetro", "Errores"
    for ref in ("D11", "N11", "W11"):
        ws[ref].font = fuente(negrita=True)

    def formulas(r, p0, p1):
        esc = f"E{r}*L{r}/M{r}"
        pref = f"F{r}*L{r}/M{r}"
        tan_v = f"SQRT(1-MIN(1,S{r}^2))/ABS(S{r})"
        tan_f = f"IF(N(I{r})=0,0,SQRT(1-MIN(1,I{r}^2))/ABS(I{r}))"
        pinza_rad = f"{P('fl_pz_fase')}*PI()/180"
        pr, sr = f"P{p0}:P{p1}", f"S{p0}:S{p1}"
        cumple = (f'=IF(OR(Y{r}="",AB{r}=""),"",IF(B{r}="FP 1",IF(AND(ABS(Y{r})<=$B$6,S{r}>=$C$6),'
                  f'"Sí","No"),IF(B{r}="FP 0,5",IF(AND(ABS(Y{r})<=$B$8,ABS(AB{r})<=$D$8,'
                  f'ABS(AA{r})<=$E$8),"Sí","No"),"")))')
        return [
            ("W", f'=IF(OR(D{r}="",N{r}=""),"",(N{r}-D{r})/D{r})', "formula", "0.00%"),
            ("X", f'=IF(OR(E{r}="",O{r}=""),"",(O{r}-{esc})/({esc}))', "formula", "0.00%"),
            ("Y", f'=IF(OR(F{r}="",P{r}=""),"",(P{r}-{pref})/({pref}))', "formula", "0.00%"),
            ("Z", f'=IF(OR(G{r}="",Q{r}=""),"",(Q{r}-G{r}*L{r}/M{r})/(G{r}*L{r}/M{r}))',
             "formula", "0.00%"),
            ("AA", f'=IF(OR(H{r}="",R{r}="",H{r}=0),"",(R{r}-H{r}*L{r}/M{r})/(H{r}*L{r}/M{r}))',
             "formula", "0.00%"),
            ("AB", f'=IF(OR(I{r}="",S{r}=""),"",S{r}-I{r})', "formula", "0.000"),
            ("AC", f'=IF(OR(J{r}="",T{r}=""),"",T{r}-J{r})', "formula", "0.000"),
            ("AD", cumple, "formula", None),
            ("AE", f"=COUNT({pr})", "formula", "0"),
            ("AF", f"=IF(AE{r}>1,STDEV({pr})/SQRT(AE{r}),0)", "formula", "0.000"),
            ("AG", f'=IF(OR(P{r}="",S{r}="",N(S{r})=0),"",ABS(P{r})*SQRT(({P("u_rv")}/100)^2'
                   f'+({P("u_ri")}/100)^2+({tan_v}*{P("u_phi")})^2))', "formula", "0.000"),
            ("AH", f'=IF(F{r}="","",SQRT(({P("fl_p_pct")}/100*ABS({pref})+{P("fl_p_cnt")}'
                   f'*{P("fl_p_res")})^2+({P("fl_pz_pct")}/100*ABS({pref}))^2'
                   f'+({P("fl_pz_pos")}/100*ABS({pref}))^2+({tan_f}*{pinza_rad}*ABS({pref}))^2)'
                   f'/SQRT(3))', "formula", "0.000"),
            ("AI", f'=IF(AG{r}="","",SQRT(AF{r}^2+AG{r}^2))', "formula", "0.000"),
            ("AJ", f'=IF(AI{r}="","",IF(AF{r}=0,{P("nu_max")},MIN({P("nu_max")},'
                   f'AI{r}^4/(AF{r}^4/(AE{r}-1)))))', "formula", "0"),
            ("AK", f'=IF(AJ{r}="","",TINV({P("alpha")},AJ{r}))', "formula", "0.00"),
            ("AL", f'=IF(AK{r}="","",AK{r}*AI{r})', "formula", "0.000"),
            ("AM", f'=IF(AH{r}="","",{P("k_ref")}*AH{r})', "formula", "0.000"),
            ("AN", f'=IF(OR(AL{r}="",AM{r}="",P{r}=""),"",IF(SQRT(AL{r}^2+AM{r}^2)=0,"",'
                   f'(P{r}-{pref})/SQRT(AL{r}^2+AM{r}^2)))', "formula", "0.00"),
            ("AO", f'=IF(AN{r}="","",ABS(AN{r}))', "formula", "0.00"),
            ("AP", f'=IF(AO{r}="","",IF(AO{r}<=$G$6,"Sí","No"))', "formula", None),
            ("AQ", f'=IF(S{r}="","",SQRT((SQRT(1-MIN(1,S{r}^2))*{P("u_phi")})^2'
                   f'+({P("r_fp")}/(2*SQRT(3)))^2+IF(COUNT({sr})>1,STDEV({sr})^2/COUNT({sr}),0)))',
             "formula", "0.0000"),
            ("AR", f'=IF(AQ{r}="","",2*AQ{r})', "formula", "0.0000"),
            ("AS", f'=IF(I{r}="","",{P("k_ref")}*SQRT(({P("fl_fp_pct")}/100*ABS(I{r}))^2'
                   f'+(SQRT(1-MIN(1,I{r}^2))*{pinza_rad})^2)/SQRT(3))', "formula", "0.0000"),
            ("AT", f'=IF(OR(AR{r}="",AS{r}="",AB{r}=""),"",IF(SQRT(AR{r}^2+AS{r}^2)=0,"",'
                   f'AB{r}/SQRT(AR{r}^2+AS{r}^2)))', "formula", "0.00"),
            ("AU", f'=IF(AT{r}="","",IF(ABS(AT{r})<=$G$6,"Sí","No"))', "formula", None),
        ]

    ejemplo = [("A", "100 V", "dato", None), ("B", "FP 0,5", "dato", None), ("C", 1, "dato", None),
               ("D", 60.2, "dato", None), ("E", 80.4, "dato", None), ("F", 241.9, "dato", None),
               ("G", 483.8, "dato", None), ("H", 419.0, "dato", None), ("I", 0.500, "dato", None),
               ("J", 0.500, "dato", None), ("K", 50.01, "dato", None), ("L", 1, "dato", None),
               ("M", 20, "dato", None), ("N", 60.1, "dato", None), ("O", 4.03, "dato", None),
               ("P", 121.4, "dato", None), ("Q", 242.2, "dato", None), ("R", 209.8, "dato", None),
               ("S", 0.501, "dato", None), ("T", 0.501, "dato", None), ("U", "ind", "dato", None),
               ("V", 50.01, "dato", None)]
    fila(ws, 13, ejemplo + formulas(13, 13, 13), ejemplo=True)
    r = 14
    filas_por_carga = {c: [] for c in CARGAS}
    for escala in ESCALAS_P:
        for carga in CARGAS:
            p0, p1 = r, r + REPETICIONES - 1
            filas_por_carga[carga].append((p0, p1))
            for rep in range(1, REPETICIONES + 1):
                datos = [("A", escala, "texto", None), ("B", carga, "texto", None),
                         ("C", rep, "texto", None)]
                for letra in ("D", "E", "F", "G", "H", "I", "J", "K", "N", "O", "P", "Q", "R",
                              "S", "T", "U", "V"):
                    datos.append((letra, None, "dato", None))
                datos += [("L", 1, "dato", None), ("M", 1, "dato", None)]
                fila(ws, r, datos + formulas(r, p0, p1))
                r += 1
    for col in ("AD", "AP", "AU"):
        si_no(ws, f"{col}13:{col}{r - 1}")
    anchos(ws, {get_column_letter(c): 11 for c in range(1, 48)})
    ws.freeze_panes = "D13"
    return filas_por_carga


# ESP: ---------------------------------------------------------------- Resumen
# ENG: Summary

def maximo_abs(rangos):
    lista = ",".join(rangos)
    return f'IF(COUNT({lista})=0,"",MAX(MAX({lista}),-MIN({lista})))'


def maximo(rangos):
    lista = ",".join(rangos)
    return f'IF(COUNT({lista})=0,"",MAX({lista}))'


def hoja_resumen(wb, bloques_v, bloques_i, filas_p):
    ws = wb.create_sheet("Resumen")
    titulo(ws, "Resumen por bloque",
           "El ajuste usa P1 a P4 en tensión y los puntos con corriente en corriente. "
           "La fila de ejemplo de cada hoja no entra.")
    enc = ["Bloque", "R² del ajuste", "Pendiente", "Ordenada", "Cumple R²",
           "Máx. |error| (pantalla)", "Filas que no cumplen (pantalla)", "Máx. |error del ajuste|",
           "Filas que no cumplen (ajuste)", "U máx. del vatímetro", "|E_n| máx.",
           "Filas con |E_n| > criterio"]
    celda(ws, "A4", "Tensión", negrita=True)
    for j, texto in enumerate(enc):
        celda(ws, f"{get_column_letter(1 + j)}5", texto, "encabezado")
    r = 6
    t = "'Tensión'!"
    for nombre, (i0, i1, b0, b1) in bloques_v.items():
        g, x = f"{t}G{b0}:G{b1}", f"{t}I{b0}:I{b1}"
        celda(ws, f"A{r}", nombre, negrita=True)
        valores = [
            ("B", f'=IF(OR(COUNT({g})<2,COUNT({x})<2),"",RSQ({g},{x}))', "0.00000"),
            ("C", f'=IF(B{r}="","",SLOPE({g},{x}))', "0.00000"),
            ("D", f'=IF(B{r}="","",INTERCEPT({g},{x}))', "0.0000"),
            ("E", f'=IF(B{r}="","",IF(B{r}>={t}$I$7,"Sí","No"))', None),
            ("F", "=" + maximo([f"{t}M{i0}:M{i1}"]), "0.00%"),
            ("G", f'=COUNTIF({t}N{i0}:N{i1},"No")', "0"),
            ("H", "=" + maximo([f"{t}AE{i0}:AE{i1}"]), "0.00%"),
            ("I", f'=COUNTIF({t}AF{i0}:AF{i1},"No")', "0"),
            ("J", "=" + maximo([f"{t}X{i0}:X{i1}"]), "0.0000"),
            ("K", "=" + maximo([f"{t}AA{i0}:AA{i1}"]), "0.00"),
            ("L", f'=COUNTIF({t}AB{i0}:AB{i1},"No")', "0"),
        ]
        for letra, formula, formato in valores:
            celda(ws, f"{letra}{r}", formula, "formula", formato=formato)
        r += 1
    r += 1
    celda(ws, f"A{r}", "Corriente", negrita=True)
    r += 1
    for j, texto in enumerate(enc):
        celda(ws, f"{get_column_letter(1 + j)}{r}", texto, "encabezado")
    r += 1
    for nombre, (i0, i1, b0, b1) in bloques_i.items():
        j_, l_ = f"Corriente!J{b0}:J{b1}", f"Corriente!L{b0}:L{b1}"
        celda(ws, f"A{r}", nombre, negrita=True)
        valores = [
            ("B", f'=IF(OR(COUNT({j_})<2,COUNT({l_})<2),"",RSQ({j_},{l_}))', "0.00000"),
            ("C", f'=IF(B{r}="","",SLOPE({j_},{l_}))', "0.0000"),
            ("D", f'=IF(B{r}="","",INTERCEPT({j_},{l_}))', "0.0000"),
            ("E", f'=IF(B{r}="","",IF(B{r}>=Corriente!$B$5,"Sí","No"))', None),
            ("F", "=" + maximo([f"Corriente!O{i0}:O{i1}"]), "0.00%"),
            ("G", f'=COUNTIF(Corriente!P{i0}:P{i1},"No")', "0"),
            ("H", "=" + maximo([f"Corriente!AF{i0}:AF{i1}"]), "0.00%"),
            ("I", f'=COUNTIF(Corriente!AG{i0}:AG{i1},"No")', "0"),
            ("J", "=" + maximo([f"Corriente!Y{i0}:Y{i1}"]), "0.0000"),
            ("K", "=" + maximo([f"Corriente!AB{i0}:AB{i1}"]), "0.00"),
            ("L", f'=COUNTIF(Corriente!AC{i0}:AC{i1},"No")', "0"),
        ]
        for letra, formula, formato in valores:
            celda(ws, f"{letra}{r}", formula, "formula", formato=formato)
        r += 1
    r += 1
    celda(ws, f"A{r}", "Fase, etapa A", negrita=True)
    r += 1
    for j, texto in enumerate(["Escala", "σ (µs)", "Cumple σ", "Retardo medio (µs)"]):
        celda(ws, f"{get_column_letter(1 + j)}{r}", texto, "encabezado")
    r += 1
    celda(ws, f"A{r}", ESCALA_FASE, negrita=True)
    celda(ws, f"B{r}", "='Fase A'!K6", "formula", formato="0.00")
    celda(ws, f"C{r}", "='Fase A'!M6", "formula")
    celda(ws, f"D{r}", "='Fase A'!J6", "formula", formato="0.0")
    r += 2
    celda(ws, f"A{r}", "Potencia", negrita=True)
    r += 1
    enc_p = ["Carga", "Máx. |eP|", "Máx. |eFP|", "Máx. |eQ1|", "Filas que no cumplen",
             "U(P) máx. del vatímetro (W)", "|E_n(P)| máx.", "Filas con |E_n(P)| > criterio",
             "U(FP) máx.", "Filas con |E_n(FP)| > criterio"]
    for j, texto in enumerate(enc_p):
        celda(ws, f"{get_column_letter(1 + j)}{r}", texto, "encabezado")
    r += 1
    for carga, tramos in filas_p.items():
        def rangos(col):
            return [f"Potencia!{col}{a}:{col}{b}" for a, b in tramos]

        def contar(col):
            return "+".join(f'COUNTIF({x},"No")' for x in rangos(col))
        celda(ws, f"A{r}", carga, negrita=True)
        valores = [
            ("B", f"={maximo_abs(rangos('Y'))}", "0.00%"),
            ("C", f"={maximo_abs(rangos('AB'))}", "0.000"),
            ("D", f"={maximo_abs(rangos('AA'))}", "0.00%"),
            ("E", f"={contar('AD')}", "0"),
            ("F", f"={maximo(rangos('AL'))}", "0.000"),
            ("G", f"={maximo(rangos('AO'))}", "0.00"),
            ("H", f"={contar('AP')}", "0"),
            ("I", f"={maximo(rangos('AR'))}", "0.0000"),
            ("J", f"={contar('AU')}", "0"),
        ]
        for letra, formula, formato in valores:
            celda(ws, f"{letra}{r}", formula, "formula", formato=formato)
        r += 1
    si_no(ws, f"C1:E{r}")
    anchos(ws, {get_column_letter(c): 16 for c in range(1, 13)})


def construir():
    wb = Workbook()
    hoja_instrucciones(wb)
    hoja_equipos(wb)
    hoja_parametros(wb)
    bloques_v = hoja_tension(wb)
    bloques_i = hoja_corriente(wb)
    hoja_fase(wb)
    filas_p = hoja_potencia(wb)
    hoja_resumen(wb, bloques_v, bloques_i, filas_p)
    return wb


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--salida", default=SALIDA, help="ruta del .xlsx a escribir")
    args = parser.parse_args()
    os.makedirs(os.path.dirname(os.path.abspath(args.salida)), exist_ok=True)
    construir().save(args.salida)
    print(f"Planilla escrita en {args.salida}")


if __name__ == "__main__":
    main()
