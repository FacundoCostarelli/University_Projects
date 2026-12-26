import math
from openpyxl import Workbook
from openpyxl.styles import Font, Alignment, PatternFill, Border, Side
from openpyxl.comments import Comment
from openpyxl.utils import get_column_letter as L
from openpyxl.worksheet.datavalidation import DataValidation
from openpyxl.formatting.rule import CellIsRule

import sys
OUT = sys.argv[1] if len(sys.argv) > 1 else "planilla-calibracion-vatimetro-fluke-435II.xlsx"
F = "Arial"
f_norm = Font(name=F, size=10)
f_bold = Font(name=F, size=10, bold=True)
f_hdr = Font(name=F, size=10, bold=True, color="FFFFFF")
f_title = Font(name=F, size=14, bold=True, color="1F3864")
f_sub = Font(name=F, size=10, italic=True, color="595959")
f_ex = Font(name=F, size=10, italic=True, color="808080")
f_input = Font(name=F, size=10, color="0000FF")
f_sec = Font(name=F, size=11, bold=True, color="FFFFFF")
f_stephdr = Font(name=F, size=10, bold=True, color="1F3864")
fill_hdr = PatternFill("solid", fgColor="1F3864")
fill_sec = PatternFill("solid", fgColor="2F5597")
fill_sub = PatternFill("solid", fgColor="D9E1F2")
fill_in = PatternFill("solid", fgColor="FFF2CC")
fill_calc = PatternFill("solid", fgColor="F2F2F2")
fill_ex = PatternFill("solid", fgColor="EDEDED")
fill_tbl = PatternFill("solid", fgColor="BDD7EE")
fill_warn = PatternFill("solid", fgColor="FCE4D6")
C_FLK = PatternFill("solid", fgColor="2E75B6")
C_VAT = PatternFill("solid", fgColor="548235")
thin = Side(style="thin", color="BFBFBF")
B = Border(left=thin, right=thin, top=thin, bottom=thin)
NOB = Border()
center = Alignment(horizontal="center", vertical="center", wrap_text=True)
red_fill = PatternFill("solid", fgColor="F8CBAD")
green_fill = PatternFill("solid", fgColor="C6EFCE")

HOJA = "hoja de pruebas pendientes (docs/testing/2026-11-28-hoja-pruebas-pendientes.md)"
FLUKE_DS = "Hoja de datos Fluke 435-II (farnell.com/datasheets/2663138.pdf)"

wb = Workbook()


# ---------------------------------------------------------------- helpers
def title(ws, t, sub):
    ws["A1"] = t; ws["A1"].font = f_title
    ws["A2"] = sub; ws["A2"].font = f_sub


def set_widths(ws, widths):
    for i, w in enumerate(widths, 1):
        ws.column_dimensions[L(i)].width = w


def span_width(ws, c1, c2):
    return sum((ws.column_dimensions[L(c)].width or 9) for c in range(c1, c2 + 1))


def height_for(text, width, base=13.5):
    lines = 0
    for part in str(text).split("\n"):
        lines += max(1, math.ceil(len(part) / max(1.0, width * 1.05)))
    return base * lines + 4


def section(ws, r, text, ncols):
    for c in range(1, ncols + 1):
        ws.cell(row=r, column=c).fill = fill_sec
    x = ws.cell(row=r, column=1, value=text); x.font = f_sec
    ws.row_dimensions[r].height = 20
    return r + 1


def steps(ws, r, items, ncols):
    """ESP: items: ('#', texto) para subtítulos, (n, texto) para pasos, ('!', texto) para advertencias.
    ENG: items: ('#', text) for subtitles, (n, text) for steps, ('!', text) for warnings.
    """
    end = 2
    while end < ncols and span_width(ws, 2, end + 1) <= 150:
        end += 1
    ncols_band = ncols
    ncols = end
    w = span_width(ws, 2, ncols)
    for n, text in items:
        a = ws.cell(row=r, column=1)
        ws.merge_cells(start_row=r, start_column=2, end_row=r, end_column=ncols)
        b = ws.cell(row=r, column=2, value=text)
        b.alignment = Alignment(wrap_text=True, vertical="top")
        if n == "#":
            for c in range(1, ncols + 1):
                ws.cell(row=r, column=c).fill = fill_sub
            a.value = None; b.font = f_stephdr
            ws.row_dimensions[r].height = 16
        elif n == "!":
            a.value = "¡Ojo!"; a.font = Font(name=F, size=10, bold=True, color="C00000")
            for c in range(1, ncols + 1):
                ws.cell(row=r, column=c).fill = fill_warn
            b.font = f_norm
            ws.row_dimensions[r].height = height_for(text, w)
        else:
            a.value = n; a.font = f_bold; a.alignment = Alignment(horizontal="center", vertical="top")
            b.font = f_norm
            ws.row_dimensions[r].height = height_for(text, w)
        r += 1
    return r


def table(ws, r, header, rows, spans):
    """ESP: Tabla de texto con columnas fusionadas según spans [(c1,c2),...].
    ENG: Text table with columns merged according to spans [(c1,c2),...].
    """
    def put(rr, vals, hdr=False):
        h = 15
        for (c1, c2), v in zip(spans, vals):
            if c2 > c1:
                ws.merge_cells(start_row=rr, start_column=c1, end_row=rr, end_column=c2)
            for c in range(c1, c2 + 1):
                cc = ws.cell(row=rr, column=c); cc.border = B
                if hdr: cc.fill = fill_tbl
            x = ws.cell(row=rr, column=c1, value=v)
            x.font = f_bold if hdr else f_norm
            x.alignment = Alignment(wrap_text=True, vertical="top")
            h = max(h, height_for(v or "", span_width(ws, c1, c2)))
        ws.row_dimensions[rr].height = h
    put(r, header, True); r += 1
    for row in rows:
        put(r, row); r += 1
    return r


def group(ws, a, b):
    ws.row_dimensions.group(a, b, outline_level=1, hidden=False)


def header(ws, row, cols, fills=None):
    for i, c in enumerate(cols, 1):
        cell = ws.cell(row=row, column=i, value=c)
        cell.font = f_hdr; cell.fill = fills[i - 1] if fills else fill_hdr
        cell.alignment = center; cell.border = B
    ws.row_dimensions[row].height = 48


def cell(ws, r, c, v=None, kind="norm", fmt=None):
    x = ws.cell(row=r, column=c, value=v)
    x.border = B; x.alignment = Alignment(vertical="center", wrap_text=True)
    if kind == "in":
        x.fill = fill_in; x.font = f_input
    elif kind == "calc":
        x.fill = fill_calc; x.font = f_norm
    elif kind == "ex":
        x.fill = fill_ex; x.font = f_ex
    elif kind == "bold":
        x.font = f_bold
    else:
        x.font = f_norm
    if fmt: x.number_format = fmt
    return x


def okfmt(ws, rng):
    ws.conditional_formatting.add(rng, CellIsRule(operator="equal", formula=['"No"'], fill=red_fill))
    ws.conditional_formatting.add(rng, CellIsRule(operator="equal", formula=['"Sí"'], fill=green_fill))


def nf(f):  # ESP: fórmula como texto para el anexo # ENG: formula as text for the appendix
    return f[1:] if f.startswith("=") else f


NORM_HDR = ["Dato o criterio", "Valor usado", "De dónde sale", "Tipo de fuente"]
ANX_HDR = ["Columna", "Magnitud", "Expresión", "Fórmula en Excel (primera fila de datos)"]

# ESP: ================================================================ Instrucciones
# ENG: Instructions
ws = wb.active; ws.title = "Instrucciones"
title(ws, "Planilla de calibración: vatímetro STM32 contra Fluke 435-II",
      "Versión 3, 29/11/2026. Todos los criterios de aceptación salen de normas (ver CRITERIOS DE ACEPTACIÓN).")
