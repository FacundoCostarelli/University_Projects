"""ESP: Pruebas del generador del registro de calibración compilado.

El formato binario es el de `calibration_record.c` (v2, 144 bytes) y los
límites son los de `calibration_table.c` (D2 del plan de calibración por
rango). La prueba cruzada en C, en `test_calibration_table.c`, carga el
fixture generado y comprueba que el firmware lo acepta con los mismos
valores.
ENG: Tests of the generator of the compiled calibration record.
The binary format is that of `calibration_record.c` (v2, 144 bytes) and the limits are those of
`calibration_table.c`. The cross test in C, in `test_calibration_table.c`, loads the generated
fixture and checks that the firmware accepts it with the same values.
"""

import copy
import json
import math
import pathlib
import re
import struct
import tempfile
import unittest

from tools import generate_calibration_data as gen

REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
FIRMWARE_DIR = REPO_ROOT / "firmware" / "stm32-f446re-power-meter"
FIXTURE_DIR = FIRMWARE_DIR / "tests" / "fixtures"
FIXTURE_JSON = FIXTURE_DIR / "calibracion_ejemplo.json"
FIXTURE_HEADER = FIXTURE_DIR / "calibration_record_ejemplo.h"
FIXTURE_P2_JSON = FIXTURE_DIR / "calibracion_ejemplo_p2.json"
EXAMPLE_REPORT = "firmware/stm32-f446re-power-meter/tests/fixtures/calibracion_ejemplo.md"


def example() -> dict:
    """ESP: Devuelve una copia del JSON de ejemplo.
    ENG: Returns a copy of the example JSON.
    """
    return json.loads(FIXTURE_JSON.read_text(encoding="utf-8"))


def build(data: dict) -> bytes:
    """ESP: Valida y serializa un JSON de coeficientes.
    ENG: Validates and serializes a coefficients JSON.
    """
    return gen.build_record(data, REPO_ROOT)


class RecordFormatTests(unittest.TestCase):
    """ESP: Formato binario: CRC, largo y offsets de D1.
    ENG: Binary format: CRC, length and offsets.
    """

    def test_crc_check_value(self) -> None:
        self.assertEqual(gen.crc32(b"123456789"), 0xCBF43926)

    def test_length_is_144(self) -> None:
        self.assertEqual(len(build(example())), 144)

    def test_field_offsets_match_d1(self) -> None:
        data = example()
        data["tension"]["220V"]["phase_delay_us"] = 123.0
        data["current_range_id"] = 1
        record = build(data)

        magic, version, payload = struct.unpack_from("<IHH", record, 0)
        self.assertEqual((magic, version, payload), (0x4C434D50, 2, 132))
        gain_10v, offset_10v = struct.unpack_from("<2f", record, 8 + 3 * 8)
        self.assertAlmostEqual(gain_10v, data["tension"]["10V"]["gain"], places=5)
        self.assertAlmostEqual(offset_10v, data["tension"]["10V"]["offset"], places=4)
        gain_100a, offset_100a = struct.unpack_from("<2f", record, 56 + 1 * 8)
        self.assertEqual(gain_100a, data["corriente"]["100A_1V"]["gain"])
        self.assertAlmostEqual(offset_100a, data["corriente"]["100A_1V"]["offset"], places=4)
        self.assertEqual(struct.unpack_from("<f", record, 96 + 5 * 4)[0], 123.0)
        self.assertAlmostEqual(struct.unpack_from("<f", record, 120)[0], 3.3, places=6)
        range_id, voltage_mask, current_mask, phase_mask = struct.unpack_from(
            "<4I", record, 124
        )
        self.assertEqual(range_id, 1)
        self.assertEqual(voltage_mask, (1 << 3) | (1 << 4))
        self.assertEqual(current_mask, 1 << 1)
        self.assertEqual(phase_mask, 1 << 4)
        self.assertEqual(struct.unpack_from("<I", record, 140)[0],
                         gen.crc32(record[:140]))

    def test_missing_slots_get_nominal_and_unvalidated(self) -> None:
        data = example()
        del data["tension"]["1V"]
        record = build(data)

        gain, offset = struct.unpack_from("<2f", record, 8 + 2 * 8)
        self.assertAlmostEqual(gain, 1.0 / 1.65, places=6)
        self.assertAlmostEqual(offset, -1.0, places=6)
        gain, offset = struct.unpack_from("<2f", record, 56 + 4 * 8)
        self.assertEqual((gain, offset), (1.0, struct.unpack("<f", struct.pack("<f", -1.65))[0]))
        self.assertFalse(struct.unpack_from("<I", record, 128)[0] & (1 << 2))


