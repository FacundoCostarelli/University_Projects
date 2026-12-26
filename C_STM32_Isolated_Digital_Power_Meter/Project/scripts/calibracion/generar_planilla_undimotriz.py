"""ESP: Genera la planilla imprimible de mediciones de campo para el generador undimotriz a escala.

Uso, desde la raíz del repositorio:

    python -X utf8 scripts/calibracion/generar_planilla_undimotriz.py [--salida RUTA] [--verificar]

Por defecto escribe:
    docs/testing/planillas/planilla-mediciones-generador-undimotriz-campus.xlsx

Requiere openpyxl. Optimizada para impresión en papel A4 y escritura a mano en
laboratorio (UTN FRBA Sede Campus — Laboratorio de Ingeniería Civil), con hoja de
post-proceso automático usando exclusivamente fórmulas clásicas de Excel 2007+.
ENG: Generates the printable spreadsheet of field measurements for the scale wave energy generator.
Run it from the repository root: python -X utf8 scripts/calibracion/generar_planilla_undimotriz.py
[--salida PATH] [--verificar]
The default output is docs/testing/planillas/planilla-mediciones-generador-undimotriz-campus.xlsx.
It needs openpyxl.
It is made for A4 paper and handwriting in the laboratory, with an automatic post-processing sheet
that uses only classic Excel 2007+ formulas.
"""
import argparse
import os
import re
import sys

from openpyxl import Workbook, load_workbook
from openpyxl.formatting.rule import CellIsRule
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter

RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SALIDA = os.path.join(
    RAIZ, "docs", "testing", "planillas",
    "planilla-mediciones-generador-undimotriz-campus.xlsx",
)

HOJA_CARATULA = "Carátula y Checklist"
HOJA_VACIO = "1 - Vacío y Barrido f"
HOJA_CARGA = "2 - Carga (TFT Pág 1-2)"
HOJA_CALIDAD = "3 - Calidad (TFT Pág 3)"
HOJA_ANALISIS = "4 - Análisis y Contraste"
HOJAS_ESPERADAS = [
    HOJA_CARATULA,
    HOJA_VACIO,
    HOJA_CARGA,
    HOJA_CALIDAD,
    HOJA_ANALISIS,
]

FUENTE = "Arial"
AMARILLO_PAPEL = PatternFill("solid", fgColor="FFF9DB")
GRIS_FORMULA = PatternFill("solid", fgColor="ECECEC")
GRIS_EJEMPLO = PatternFill("solid", fgColor="E7E6E6")
ENCABEZADO = PatternFill("solid", fgColor="D9E1F2")
SUBENCABEZADO = PatternFill("solid", fgColor="EDF2F8")
ALERTA = PatternFill("solid", fgColor="FCE4D6")
VERDE = PatternFill("solid", fgColor="C6EFCE")
ROJO = PatternFill("solid", fgColor="FFC7CE")

BORDE_THIN = Border(*(Side(style="thin", color="595959"),) * 4)
BORDE_SUAVE = Border(*(Side(style="thin", color="A6A6A6"),) * 4)

FILA_EJEMPLO = 6
FILA_DATOS_INICIO = 7
FILAS_TOMA = 15
FILA_DATOS_FIN = FILA_DATOS_INICIO + FILAS_TOMA - 1  # 21
ALTURA_FILA_MANO = 26

ESCALAS_R01 = [
    ("0,1 V", "J18.6 / D2 (PA10)", "±0,108 Vp", "0,076 Vrms", "0,073 Vrms", "1,71 mV", "8,54 mV"),
    ("1 V", "J18.5 / D4 (PB5)", "±1,205 Vp", "0,852 Vrms", "0,810 Vrms", "18,7 mV", "93,7 mV"),
    ("10 V", "J18.4 / D5 (PB4)", "±11,83 Vp", "8,365 Vrms", "7,947 Vrms", "0,183 V", "0,917 V"),
    ("100 V", "J18.3 / D6 (PB10)", "±119,5 Vp", "84,48 Vrms", "80,25 Vrms", "1,854 V", "9,271 V"),
    ("100A_1V (×13,5)", "J19 / SCT-013-100", "±12,20 Ap", "8,63 Arms (tope 8 A)", "CLP ≥4091 LSB", "0,183 A", "0,913 A"),
]

# ESP: Definición centralizada de columnas de toma manual (permite referenciarlas sin magia)
# ENG: Central definition of the columns filled in by hand, so that they can be referenced by name
COLS_VACIO = [
    ("A", "Punto", 7),
    ("B", "Hora / Foto", 11),
    ("C", "Régimen ola / Vel.", 17),
    ("D", "Fase / Punto", 10),
    ("E", "Escala V", 8),
    ("F", "V_mult AC (Vrms)", 11),
    ("G", "V_mult DC (V)", 10),
    ("H", "f_mult (Hz)", 10),
    ("I", "V_tft (Vrms)", 11),
    ("J", "f_tft (Hz)", 10),
    ("K", "THDu (%)", 9),
    ("L", "FC V", 8),
    ("M", "Alarmas TFT", 11),
    ("N", "Observaciones", 24),
]

COLS_CARGA = [
    ("A", "Punto", 5),
    ("B", "Foto", 6),
    ("C", "Régimen / Carga", 15),
    ("D", "Fase", 7),
    ("E", "Esc. V", 6),
    ("F", "Esp. N", 5),
    ("G", "V_mult (V)", 9),
    ("H", "I_mult (A)", 9),
    ("I", "V_tft (V)", 9),
    ("J", "I_leída (A)", 9),
    ("K", "P_leída (W)", 9),
    ("L", "FP", 7),
    ("M", "ind / cap", 7),
    ("N", "f (Hz)", 8),
    ("O", "Q_leída (var)", 9),
    ("P", "S_leída (VA)", 9),
    ("Q", "D_leída (var)", 9),
    ("R", "Alarmas", 8),
]

COLS_CALIDAD = [
    ("A", "Punto", 6),
    ("B", "Foto Pág. 3", 10),
    ("C", "THDu (%)", 10),
    ("D", "THDi (%)", 10),
    ("E", "FP1", 9),
    ("F", "ind / cap", 9),
    ("G", "FC V", 9),
    ("H", "FC I", 9),
    ("I", "H máx (I)", 9),
    ("J", "Valor H máx (%)", 11),
    ("K", "Escala esc (%)", 10),
    ("L", "Otros armónicos visibles", 20),
    ("M", "Observaciones (rectif. / estab.)", 24),
]


def fuente(negrita=False, cursiva=False, azul=False, tam=10, color=None):
    if color is None:
        color = "0000CC" if azul else "000000"
    return Font(name=FUENTE, bold=negrita, italic=cursiva, size=tam, color=color)