set_widths(ws, [28, 40, 40, 34])
r = 4
r = section(ws, r, "CÓMO ESTÁ ORGANIZADA", 4)
r = steps(ws, r, [
    (1, "Cada hoja de ensayo (Tensión, Corriente, Fase A, Potencia) tiene, de arriba hacia abajo: INSTRUCTIVO paso a paso → NORMAS Y FUENTES de cada criterio y valor de referencia → PARÁMETROS (celdas amarillas con los criterios) → MEDICIONES (la tabla que se llena) → ANEXO con las fórmulas escritas."),
    (2, "Los bloques de instructivo y normas se pliegan con el botón «−» que aparece a la izquierda de los números de fila, para llegar rápido a la tabla."),
    (3, "Celda amarilla con texto azul: se completa a mano (o es un valor supuesto que hay que verificar). Celda gris: fórmula, no escribir encima. Fila gris en cursiva: ejemplo, no cuenta en el resumen."),
    (4, "Orden recomendado de los ensayos (hoja de pruebas pendientes, §4): Equipos → M1 (ganancia de U11A) → Tensión → Corriente → Fase A → Potencia → Resumen."),
], 4)
r += 1
r = section(ws, r, "CÓMO USAR EL FLUKE 435-II (vale para todas las hojas)", 4)
r = steps(ws, r, [
    (1, "SETUP → configuración de cableado «1Ø + NEUTRAL». Frecuencia nominal 50 Hz, tensión nominal 220 V. Tipo de pinza: la que se use (i430-Flex) con sensibilidad 10x para menos de 60 A. Los nombres del menú pueden variar con el idioma del equipo."),
    (2, "Tensión: punta roja (L1/A) al vivo y negra (N) al neutro, en paralelo con la entrada de la AFE, en los bornes del separador. Nunca a GND2 (masa de la NUCLEO)."),
    (3, "Corriente: la pinza del Fluke abrazando el mismo conductor (o el mismo manojo de vueltas) que la SCT-013, con la flecha hacia la carga."),
    (4, "Pantallas: «Potencia y energía» (V, A, W, VA, var, PF, DPF), «Volts/Amps/Hz», «Armónicos» (THD)."),
    (5, "Leer con la lectura estable, en el mismo momento en que corre la captura del vatímetro, y guardar la pantalla (SAVE) con el mismo nombre que la etiqueta de la fila."),
    ("!", "Exactitud del Fluke en potencia: ±1 % ±10 cuentas, igual al límite de la clase 1 de IEC 62053-21. La comparación muestra coincidencia dentro de ese margen, pero no alcanza para certificar la clase: informarlo. Por debajo de 0,5 A (i430-Flex 10x) el Fluke no sirve de referencia de corriente."),
], 4)
r += 1
r = section(ws, r, "NORMAS Y DOCUMENTOS DE REFERENCIA DE TODA LA PLANILLA", 4)
r = table(ws, r, ["Documento", "Qué se toma de ahí", "Dónde se usa", "Comentario"], [
    ["JCGM 100:2008 (GUM)", "Método de evaluación de la incertidumbre: tipo A (desvío de las repeticiones / √n), tipo B, combinación e incertidumbre expandida U = k·u_c.", "Repeticiones de todas las hojas; versión con incertidumbre de la planilla.", "Es la referencia internacional (BIPM). Hay traducción al español del CEM."],
    ["JCGM 200:2012 (VIM)", "Definiciones de error de medida, error relativo, calibración, repetibilidad, trazabilidad.", "Columnas de error de todas las hojas.", "Vocabulario, no fija límites."],
    ["ISO/IEC 17025:2017", "Requisitos para laboratorios de ensayo y calibración: registro de equipos, condiciones ambientales, trazabilidad y registros técnicos.", "Hoja Equipos; columnas de etiqueta y observaciones.", "No hace falta estar acreditados; se usa como guía de buenas prácticas."],
    ["IEEE Std 1459-2010", "Definiciones de V e I eficaces, P, S, Q1 (reactiva fundamental), FP y cos φ1 en régimen no senoidal.", "Hojas Potencia y Fase A.", "Es la que usa el firmware del vatímetro."],
    ["IEC 61000-4-30 Ed. 3", "Límites de tensión (clase S: ±0,5 % de Udin) y de corriente (clase S: ±2 % de la lectura, 10–100 % de In). El Fluke 435-II cumple la clase A.", "Criterios de aceptación de las hojas Tensión y Corriente; validez del Fluke como referencia.", "Valores confirmados en la nota técnica de Schneider Electric sobre IEC 61000-4-30."],
    ["IEC 61000-4-7", "Medición de armónicos (THD).", "Columnas THD de la hoja Potencia.", "La implementa el Fluke."],
    ["IEC 62053-21 (clase 1) e IEC 61557-12 (clase 1)", "Límites de error de potencia activa según FP y % de Ib. IEC 61557-12, tabla 29: límite de FP.", "Criterio de aceptación de la hoja Potencia (eP y eFP).", "Valores de eP confirmados en la guía MicroLogic X de Schneider Electric. eFP a confirmar con la norma. Para declarar la clase hay que hacer todos los ensayos de la norma (temperatura, armónicos, etc.)."],
    ["IEC 62053-24 (clase 2)", "Límite de error de energía reactiva fundamental (Q1).", "Criterio de eQ1 de la hoja Potencia.", "A confirmar con la tabla de la norma."],
    ["IEC 61869-2", "Definición del error de relación y del error de fase de transformadores de corriente.", "Hojas Corriente y Fase A (pinza SCT-013).", "Solo definiciones."],
    ["IEC 61010-1", "Seguridad de equipos de medición; categorías de medición (CAT) de puntas y pinzas.", "Todo ensayo con 220 V.", "Junto con el §4.2 de la hoja de pruebas pendientes."],
    ["Hoja de pruebas pendientes y protocolos del repo", "Puntos de ensayo, cantidad de repeticiones y seguridad (§4.2). Ya no se usan sus criterios de aceptación.", "Diseño del ensayo.", HOJA + "; docs/calibration/protocolo-calibracion-canal-*.md."],
    ["Hoja de datos Fluke 435-II", "Exactitud de V (±0,1 % de la nominal), I (±0,5 % ±5 cuentas + pinza), W/VA/var (±1 % ±10 cuentas), PF/DPF (±0,1 %), rango de la i430-Flex.", "Columnas del Fluke y criterio de 0,5 A mínimo.", "farnell.com/datasheets/2663138.pdf"],
], [(1, 1), (2, 2), (3, 3), (4, 4)])
r += 1
r = section(ws, r, "CRITERIOS DE ACEPTACIÓN ADOPTADOS (todos de norma)", 4)
r = table(ws, r, ["Magnitud", "Límite", "Norma y clase", "Estado del valor"], [
    ["Tensión (cada escala)", "±0,5 % de Udin, desde 10 % de Udin. Udin = fondo de escala.", "IEC 61000-4-30 Ed. 3, §5.2, clase S", "Confirmado en fuente secundaria (Schneider Electric)"],
    ["Corriente (cada configuración)", "±2 % de la lectura, entre 10 y 100 % de In. In = fondo de escala.", "IEC 61000-4-30 Ed. 3, §5.13.2, clase S", "Confirmado en fuente secundaria (Schneider Electric)"],
    ["Potencia activa, cos φ = 1", "±1,0 % desde 10 % de Ib; ±1,5 % entre 5 y 10 % de Ib", "IEC 62053-21 clase 1 (= IEC 61557-12 clase 1)", "Confirmado en fuente secundaria (Schneider Electric)"],
    ["Potencia activa, FP 0,5 ind a 0,8 cap", "±1,0 % desde 20 % de Ib; ±1,5 % entre 10 y 20 % de Ib", "IEC 62053-21 clase 1 (= IEC 61557-12 clase 1)", "Confirmado en fuente secundaria (Schneider Electric)"],
    ["Potencia reactiva Q1", "±2 %", "IEC 62053-24 clase 2", "A confirmar con la norma"],
    ["Factor de potencia", "±0,01", "IEC 61557-12, tabla 29, clase 1", "A confirmar con la norma"],
    ["Retardo entre canales (Fase A)", "Sin límite propio: se juzga en Potencia con FP 0,5", "IEC 62053-21 (indirecto)", "—"],
    ["Linealidad R²", "Sin límite: informativo", "Ninguna", "—"],
], [(1, 1), (2, 2), (3, 3), (4, 4)])
r += 1
r = steps(ws, r, [
    (1, "Udin, In e Ib son valores que, según las normas, declara el fabricante. Los declaramos iguales al fondo de escala de cada escala o configuración, y así hay que ponerlo en el informe."),
    (2, "Los valores «a confirmar» hay que contrastarlos con el texto de la norma (biblioteca de la facultad, o el IRAM equivalente) antes de presentar el informe. Están en celdas amarillas: si la norma dice otra cosa, se cambia ahí y todo se recalcula."),
], 4)
r += 1
r = section(ws, r, "TRAZABILIDAD", 4)
r = steps(ws, r, [
    (1, "El Fluke y el multímetro de banco tienen que tener certificado de calibración vigente (INTI o laboratorio acreditado por el OAA). Anotar número de serie y fecha del certificado en la hoja Equipos. Sin certificado, los resultados se informan como «comparación», no como calibración."),
], 4)

# ESP: ================================================================ Equipos
# ENG: Equipment
we = wb.create_sheet("Equipos")
title(we, "Equipos, configuración y condiciones", "Una columna por visita. Completar antes de empezar a medir.")
set_widths(we, [46, 30, 30])
r = 4
r = section(we, r, "INSTRUCTIVO", 3); g0 = r
r = steps(we, r, [
    (1, "Completá una columna por día de ensayo, antes de medir. Si algo cambia en el día (por ejemplo, se suelda el RC), usá la columna siguiente."),
    (2, "Número de serie y fecha de certificado: están en la etiqueta del equipo o en el certificado. Pedilos al laboratorio junto con el Fluke."),
    (3, "Commit del firmware: en la terminal del repo, git log -1 --format=%h. Temperatura: la del ambiente donde se mide."),
], 3)
r = section(we, r, "NORMAS Y FUENTES", 3)
r = table(we, r, ["Dato", "Por qué se pide", "Fuente"], [
    ["Equipos, series y certificados", "Trazabilidad de la medición", "ISO/IEC 17025:2017 (registros de equipos)"],
    ["Temperatura y fecha", "Condiciones del ensayo, afectan la exactitud", "ISO/IEC 17025:2017; las especificaciones del Fluke valen en un rango de temperatura (ver su hoja de datos)"],
    ["Commit, R10/R8, RC, M1", "El resultado vale para esa configuración del instrumento", "ISO/IEC 17025:2017 (identificación del ítem calibrado); " + HOJA],
], [(1, 1), (2, 2), (3, 3)])
group(we, g0, r - 1); r += 1
r = section(we, r, "DATOS", 3)
header(we, r, ["Dato", "Visita 1", "Visita 2"]); r += 1
eq = ["Fecha", "Lugar", "Operadores", "Temperatura ambiente (°C)",
      "Fluke 435-II: número de serie", "Fluke: fecha del último certificado de calibración",
      "Fluke: pinza (modelo) y sensibilidad (1x / 10x)", "Fluke: configuración de cableado",
      "Multímetro de banco: modelo y serie", "Multímetro: exactitud en V AC y A AC a 50 Hz (del manual)",
      "Generador: modelo y modo de salida (High-Z)",
      "Transformador separador, variac y fusible (valores)",
      "Vatímetro: commit del firmware", "AFE: R10 y R8 ajustados (sí/no, fecha)",
      "Filtro RC en A0 y A1 (sí/no, valores)", "Resultado de M1: ganancia de U11A (×13,5 o ×1)",
      "Pinza del vatímetro: modelo (etiqueta)", "Notebook: con cargador o a batería", "Observaciones"]
for d in eq:
    cell(we, r, 1, d, "bold"); cell(we, r, 2, None, "in"); cell(we, r, 3, None, "in"); r += 1