class ValidationTests(unittest.TestCase):
    """ESP: Rechazos antes de compilar, con el criterio de D1, D2 y D7.
    ENG: Rejections before compiling.
    """

    def assert_rejected(self, data: dict, fragment: str) -> None:
        with self.assertRaises(gen.CalibrationDataError) as raised:
            build(data)
        self.assertIn(fragment, str(raised.exception))

    def test_example_is_accepted(self) -> None:
        build(example())

    def test_missing_report_is_rejected(self) -> None:
        data = example()
        del data["informe"]
        self.assert_rejected(data, "informe")

    def test_validated_with_nonexistent_report_is_rejected(self) -> None:
        data = example()
        data["informe"] = "docs/calibration/no-existe.md"
        self.assert_rejected(data, "no existe")

    def test_phase_without_voltage_validation_is_rejected(self) -> None:
        data = example()
        data["tension"]["100V"]["validado"] = False
        self.assert_rejected(data, "fase_validada")

    def test_phase_without_sensor_validation_is_rejected(self) -> None:
        data = example()
        data["corriente"]["100A_1V"]["validado"] = False
        self.assert_rejected(data, "sensor")

    def test_phase_in_low_ranges_is_rejected(self) -> None:
        for name in ("0V1", "1V", "10V"):
            data = example()
            data["tension"][name].update(
                {"validado": True, "gain": gen.nominal_voltage_gain(name),
                 "offset": -gen.nominal_voltage_gain(name) * 1.65,
                 "fase_validada": True, "phase_delay_us": 100.0}
            )
            with self.subTest(name=name):
                self.assert_rejected(data, "100V y 220V")

    def test_voltage_gain_outside_forty_percent_is_rejected(self) -> None:
        accepted = example()
        accepted["tension"]["10V"]["gain"] *= 1.32
        accepted["tension"]["10V"]["offset"] *= 1.32
        build(accepted)

        data = example()
        data["tension"]["10V"]["gain"] *= 1.41
        data["tension"]["10V"]["offset"] *= 1.41
        self.assert_rejected(data, "ganancia")

    def test_rest_outside_window_is_rejected(self) -> None:
        for rest_v in (1.40, 1.90):
            data = example()
            data["tension"]["10V"]["offset"] = -data["tension"]["10V"]["gain"] * rest_v
            with self.subTest(rest_v=rest_v):
                self.assert_rejected(data, "reposo")

    def test_current_gain_between_windows_is_rejected(self) -> None:
        for gain in (40.0, 1.0):
            data = example()
            data["corriente"]["100A_1V"].update({"gain": gain, "offset": -gain * 1.65})
            with self.subTest(gain=gain):
                self.assert_rejected(data, "ganancia")

    def test_current_gain_in_x1_window_is_accepted(self) -> None:
        data = example()
        data["corriente"]["100A_1V"].update({"gain": 101.0, "offset": -101.0 * 1.65})
        build(data)

    def test_delay_above_limit_is_rejected(self) -> None:
        data = example()
        data["tension"]["100V"]["phase_delay_us"] = -600.0
        self.assert_rejected(data, "retardo")

    def test_unvalidated_slot_is_not_limited(self) -> None:
        data = example()
        data["tension"]["1V"].update({"gain": 99.0, "offset": 0.0, "validado": False})
        build(data)

    def test_non_finite_is_rejected(self) -> None:
        data = example()
        data["tension"]["1V"]["gain"] = math.nan
        self.assert_rejected(data, "finito")

    def test_unknown_slot_is_rejected(self) -> None:
        data = example()
        data["tension"]["110V"] = copy.deepcopy(data["tension"]["100V"])
        self.assert_rejected(data, "110V")

    def test_validated_slot_needs_measured_fields(self) -> None:
        for field in ("gain", "offset"):
            data = example()
            del data["tension"]["10V"][field]
            with self.subTest(field=field):
                self.assert_rejected(data, field)
        data = example()
        del data["corriente"]["100A_1V"]["gain"]
        self.assert_rejected(data, "gain")

    def test_validated_phase_needs_measured_delay(self) -> None:
        data = example()
        del data["tension"]["100V"]["phase_delay_us"]
        self.assert_rejected(data, "phase_delay_us")

    def test_validation_flags_must_be_booleans(self) -> None:
        for value in (1, "true", None):
            data = example()
            data["tension"]["10V"]["validado"] = value
            with self.subTest(value=value):
                self.assert_rejected(data, "validado")
        data = example()
        data["tension"]["100V"]["fase_validada"] = "si"
        self.assert_rejected(data, "fase_validada")

    def test_unknown_top_level_field_is_rejected(self) -> None:
        data = example()
        data["corrientes"] = data.pop("corriente")
        self.assert_rejected(data, "corrientes")

    def test_malformed_sections_are_rejected_without_traceback(self) -> None:
        cases = (
            ("tension", None, "tension"),
            ("tension", {"10V": 3.0}, "tension.10V"),
            ("corriente", [], "corriente"),
        )
        for key, value, fragment in cases:
            data = example()
            data[key] = value
            with self.subTest(key=key, value=value):
                self.assert_rejected(data, fragment)

    def test_values_outside_float32_are_rejected(self) -> None:
        data = example()
        data["tension"]["1V"]["gain"] = 1.0e39
        self.assert_rejected(data, "float32")

    def test_report_list_with_every_report(self) -> None:
        data = example()
        data["informe"] = [EXAMPLE_REPORT, EXAMPLE_REPORT]
        build(data)
        data["informe"] = [EXAMPLE_REPORT, "docs/calibration/no-existe.md"]
        self.assert_rejected(data, "no existe")
        data["informe"] = []
        self.assert_rejected(data, "informe")

    def test_bad_sensor_and_reference_are_rejected(self) -> None:
        data = example()
        data["current_range_id"] = 0
        self.assert_rejected(data, "current_range_id")
        data = example()
        data["reference_voltage"] = 3.7
        self.assert_rejected(data, "reference_voltage")