def celda(ws, ref, valor=None, tipo="texto", negrita=False, formato=None,
          tam=10, alineacion="left", wrap=False):
    """ESP: Escribe una celda aplicando el estilo homogéneo de papel/análisis.
    ENG: Writes a cell with the common paper/analysis style.
    """
    c = ws[ref]
    if valor is not None:
        c.value = valor
    if tipo == "dato":
        c.fill, c.font = AMARILLO_PAPEL, fuente(azul=True, tam=tam)
        c.border = BORDE_THIN
    elif tipo == "formula":
        c.fill, c.font = GRIS_FORMULA, fuente(negrita=negrita, tam=tam)
        c.border = BORDE_SUAVE
    elif tipo == "ejemplo":
        c.fill, c.font = GRIS_EJEMPLO, fuente(cursiva=True, tam=tam, color="333333")
        c.border = BORDE_THIN
    elif tipo == "encabezado":
        c.fill, c.font = ENCABEZADO, fuente(negrita=True, tam=9)
        c.border = BORDE_THIN
        c.alignment = Alignment(wrap_text=True, vertical="center", horizontal="center")
    elif tipo == "grupo":
        c.fill, c.font = SUBENCABEZADO, fuente(negrita=True, tam=9)
        c.border = BORDE_THIN
        c.alignment = Alignment(wrap_text=True, vertical="center", horizontal="center")
    elif tipo == "alerta":
        c.fill, c.font = ALERTA, fuente(negrita=negrita, tam=tam, color="7F2400")
        c.border = BORDE_THIN
    elif tipo == "id":
        c.fill, c.font = SUBENCABEZADO, fuente(negrita=True, tam=tam)
        c.border = BORDE_THIN
        c.alignment = Alignment(vertical="center", horizontal="center")
    else:
        c.font = fuente(negrita=negrita, tam=tam)
    if tipo not in ("encabezado", "grupo", "id"):
        c.alignment = Alignment(vertical="center", horizontal=alineacion, wrap_text=wrap)
    if formato:
        c.number_format = formato
    return c


def titulo(ws, texto, nota=None):
    celda(ws, "A1", texto, negrita=True, tam=12)
    ws.row_dimensions[1].height = 20
    if nota:
        celda(ws, "A2", nota, tam=9)
        ws["A2"].font = fuente(cursiva=True, tam=9, color="333333")
        ws.row_dimensions[2].height = 16


def anchos(ws, lista_cols):
    for col, _, ancho in lista_cols:
        ws.column_dimensions[col].width = ancho


def configurar_impresion(ws, landscape=True, fit_height=1, print_titles=None):
    ws.page_setup.paperSize = ws.PAPERSIZE_A4
    ws.page_setup.orientation = (
        ws.ORIENTATION_LANDSCAPE if landscape else ws.ORIENTATION_PORTRAIT
    )
    ws.sheet_properties.pageSetUpPr.fitToPage = True
    ws.page_setup.fitToWidth = 1
    ws.page_setup.fitToHeight = fit_height
    ws.page_margins.left = 0.30
    ws.page_margins.right = 0.30
    ws.page_margins.top = 0.45
    ws.page_margins.bottom = 0.45
    ws.page_margins.header = 0.20
    ws.page_margins.footer = 0.20
    ws.print_options.horizontalCentered = True
    ws.oddFooter.left.text = "UTN FRBA — ME1 Grupo 5 — Campaña Generador Undimotriz (Campus)"
    ws.oddFooter.right.text = "Página &P de &N"
    if print_titles:
        ws.print_title_rows = print_titles


def regla_ok_revisar(ws, rango):
    ws.conditional_formatting.add(
        rango, CellIsRule(operator="equal", formula=['"OK"'], fill=VERDE)
    )
    ws.conditional_formatting.add(
        rango, CellIsRule(operator="equal", formula=['"Revisar"'], fill=ROJO)
    )
    ws.conditional_formatting.add(
        rango, CellIsRule(operator="equal", formula=['"Revisar (>95%)"'], fill=ROJO)
    )


def pintar_banda_grupo(ws, fila, c0, c1, texto):
    if c0 != c1:
        ws.merge_cells(f"{c0}{fila}:{c1}{fila}")
    celda(ws, f"{c0}{fila}", texto, "grupo")
    # ESP: Asegurar borde en todas las celdas combinadas
    # ENG: Keep the border in all merged cells
    idx0 = _col_idx(c0)
    idx1 = _col_idx(c1)
    for idx in range(idx0, idx1 + 1):
        ws.cell(row=fila, column=idx).border = BORDE_THIN


def _col_idx(letra):
    val = 0
    for ch in letra:
        val = val * 26 + (ord(ch.upper()) - ord("A") + 1)
    return val


# ESP: --------------------------------------------------- Hoja 1: Carátula
# ENG: Sheet 1: Cover