# ESP: ================================================================ Tensión
# ENG: Voltage
wt = wb.create_sheet("Tensión")
NT = 15
set_widths(wt, [13, 8, 8, 12, 10, 18, 13, 13, 13, 22, 12, 11, 11, 9, 28])
title(wt, "Canal de tensión (#8): cinco escalas", "Las cinco escalas, cinco puntos y tres repeticiones. Las celdas amarillas se completan.")
r = 4
r = section(wt, r, "INSTRUCTIVO PASO A PASO", NT); g0 = r
r = steps(wt, r, [
    ("#", "Antes de empezar"),
    (1, "Completá la hoja Equipos. Anotá sobre todo el multímetro, el commit y si el RC está puesto."),
    (2, "Elegí la escala. En la tabla PARÁMETROS (más abajo) figuran el borne de J18 y la llave de cada una. Conectá y desconectá siempre con la fuente apagada."),
    (3, "Escalas 0,1 V, 1 V y 10 V (se pueden hacer en casa). Generador de funciones en senoidal, 50 Hz, offset 0 y salida High-Z. La salida va entre el borne de la escala y el común de J18 (el lado GND1; confirmá cuál es en el esquemático). El multímetro true RMS en V AC va en paralelo, en esos mismos dos bornes. En la escala de 0,1 V usá el rango de mV."),
    (4, "Escalas 100 V y red (solo en el laboratorio). Cumplí todo el §4.2 de la hoja de pruebas pendientes: transformador separador → variac en cero → fusible de 200 mA → borne. El Fluke o el multímetro van en paralelo en el borne. Antes de energizar, medí GND1–GND2: tiene que dar más de 100 MΩ."),
    ("!", "Nunca conectes la red de 220 V a J18 fuera del laboratorio. Con 220 V, la notebook va a batería y las masas del osciloscopio solo a GND2."),
    (5, "Conectá la NUCLEO a la notebook, abrí la terminal en la carpeta del repo y dejá listo acquire_signals.py."),
    ("#", "Medición"),
    (6, "La columna D dice cuántos Vrms poner en cada punto. Con el generador: Vpp = 2,83 × Vrms (por ejemplo, 3,54 Vrms son 10 Vpp). Ajustá hasta que el multímetro marque D con ±2 %. No hace falta clavarlo, porque el error se calcula contra la lectura real (G)."),
    (7, "P0 (0 %): todo conectado y con la salida del generador apagada (o el variac en cero)."),
    (8, "Esperá unos 10 s a que se estabilice. En el mismo momento: anotá el multímetro o el Fluke en G y la pantalla del vatímetro en H. Corré la captura con la etiqueta de la columna J (por ejemplo, v10_p2_r1) y anotá en I el Vrms que da la captura."),
    (9, "En F elegí el instrumento que usaste (lista desplegable)."),
    (10, "Recorré P0 → P1 → P2 → P3 → P4 (repetición 1), volvé a cero y repetí toda la secuencia para las repeticiones 2 y 3. No hagas las tres repeticiones seguidas en el mismo punto."),
    (11, "Si en P4 el vatímetro marca sobre rango (luz roja) o CLP, anotalo en Observaciones. Pasá P4 al 90 % (celda amarilla de P4 en PARÁMETROS) y repetí ese punto."),
    (12, "Para cambiar de escala: apagá la fuente, cambiá el borne y la llave, y recién ahí volvé a encender."),
    ("#", "Cómo leer el resultado"),
    (13, "K, L, M y N se calculan solas. El error se refiere a Udin (el fondo de escala), como pide IEC 61000-4-30. Un «No» en rojo en N significa que el punto supera ±0,5 % de Udin: repetilo una vez para descartar un error de lectura antes de darlo por malo."),
    (14, "P0 (0 %) queda fuera del rango de la norma (menos del 10 % de Udin) y figura como «N/A»: se registra, pero no decide. En la hoja Resumen están el error máximo y el R² (informativo) de cada escala."),
], NT)
r += 1
r = section(wt, r, "NORMAS Y FUENTES DE LOS CRITERIOS Y VALORES DE REFERENCIA", NT)
r = table(wt, r, NORM_HDR, [
    ["Límite de error (criterio de aceptación)", "±0,5 % de Udin", "IEC 61000-4-30 Ed. 3, §5.2 (magnitud de la tensión), clase S: incertidumbre ±0,5 % de Udin. La clase A exige ±0,1 % (es la del Fluke). Valor confirmado en la nota técnica de Schneider Electric sobre IEC 61000-4-30.", "Norma"],
    ["Udin (tensión de entrada declarada)", "Fondo de escala de cada borne", "IEC 61000-4-30: Udin es la tensión nominal que declara el fabricante para la entrada. Declaramos como Udin el fondo de escala de cada escala.", "Norma (declaración nuestra)"],
    ["Rango donde se aplica el límite", "Desde 10 % de Udin", "IEC 61000-4-30, §5.2: el límite vale dentro del rango de medición. Abajo del 10 % (P0) el resultado es informativo («N/A»).", "Norma"],
    ["Linealidad R²", "Solo informativo", "Ninguna norma fija un R² mínimo. Se muestra en el Resumen, pero no decide.", "Informativo"],
    ["Puntos de ensayo", "0, 25, 50, 75 y 100 % de Udin", "Diseño del ensayo (no es criterio de aceptación): cubren el rango de la norma. P4 puede pasar al 90 % si recorta.", "Diseño del ensayo"],
    ["Repeticiones", "3 por punto", "Diseño del ensayo. Permiten calcular la incertidumbre tipo A (JCGM 100:2008, §4.2).", "Diseño del ensayo + GUM"],
    ["Fondo de escala de cada borne", "Vpico / √2", "Supuesto a partir del diseño de la AFE (el P1 de 17,7 mV de la escala de 0,1 V coincide). Verificar contra el esquemático y el protocolo.", "Supuesto de diseño"],
    ["Exactitud del Fluke en tensión", "±0,1 % de la tensión nominal (50–500 V)", FLUKE_DS, "Hoja de datos"],
    ["Exactitud del multímetro", "Completar en Equipos", "Manual del multímetro (rango V AC a 50 Hz).", "Hoja de datos"],
    ["Error absoluto y relativo", "Vatímetro − referencia", "JCGM 200:2012 (VIM), definiciones de error de medida y error relativo.", "Norma (vocabulario)"],
    ["Valor eficaz (rms)", "—", "IEEE Std 1459-2010.", "Norma"],
    ["Seguridad con 220 V", "—", "§4.2 de la hoja de pruebas pendientes; IEC 61010-1 (categoría de medición de puntas y equipos).", "Norma"],
], [(1, 3), (4, 5), (6, 10), (11, 13)])
group(wt, g0, r - 1); r += 1

r = section(wt, r, "PARÁMETROS", NT)
p = r
for c, t in [(1, "Escala"), (2, "Borne de J18"), (3, "Llave"), (4, "Fondo de escala (Vrms)"), (6, "Punto"), (7, "% del fondo de escala"), (9, "Criterios")]:
    cell(wt, p, c, t, "bold")
esc = [("0,1 V", "6", "ver protocolo", 0.1 / 2 ** 0.5), ("1 V", "5", "ver protocolo", 1 / 2 ** 0.5),
       ("10 V", "4", "D5", 10 / 2 ** 0.5), ("100 V", "3", "D6", 100 / 2 ** 0.5), ("Red (220 V)", "2", "D7", 380 / 2 ** 0.5)]
for i, (n, b, ll, fs) in enumerate(esc):
    rr = p + 1 + i
    cell(wt, rr, 1, n, "bold"); cell(wt, rr, 2, b, "in"); cell(wt, rr, 3, ll, "in"); cell(wt, rr, 4, fs, "in", "0.0000")
pts = [("P0", 0), ("P1", 0.25), ("P2", 0.5), ("P3", 0.75), ("P4", 1.0)]
for i, (pp, v) in enumerate(pts):
    cell(wt, p + 1 + i, 6, pp, "bold"); cell(wt, p + 1 + i, 7, v, "in", "0%")
cell(wt, p + 1, 9, "Límite (% de Udin)", "bold"); cell(wt, p + 1, 10, 0.005, "in", "0.00%")
cell(wt, p + 2, 9, "Válido desde (% Udin)", "bold"); cell(wt, p + 2, 10, 0.10, "in", "0%")
wt.cell(p + 1, 10).comment = Comment("IEC 61000-4-30 Ed. 3, §5.2, clase S: ±0,5 % de Udin.", "Claude")
wt.cell(p + 1, 4).comment = Comment("Supuesto: fondo de escala = Vpico/√2 del borne. Verificar contra el protocolo.", "Claude")
wt.cell(p + 5, 4).comment = Comment("Supuesto: el borne de red es Vin_380V (380 V pico → 268,7 Vrms). Verificar.", "Claude")
wt.cell(p + 5, 7).comment = Comment("Pendiente con Enzo (§4.6): con ganancia nominal, P4 al 100 % recorta. Puede pasar al 90 %.", "Claude")
ESC = f"$A${p+1}:$A${p+5}"; FS = f"$D${p+1}:$D${p+5}"; PT = f"$F${p+1}:$F${p+5}"; PC = f"$G${p+1}:$G${p+5}"
T_ERR = f"$J${p+1}"; T_VAL = f"$J${p+2}"
r = p + 7

r = section(wt, r, "MEDICIONES", NT)
H = r
cols = ["Escala", "Punto", "% FS", "V objetivo (Vrms)", "Repetición", "Instrumento de referencia",
        "V referencia (Vrms)", "V vatímetro (pantalla)", "V vatímetro (captura)", "Etiqueta de la captura",
        "Error absoluto (V)", "Error referido a Udin", "|Error| (% Udin)", "Cumple", "Observaciones"]
