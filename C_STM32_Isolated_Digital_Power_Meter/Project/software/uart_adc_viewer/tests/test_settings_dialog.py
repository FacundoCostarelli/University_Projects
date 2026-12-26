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

"""ESP: Pruebas de opciones visibles del diálogo de configuración.
ENG: Tests of the visible options of the settings dialog.
"""

import os
import tempfile
import unittest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PyQt6.QtCore import QSettings
from PyQt6.QtWidgets import QApplication

from adc_viewer.config import AppConfig
from adc_viewer.settings_dialog import SettingsDialog


class SettingsDialogTests(unittest.TestCase):
    """ESP: Evita volver a exponer controles sin backend operativo.
    ENG: Avoids showing again controls without a working backend.
    """

    @classmethod
    def setUpClass(cls):
        cls.app = QApplication.instance() or QApplication([])

    def test_unimplemented_preferences_are_hidden(self):
        with tempfile.TemporaryDirectory() as directory:
            config = AppConfig(QSettings(os.path.join(directory, "test.ini"), QSettings.Format.IniFormat))
            dialog = SettingsDialog(config)
            hidden = (("communication", "clear_parser_on_reconnect"),
                ("acquisition", "visual_pause_only"), ("logging", "save_log"),
                ("logging", "export_format"), ("logging", "include_raw"),
                ("logging", "include_processed"), ("logging", "include_metadata"))
            for key in hidden:
                self.assertNotIn(key, dialog.widgets)
            dialog.close()