def hoja_caratula(wb):
    ws = wb.active
    ws.title = HOJA_CARATULA
    titulo(
        ws,
        "Planilla de mediciones en campo — Generador undimotriz a escala (UTN FRBA Campus)",
        "Campaña operativa del vatímetro (sin PC, lectura desde TFT) + multímetro True-RMS. "
        "No es calibración del vatímetro ni caracterización formal del generador.",
    )
    ws.merge_cells("A1:G1")
    ws.merge_cells("A2:G2")
    celda(
        ws, "A3",
        "IMPRESIÓN A4: imprimir las 4 primeras hojas para anotar con lapicera y transcribir luego a Excel (Hoja 5 automática).",
        "alerta", negrita=True, tam=9, wrap=True,
    )
    ws.merge_cells("A3:G3")
    ws.row_dimensions[3].height = 20

    def bloque_kv(fila_ini, titulo_sec, items):
        celda(ws, f"A{fila_ini}", titulo_sec, "encabezado")
        ws.merge_cells(f"A{fila_ini}:G{fila_ini}")
        ws.row_dimensions[fila_ini].height = 20
        r = fila_ini + 1
        for etiqueta, sugerencia in items:
            ws.merge_cells(f"A{r}:B{r}")
            ws.merge_cells(f"C{r}:G{r}")
            celda(ws, f"A{r}", etiqueta, negrita=True, tam=9, wrap=True)
            ws[f"A{r}"].border = BORDE_SUAVE
            ws[f"B{r}"].border = BORDE_SUAVE
            ws[f"A{r}"].fill = SUBENCABEZADO
            ws[f"B{r}"].fill = SUBENCABEZADO
            celda(ws, f"C{r}", sugerencia, "dato", tam=9, wrap=True)
            for c_let in ("C", "D", "E", "F", "G"):
                ws[f"{c_let}{r}"].border = BORDE_THIN
            ws.row_dimensions[r].height = 20
            r += 1
        return r

    r = 4
    r = bloque_kv(
        r,
        "1. Datos de la jornada y relevamiento del banco (Lab. Ingeniería Civil — Campus)",
        [
            ("Fecha / Hora inicio y fin", None),
            ("Lugar", "UTN FRBA — Sede Campus, Laboratorio de Ingeniería Civil"),
            ("Operadores (Grupo 5) / Docente banco", None),
            ("Tipo de generador (PM / inducción / otro)", "Multipolo imanes permanentes (confirmar placa en Paso 0)"),
            ("Topología eléctrica (1φ / 3φ-Y+N / 3φ-Δ)", "3φ-Δ sin neutro — 3 hilos R, S, T (confirmar en Paso 0)"),
            ("¿Tiene rectificador? (Sí/No · tipo · punto elegido)", "Puente 3φ 6 diodos B6U (confirmar) · MEDIR EN AC ANTES DEL RECTIF."),
            ("Carga disponible (vacío / R / lámparas / otra)", None),
            ("Rango f observado (Hz) y V_máx vacío (Vrms / Vdc)", "Esperado: 0–100 Hz · V_LL máx ≈ 80 Vrms (confirmar con multímetro)"),
        ],
    )
    r += 1
    r = bloque_kv(
        r,
        "2. Instrumental empleado",
        [
            ("Vatímetro Grupo 5 (firmware / cal.)", "Commit 2277d36 (Release) · Calibración 2026-11-30-r01.json"),
            ("Canal corriente / alimentación 3V3 medida (V)", "SCT-013-100 (×13,5 · tope 8,0 Arms) · 3V3 =       V"),
            ("Multímetro True-RMS lab. (Marca / Modelo / Serie)", None),
            ("Multímetro: exactitud AC y ancho de banda (Hz)", None),
            ("Otro instrumento (osciloscopio / tacómetro / ola)", None),
        ],
    )

    r += 1
    celda(ws, f"A{r}", "3. Checklist obligatorio de seguridad y puesta en marcha (tildar antes de medir)", "encabezado")
    ws.merge_cells(f"A{r}:G{r}")
    ws.row_dimensions[r].height = 20
    r += 1
    checks = [
        "Confirmada medición en lado AC ANTES del rectificador (NO bus DC: TFT muestra Vrms-AC y SCT-013-100 solo mide AC).",
        "Medida tensión máx. entre fases (V_LL) en vacío con multímetro True-RMS: <= 80 Vrms (escala 100V: aviso 80,25 Vrms, techo 84,48 Vrms; J18.2 / 220V INACTIVO).",
        "Borne de J18 y llave selectora física en la MISMA escala (nunca aplicar > 10 V en 0.1V/1V/10V ni dejar entre puntos).",
        "Pinza SCT-013-100 abrazando UN solo conductor, flecha hacia la carga; si I < 1 A, dar N espiras y anotar N.",
        "Al encender el vatímetro verificar TFT: ADQ: RUN, CAL: OK, Rango en blanco (no rojo), CLP y PM apagados.",
        "Quiebre en 30 Hz: debajo de 30 Hz el TFT muestra '---' en f, Q, D, FP1, THD y barras (comportamiento esperado).",
    ]
    for texto in checks:
        celda(ws, f"A{r}", "[   ]", "id", tam=10)
        ws.merge_cells(f"B{r}:G{r}")
        celda(ws, f"B{r}", texto, tam=9, wrap=True)
        for c_let in ("B", "C", "D", "E", "F", "G"):
            ws[f"{c_let}{r}"].border = BORDE_SUAVE
        ws.row_dimensions[r].height = 24
        r += 1

    r += 1
    celda(ws, f"A{r}", "4. Referencia rápida de escalas R01 as-built calibradas (30/11/2026)", "encabezado")
    ws.merge_cells(f"A{r}:G{r}")
    ws.row_dimensions[r].height = 19
    r += 1
    enc_esc = ["Escala", "Borne / Pin", "Techo ±Pico", "Techo RMS", "Aviso 95% / CLP", "Umbral f (2%)", "Umbral THD (10%)"]
    for idx, tit in enumerate(enc_esc, start=1):
        celda(ws, f"{get_column_letter(idx)}{r}", tit, "grupo")
    ws.row_dimensions[r].height = 22
    r += 1
    for fila_esc in ESCALAS_R01:
        for idx, val in enumerate(fila_esc, start=1):
            c_let = get_column_letter(idx)
            celda(ws, f"{c_let}{r}", val, "texto", negrita=(idx == 1), tam=8,
                  alineacion="center" if idx != 2 else "left")
            ws[f"{c_let}{r}"].border = BORDE_SUAVE
        ws.row_dimensions[r].height = 18
        r += 1

    anchos(ws, [
        ("A", "", 13), ("B", "", 22), ("C", "", 14), ("D", "", 14),
        ("E", "", 14), ("F", "", 14), ("G", "", 15),
    ])
    configurar_impresion(ws, landscape=False, fit_height=1)


# ESP: ----------------------------------------- Hoja 2: 1 - Vacío y Barrido f
# ENG: Sheet 2: 1 - No load and f sweep

def hoja_vacio(wb):
    ws = wb.create_sheet(HOJA_VACIO)
    titulo(
        ws,
        "1 - Vacío y Barrido en Frecuencia (0–100 Hz) / Verificación de fases",
        "Medir V_LL entre fases (R-T, S-T o R-S) en AC antes del puente B6U. Debajo de 30 Hz anotar '---' si el TFT muestra guiones en f y THDu. Usar 100V si V > 8 Vrms.",
    )
    ws.merge_cells("A1:N1")
    ws.merge_cells("A2:N2")
    ws.row_dimensions[3].height = 8

    pintar_banda_grupo(ws, 4, "A", "E", "Identificación y escala")
    pintar_banda_grupo(ws, 4, "F", "H", "Multímetro True-RMS (referencia)")
    pintar_banda_grupo(ws, 4, "I", "M", "Vatímetro TFT (Pág. 1 y Pág. 3)")
    pintar_banda_grupo(ws, 4, "N", "N", "Notas")
    ws.row_dimensions[4].height = 18

    for col, nombre, _ in COLS_VACIO:
        celda(ws, f"{col}5", nombre, "encabezado")
    ws.row_dimensions[5].height = 28

    ejemplo = [
        ("A", "Ej."), ("B", "10:15 / F01"), ("C", "Ola media 0,8 Hz"),
        ("D", "R-T"), ("E", "100V"), ("F", 42.50), ("G", 0.02),
        ("H", 48.20), ("I", 42.35), ("J", 48.20), ("K", 3.4),
        ("L", 1.43), ("M", "OK"), ("N", "Estable; antes de rectif."),
    ]
    for col, val in ejemplo:
        celda(ws, f"{col}{FILA_EJEMPLO}", val, "ejemplo", tam=9,
              alineacion="center" if col in ("A", "D", "E", "M") else ("left" if col in ("B", "C", "N") else "right"))
    ws.row_dimensions[FILA_EJEMPLO].height = 22

    for idx in range(FILAS_TOMA):
        r = FILA_DATOS_INICIO + idx
        celda(ws, f"A{r}", f"V{idx + 1}", "id", tam=9)
        for col, _, _ in COLS_VACIO[1:]:
            celda(ws, f"{col}{r}", None, "dato", tam=10,
                  alineacion="center" if col in ("D", "E", "M") else ("left" if col in ("B", "C", "N") else "right"))
        ws.row_dimensions[r].height = ALTURA_FILA_MANO

    anchos(ws, COLS_VACIO)
    ws.freeze_panes = "B7"
    configurar_impresion(ws, landscape=True, fit_height=1, print_titles="1:5")