header(wt, H, cols, [fill_hdr] * 6 + [C_FLK] + [C_VAT] * 2 + [fill_hdr] * 6)
fT = {
    3: lambda r: f"=INDEX({PC},MATCH(B{r},{PT},0))",
    4: lambda r: f"=C{r}*INDEX({FS},MATCH(A{r},{ESC},0))",
    11: lambda r: f'=IF(OR(G{r}="",I{r}=""),"",I{r}-G{r})',
    12: lambda r: f'=IF(K{r}="","",K{r}/INDEX({FS},MATCH(A{r},{ESC},0)))',
    13: lambda r: f'=IF(L{r}="","",ABS(L{r}))',
    14: lambda r: f'=IF(M{r}="","",IF(C{r}<{T_VAL},"N/A",IF(M{r}<={T_ERR},"Sí","No")))',
}
ex = H + 1
vals = ["10 V", "P2", 0.5, 3.536, 1, "Multímetro de banco", 3.536, 3.54, 3.541, "v10_p2_r1", 0.005, 0.0007, 0.0007, "Sí", "Ejemplo"]
fm = [None, None, "0%", "0.000", None, None, "0.0000", "0.000", "0.0000", None, "0.0000", "0.00%", "0.00%", None, None]
for j, v in enumerate(vals, 1):
    cell(wt, ex, j, v, "ex", fm[j - 1])
start = ex + 1; r = start; blocks = {}
for (n, *_r) in esc:
    b0 = r
    for pp, _ in pts:
        for rep in (1, 2, 3):
            cell(wt, r, 1, n); cell(wt, r, 2, pp); cell(wt, r, 5, rep)
            cell(wt, r, 3, fT[3](r), "calc", "0%"); cell(wt, r, 4, fT[4](r), "calc", "0.0000")
            cell(wt, r, 6, "Fluke 435-II" if n in ("100 V", "Red (220 V)") else "Multímetro de banco", "in")
            for c in (7, 8, 9, 10, 15):
                cell(wt, r, c, None, "in", "0.0000" if c in (7, 8, 9) else None)
            cell(wt, r, 11, fT[11](r), "calc", "0.0000"); cell(wt, r, 12, fT[12](r), "calc", "0.00%")
            cell(wt, r, 13, fT[13](r), "calc", "0.00%"); cell(wt, r, 14, fT[14](r), "calc")
            r += 1
    blocks[n] = (b0, r - 1)
okfmt(wt, f"N{start}:N{r-1}")
dv = DataValidation(type="list", formula1='"Fluke 435-II,Multímetro de banco,Otro"', allow_blank=True)
wt.add_data_validation(dv); dv.add(f"F{start}:F{r-1}")
wt.cell(H, 9).comment = Comment("Preferir el valor de la captura (más dígitos) al de la pantalla.", "Claude")
r += 1
r = section(wt, r, "ANEXO: FÓRMULAS DE ESTA HOJA", NT)
s = start
a, b = blocks["0,1 V"]
r = table(wt, r, ANX_HDR, [
    ["C", "% del fondo de escala", "Valor del punto (P0…P4) en la tabla PARÁMETROS", nf(fT[3](s))],
    ["D", "V objetivo", "V_obj = %FS × V_FS de la escala", nf(fT[4](s))],
    ["K", "Error absoluto", "e = V_vatímetro − V_referencia  (V_vatímetro = columna I, captura)", nf(fT[11](s))],
    ["L", "Error referido a Udin", "e_U = (V_vat − V_ref) / Udin, con Udin = fondo de escala de la escala (IEC 61000-4-30)", nf(fT[12](s))],
    ["M", "|Error| (% Udin)", "|e_U|", nf(fT[13](s))],
    ["N", "Cumple", "N/A si el punto está por debajo del 10 % de Udin. Si no: Sí si |e_U| ≤ 0,5 % (clase S)", nf(fT[14](s))],
    ["Resumen", "Linealidad R² (informativo)", "R² de la regresión lineal V_vat contra V_ref, con todas las filas de la escala", f"RSQ('Tensión'!I{a}:I{b},'Tensión'!G{a}:G{b})  (escala 0,1 V; las demás igual con sus filas)"],
    ["Resumen", "Error máximo", "máx |e_U| de la escala", f"MAX('Tensión'!M{a}:M{b})"],
], [(1, 1), (2, 3), (4, 8), (9, 13)])

# ESP: ================================================================ Corriente
# ENG: Current
wc = wb.create_sheet("Corriente")
NC = 18
set_widths(wc, [13, 7, 11, 10, 11, 11, 12, 12, 11, 12, 11, 11, 20, 11, 10, 10, 8, 26])
title(wc, "Canal de corriente (#9)", "Se completa solo el bloque que corresponda al resultado de M1. Valores en A·vuelta = corriente del cable × vueltas por la SCT-013.")
r = 4
r = section(wc, r, "INSTRUCTIVO PASO A PASO", NC); g0 = r
r = steps(wc, r, [
    ("#", "Antes de empezar"),
    (1, "Completá la hoja Equipos. Hacé primero el ensayo M1 (hoja de pruebas pendientes, §4, paso 2) y anotá la ganancia de U11A. Si da entre 11 y 16, la placa está en ×13,5 (máximo cerca de 8 A·vuelta); si da entre 0,8 y 1,2, está en ×1 (máximo cerca de 100 A·vuelta). Completá solo ese bloque de la tabla."),
    (2, "Armá el circuito con todo apagado. En casa: transformador 220/24 V con fusible de 0,5 A en el primario → fusible de 3,15 A en el secundario → resistencia de carga. En el laboratorio: separador → variac → fusible → halógenos."),
    (3, "Pasá uno de los cables de la carga N veces por dentro de la SCT-013, con la flecha hacia la carga, y anotá N en la columna E. Cada pasada por dentro del núcleo cuenta como una vuelta."),
    (4, "Referencia, una de dos: (a) el Fluke con la i430-Flex abrazando el mismo manojo de vueltas (N_F = N_V) o un solo conductor (N_F = 1); (b) el multímetro en serie con la carga, en el rango de 10 A (N_F = 1). Anotá N_F en la columna G."),
    (5, "La columna F dice cuánta corriente tiene que circular por el cable (objetivo ÷ vueltas). Con el transformador de 24 V, R = 24 / F. Por ejemplo: 3 A → 8 Ω (disipa 72 W); 1,5 A → 16 Ω; 0,5 A → 48 Ω. Para subir los A·vuelta sin más corriente, sumá vueltas y corregí E."),
    (6, "Si no llegás exacto al objetivo, escribí en C el valor real (también es amarilla). Todo lo demás se recalcula."),
    ("!", "La resistencia de 8 Ω a 3 A quema: montala sobre un disipador y no la toques. Apagá siempre antes de cambiar vueltas o resistencias."),
    ("#", "Medición"),
    (7, "P0: carga desconectada y la SCT puesta. Anotá en K y L lo que marca el vatímetro (es el ruido sin corriente). Queda fuera del rango de la norma y figura como «N/A»: se registra, pero no decide."),
    (8, "Encendé y esperá 10 s. En el mismo momento: anotá la referencia en H y la pantalla del vatímetro en K. Corré la captura con la etiqueta de M (por ejemplo, i135_p3_r1) y anotá en L la corriente de la captura."),
    (9, "Columna I: si usás el Fluke y aparece «No», el Fluke está leyendo menos de 0,5 A y no sirve de referencia. Pasá más vueltas por la pinza del Fluke (y corregí G) o usá el multímetro. Si usás el multímetro, ignorá esa columna."),
    (10, "Recorré todos los puntos (repetición 1), apagá y repetí la secuencia completa para las repeticiones 2 y 3."),
    ("#", "Cómo leer el resultado"),
    (11, "N, O, P y Q se calculan solas. Un «No» en rojo significa que el error supera ±2 % de la lectura (IEC 61000-4-30, clase S): repetilo una vez. «N/A» = punto por debajo del 10 % de In, informativo. Si el error tiene siempre el mismo signo y casi el mismo valor, es error de ganancia (se corrige en la calibración); no es una falla."),
    (12, "En la hoja Resumen están el R² y el error máximo de cada bloque."),
], NC)
r += 1
r = section(wc, r, "NORMAS Y FUENTES DE LOS CRITERIOS Y VALORES DE REFERENCIA", NC)
r = table(wc, r, NORM_HDR, [
    ["Límite de error (criterio de aceptación)", "±2 % de la lectura", "IEC 61000-4-30 Ed. 3, §5.13.2 (magnitud de la corriente), clase S: ±2 % de la lectura entre el 10 % y el 100 % de In. La clase A exige ±1 %. Valores confirmados en la nota técnica de Schneider Electric sobre IEC 61000-4-30. Es la misma norma y la misma clase que en Tensión.", "Norma"],
    ["In (corriente nominal declarada)", "8 A·vuelta (×13,5) / 100 A·vuelta (×1)", "IEC 61000-4-30: In la declara el fabricante. Declaramos como In el fondo de escala de cada configuración (verificar con el resultado de M1).", "Norma (declaración nuestra)"],
    ["Rango donde se aplica el límite", "10 % a 100 % de In", "IEC 61000-4-30 Ed. 3, §5.13.2. Abajo del 10 % (P0 y P0 de ×13,5) el resultado es informativo («N/A»).", "Norma"],
    ["Linealidad R²", "Solo informativo", "Ninguna norma fija un R² mínimo. Se muestra en el Resumen, pero no decide.", "Informativo"],
    ["Puntos ×13,5 y ×1", "0,5–8 A·vuelta / 0–100 A·vuelta", "Diseño del ensayo (no es criterio de aceptación): cubren el rango de 10 a 100 % de In.", "Diseño del ensayo"],
    ["Ganancia de U11A para elegir bloque", "11–16 → ×13,5; 0,8–1,2 → ×1", "Medición de M1: sirve para saber qué configuración tiene la placa. No es criterio de aceptación.", "Diseño del ensayo"],
    ["Corriente mínima del Fluke", "0,5 A (i430-Flex, 10x)", FLUKE_DS, "Hoja de datos"],
    ["Exactitud del Fluke en corriente", "±0,5 % ±5 cuentas, más el error de la pinza", FLUKE_DS + ". El error de la i430-Flex está en su propia hoja de datos.", "Hoja de datos"],
    ["Error de relación de la SCT-013", "—", "Definición según IEC 61869-2 (transformadores de corriente).", "Norma (definición)"],
    ["Repeticiones", "3 por punto", "Diseño del ensayo; incertidumbre tipo A según JCGM 100:2008.", "Diseño del ensayo + GUM"],
    ["Error absoluto y relativo", "Vatímetro − referencia", "JCGM 200:2012 (VIM).", "Norma (vocabulario)"],
], [(1, 3), (4, 5), (6, 11), (12, 14)])
group(wc, g0, r - 1); r += 1
r = section(wc, r, "PARÁMETROS", NC)
p = r
for i, (lab, val, fmt) in enumerate([
        ("Límite (% de la lectura)", 0.02, "0.0%"),
        ("Válido desde (% de In)", 0.10, "0%"),
        ("In ×13,5 (A·vuelta)", 8, "0.0"),
        ("In ×1 (A·vuelta)", 100, "0.0"),
        ("Mínimo del Fluke (A, 10x)", 0.5, "0.0")]):
    wc.merge_cells(start_row=p + i, start_column=1, end_row=p + i, end_column=3)
    cell(wc, p + i, 1, lab, "bold"); cell(wc, p + i, 4, val, "in", fmt)
