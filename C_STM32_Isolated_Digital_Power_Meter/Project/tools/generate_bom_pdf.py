#!/usr/bin/env python3
"""ESP: Genera un PDF imprimible a partir de una o más BOM CSV de KiCad.
ENG: Generates a printable PDF from one or more KiCad BOM CSV files.
"""

from __future__ import annotations

import argparse
import csv
from pathlib import Path
from typing import Iterable


def parse_args() -> argparse.Namespace:
    """ESP: Parsea los argumentos de la línea de comandos.
    ENG: Parses the command line arguments.
    """
    parser = argparse.ArgumentParser(
        description="Genera un PDF A4 apaisado con una o más BOM CSV."
    )
    parser.add_argument(
        "--output",
        type=Path,
        required=True,
        help="Ruta del PDF de salida.",
    )
    parser.add_argument(
        "inputs",
        nargs="+",
        type=Path,
        help="Archivos CSV de BOM de KiCad.",
    )
    return parser.parse_args()


def read_bom(path: Path) -> tuple[list[str], list[list[str]]]:
    """ESP: Lee una BOM CSV y devuelve encabezados y filas.
    ENG: Reads a BOM CSV and returns headers and rows.
    """
    with path.open("r", encoding="utf-8-sig", newline="") as csv_file:
        rows = list(csv.reader(csv_file))

    if not rows:
        raise ValueError(f"La BOM está vacía: {path}")

    return rows[0], rows[1:]


def build_document(output: Path, inputs: Iterable[Path]) -> None:
    """ESP: Construye el PDF con tablas legibles y encabezados repetidos.
    ENG: Builds the PDF with readable tables and repeated headers.
    """
    try:
        from reportlab.lib import colors
        from reportlab.lib.enums import TA_CENTER, TA_LEFT
        from reportlab.lib.pagesizes import A4, landscape
        from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
        from reportlab.lib.units import mm
        from reportlab.platypus import (
            PageBreak,
            Paragraph,
            SimpleDocTemplate,
            Spacer,
            Table,
            TableStyle,
        )
    except ImportError as error:
        raise RuntimeError(
            "Falta reportlab. Instalar con: python -m pip install reportlab"
        ) from error

    output.parent.mkdir(parents=True, exist_ok=True)
    page_width, page_height = landscape(A4)
    document = SimpleDocTemplate(
        str(output),
        pagesize=(page_width, page_height),
        rightMargin=10 * mm,
        leftMargin=10 * mm,
        topMargin=10 * mm,
        bottomMargin=10 * mm,
        title="Bill of Materials - Power Meter",
        author="Power Meter",
    )

    styles = getSampleStyleSheet()
    title_style = ParagraphStyle(
        "BomTitle",
        parent=styles["Title"],
        fontName="Helvetica-Bold",
        fontSize=16,
        leading=19,
        alignment=TA_CENTER,
        spaceAfter=5 * mm,
    )
    section_style = ParagraphStyle(
        "BomSection",
        parent=styles["Heading2"],
        fontName="Helvetica-Bold",
        fontSize=12,
        leading=14,
        alignment=TA_LEFT,
        spaceBefore=2 * mm,
        spaceAfter=3 * mm,
    )
    cell_style = ParagraphStyle(
        "BomCell",
        parent=styles["BodyText"],
        fontName="Helvetica",
        fontSize=7,
        leading=8,
        alignment=TA_LEFT,
    )
    header_style = ParagraphStyle(
        "BomHeader",
        parent=cell_style,
        fontName="Helvetica-Bold",
        textColor=colors.white,
        alignment=TA_CENTER,
    )

    story = [Paragraph("Bill of Materials — Power Meter", title_style)]
    for index, input_path in enumerate(inputs):
        headers, rows = read_bom(input_path)
        story.append(Paragraph(input_path.stem, section_style))
        table_data = [
            [Paragraph(str(value), header_style) for value in headers]
        ]
        table_data.extend(
            [[Paragraph(str(value), cell_style) for value in row] for row in rows]
        )

        column_widths = _column_widths(headers)
        table = Table(table_data, colWidths=column_widths, repeatRows=1)
        table.setStyle(
            TableStyle(
                [
                    ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#1F4E78")),
                    ("GRID", (0, 0), (-1, -1), 0.25, colors.HexColor("#A6A6A6")),
                    ("VALIGN", (0, 0), (-1, -1), "TOP"),
                    ("LEFTPADDING", (0, 0), (-1, -1), 3),
                    ("RIGHTPADDING", (0, 0), (-1, -1), 3),
                    ("TOPPADDING", (0, 0), (-1, -1), 2),
                    ("BOTTOMPADDING", (0, 0), (-1, -1), 2),
                    (
                        "ROWBACKGROUNDS",
                        (0, 1),
                        (-1, -1),
                        [colors.white, colors.HexColor("#EAF2F8")],
                    ),
                ]
            )
        )
        story.append(table)
        if index < len(list(inputs)) - 1:
            story.append(PageBreak())

    document.build(story)


def _column_widths(headers: list[str]) -> list[float]:
    """ESP: Calcula anchos de columna para una hoja A4 apaisada.
    ENG: Calculates the column widths for a landscape A4 page.
    """
    from reportlab.lib.units import mm

    preferred = {
        "Reference": 42,
        "Value": 38,
        "Footprint": 92,
        "QUANTITY": 20,
    }
    widths = [preferred.get(header, 35) for header in headers]
    available = 277
    scale = available / sum(widths)
    return [width * scale * mm for width in widths]


def main() -> int:
    """ESP: Punto de entrada del generador.
    ENG: Entry point of the generator.
    """
    arguments = parse_args()
    inputs = list(arguments.inputs)
    build_document(arguments.output, inputs)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