# ESP: ------------------------------------ Hoja 3: 2 - Carga (TFT Pág 1-2)
# ENG: Sheet 3: 2 - Load (TFT pages 1-2)

def hoja_carga(wb):
    ws = wb.create_sheet(HOJA_CARGA)
    titulo(
        ws,
        "2 - Ensayos con Carga — Lecturas TFT Páginas 1 y 2",
        "En 3φ-Δ sin neutro usar dos vatímetros (Blondel): fila impar R-T (pinza en R -> P1) + fila par S-T (pinza en S -> P2) -> P_3φ = P1+P2 en Hoja 4. Con N espiras anotar I/P/Q/S/D LEÍDOS y N.",
    )
    ws.merge_cells("A1:R1")
    ws.merge_cells("A2:R2")
    ws.row_dimensions[3].height = 8

    pintar_banda_grupo(ws, 4, "A", "F", "Condición y pinza")
    pintar_banda_grupo(ws, 4, "G", "H", "Multímetro")
    pintar_banda_grupo(ws, 4, "I", "N", "TFT Página 1 — Principal")
    pintar_banda_grupo(ws, 4, "O", "Q", "TFT Página 2 — Potencias")
    pintar_banda_grupo(ws, 4, "R", "R", "Estado")
    ws.row_dimensions[4].height = 18

    for col, nombre, _ in COLS_CARGA:
        celda(ws, f"{col}5", nombre, "encabezado")
    ws.row_dimensions[5].height = 28

    ejemplo = [
        ("A", "Ej."), ("B", "F08"), ("C", "Ola alta / Rect.+R"),
        ("D", "R-T"), ("E", "100V"), ("F", 2), ("G", 48.20),
        ("H", 1.85), ("I", 48.10), ("J", 3.72), ("K", 158.4),
        ("L", 0.885), ("M", "ind"), ("N", 52.40), ("O", 34.2),
        ("P", 178.9), ("Q", 76.1), ("R", "OK"),
    ]
    for col, val in ejemplo:
        celda(ws, f"{col}{FILA_EJEMPLO}", val, "ejemplo", tam=9,
              alineacion="center" if col in ("A", "B", "D", "E", "F", "M", "R") else ("left" if col == "C" else "right"))
    ws.row_dimensions[FILA_EJEMPLO].height = 22

    for idx in range(FILAS_TOMA):
        r = FILA_DATOS_INICIO + idx
        celda(ws, f"A{r}", f"C{idx + 1}", "id", tam=9)
        for col, _, _ in COLS_CARGA[1:]:
            celda(ws, f"{col}{r}", None, "dato", tam=10,
                  alineacion="center" if col in ("B", "D", "E", "F", "M", "R") else ("left" if col == "C" else "right"))
        ws.row_dimensions[r].height = ALTURA_FILA_MANO

    anchos(ws, COLS_CARGA)
    ws.freeze_panes = "B7"
    configurar_impresion(ws, landscape=True, fit_height=1, print_titles="1:5")


# ESP: ------------------------------------ Hoja 4: 3 - Calidad (TFT Pág 3)
# ENG: Sheet 4: 3 - Quality (TFT page 3)

def hoja_calidad(wb):
    ws = wb.create_sheet(HOJA_CALIDAD)
    titulo(
        ws,
        "3 - Calidad de Energía — Lecturas TFT Página 3 (correlacionadas por Punto C1..C15)",
        "Los puntos C1..C15 corresponden a la Hoja 2. Solo válido en 30–100 Hz con señal > 10% FS; debajo anotar '---'. En puente 3φ 6 pulsos (B6U) esperar armónicos H5, H7, H11, H13.",
    )
    ws.merge_cells("A1:M1")
    ws.merge_cells("A2:M2")
    ws.row_dimensions[3].height = 8

    pintar_banda_grupo(ws, 4, "A", "B", "Identificación")
    pintar_banda_grupo(ws, 4, "C", "H", "TFT Página 3 — Calidad y factor de cresta")
    pintar_banda_grupo(ws, 4, "I", "K", "Espectro armónico I (h2–h15)")
    pintar_banda_grupo(ws, 4, "L", "M", "Notas")
    ws.row_dimensions[4].height = 18

    for col, nombre, _ in COLS_CALIDAD:
        celda(ws, f"{col}5", nombre, "encabezado")
    ws.row_dimensions[5].height = 28

    ejemplo = [
        ("A", "Ej."), ("B", "F09"), ("C", 4.2), ("D", 38.5),
        ("E", 0.952), ("F", "ind"), ("G", 1.44), ("H", 2.15),
        ("I", "H5"), ("J", 28.4), ("K", "50%"),
        ("L", "H7 ~16%, H11 ~8%"), ("M", "Corriente pulsada por rectif."),
    ]
    for col, val in ejemplo:
        celda(ws, f"{col}{FILA_EJEMPLO}", val, "ejemplo", tam=9,
              alineacion="center" if col in ("A", "B", "F", "I", "K") else ("left" if col in ("L", "M") else "right"))
    ws.row_dimensions[FILA_EJEMPLO].height = 22

    for idx in range(FILAS_TOMA):
        r = FILA_DATOS_INICIO + idx
        celda(ws, f"A{r}", f"C{idx + 1}", "id", tam=9)
        for col, _, _ in COLS_CALIDAD[1:]:
            celda(ws, f"{col}{r}", None, "dato", tam=10,
                  alineacion="center" if col in ("B", "F", "I", "K") else ("left" if col in ("L", "M") else "right"))
        ws.row_dimensions[r].height = ALTURA_FILA_MANO

    anchos(ws, COLS_CALIDAD)
    ws.freeze_panes = "B7"
    configurar_impresion(ws, landscape=True, fit_height=1, print_titles="1:5")


# ESP: ------------------------------------ Hoja 5: 4 - Análisis y Contraste
# ENG: Sheet 5: 4 - Analysis and comparison