wc.cell(p, 4).comment = Comment("IEC 61000-4-30 Ed. 3, §5.13.2, clase S: ±2 % de la lectura (10–100 % de In).", "Claude")
C_ERR, C_VAL, C_IN135, C_IN1, C_MIN = (f"$D${p+i}" for i in range(5))
r = p + 6
r = section(wc, r, "MEDICIONES", NC)
H2 = r
ccols = ["Configuración", "Punto", "Objetivo (A·vuelta)", "Repetición", "Vueltas por la SCT-013 (N_V)",
         "Corriente en el cable (A)", "Vueltas por la referencia (N_F)", "I leída en la referencia (Fluke o multímetro, A)",
         "Fluke en rango (≥ 0,5 A)", "I referencia (A·vuelta)", "I vatímetro (pantalla)", "I vatímetro (captura)",
         "Etiqueta de la captura", "Error absoluto (A)", "Error relativo", "|Error relativo|", "Cumple", "Observaciones"]
header(wc, H2, ccols, [fill_hdr] * 6 + [C_FLK] * 3 + [fill_hdr] + [C_VAT] * 2 + [fill_hdr] * 6)
fC = {
    6: lambda r: f'=IF(E{r}="","",C{r}/E{r})',
    9: lambda r: f'=IF(H{r}="","",IF(H{r}>={C_MIN},"Sí","No"))',
    10: lambda r: f'=IF(OR(H{r}="",G{r}="",E{r}=""),"",H{r}*E{r}/G{r})',
    14: lambda r: f'=IF(OR(J{r}="",L{r}=""),"",L{r}-J{r})',
    15: lambda r: f'=IF(OR(J{r}="",L{r}=""),"",IF(C{r}=0,"",(L{r}-J{r})/J{r}))',
    16: lambda r: f'=IF(O{r}="","",ABS(O{r}))',
    17: lambda r: f'=IF(L{r}="","",IF(C{r}/IF(A{r}="×1",{C_IN1},{C_IN135})<{C_VAL},"N/A",IF(P{r}="","",IF(P{r}<={C_ERR},"Sí","No"))))',
}
ex = H2 + 1
exv = ["×13,5", "P3", 2, 1, 10, 0.2, 10, 2.01, "Sí", 2.01, 2.0, 2.004, "i135_p3_r1", -0.006, -0.003, 0.003, "Sí", "Ejemplo"]
exf = [None, None, "0.0", None, "0", "0.000", "0", "0.000", None, "0.000", "0.00", "0.000", None, "0.000", "0.00%", "0.00%", None, None]
for j, v in enumerate(exv, 1):
    cell(wc, ex, j, v, "ex", exf[j - 1])
cfg = [("×13,5", [0.5, 1, 2, 4, 6, 8], 10), ("×1", [0, 10, 25, 50, 75, 100], 10)]
r = ex + 1; cstart = r; cblocks = {}
for name, targets, nv in cfg:
    b0 = r
    for k, t in enumerate(targets):
        for rep in (1, 2, 3):
            cell(wc, r, 1, name); cell(wc, r, 2, f"P{k}"); cell(wc, r, 3, t, "in", "0.0"); cell(wc, r, 4, rep)
            cell(wc, r, 5, nv, "in", "0")
            for c in (7, 8, 11, 12, 13, 18):
                cell(wc, r, c, None, "in", "0.000" if c in (8, 11, 12) else ("0" if c == 7 else None))
            for c, fmt in ((6, "0.000"), (9, None), (10, "0.000"), (14, "0.000"), (15, "0.00%"), (16, "0.00%"), (17, None)):
                cell(wc, r, c, fC[c](r), "calc", fmt)
            r += 1
    cblocks[name] = (b0, r - 1)
okfmt(wc, f"Q{cstart}:Q{r-1}"); okfmt(wc, f"I{cstart}:I{r-1}")
r += 1
r = section(wc, r, "ANEXO: FÓRMULAS DE ESTA HOJA", NC)
s = cstart; a, b = cblocks["×13,5"]
r = table(wc, r, ANX_HDR, [
    ["F", "Corriente en el cable", "I_cable = objetivo / N_V", nf(fC[6](s))],
    ["I", "Fluke en rango", "Sí si I_leída ≥ 0,5 A (mínimo de la i430-Flex 10x)", nf(fC[9](s))],
    ["J", "I referencia", "I_ref = I_leída × N_V / N_F  (lleva la lectura de la referencia a los A·vuelta que ve la SCT-013)", nf(fC[10](s))],
    ["N", "Error absoluto", "e = I_vat − I_ref  (I_vat = columna L, captura)", nf(fC[14](s))],
    ["O", "Error relativo", "e_r = (I_vat − I_ref) / I_ref. No se calcula en P0 (objetivo 0).", nf(fC[15](s))],
    ["P", "|Error relativo|", "|e_r|", nf(fC[16](s))],
    ["Q", "Cumple", "N/A si objetivo / In < 10 %. Si no: Sí si |e_r| ≤ 2 % (IEC 61000-4-30, clase S).", nf(fC[17](s))],
    ["Resumen", "Linealidad R² (informativo)", "R² de I_vat contra I_ref en el bloque", f"RSQ(Corriente!L{a}:L{b},Corriente!J{a}:J{b})  (bloque ×13,5)"],
], [(1, 1), (2, 3), (4, 8), (9, 14)])