class OutputTests(unittest.TestCase):
    """ESP: Archivos generados y su vínculo con el firmware.
    ENG: Generated files and their link with the firmware.
    """

    def test_c_output_defines_calibration_data_get(self) -> None:
        text = gen.render_c(build(example()), "datos.json", example())
        self.assertIn("void calibration_data_get(const uint8_t **data, uint32_t *size)", text)
        self.assertIn('#include "calibration_data.h"', text)
        self.assertIn("144U", text)

    def test_fixture_header_is_up_to_date(self) -> None:
        expected = gen.render_header(build(example()), FIXTURE_JSON.name, example())
        self.assertEqual(FIXTURE_HEADER.read_text(encoding="utf-8"), expected)

    def test_comment_terminator_in_text_does_not_break_c(self) -> None:
        data = example()
        data["origen"] = "ejemplo */ roto"
        text = gen.render_c(build(data), "datos.json", data)
        self.assertEqual(text.count("*/"), 1)

    def test_p2_example_validates_only_10v_and_sensor(self) -> None:
        data = json.loads(FIXTURE_P2_JSON.read_text(encoding="utf-8"))
        record = build(data)
        voltage_mask, current_mask, phase_mask = struct.unpack_from("<3I", record, 128)
        self.assertEqual(voltage_mask, 1 << 3)
        self.assertEqual(current_mask, 1 << 1)
        self.assertEqual(phase_mask, 0)
        self.assertEqual(data["origen"], "ejemplo de prueba, no medido")

    def test_example_is_marked_as_not_measured(self) -> None:
        data = example()
        self.assertEqual(data["origen"], "ejemplo de prueba, no medido")
        self.assertEqual(data["informe"], EXAMPLE_REPORT)

    def test_cli_writes_c_file(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            output = pathlib.Path(folder) / "calibration_data.c"
            self.assertEqual(gen.main([str(FIXTURE_JSON), "--salida", str(output)]), 0)
            self.assertIn("calibration_data_get", output.read_text(encoding="utf-8"))

    def test_cli_reports_errors_without_writing(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            source = pathlib.Path(folder) / "malo.json"
            data = example()
            del data["informe"]
            source.write_text(json.dumps(data), encoding="utf-8")
            output = pathlib.Path(folder) / "calibration_data.c"
            self.assertEqual(gen.main([str(source), "--salida", str(output)]), 1)
            self.assertFalse(output.exists())


class FirmwareConstantsTests(unittest.TestCase):
    """ESP: Los límites del generador son los del firmware.
    ENG: The limits of the generator are those of the firmware.
    """

    def test_limits_match_calibration_table(self) -> None:
        table = (FIRMWARE_DIR / "Core" / "Src" / "calibration_table.c").read_text(encoding="utf-8")
        header = (FIRMWARE_DIR / "Core" / "Inc" / "calibration_table.h").read_text(encoding="utf-8")

        def constant(text: str, name: str) -> float:
            match = re.search(rf"#define {name}\s+\(?([-0-9.]+)f", text)
            self.assertIsNotNone(match, name)
            return float(match.group(1))

        self.assertEqual(constant(table, "VOLTAGE_GAIN_TOLERANCE"),
                         gen.VOLTAGE_GAIN_TOLERANCE)
        self.assertEqual(constant(table, "CURRENT_GAIN_TOLERANCE"),
                         gen.CURRENT_GAIN_TOLERANCE)
        self.assertEqual(constant(table, "REST_TOLERANCE"), gen.REST_TOLERANCE)
        self.assertEqual(constant(table, "REST_NOMINAL_V"), gen.REST_NOMINAL_V)
        self.assertEqual(constant(table, "AFE_GAIN_X13_LOW"), gen.AFE_GAIN_X13_LOW)
        self.assertEqual(constant(table, "AFE_GAIN_X13_HIGH"), gen.AFE_GAIN_X13_HIGH)
        self.assertEqual(constant(table, "AFE_GAIN_X1_HIGH"), gen.AFE_GAIN_X1_HIGH)
        self.assertIn("(26.0f / 27.0f)", table)
        self.assertEqual(gen.AFE_GAIN_X1_LOW, 26.0 / 27.0)
        self.assertEqual(constant(header, "CALIBRATION_TABLE_MAX_PHASE_DELAY_US"),
                         gen.MAX_PHASE_DELAY_US)


if __name__ == "__main__":
    unittest.main()