def hoja_analisis(wb):
    ws = wb.create_sheet(HOJA_ANALISIS)
    titulo(
        ws,
        "4 - Análisis y Contraste Automático (post-proceso en Excel)",
        "No requiere impresión previa. Fórmulas compatibles con Excel 2007+ y LibreOffice; ignoran celdas vacías y texto '---'.",
    )
    ws.merge_cells("A1:Q1")
    ws.merge_cells("A2:Q2")

    v_sh = f"'{HOJA_VACIO}'!"
    c_sh = f"'{HOJA_CARGA}'!"
    q_sh = f"'{HOJA_CALIDAD}'!"

    # ESP: Coordenadas del Bloque B (Vacío procesado) y Bloque C (Carga procesada)
    # ENG: Coordinates of Block B (processed no load) and Block C (processed load)
    b_hdr_row = 19
    b_ini = 21
    b_fin = b_ini + FILAS_TOMA - 1  # 35

    c_hdr_row = 38
    c_ini = 40
    c_fin = c_ini + FILAS_TOMA - 1  # 54

    # ESP: ---------------- Bloque A: Resumen ejecutivo ----------------
    # ENG: Block A: Executive summary
    celda(ws, "A4", "A. Resumen ejecutivo de campaña", negrita=True, tam=11)
    ws.row_dimensions[4].height = 20
    enc_res = ["Magnitud / Indicador", "Valor / Mínimo", "Máximo", "Criterio / Alcance"]
    for idx, tit in enumerate(enc_res, start=1):
        celda(ws, f"{get_column_letter(idx)}5", tit, "encabezado")
    ws.row_dimensions[5].height = 24

    v_v_rng = f"{v_sh}I{FILA_DATOS_INICIO}:I{FILA_DATOS_FIN}"
    c_v_rng = f"{c_sh}I{FILA_DATOS_INICIO}:I{FILA_DATOS_FIN}"
    v_f_rng = f"{v_sh}J{FILA_DATOS_INICIO}:J{FILA_DATOS_FIN}"
    c_f_rng = f"{c_sh}N{FILA_DATOS_INICIO}:N{FILA_DATOS_FIN}"
    v_thdu_rng = f"{v_sh}K{FILA_DATOS_INICIO}:K{FILA_DATOS_FIN}"
    q_thdu_rng = f"{q_sh}C{FILA_DATOS_INICIO}:C{FILA_DATOS_FIN}"
    q_thdi_rng = f"{q_sh}D{FILA_DATOS_INICIO}:D{FILA_DATOS_FIN}"
    q_fci_rng = f"{q_sh}H{FILA_DATOS_INICIO}:H{FILA_DATOS_FIN}"

    resumen_filas = [
        (
            "Puntos válidos en Vacío (V_tft)",
            f"=COUNT({v_v_rng})",
            "0",
            "",
            None,
            "Puntos anotados en hoja 1",
        ),
        (
            "Puntos válidos en Carga (V_tft)",
            f"=COUNT({c_v_rng})",
            "0",
            "",
            None,
            "Puntos anotados en hoja 2",
        ),
        (
            "Tensión TFT Vrms-AC (V)",
            f'=IF(COUNT({v_v_rng},{c_v_rng})>0,MIN({v_v_rng},{c_v_rng}),"")',
            "0.00",
            f'=IF(COUNT({v_v_rng},{c_v_rng})>0,MAX({v_v_rng},{c_v_rng}),"")',
            "0.00",
            "Aviso 95% en 100V = 80,25 Vrms; techo 84,48 Vrms",
        ),
        (
            "Corriente real I_real = I_leída/N (A)",
            f'=IF(COUNT(F{c_ini}:F{c_fin})>0,MIN(F{c_ini}:F{c_fin}),"")',
            "0.000",
            f'=IF(COUNT(F{c_ini}:F{c_fin})>0,MAX(F{c_ini}:F{c_fin}),"")',
            "0.000",
            "Tope en pinza = 8,0 Arms (×13,5); piso ~0,07 A",
        ),
        (
            "Potencia activa real P_real = P_leída/N (W)",
            f'=IF(COUNT(G{c_ini}:G{c_fin})>0,MIN(G{c_ini}:G{c_fin}),"")',
            "0.00",
            f'=IF(COUNT(G{c_ini}:G{c_fin})>0,MAX(G{c_ini}:G{c_fin}),"")',
            "0.00",
            "Por fase o línea según conexión; no multiplica L-L",
        ),
        (
            "Frecuencia válida TFT f (Hz)",
            f'=IF(COUNT({v_f_rng},{c_f_rng})>0,MIN({v_f_rng},{c_f_rng}),"")',
            "0.00",
            f'=IF(COUNT({v_f_rng},{c_f_rng})>0,MAX({v_f_rng},{c_f_rng}),"")',
            "0.00",
            "Solo numéricas (30–100 Hz; '<30 Hz' muestra ---)",
        ),
        (
            "THDu (%) / THDi (%) máximos",
            f'=IF(COUNT({v_thdu_rng},{q_thdu_rng})>0,MAX({v_thdu_rng},{q_thdu_rng}),"")',
            "0.0",
            f'=IF(COUNT({q_thdi_rng})>0,MAX({q_thdi_rng}),"")',
            "0.0",
            "Izq: máx. THDu (%) · Der: máx. THDi (%)",
        ),
        (
            "Factor de cresta corriente máx. (FC I)",
            "",
            None,
            f'=IF(COUNT({q_fci_rng})>0,MAX({q_fci_rng}),"")',
            "0.00",
            "Ojo pico ±12,20 A (CLP) con corriente pulsada",
        ),
        (
            "Máx. |Error V| vs multímetro (%)",
            "",
            None,
            f'=IF(COUNT(J{b_ini}:J{b_fin},L{c_ini}:L{c_fin})>0,'
            f'MAX(MAX(J{b_ini}:J{b_fin},L{c_ini}:L{c_fin}),'
            f'-MIN(J{b_ini}:J{b_fin},L{c_ini}:L{c_fin})),"")',
            "0.00%",
            "Contraste operativo Vacío + Carga",
        ),
        (
            "Máx. |Error I| vs multímetro (%)",
            "",
            None,
            f'=IF(COUNT(M{c_ini}:M{c_fin})>0,'
            f'MAX(MAX(M{c_ini}:M{c_fin}),-MIN(M{c_ini}:M{c_fin})),"")',
            "0.00%",
            "Contraste operativo I_real vs I_mult",
        ),
    ]

    for offset, (nombre, f_min, fmt_min, f_max, fmt_max, nota) in enumerate(resumen_filas):
        r = 6 + offset
        celda(ws, f"A{r}", nombre, negrita=True, tam=9)
        ws[f"A{r}"].border = BORDE_SUAVE
        if f_min:
            celda(ws, f"B{r}", f_min, "formula", formato=fmt_min, tam=9, alineacion="right")
        else:
            celda(ws, f"B{r}", "—", "formula", tam=9, alineacion="center")
        if f_max:
            celda(ws, f"C{r}", f_max, "formula", formato=fmt_max, tam=9, alineacion="right")
        else:
            celda(ws, f"C{r}", "—", "formula", tam=9, alineacion="center")
        celda(ws, f"D{r}", nota, tam=9)
        ws[f"D{r}"].border = BORDE_SUAVE
        ws.row_dimensions[r].height = 19

    # ESP: ---------------- Bloque B: Vacío procesado ----------------
    # ENG: Block B: Processed no load
    celda(ws, f"A{b_hdr_row}", "B. Procesamiento — Vacío y Barrido en frecuencia (V1..V15)", negrita=True, tam=11)
    ws.row_dimensions[b_hdr_row].height = 20
    enc_b = [
        ("A", "Punto"),
        ("B", "Régimen ola / Vel."),
        ("C", "Fase"),
        ("D", "Escala V"),
        ("E", "V_mult AC (V)"),
        ("F", "V_tft (V)"),
        ("G", "f ref/tft (Hz)"),
        ("H", "Alarmas"),
        ("I", "ΔV (V)"),
        ("J", "Error V (%)"),
        ("K", "Δf (Hz)"),
        ("L", "Banda de frecuencia"),
        ("M", "Alerta techo V"),
    ]
    for col, tit in enc_b:
        celda(ws, f"{col}{b_hdr_row + 1}", tit, "encabezado")
    ws.row_dimensions[b_hdr_row + 1].height = 26

    for idx in range(FILAS_TOMA):
        rs = FILA_DATOS_INICIO + idx
        rb = b_ini + idx
        filas_b = [
            ("A", f"={v_sh}A{rs}", None, "center"),
            ("B", f'=IF({v_sh}C{rs}="","", {v_sh}C{rs})', None, "left"),
            ("C", f'=IF({v_sh}D{rs}="","", {v_sh}D{rs})', None, "center"),
            ("D", f'=IF({v_sh}E{rs}="","", {v_sh}E{rs})', None, "center"),
            ("E", f'=IF(ISNUMBER({v_sh}F{rs}),{v_sh}F{rs},"")', "0.00", "right"),
            ("F", f'=IF(ISNUMBER({v_sh}I{rs}),{v_sh}I{rs},"")', "0.00", "right"),
            ("G", f'=IF(ISNUMBER({v_sh}H{rs}),{v_sh}H{rs},IF(ISNUMBER({v_sh}J{rs}),{v_sh}J{rs},""))', "0.00", "right"),
            ("H", f'=IF({v_sh}M{rs}="","", {v_sh}M{rs})', None, "center"),
            ("I", f'=IF(AND(ISNUMBER(E{rb}),ISNUMBER(F{rb})),F{rb}-E{rb},"")', "0.00", "right"),
            ("J", f'=IF(AND(ISNUMBER(E{rb}),ISNUMBER(F{rb}),E{rb}<>0),(F{rb}-E{rb})/E{rb},"")', "0.00%", "right"),
            ("K", f'=IF(AND(ISNUMBER({v_sh}H{rs}),ISNUMBER({v_sh}J{rs})),{v_sh}J{rs}-{v_sh}H{rs},"")', "0.00", "right"),
            ("L", f'=IF(NOT(ISNUMBER(G{rb})),"",IF(G{rb}<30,"<30 Hz (sin f/THD en TFT)",IF(G{rb}<=100,"30-100 Hz (completo)",">100 Hz (fuera de banda)")))', None, "left"),
            ("M", f'=IF(NOT(ISNUMBER(F{rb})),"",IF(AND(D{rb}="100V",F{rb}>=80.25),"Revisar (>95%)",IF(AND(H{rb}<>"",H{rb}<>"OK"),"Revisar","OK")))', None, "center"),
        ]
        for col, form, fmt, alin in filas_b:
            celda(ws, f"{col}{rb}", form, "formula", formato=fmt, tam=9, alineacion=alin)
        ws.row_dimensions[rb].height = 19
    regla_ok_revisar(ws, f"M{b_ini}:M{b_fin}")

    # ESP: ---------------- Bloque C: Carga + Calidad procesada ----------------
    # ENG: Block C: Processed load + quality
    celda(ws, f"A{c_hdr_row}", "C. Procesamiento — Ensayos con Carga y Calidad (C1..C15)", negrita=True, tam=11)
    ws.row_dimensions[c_hdr_row].height = 20
    enc_c = [
        ("A", "Punto"),
        ("B", "Régimen / Carga"),
        ("C", "Fase"),
        ("D", "N"),
        ("E", "V_tft (V)"),
        ("F", "I_real (A)"),
        ("G", "P_real (W)"),
        ("H", "Q_real (var)"),
        ("I", "S_real (VA)"),
        ("J", "D_real (var)"),
        ("K", "P_3φ est. (W)"),
        ("L", "Error V (%)"),
        ("M", "Error I (%)"),
        ("N", "Chequeo S vs V·I"),
        ("O", "Chequeo IEEE 1459"),
        ("P", "FP / FP1"),
        ("Q", "Estado"),
    ]
    for col, tit in enc_c:
        celda(ws, f"{col}{c_hdr_row + 1}", tit, "encabezado")
    ws.row_dimensions[c_hdr_row + 1].height = 26

    for idx in range(FILAS_TOMA):
        rs = FILA_DATOS_INICIO + idx
        rc = c_ini + idx
        has_meas = f"OR(ISNUMBER({c_sh}I{rs}),ISNUMBER({c_sh}J{rs}),ISNUMBER({c_sh}K{rs}))"
        filas_c = [
            ("A", f"={c_sh}A{rs}", None, "center"),
            ("B", f'=IF({c_sh}C{rs}="","",{c_sh}C{rs})', None, "left"),
            ("C", f'=IF({c_sh}D{rs}="","",{c_sh}D{rs})', None, "center"),
            ("D", f'=IF({has_meas},IF(ISNUMBER({c_sh}F{rs}),{c_sh}F{rs},1),"")', "0", "center"),
            ("E", f'=IF(ISNUMBER({c_sh}I{rs}),{c_sh}I{rs},"")', "0.00", "right"),
            ("F", f'=IF(AND(ISNUMBER({c_sh}J{rs}),ISNUMBER(D{rc}),D{rc}<>0),{c_sh}J{rs}/D{rc},"")', "0.000", "right"),
            ("G", f'=IF(AND(ISNUMBER({c_sh}K{rs}),ISNUMBER(D{rc}),D{rc}<>0),{c_sh}K{rs}/D{rc},"")', "0.00", "right"),
            ("H", f'=IF(AND(ISNUMBER({c_sh}O{rs}),ISNUMBER(D{rc}),D{rc}<>0),{c_sh}O{rs}/D{rc},"")', "0.00", "right"),
            ("I", f'=IF(AND(ISNUMBER({c_sh}P{rs}),ISNUMBER(D{rc}),D{rc}<>0),{c_sh}P{rs}/D{rc},"")', "0.00", "right"),
            ("J", f'=IF(AND(ISNUMBER({c_sh}Q{rs}),ISNUMBER(D{rc}),D{rc}<>0),{c_sh}Q{rs}/D{rc},"")', "0.00", "right"),
            ("K", f'=IF(AND(ISNUMBER(G{rc}),ISNUMBER(SEARCH("-N",C{rc}))),3*G{rc},"")', "0.00", "right"),
            ("L", f'=IF(AND(ISNUMBER(E{rc}),ISNUMBER({c_sh}G{rs}),{c_sh}G{rs}<>0),(E{rc}-{c_sh}G{rs})/{c_sh}G{rs},"")', "0.00%", "right"),
            ("M", f'=IF(AND(ISNUMBER(F{rc}),ISNUMBER({c_sh}H{rs}),{c_sh}H{rs}<>0),(F{rc}-{c_sh}H{rs})/{c_sh}H{rs},"")', "0.00%", "right"),
            ("N", f'=IF(AND(ISNUMBER(I{rc}),ISNUMBER(E{rc}),ISNUMBER(F{rc}),E{rc}*F{rc}<>0),(I{rc}-E{rc}*F{rc})/(E{rc}*F{rc}),"")', "0.00%", "right"),
            ("O", f'=IF(AND(ISNUMBER(G{rc}),ISNUMBER(H{rc}),ISNUMBER(I{rc}),ISNUMBER(J{rc}),I{rc}<>0),(SQRT(G{rc}^2+H{rc}^2+J{rc}^2)-I{rc})/I{rc},"")', "0.00%", "right"),
            ("P", f'=IF(AND(ISNUMBER({c_sh}L{rs}),ISNUMBER({q_sh}E{rs}),{q_sh}E{rs}<>0),{c_sh}L{rs}/{q_sh}E{rs},"")', "0.000", "right"),
            ("Q", f'=IF(AND(NOT(ISNUMBER(E{rc})),NOT(ISNUMBER(F{rc}))),"",'
                  f'IF(OR(AND({c_sh}R{rs}<>"",{c_sh}R{rs}<>"OK"),'
                  f'AND(ISNUMBER({c_sh}J{rs}),{c_sh}J{rs}>8),'
                  f'AND(ISNUMBER(N{rc}),ABS(N{rc})>0.05)),"Revisar","OK"))', None, "center"),
        ]
        for col, form, fmt, alin in filas_c:
            celda(ws, f"{col}{rc}", form, "formula", formato=fmt, tam=9, alineacion=alin)
        ws.row_dimensions[rc].height = 19
    regla_ok_revisar(ws, f"Q{c_ini}:Q{c_fin}")

    # ESP: Bloque D: Método de los dos vatímetros (Blondel) para 3φ-Δ sin neutro
    # ENG: Block D: Two-wattmeter method (Blondel) for 3φ-Δ without neutral
    d_hdr_row = c_fin + 2
    d_ini = d_hdr_row + 2
    d_fin = d_ini + 6
    celda(
        ws, f"A{d_hdr_row}",
        "Bloque D — Potencia trifásica en 3φ-Δ sin neutro (método de los dos vatímetros: pares C1+C2 .. C13+C14)",
        "grupo",
    )
    ws.merge_cells(f"A{d_hdr_row}:H{d_hdr_row}")
    ws.row_dimensions[d_hdr_row].height = 20

    enc_d = [
        ("A", "Par"),
        ("B", "Régimen / Carga"),
        ("C", "Toma 1 (Fase)"),
        ("D", "P1 real (W)"),
        ("E", "Toma 2 (Fase)"),
        ("F", "P2 real (W)"),
        ("G", "P_3φ = P1+P2 (W)"),
        ("H", "Estado par"),
    ]
    for col, tit in enc_d:
        celda(ws, f"{col}{d_hdr_row + 1}", tit, "encabezado")
    ws.row_dimensions[d_hdr_row + 1].height = 24

    for k in range(7):
        r1 = c_ini + 2 * k
        r2 = r1 + 1
        rd = d_ini + k
        celda(ws, f"A{rd}", f"C{2 * k + 1}+C{2 * k + 2}", "id", tam=9)
        filas_d = [
            ("B", f'=IF(B{r1}="","",B{r1})', None, "left"),
            ("C", f'=IF(C{r1}="","",C{r1})', None, "center"),
            ("D", f'=IF(ISNUMBER(G{r1}),G{r1},"")', "0.00", "right"),
            ("E", f'=IF(C{r2}="","",C{r2})', None, "center"),
            ("F", f'=IF(ISNUMBER(G{r2}),G{r2},"")', "0.00", "right"),
            ("G", f'=IF(AND(ISNUMBER(G{r1}),ISNUMBER(G{r2})),G{r1}+G{r2},"")', "0.00", "right"),
            ("H", f'=IF(OR(NOT(ISNUMBER(G{r1})),NOT(ISNUMBER(G{r2}))),"",IF(C{r1}=C{r2},"Revisar","OK"))', None, "center"),
        ]
        for col, form, fmt, alin in filas_d:
            celda(ws, f"{col}{rd}", form, "formula", formato=fmt, tam=9, alineacion=alin)
        ws.row_dimensions[rd].height = 19
    regla_ok_revisar(ws, f"H{d_ini}:H{d_fin}")

    anchos(ws, [
        ("A", "", 10), ("B", "", 18), ("C", "", 14), ("D", "", 16),
        ("E", "", 11), ("F", "", 10), ("G", "", 11), ("H", "", 11),
        ("I", "", 11), ("J", "", 11), ("K", "", 12), ("L", "", 22),
        ("M", "", 15), ("N", "", 14), ("O", "", 15), ("P", "", 10),
        ("Q", "", 10),
    ])
    ws.freeze_panes = "B6"
    configurar_impresion(ws, landscape=True, fit_height=0)