# ESP: ================================================================ Fase A
# ENG: Phase A
wf = wb.create_sheet("Fase A")
NF = 9
set_widths(wf, [20, 9, 20, 16, 12, 12, 12, 10, 30])
title(wf, "Fase, etapa A (#10): retardo entre canales con FP 1", "Carga resistiva pura. Se anota current_channel_delay_us de acquire_signals.py.")
r = 4
r = section(wf, r, "INSTRUCTIVO PASO A PASO", NF); g0 = r
r = steps(wf, r, [
    ("#", "Qué se mide"),
    (1, "Con una carga resistiva, la tensión y la corriente están en fase. Cualquier desfase que mida el vatímetro es retardo propio del instrumento (IL300, Sallen-Key, pinza y muestreo). Ese retardo después se compensa en el firmware. A 50 Hz, 1° equivale a 55,6 µs."),
    ("#", "Antes de empezar"),
    (2, "Completá la hoja Equipos. Importa sobre todo si el RC está puesto, porque cambia el retardo: hay que medir con la configuración final de la placa."),
    (3, "La carga tiene que ser resistiva pura: nada de motores, balastos ni fuentes conmutadas. Para la escala de 100 V (en casa): transformador 220/24 V + 8 Ω, con la tensión de la carga al borne 3 y la llave en D6. Para la escala de 220 V (solo en el laboratorio, §4.2): separador → variac a 220 V → fusible → halógenos de 500 a 1000 W, con la tensión al borne 2 y la llave en D7."),
    (4, "Poné la SCT-013 en el cable de la carga, con la flecha hacia la carga, y elegí las vueltas para que el canal quede a media escala: en ×1, 10 vueltas (con 3 A son 30 A·vuelta); en ×13,5, 2 vueltas (6 A·vuelta)."),
    (5, "Si tenés el Fluke, conectalo también (tensión en paralelo y pinza en el mismo cable) para documentar la condición de ensayo «cos φ = 1» de IEC 62053-21: anotá el DPF; tiene que dar prácticamente 1."),
    ("#", "Medición"),
    (6, "Encendé y esperá 1 minuto a que se estabilice (los halógenos y la resistencia se calientan)."),
    (7, "Corré acquire_signals.py con la etiqueta de la fila (por ejemplo, faseA_100V_c1) y anotá current_channel_delay_us en D. Si tenés el Fluke, anotá V, I, P y DPF en E a H."),
    (8, "Repetí hasta completar 5 capturas sin tocar nada del circuito. Después apagá y pasá a la otra escala."),
    ("#", "Cómo leer el resultado"),
    (9, "Abajo, en RESULTADO, se calculan la media y σ de cada escala. La media es el retardo que hay que compensar en el firmware (eso se hace después de la entrega). Esta hoja no tiene «Cumple», porque ninguna norma fija un límite para el retardo: la planilla muestra cuánto error de P produciría con FP 0,5 y qué parte del límite de ±1 % de IEC 62053-21 consume la dispersión. El veredicto lo da la hoja Potencia con la carga de FP 0,5."),
    (10, "Si la media da cerca de 10 000 µs en valor absoluto (media onda a 50 Hz), la SCT está al revés: dala vuelta y repetí."),
    (11, "Si σ es grande (la columna F muestra que consume una parte importante del límite de ±1 %), revisá cables y masas y repetí. Si sigue igual, anotalo en Observaciones: puede ser ruido (ver la decisión del RC)."),
], NF)
r += 1
r = section(wf, r, "NORMAS Y FUENTES DE LOS CRITERIOS Y VALORES DE REFERENCIA", NF)
r = table(wf, r, NORM_HDR, [
    ["Cantidad de capturas", "5 por escala", "Diseño del ensayo (no es criterio de aceptación).", "Diseño del ensayo"],
    ["σ como desvío estándar muestral", "STDEV (n − 1)", "JCGM 100:2008, §4.2 (desvío experimental).", "Norma (GUM)"],
    ["Error de P equivalente", "eP ≈ tan φ × 2π f Δt", "Error de potencia que produce un desfase Δφ = 2π f Δt con una carga de ángulo φ: P = V·I·cos(φ + Δφ). Con FP 0,5 (φ = 60°), tan φ = √3.", "Definición (IEEE 1459-2010)"],
    ["Límite contra el que se compara", "±1 % con FP 0,5 inductivo", "IEC 62053-21, clase 1 (equivalente a la clase 1 de IEC 61557-12 para energía activa).", "Norma"],
    ["Carga resistiva válida", "cos φ = 1", "Condición de ensayo «cos φ = 1» de IEC 62053-21. Se registra el DPF que mide el Fluke para documentarla. FP y cos φ1 según IEEE 1459-2010.", "Norma"],
    ["Exactitud del Fluke en DPF", "±0,1 %", FLUKE_DS, "Hoja de datos"],
    ["Error de fase de la pinza", "—", "Definición según IEC 61869-2 (transformadores de corriente).", "Norma (definición)"],
    ["Por qué no hay «Cumple» acá", "—", "Ninguna norma fija un límite para el retardo entre canales. El efecto del retardo se juzga en la hoja Potencia, con FP 0,5 inductivo, contra el límite de IEC 62053-21 clase 1 (±1 %). Esta hoja da el valor a compensar y cuánto pesaría en P.", "Norma (indirecto)"],
], [(1, 2), (3, 4), (5, 7), (8, 9)])
group(wf, g0, r - 1); r += 1
r = section(wf, r, "PARÁMETROS", NF)
p = r
cell(wf, p, 1, "Frecuencia de red (Hz)", "bold"); cell(wf, p, 2, 50, "in", "0.0")
cell(wf, p + 1, 1, "tan φ con FP 0,5", "bold"); cell(wf, p + 1, 2, "=TAN(ACOS(0.5))", "calc", "0.000")
cell(wf, p + 2, 1, "Límite de P con FP 0,5 (IEC 62053-21 cl. 1)", "bold"); cell(wf, p + 2, 2, 0.01, "in", "0.0%")
F_F, F_TAN, F_LIM = f"$B${p}", f"$B${p+1}", f"$B${p+2}"
p += 2
r = p + 2
r = section(wf, r, "MEDICIONES", NF)
H3 = r
header(wf, H3, ["Escala", "Captura", "Etiqueta", "current_channel_delay_us (µs)", "Fluke: V (Vrms)", "Fluke: I (A)", "Fluke: P (W)", "Fluke: DPF", "Observaciones"],
       [fill_hdr] * 3 + [C_VAT] + [C_FLK] * 4 + [fill_hdr])
r = H3 + 1; fblocks = {}
for esc_n in ("220 V (borne 2, D7)", "100 V (borne 3, D6)"):
    b0 = r
    for k in range(1, 6):
        cell(wf, r, 1, esc_n); cell(wf, r, 2, k)
        for c in range(3, 10):
            cell(wf, r, c, None, "in", "0.00" if c in (4, 5, 6, 7) else ("0.000" if c == 8 else None))
        r += 1
    fblocks[esc_n] = (b0, r - 1)
r += 1
r = section(wf, r, "RESULTADO", NF)
for c, t in ((1, "Escala"), (2, "Media Δt̄ (µs) = valor a compensar"), (3, "σ (µs)"), (4, "Error de P con FP 0,5 si no se compensa"),
             (5, "Error de P con FP 0,5 por la dispersión σ"), (6, "Fracción del límite de clase 1 que consume σ")):
    cell(wf, r, c, t, "bold")
wf.row_dimensions[r].height = 45
fsum = r + 1
fF = {
    2: lambda a, b: f'=IF(COUNT(D{a}:D{b})=0,"",AVERAGE(D{a}:D{b}))',
    3: lambda a, b: f'=IF(COUNT(D{a}:D{b})<2,"",STDEV(D{a}:D{b}))',
    4: lambda rr: f'=IF(B{rr}="","",{F_TAN}*2*PI()*{F_F}*B{rr}*1E-6)',
    5: lambda rr: f'=IF(C{rr}="","",{F_TAN}*2*PI()*{F_F}*C{rr}*1E-6)',
    6: lambda rr: f'=IF(E{rr}="","",E{rr}/{F_LIM})',
}
for i, (n, (a, b)) in enumerate(fblocks.items()):
    rr = fsum + i
    cell(wf, rr, 1, n)
    cell(wf, rr, 2, fF[2](a, b), "calc", "0.00"); cell(wf, rr, 3, fF[3](a, b), "calc", "0.00")
    cell(wf, rr, 4, fF[4](rr), "calc", "0.000%"); cell(wf, rr, 5, fF[5](rr), "calc", "0.000%"); cell(wf, rr, 6, fF[6](rr), "calc", "0%")
r = fsum + 3
r = section(wf, r, "ANEXO: FÓRMULAS DE ESTA HOJA", NF)
a, b = fblocks["220 V (borne 2, D7)"]
r = table(wf, r, ANX_HDR, [
    ["B (resultado)", "Media del retardo", "Δt̄ = (Δt₁ + … + Δt₅) / 5", nf(fF[2](a, b))],
    ["C (resultado)", "Dispersión", "σ = √[ Σ(Δtᵢ − Δt̄)² / (n − 1) ]", nf(fF[3](a, b))],
    ["D (resultado)", "Error de P sin compensar", "eP ≈ tan φ × 2π f × Δt̄, con φ = 60° (FP 0,5)", nf(fF[4](fsum))],
    ["E (resultado)", "Error de P por la dispersión", "eP_σ ≈ tan φ × 2π f × σ", nf(fF[5](fsum))],
    ["F (resultado)", "Fracción del límite", "eP_σ / 1 % (límite de IEC 62053-21 clase 1 con FP 0,5)", nf(fF[6](fsum))],
    ["—", "Equivalencia en grados", "φ = 360° × f × Δt  (a 50 Hz, 1 µs ≈ 0,018°)", "No se calcula en la planilla"],
], [(1, 1), (2, 3), (4, 6), (7, 9)])

