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

"""ESP: Punto de entrada del visor ADC por UART.
ENG: Entry point of the UART ADC viewer.
"""

import sys

from PyQt6.QtWidgets import QApplication

from adc_viewer.license_dialog import (
    LICENSE_FILENAME, THIRD_PARTY_FILENAME, LicenseDialog, resolve_notice_path,
)
from adc_viewer.main_window import MainWindow


def run_self_test() -> int:
    """ESP: Verifica arranque GUI y carga real de licencia y avisos embebidos.
    ENG: Checks the GUI start and the loading of the embedded license and notices.
    """
    _ = QApplication.instance() or QApplication(sys.argv[:1])
    window = MainWindow()
    dialog = LicenseDialog(window)
    try:
        license_path = resolve_notice_path(LICENSE_FILENAME)
        third_party_path = resolve_notice_path(THIRD_PARTY_FILENAME)
        if license_path is None or third_party_path is None:
            print(
                f"Faltan archivos de licencia: LICENSE={license_path}, "
                f"THIRD_PARTY_NOTICES.md={third_party_path}",
                file=sys.stderr,
            )
            return 1
        license_text = dialog.license_text.toPlainText()
        third_party_text = dialog.third_party_text.toPlainText()
        if "GNU GENERAL PUBLIC LICENSE" not in license_text:
            print("LICENSE cargado no contiene GNU GENERAL PUBLIC LICENSE.", file=sys.stderr)
            return 1
        if "Avisos de terceros" not in third_party_text or "PyQt6" not in third_party_text:
            print("THIRD_PARTY_NOTICES.md cargado no contiene los avisos esperados.", file=sys.stderr)
            return 1
        return 0
    finally:
        dialog.close()
        window.close()


def main(argv=None) -> int:
    """ESP: Inicia la aplicación gráfica o ejecuta el autochequeo de empaquetado.
    ENG: Starts the graphical application or runs the packaging self-check.
    """
    args = sys.argv[1:] if argv is None else list(argv)
    if "--self-test" in args:
        return run_self_test()
    application = QApplication(sys.argv)
    window = MainWindow()
    window.show()
    return application.exec()


if __name__ == "__main__":
    raise SystemExit(main())