def construir():
    wb = Workbook()
    hoja_caratula(wb)
    hoja_vacio(wb)
    hoja_carga(wb)
    hoja_calidad(wb)
    hoja_analisis(wb)
    return wb


# ESP: ----------------------------------------------------------- Verificación
# ENG: Verification

FUNCIONES_PROHIBIDAS = (
    "XLOOKUP", "LET", "FILTER", "MAXIFS", "MINIFS", "AVERAGEIFS", "IFERROR",
)


def _parentesis_balanceados(formula):
    prof = 0
    en_comillas = False
    for ch in formula:
        if ch == '"':
            en_comillas = not en_comillas
        elif not en_comillas:
            if ch == "(":
                prof += 1
            elif ch == ")":
                prof -= 1
                if prof < 0:
                    return False
    return prof == 0 and not en_comillas


def verificar_planilla(ruta):
    wb = load_workbook(ruta, data_only=False)
    errores = []

    if wb.sheetnames != HOJAS_ESPERADAS:
        errores.append(f"Hojas esperadas {HOJAS_ESPERADAS}, obtenidas {wb.sheetnames}")

    # ESP: 1. Impresión y alturas en filas de toma manual
    # ENG: 1. Printing and heights of the rows filled in by hand
    for nombre in HOJAS_ESPERADAS:
        if nombre not in wb.sheetnames:
            continue
        ws = wb[nombre]
        esp_orient = ws.ORIENTATION_PORTRAIT if nombre == HOJA_CARATULA else ws.ORIENTATION_LANDSCAPE
        if str(ws.page_setup.paperSize) != str(ws.PAPERSIZE_A4):
            errores.append(f"[{nombre}] paperSize={ws.page_setup.paperSize} != A4")
        if ws.page_setup.orientation != esp_orient:
            errores.append(f"[{nombre}] orientación={ws.page_setup.orientation} != {esp_orient}")
        if not ws.sheet_properties.pageSetUpPr.fitToPage or ws.page_setup.fitToWidth != 1:
            errores.append(f"[{nombre}] fitToPage/fitToWidth inválido")
        if nombre != HOJA_ANALISIS and ws.page_setup.fitToHeight != 1:
            errores.append(f"[{nombre}] fitToHeight={ws.page_setup.fitToHeight} != 1")

    for nombre in (HOJA_VACIO, HOJA_CARGA, HOJA_CALIDAD):
        ws = wb[nombre]
        for r in range(FILA_DATOS_INICIO, FILA_DATOS_FIN + 1):
            h = ws.row_dimensions[r].height
            if h is None or h < 25:
                errores.append(f"[{nombre}] fila {r} altura={h} < 25 pt")

    # ESP: 2. Verificar ancho razonable de Hoja Carga (<= 165 chars)
    # ENG: 2. Check a reasonable width of the Load sheet (<= 165 chars)
    ancho_carga = sum(w for _, _, w in COLS_CARGA)
    if ancho_carga > 165:
        errores.append(f"[{HOJA_CARGA}] suma de anchos={ancho_carga} > 165")

    # ESP: 3. Revisar todas las fórmulas de Hoja 5 (4 - Análisis y Contraste)
    # ENG: 3. Review all the formulas of Sheet 5
    ws_an = wb[HOJA_ANALISIS]
    formulas_vistas = 0
    patron_ref_hoja = re.compile(r"'([^']+)'!([A-Z]+)(\d+)(?::([A-Z]+)(\d+))?")
    for row in ws_an.iter_rows():
        for cell in row:
            val = cell.value
            if isinstance(val, str) and val.startswith("="):
                formulas_vistas += 1
                coord = cell.coordinate
                if not _parentesis_balanceados(val):
                    errores.append(f"[{HOJA_ANALISIS}!{coord}] paréntesis desbalanceados: {val}")
                up = val.upper()
                for func in FUNCIONES_PROHIBIDAS:
                    if re.search(rf"\b{func}\s*\(", up):
                        errores.append(f"[{HOJA_ANALISIS}!{coord}] función prohibida {func}: {val}")
                for m in patron_ref_hoja.finditer(val):
                    sh_ref, _, r1s, _, r2s = m.groups()
                    if sh_ref not in wb.sheetnames:
                        errores.append(f"[{HOJA_ANALISIS}!{coord}] hoja inexistente '{sh_ref}'")
                    for rs in (r1s, r2s):
                        if rs is not None and int(rs) == FILA_EJEMPLO:
                            errores.append(f"[{HOJA_ANALISIS}!{coord}] referencia la fila de ejemplo {FILA_EJEMPLO}: {val}")

    # ESP: 4. Chequeo cruzado de columnas clave en fórmulas de Bloque C (fila 40 -> fila 7 de origen)
    # ENG: 4. Cross check of the key columns in the Block C formulas (row 40 -> source row 7)
    r_src = FILA_DATOS_INICIO
    r_dst = 40
    checks_cruzados = {
        f"D{r_dst}": f"'{HOJA_CARGA}'!F{r_src}",   # ESP: Espiras N # ENG: Turns N
        f"E{r_dst}": f"'{HOJA_CARGA}'!I{r_src}",   # ESP: V_tft # ENG: V_tft
        f"F{r_dst}": f"'{HOJA_CARGA}'!J{r_src}",   # ESP: I_real <- I_leída # ENG: I_real <- I_read
        f"G{r_dst}": f"'{HOJA_CARGA}'!K{r_src}",   # ESP: P_real <- P_leída # ENG: P_real <- P_read
        f"H{r_dst}": f"'{HOJA_CARGA}'!O{r_src}",   # ESP: Q_real <- Q_leída # ENG: Q_real <- Q_read
        f"I{r_dst}": f"'{HOJA_CARGA}'!P{r_src}",   # ESP: S_real <- S_leída # ENG: S_real <- S_read
        f"J{r_dst}": f"'{HOJA_CARGA}'!Q{r_src}",   # ESP: D_real <- D_leída # ENG: D_real <- D_read
        f"L{r_dst}": f"'{HOJA_CARGA}'!G{r_src}",   # ESP: Error V <- V_mult # ENG: V error <- V_mult
        f"M{r_dst}": f"'{HOJA_CARGA}'!H{r_src}",   # ESP: Error I <- I_mult # ENG: I error <- I_mult
        f"P{r_dst}": f"'{HOJA_CALIDAD}'!E{r_src}", # ESP: FP / FP1 <- FP1 # ENG: PF / PF1 <- PF1
    }
    for coord, substr in checks_cruzados.items():
        val = ws_an[coord].value or ""
        if substr not in val:
            errores.append(f"[{HOJA_ANALISIS}!{coord}] falta referencia esperada {substr} en {val}")

    # ESP: Chequeo de tolerancia a '---' y vacíos: las operaciones aritméticas deben usar ISNUMBER(...)
    # ENG: Tolerance to '---' and empty cells: the arithmetic operations must use ISNUMBER(...)
    for coord in (f"F{r_dst}", f"G{r_dst}", f"L{r_dst}", f"M{r_dst}", f"N{r_dst}", f"O{r_dst}", f"P{r_dst}"):
        val = ws_an[coord].value or ""
        if "ISNUMBER(" not in val:
            errores.append(f"[{HOJA_ANALISIS}!{coord}] no protege contra '---'/vacíos con ISNUMBER: {val}")

    print(
        f"Verificación completada: {len(wb.sheetnames)} hojas, {formulas_vistas} fórmulas revisadas, "
        f"ancho Hoja Carga={ancho_carga} chars, errores={len(errores)}."
    )
    for err in errores:
        print("  ERROR:", err)
    return len(errores)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--salida", default=SALIDA, help="ruta del .xlsx a escribir")
    parser.add_argument("--verificar", action="store_true", help="verifica estructura, impresión y fórmulas")
    args = parser.parse_args()
    os.makedirs(os.path.dirname(os.path.abspath(args.salida)), exist_ok=True)
    construir().save(args.salida)
    print(f"Planilla escrita en {args.salida}")
    if args.verificar:
        return 1 if verificar_planilla(args.salida) > 0 else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