# ESP: ================================================================ Potencia
# ENG: Power
wp = wb.create_sheet("Potencia")
NP = 35
set_widths(wp, [18, 9, 16] + [10] * 10 + [10] * 9 + [9] * 7 + [9, 10, 9, 9, 9, 26])
title(wp, "Potencia por carga: vatímetro contra Fluke 435-II (#10 etapa B y #15)", "Solo en el laboratorio. Tensión en la escala de red. Errores de FP y cos φ1 absolutos; los demás, relativos al Fluke.")
r = 4
r = section(wp, r, "INSTRUCTIVO PASO A PASO", NP); g0 = r
r = steps(wp, r, [
    ("#", "Antes de empezar"),
    (1, "Solo en el laboratorio. Cumplí todo el §4.2 de la hoja de pruebas pendientes y completá la hoja Equipos."),
    (2, "Circuito con todo apagado: red → transformador separador → variac en cero → fusible → carga. Las puntas de tensión del Fluke (L1 y N) y la entrada de la AFE (borne 2, llave D7) van en paralelo sobre la carga. La SCT-013 y la pinza del Fluke van en el mismo conductor, con las mismas vueltas y las flechas hacia la carga."),
    (3, "Fluke: SETUP → «1Ø + NEUTRAL», 50 Hz, 220 V, pinza i430-Flex 10x. Dejalo en la pantalla «Potencia y energía»."),
    (4, "En PARÁMETROS, poné en Ib la corriente nominal de la configuración que dio M1 (la misma In de la hoja Corriente: 8 A·vuelta para ×13,5 o 100 A·vuelta para ×1). El límite de error depende de qué porcentaje de Ib circula."),
    ("#", "Cómo armar cada carga"),
    (5, "Resistiva (cos φ = 1): halógenos de 500 W, con el variac a 220 V. Para que valga el límite de ±1 %, la corriente que lee el vatímetro (con las vueltas) tiene que ser al menos el 10 % de Ib; si no, sumá vueltas."),
    (6, "Inductiva (FP 0,8 y FP 0,5): balasto de lámpara de sodio o mercurio de 250 W en paralelo con halógenos, con el variac entre 120 y 150 V. Nunca conectes el balasto solo a 220 V. Para FP 0,8, la corriente de los halógenos tiene que ser unas 1,33 veces la del balasto; para FP 0,5, unas 0,58 veces. Ajustá sumando o sacando halógenos y con el variac, mirando el PF en el Fluke. Con ±0,03 alcanza. Corriente mínima para el límite de ±1 %: 20 % de Ib."),
    (7, "Capacitiva (opcional): capacitor de marcha de motor de 30 a 40 µF y 450 VAC (de film, no polarizado), con una resistencia de descarga de 100 kΩ y 2 W soldada en paralelo, y el conjunto en paralelo con halógenos. La norma solo cubre hasta FP 0,8 capacitivo: con 40 µF a 220 V hacen falta al menos unos 800 W de halógenos en paralelo para no pasar de ahí."),
    ("!", "Nunca uses electrolíticos en alterna. Después de apagar la carga capacitiva, esperá 1 minuto y medí que el capacitor tenga menos de 5 V antes de tocarlo."),
    ("#", "Medición"),
    (8, "Encendé, llevá el variac a la tensión de la carga y esperá 30 s a que se estabilice (el balasto se calienta)."),
    (9, "En el mismo momento: SAVE en el Fluke y anotá sus valores en D a M. Corré la captura con la etiqueta de C (por ejemplo, pfr_r1) y anotá los valores del vatímetro en N a V."),
    (10, "Tres repeticiones por carga, apagando y volviendo a encender entre una y otra. Bajá el variac a cero antes de cambiar de carga."),
    ("#", "Cómo leer el resultado"),
    (11, "W a AC calculan los errores. AD da el % de Ib y AE el límite de |eP| que corresponde según IEC 62053-21 clase 1. AF, AG y AH dicen si cumplen eP, eQ1 y eFP. «N/A» = corriente por debajo del rango de la norma: el punto se registra, pero no decide."),
    (12, "Si el THD-I del Fluke supera alrededor del 5 %, anotalo: comparar Q1 con la var del Fluke depende de si esa var es la fundamental o la total."),
    (13, "La exactitud del Fluke en potencia (±1 %) es igual al límite de la clase 1. La comparación muestra que el vatímetro y el Fluke coinciden dentro de ese margen, pero no alcanza para certificar la clase. Eso tiene que figurar en el informe."),
], NP)
r += 1
r = section(wp, r, "NORMAS Y FUENTES DE LOS CRITERIOS Y VALORES DE REFERENCIA", NP)
r = table(wp, r, NORM_HDR, [
    ["Definiciones de P, S, Q1, FP y cos φ1", "—", "IEEE Std 1459-2010. Q1 es la potencia reactiva de la fundamental, la que calcula el vatímetro.", "Norma"],
    ["Límite de eP con cos φ = 1", "±1,0 % desde 10 % de Ib; ±1,5 % entre 5 y 10 % de Ib", "IEC 62053-21, clase 1 (equivalente a la clase 1 de IEC 61557-12 para potencia y energía activa). Valores confirmados en la guía de Schneider Electric (MicroLogic X, «Measurement Accuracy in Accordance with IEC 61557-12»).", "Norma"],
    ["Límite de eP con FP 0,5 inductivo a 0,8 capacitivo", "±1,0 % desde 20 % de Ib; ±1,5 % entre 10 y 20 % de Ib", "IEC 62053-21, clase 1. Vale para FP 0,8 inductivo, FP 0,5 inductivo y la capacitiva hasta 0,8. Misma fuente.", "Norma"],
    ["Ib (corriente de base declarada)", "In de la configuración (8 o 100 A·vuelta)", "IEC 62053-21: Ib la declara el fabricante. Declaramos la misma In que en la hoja Corriente.", "Norma (declaración nuestra)"],
    ["Límite de eQ1", "±2 %", "IEC 62053-24 (energía reactiva fundamental), clase 2. Confirmar en la tabla de límites de la norma según sen φ antes del informe.", "Norma (a confirmar)"],
    ["Límite de eFP", "±0,01", "IEC 61557-12, tabla 29 (factor de potencia), clase 1. Confirmar con la norma antes del informe.", "Norma (a confirmar)"],
    ["Exactitud del Fluke", "W/VA/var ±1 % ±10 cuentas; PF/DPF ±0,1 %; V ±0,1 %; I ±0,5 % ±5 cuentas + pinza", FLUKE_DS, "Hoja de datos"],
    ["Método de medición del Fluke", "Clase A", "IEC 61000-4-30, según la hoja de datos de Fluke. Armónicos y THD según IEC 61000-4-7.", "Norma"],
    ["Repeticiones", "3 por carga", "Diseño del ensayo; incertidumbre tipo A según JCGM 100:2008.", "Diseño del ensayo + GUM"],
    ["Seguridad", "—", "§4.2 de la hoja de pruebas pendientes; IEC 61010-1.", "Norma"],
], [(1, 3), (4, 6), (7, 12), (13, 15)])
group(wp, g0, r - 1); r += 1
r = section(wp, r, "PARÁMETROS (límites por carga según IEC 62053-21 clase 1)", NP)
p = r
cell(wp, p, 1, "Ib (en las unidades de la columna O)", "bold"); cell(wp, p, 2, 8, "in", "0.0")
wp.cell(p, 2).comment = Comment("Poner la In de la configuración que dio M1: 8 A·vuelta (×13,5) o 100 A·vuelta (×1). Verificar.", "Claude")
P_IB = f"$B${p}"
p += 2
for c, t in ((1, "Carga"), (2, "Banda de FP de la norma"), (3, "Límite |eP| (rango alto)"), (4, "Desde (% Ib)"),
             (5, "Límite |eP| (rango bajo)"), (6, "Desde (% Ib)"), (7, "|eQ1| máx."), (8, "|eFP| máx.")):
    cell(wp, p, c, t, "bold")
wp.row_dimensions[p].height = 30
crit = [("Resistiva (FP 1)", "cos φ = 1", 0.01, 0.10, 0.015, 0.05, None, 0.01),
        ("Inductiva FP 0,8", "0,5 ind a 0,8 cap", 0.01, 0.20, 0.015, 0.10, 0.02, 0.01),
        ("Inductiva FP 0,5", "0,5 ind a 0,8 cap", 0.01, 0.20, 0.015, 0.10, 0.02, 0.01),
        ("Capacitiva (opcional)", "0,5 ind a 0,8 cap", 0.01, 0.20, 0.015, 0.10, 0.02, 0.01)]
for i, row in enumerate(crit):
    rr = p + 1 + i
    cell(wp, rr, 1, row[0], "bold"); cell(wp, rr, 2, row[1])
    for c, v, fmt in zip(range(3, 9), row[2:], ("0.0%", "0%", "0.0%", "0%", "0.0%", "0.000")):
        cell(wp, rr, c, v, "in", fmt)
wp.cell(p + 2, 7).comment = Comment("IEC 62053-24 clase 2. Confirmar el valor en la norma.", "Claude")
wp.cell(p + 1, 8).comment = Comment("IEC 61557-12 tabla 29, clase 1. Confirmar el valor en la norma.", "Claude")
rng = lambda col: f"${col}${p+1}:${col}${p+4}"
PCAR = rng("A")
look = lambda col, r: f"INDEX({rng(col)},MATCH(A{r},{PCAR},0))"
r = p + 6
r = section(wp, r, "MEDICIONES", NP)
H4 = r
pcols = ["Carga", "Repetición", "Etiqueta",
         "Fluke V (Vrms)", "Fluke I (A)", "Fluke P (W)", "Fluke S (VA)", "Fluke Q fund. (var)", "Fluke PF", "Fluke DPF (cos φ1)", "Fluke f (Hz)", "Fluke THD-V (%)", "Fluke THD-I (%)",
         "Vat. V (Vrms)", "Vat. I (A)", "Vat. P (W)", "Vat. S (VA)", "Vat. Q1 (var)", "Vat. FP", "Vat. cos φ1", "Vat. ind/cap", "Vat. f (Hz)",
         "eV", "eI", "eP", "eS", "eQ1", "eFP (abs)", "e cos φ1 (abs)", "% de Ib", "Límite |eP| (norma)",
         "Cumple eP", "Cumple eQ1", "Cumple eFP", "Observaciones"]
header(wp, H4, pcols, [fill_hdr] * 3 + [C_FLK] * 10 + [C_VAT] * 9 + [fill_hdr] * 13)


def perr(vat, flk):
    return lambda r: f'=IF(OR({vat}{r}="",{flk}{r}=""),"",IF({flk}{r}=0,"",({vat}{r}-{flk}{r})/{flk}{r}))'


fP = {23: perr("N", "D"), 24: perr("O", "E"), 25: perr("P", "F"), 26: perr("Q", "G"), 27: perr("R", "H"),
      28: lambda r: f'=IF(OR(S{r}="",I{r}=""),"",S{r}-I{r})',
      29: lambda r: f'=IF(OR(T{r}="",J{r}=""),"",T{r}-J{r})',
      30: lambda r: f'=IF(OR(O{r}="",{P_IB}=""),"",O{r}/{P_IB})',
      31: lambda r: f'=IF(AD{r}="","",IF(AD{r}>={look("D", r)},{look("C", r)},IF(AD{r}>={look("F", r)},{look("E", r)},"N/A")))',
      32: lambda r: f'=IF(OR(Y{r}="",AE{r}=""),"",IF(AE{r}="N/A","N/A",IF(ABS(Y{r})<=AE{r},"Sí","No")))',
      33: lambda r: f'=IF(OR(AA{r}="",{look("G", r)}=""),"",IF(ABS(AA{r})<={look("G", r)},"Sí","No"))',
      34: lambda r: f'=IF(OR(AB{r}="",{look("H", r)}=""),"",IF(ABS(AB{r})<={look("H", r)},"Sí","No"))'}
FMT = {23: "0.00%", 24: "0.00%", 25: "0.00%", 26: "0.00%", 27: "0.00%", 28: "0.000", 29: "0.000", 30: "0%", 31: "0.0%", 32: None, 33: None, 34: None}
ex = H4 + 1
exv = ["Resistiva (FP 1)", 1, "pfr_r1", 220.4, 3.02, 665.1, 665.6, 2.1, 0.999, 1.0, 50.01, 1.8, 2.0,
       220.9, 3.01, 664.0, 664.9, 3.0, 0.999, 1.0, "ind", 50.01]
for j, v in enumerate(exv, 1):
    cell(wp, ex, j, v, "ex", "0.000" if j in (9, 10, 19, 20) else ("0.00" if j >= 4 and not isinstance(v, str) else None))
for j in range(23, 35):
    cell(wp, ex, j, fP[j](ex), "ex", FMT[j])
