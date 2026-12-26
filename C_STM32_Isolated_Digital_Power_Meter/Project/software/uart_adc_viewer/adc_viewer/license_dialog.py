# Power Meter — Visor de adquisición ADC por UART / UART ADC acquisition viewer
# Copyright (C) 2026 Grupo 5 — Medidas Electrónicas I (R4053), UTN FRBA
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""ESP: Diálogo con la licencia del proyecto y los avisos de terceros.
ENG: Dialog with the project license and the third-party notices.
"""

from pathlib import Path
import sys

from PyQt6.QtWidgets import (
    QDialog, QDialogButtonBox, QLabel, QTabWidget, QTextBrowser, QVBoxLayout,
)

LICENSE_FILENAME = "LICENSE"
THIRD_PARTY_FILENAME = "THIRD_PARTY_NOTICES.md"

LICENSE_FALLBACK = (
    "# GNU GENERAL PUBLIC LICENSE (GPL-3.0)\n\n"
    "Copyright (C) 2026 Grupo 5 — Medidas Electrónicas I (R4053), UTN FRBA.\n\n"
    "Este visor se distribuye bajo GNU General Public License v3.0 (o posterior).\n"
    "Sin garantía metrológica ni de seguridad eléctrica.\n\n"
    "Consulte el texto completo en `software/uart_adc_viewer/LICENSE`."
)

THIRD_PARTY_FALLBACK = (
    "# Avisos de terceros\n\n"
    "Dependencias del visor Python:\n\n"
    "- **PyQt6** (incl. `PyQt6-Qt6` y `PyQt6-sip`): GPL-3.0 / licencia comercial Riverbank.\n"
    "- **pyqtgraph**: MIT.\n"
    "- **pyserial**: BSD-3-Clause.\n"
    "- **NumPy**: BSD-3-Clause.\n"
    "- **colorama**: BSD-3-Clause (dependencia transitiva de `pyqtgraph`).\n\n"
    "Consulte `THIRD_PARTY_NOTICES.md` en el repositorio o paquete de entrega."
)

DOCUMENT_CSS = (
    "body { color: #1B2733; line-height: 1.45; }"
    "h1 { color: #12344D; font-size: 16px; margin: 6px 0 8px 0; }"
    "h2 { color: #12344D; font-size: 14px; margin: 12px 0 6px 0; }"
    "h3 { color: #1677B8; font-size: 12px; margin: 10px 0 4px 0; }"
    "p, li { margin-bottom: 6px; }"
    "code { background-color: #EEF3F7; padding: 1px 4px; font-family: 'DejaVu Sans Mono', monospace; }"
    "pre { background-color: #F4F7F9; border: 1px solid #D8E0E6; padding: 8px; }"
    "table { border-collapse: collapse; margin: 8px 0; width: 100%; }"
    "th, td { border: 1px solid #D8E0E6; padding: 4px 8px; text-align: left; }"
    "th { background-color: #F3F6F8; font-weight: bold; }"
    "a { color: #1677B8; }"
)


def resolve_notice_path(filename: str) -> Path | None:
    """ESP: Busca un archivo de aviso en bundle PyInstaller, binario, módulo, repo o cwd.
    ENG: Looks for a notice file in the PyInstaller bundle, binary, module, repo or cwd.
    """
    candidates: list[Path] = []
    meipass = getattr(sys, "_MEIPASS", None)
    if meipass:
        candidates.append(Path(meipass) / filename)
    candidates.append(Path(sys.executable).resolve().parent / filename)
    candidates.append(Path(__file__).resolve().parents[1] / filename)
    candidates.append(Path(__file__).resolve().parents[3] / filename)
    candidates.append(Path.cwd() / filename)
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


def load_notice_text(filename: str, fallback: str) -> str:
    """ESP: Lee un aviso UTF-8 desde disco o devuelve un respaldo informativo.
    ENG: Reads a UTF-8 notice from disk or returns a fallback text.
    """
    path = resolve_notice_path(filename)
    if path is None:
        return fallback
    try:
        return path.read_text(encoding="utf-8")
    except OSError:
        return fallback


class LicenseDialog(QDialog):
    """ESP: Muestra la licencia del proyecto y los avisos de software de terceros.
    ENG: Shows the project license and the third-party software notices.
    """

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setWindowTitle("Licencia y avisos de terceros — Power Meter")
        self.setMinimumSize(700, 520)
        layout = QVBoxLayout(self)

        summary = QLabel(
            "Power Meter · Visor UART — © 2026 Grupo 5 UTN FRBA · "
            "Licencia GNU GPL-3.0 · Sin garantía metrológica ni de seguridad eléctrica.\n"
            "Contacto: ebelmonte@frba.utn.edu.ar · Depto. de Ingeniería Electrónica, "
            "UTN FRBA (CABA, Argentina)."
        )
        summary.setWordWrap(True)
        layout.addWidget(summary)

        self.tabs = QTabWidget()
        self.license_text = self._make_viewer(
            load_notice_text(LICENSE_FILENAME, LICENSE_FALLBACK)
        )
        self.third_party_text = self._make_viewer(
            load_notice_text(THIRD_PARTY_FILENAME, THIRD_PARTY_FALLBACK)
        )
        self.tabs.addTab(self.license_text, "Licencia (GNU GPL-3.0)")
        self.tabs.addTab(self.third_party_text, "Avisos de terceros")
        layout.addWidget(self.tabs)

        buttons = QDialogButtonBox()
        close_button = buttons.addButton("Cerrar", QDialogButtonBox.ButtonRole.AcceptRole)
        close_button.clicked.connect(self.accept)
        layout.addWidget(buttons)

    @staticmethod
    def _make_viewer(content: str) -> QTextBrowser:
        viewer = QTextBrowser()
        viewer.setReadOnly(True)
        viewer.setOpenExternalLinks(True)
        viewer.setStyleSheet(
            "QTextBrowser { background: white; color: #1B2733; "
            "border: 1px solid #D8E0E6; border-radius: 4px; padding: 10px; "
            "font-family: 'DejaVu Sans'; font-size: 12px; }"
        )
        viewer.document().setDefaultStyleSheet(DOCUMENT_CSS)
        viewer.setMarkdown(content)
        return viewer
