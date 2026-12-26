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

"""ESP: Pruebas de configuración persistente y perfiles.
ENG: Tests of the persistent configuration and profiles.
"""

from copy import deepcopy
import json
from pathlib import Path
import tempfile
import unittest

from PyQt6.QtCore import QSettings

from adc_viewer.config import (
    AppConfig, DEFAULTS, SCHEMA_VERSION, DEFAULT_VOLTAGE_RANGE, VOLTAGE_RANGE_BY_ID,
)


class ConfigTests(unittest.TestCase):
    """ESP: Usa INI temporales; no modifica preferencias del usuario.
    ENG: Uses temporary INI files; it does not change the user preferences.
    """

    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.path = str(Path(self.directory.name) / "settings.ini")

    def tearDown(self):
        self.directory.cleanup()

    def config(self):
        return AppConfig(QSettings(self.path, QSettings.Format.IniFormat))

    def test_first_run_uses_defaults(self):
        config = self.config(); self.assertEqual(config.values, DEFAULTS); self.assertEqual(config.warnings, [])

    def test_save_and_restore(self):
        config = self.config(); config.values["communication"]["baud_rate"] = 460800; config.save()
        self.assertEqual(self.config().values["communication"]["baud_rate"], 460800)

    def test_incomplete_config_keeps_valid_fields(self):
        settings = QSettings(self.path, QSettings.Format.IniFormat)
        settings.setValue("preferences_json", json.dumps({"schema_version": SCHEMA_VERSION, "values": {"communication": {"baud_rate": 115200}}}))
        config = self.config(); self.assertEqual(config.values["communication"]["baud_rate"], 115200); self.assertEqual(config.values["alarms"]["clip_high"], 4087)

    def test_corrupt_config_does_not_abort(self):
        settings = QSettings(self.path, QSettings.Format.IniFormat); settings.setValue("preferences_json", "{bad")
        config = self.config(); self.assertEqual(config.values, DEFAULTS); self.assertTrue(config.warnings)

    def test_wrong_type_and_range_are_replaced(self):
        source = deepcopy(DEFAULTS); source["communication"]["baud_rate"] = "fast"; source["communication"]["stale_timeout_s"] = -2.0
        warnings = []; values = AppConfig.validate(source, warnings)
        self.assertEqual(values["communication"]["baud_rate"], DEFAULTS["communication"]["baud_rate"]); self.assertGreaterEqual(len(warnings), 2)

    def test_unsupported_units_are_replaced(self):
        source = deepcopy(DEFAULTS); source["magnitudes"]["voltage_unit"] = "kV"; source["magnitudes"]["current_unit"] = "mA"
        warnings = []; values = AppConfig.validate(source, warnings)
        self.assertEqual(values["magnitudes"]["voltage_unit"], "V"); self.assertEqual(values["magnitudes"]["current_unit"], "mA")
        self.assertIn("Valor no admitido: magnitudes/voltage_unit.", warnings)

    def test_integer_y_limits_are_preserved(self):
        source = deepcopy(DEFAULTS); source["visualization"]["y_min"] = -10; source["visualization"]["y_max"] = 10
        self.assertEqual(AppConfig.validate(source)["visualization"]["y_min"], -10)

    def test_old_version_is_migrated(self):
        settings = QSettings(self.path, QSettings.Format.IniFormat); settings.setValue("preferences_json", json.dumps({"schema_version": 1, "values": DEFAULTS}))
        self.assertTrue(any("migrada" in item for item in self.config().warnings))

    def test_reset_does_not_clear_calibration(self):
        config = self.config(); config.settings.setValue("calibration/channel_0/gain", 1.1); config.reset_preferences()
        self.assertEqual(config.settings.value("calibration/channel_0/gain", type=float), 1.1)

    def test_profile_persistence(self):
        config = self.config(); values = deepcopy(DEFAULTS); values["magnitudes"]["frequency_max_hz"] = 300.0; config.save_profiles({"Banco 300 Hz": values})
        self.assertEqual(self.config().profiles()["Banco 300 Hz"]["magnitudes"]["frequency_max_hz"], 300.0)

    def test_valid_export_import(self):
        config = self.config(); target = str(Path(self.directory.name) / "profile.json"); config.export_profile(target, "Laboratorio"); values, warnings = config.import_profile(target)
        self.assertEqual(values, config.values); self.assertEqual(warnings, [])

    def test_invalid_import(self):
        target = Path(self.directory.name) / "invalid.json"; target.write_text("[]", encoding="utf-8")
        with self.assertRaises(ValueError): self.config().import_profile(str(target))

    def test_unknown_fields_are_ignored(self):
        source = deepcopy(DEFAULTS); source["execute"] = "never"; warnings = []; self.assertNotIn("execute", AppConfig.validate(source, warnings)); self.assertTrue(warnings)

    def test_defaults_center_voltage_and_100a_current_around_zero(self):
        self.assertEqual(DEFAULTS["scaling"]["voltage_range"], "10 V")
        self.assertAlmostEqual(DEFAULTS["scaling"]["voltage_gain"], 20.0 / 4095.0, places=9)
        self.assertAlmostEqual(DEFAULTS["scaling"]["voltage_offset"], -10.0, places=6)
        self.assertAlmostEqual(DEFAULTS["scaling"]["current_gain"], 200.0 / 4095.0, places=9)
        self.assertAlmostEqual(DEFAULTS["scaling"]["current_offset"], -100.0, places=6)
        self.assertAlmostEqual(DEFAULTS["visualization"]["y_min"], -10.0, places=6)
        self.assertAlmostEqual(DEFAULTS["visualization"]["y_max"], 10.0, places=6)

    def test_legacy_raw_adc_scaling_is_migrated_to_zero_centered_defaults(self):
        legacy = deepcopy(DEFAULTS)
        legacy["communication"]["last_port"] = "COM6"
        legacy["visualization"]["y_min"] = 0
        legacy["visualization"]["y_max"] = 4095
        legacy["scaling"] = {
            "voltage_gain": 1.0, "voltage_offset": 0.0,
            "current_gain": 1.0, "current_offset": 0.0,
        }
        settings = QSettings(self.path, QSettings.Format.IniFormat)
        settings.setValue("preferences_json", json.dumps({"schema_version": 4, "values": legacy}))
        config = self.config()
        self.assertEqual(config.values["communication"]["last_port"], "COM6")
        self.assertAlmostEqual(config.values["scaling"]["voltage_offset"], -10.0, places=6)
        self.assertAlmostEqual(config.values["scaling"]["current_offset"], -100.0, places=6)
        self.assertAlmostEqual(config.values["visualization"]["y_min"], -10.0, places=6)
        self.assertAlmostEqual(config.values["visualization"]["y_max"], 10.0, places=6)

    def test_default_voltage_range_is_10v(self):
        self.assertEqual(DEFAULT_VOLTAGE_RANGE, "10 V")
        self.assertEqual(VOLTAGE_RANGE_BY_ID[1], "0,1 V")
        self.assertEqual(VOLTAGE_RANGE_BY_ID[2], "1 V")
        self.assertEqual(VOLTAGE_RANGE_BY_ID[3], "10 V")
        self.assertEqual(VOLTAGE_RANGE_BY_ID[4], "100 V")
        self.assertEqual(VOLTAGE_RANGE_BY_ID[5], "220 Vrms (±400 V)")
        config = self.config()
        self.assertEqual(config.values["scaling"]["voltage_range"], "10 V")
        self.assertAlmostEqual(config.values["visualization"]["y_min"], -10.0, places=6)
        self.assertAlmostEqual(config.values["visualization"]["y_max"], 10.0, places=6)