cell(wp, ex, 35, "Ejemplo (con Ib = 8, I = 3,01 → 38 % de Ib)", "ex")
r = ex + 1; pstart = r; pblocks = {}
for row in crit:
    n = row[0]; b0 = r
    for rep in (1, 2, 3):
        cell(wp, r, 1, n); cell(wp, r, 2, rep)
        for c in list(range(3, 23)) + [35]:
            cell(wp, r, c, None, "in", "0.000" if c in (9, 10, 19, 20) else ("0.00" if 4 <= c <= 22 and c != 21 else None))
        for j in range(23, 35):
            cell(wp, r, j, fP[j](r), "calc", FMT[j])
        r += 1
    pblocks[n] = (b0, r - 1)
okfmt(wp, f"AF{pstart}:AH{r-1}")
dv2 = DataValidation(type="list", formula1='"ind,cap,---"', allow_blank=True)
wp.add_data_validation(dv2); dv2.add(f"U{pstart}:U{r-1}")
r += 1
r = section(wp, r, "ANEXO: FÓRMULAS DE ESTA HOJA", NP)
s = pstart
r = table(wp, r, ANX_HDR, [
    ["W", "eV", "e_V = (V_vat − V_Fluke) / V_Fluke", nf(fP[23](s))],
    ["X", "eI", "e_I = (I_vat − I_Fluke) / I_Fluke", nf(fP[24](s))],
    ["Y", "eP", "e_P = (P_vat − P_Fluke) / P_Fluke", nf(fP[25](s))],
    ["Z", "eS", "e_S = (S_vat − S_Fluke) / S_Fluke", nf(fP[26](s))],
    ["AA", "eQ1", "e_Q = (Q1_vat − Q_fund,Fluke) / Q_fund,Fluke. No significativo con FP 1.", nf(fP[27](s))],
    ["AB", "eFP (absoluto)", "e_FP = FP_vat − PF_Fluke", nf(fP[28](s))],
    ["AC", "e cos φ1 (absoluto)", "e_cos = cos φ1_vat − DPF_Fluke", nf(fP[29](s))],
    ["AD", "% de Ib", "I_vat / Ib", nf(fP[30](s))],
    ["AE", "Límite |eP|", "IEC 62053-21 clase 1: límite del rango alto si %Ib ≥ su umbral; si no, el del rango bajo si %Ib ≥ su umbral; si no, N/A", nf(fP[31](s))],
    ["AF", "Cumple eP", "Sí si |e_P| ≤ límite (AE). N/A si la corriente está fuera de rango.", nf(fP[32](s))],
    ["AG", "Cumple eQ1", "Sí si |e_Q| ≤ |eQ1| máx. de la carga (IEC 62053-24 clase 2). Vacío en la resistiva.", nf(fP[33](s))],
    ["AH", "Cumple eFP", "Sí si |e_FP| ≤ |eFP| máx. de la carga (IEC 61557-12 clase 1).", nf(fP[34](s))],
], [(1, 1), (2, 3), (4, 8), (9, 15)])

# ESP: ================================================================ Resumen
# ENG: Summary
wr = wb.create_sheet("Resumen")
NR = 7
set_widths(wr, [14, 22, 12, 13, 12, 14, 14])
title(wr, "Resumen", "No se completa nada: todo es fórmula. «Sin datos» mientras falten mediciones.")
r = 4
r = section(wr, r, "INSTRUCTIVO", NR); g0 = r
r = steps(wr, r, [
    (1, "Esta hoja no se completa: toma los datos de las otras hojas."),
    (2, "Resultado «Sí» = ninguna fila del bloque da «No» frente al límite de la norma. «No» = hay al menos una fila que no cumple: buscala en rojo en su hoja. «Sin datos» = faltan mediciones. «Informativo» = la norma no fija un límite (Fase A)."),
    (3, "Para que un bloque deje de figurar «Sin datos» hacen falta 15 mediciones por escala de tensión, 18 por bloque de corriente, 5 capturas en Fase A y 3 repeticiones por carga."),
], NR)
r = section(wr, r, "NORMAS Y FUENTES", NR)
r = table(wr, r, ["Qué", "Fuente", "Comentario"], [
    ["Tensión", "IEC 61000-4-30 Ed. 3, clase S: ±0,5 % de Udin.", "Por escala."],
    ["Corriente", "IEC 61000-4-30 Ed. 3, clase S: ±2 % de la lectura (10–100 % de In).", "Por configuración."],
    ["Fase A", "Ninguna norma fija un límite para el retardo; se juzga en Potencia con FP 0,5.", "Informativo."],
    ["Potencia", "IEC 62053-21 clase 1 (eP); IEC 62053-24 clase 2 (eQ1, a confirmar); IEC 61557-12 clase 1 (eFP, a confirmar).", "Por carga."],
    ["R²", "Ninguna norma lo exige.", "Informativo, no decide."],
    ["Decisión de conformidad", "Por ahora se compara el error contra el límite, sin incertidumbre. Cuando se agregue la incertidumbre, la regla de decisión sigue ILAC-G8:09/2019 y la evaluación JCGM 100:2008.", "Pendiente (revisión del PDF de la primera entrega)."],
], [(1, 2), (3, 5), (6, 7)])
group(wr, g0, r - 1); r += 1
r = section(wr, r, "RESULTADOS", NR)
header(wr, r, ["Ensayo", "Bloque", "Mediciones", "R² (informativo)", "Máx. |error|", "Filas que no cumplen", "Resultado"]); r += 1
rs0 = r
for n, (a, b) in blocks.items():
    cell(wr, r, 1, "Tensión"); cell(wr, r, 2, n)
    cell(wr, r, 3, f"=COUNT('Tensión'!I{a}:I{b})", "calc", "0")
    cell(wr, r, 4, f"=IFERROR(RSQ('Tensión'!I{a}:I{b},'Tensión'!G{a}:G{b}),\"\")", "calc", "0.00000")
    cell(wr, r, 5, f"=IF(COUNT('Tensión'!M{a}:M{b})=0,\"\",MAX('Tensión'!M{a}:M{b}))", "calc", "0.00%")
    cell(wr, r, 6, f"=COUNTIF('Tensión'!N{a}:N{b},\"No\")", "calc", "0")
    cell(wr, r, 7, f"=IF(C{r}<15,\"Sin datos\",IF(F{r}=0,\"Sí\",\"No\"))", "calc")
    r += 1
for n, (a, b) in cblocks.items():
    cell(wr, r, 1, "Corriente"); cell(wr, r, 2, n)
    cell(wr, r, 3, f"=COUNT(Corriente!L{a}:L{b})", "calc", "0")
    cell(wr, r, 4, f"=IFERROR(RSQ(Corriente!L{a}:L{b},Corriente!J{a}:J{b}),\"\")", "calc", "0.00000")
    cell(wr, r, 5, f"=IF(COUNT(Corriente!P{a}:P{b})=0,\"\",MAX(Corriente!P{a}:P{b}))", "calc", "0.00%")
    cell(wr, r, 6, f"=COUNTIF(Corriente!Q{a}:Q{b},\"No\")", "calc", "0")
    cell(wr, r, 7, f"=IF(C{r}<18,\"Sin datos\",IF(F{r}=0,\"Sí\",\"No\"))", "calc")
    r += 1
for i, n in enumerate(fblocks):
    a, b = fblocks[n]
    cell(wr, r, 1, "Fase A"); cell(wr, r, 2, n)
    cell(wr, r, 3, f"=COUNT('Fase A'!D{a}:D{b})", "calc", "0")
    cell(wr, r, 4, "—", "calc"); cell(wr, r, 5, f"='Fase A'!E{fsum+i}", "calc", "0.000%")
    cell(wr, r, 6, "—", "calc")
    cell(wr, r, 7, f"=IF(C{r}<5,\"Sin datos\",\"Informativo\")", "calc")
    r += 1
for n, (a, b) in pblocks.items():
    cell(wr, r, 1, "Potencia"); cell(wr, r, 2, n)
    cell(wr, r, 3, f"=COUNT(Potencia!P{a}:P{b})", "calc", "0")
    cell(wr, r, 4, "—", "calc")
    cell(wr, r, 5, f"=IF(COUNT(Potencia!Y{a}:Y{b})=0,\"\",MAX(MAX(Potencia!Y{a}:Y{b}),-MIN(Potencia!Y{a}:Y{b})))", "calc", "0.00%")
    cell(wr, r, 6, f"=COUNTIF(Potencia!AF{a}:AH{b},\"No\")", "calc", "0")
    cell(wr, r, 7, f"=IF(C{r}<3,\"Sin datos\",IF(F{r}=0,\"Sí\",\"No\"))", "calc")
    r += 1
okfmt(wr, f"G{rs0}:G{r-1}")
r += 1
r = section(wr, r, "ANEXO: FÓRMULAS DE ESTA HOJA", NR)
r = table(wr, r, ["Columna", "Magnitud", "Expresión y fórmula (primera fila de cada tipo)"], [
    ["C", "Mediciones", f"Cantidad de valores cargados. Tensión: COUNT('Tensión'!I{blocks['0,1 V'][0]}:I{blocks['0,1 V'][1]})"],
    ["D", "R² (informativo)", "Coeficiente de determinación de la recta vatímetro contra referencia. RSQ('Tensión'!I…, 'Tensión'!G…)"],
    ["E", "Máx. |error|", "Tensión: máx |e_U| (% de Udin). Corriente: máx |e_r|. Fase A: error de P por σ con FP 0,5. Potencia: máx |e_P| = MAX(MAX(Y…), −MIN(Y…))"],
    ["F", "Filas que no cumplen", "COUNTIF(columnas Cumple, \"No\")"],
    ["G", "Resultado", "Sí si F = 0. Fase A: «Informativo». «Sin datos» si C es menor que el total de filas."],
], [(1, 1), (2, 2), (3, 7)])

for sh in wb.worksheets:
    sh.page_setup.orientation = "landscape"
    sh.page_setup.paperSize = sh.PAPERSIZE_A4
    sh.sheet_properties.pageSetUpPr.fitToPage = True
    sh.page_setup.fitToWidth = 1
    sh.page_setup.fitToHeight = 0
wb.save(OUT)
print("ok", OUT)
