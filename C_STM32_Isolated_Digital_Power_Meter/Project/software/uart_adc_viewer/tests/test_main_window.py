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

"""ESP: Pruebas funcionales de GUI sin STM32 física.
ENG: Functional tests of the GUI without a physical STM32.
"""

import os
import tempfile
import unittest
from unittest.mock import patch

import numpy as np

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PyQt6.QtCore import QSettings
from PyQt6.QtWidgets import QApplication, QLabel

from adc_viewer.acquisition import AcquisitionState
from adc_viewer.config import UNIT_FACTORS, AppConfig
from adc_viewer.license_dialog import LicenseDialog, load_notice_text
from adc_viewer.main_window import MainWindow
import app as viewer_app
from adc_viewer.protocol import (
    MeasurementFrame, PowerMeasurementFrame, SampleFrame,
    POWER_FLAG_CALIBRATION_IDENTITY, POWER_FLAG_CURRENT_THD_INVALID,
    POWER_FLAG_ADC_DISCONTINUITY, POWER_FLAG_INVALID, POWER_FLAG_FUNDAMENTAL_INVALID,
    POWER_FLAG_PHASE_UNCALIBRATED, POWER_FLAG_RANGE_UNSTABLE,
    POWER_FLAG_VOLTAGE_CLIPPED, POWER_FLAG_VOLTAGE_OVER_RANGE,
    POWER_FLAG_CLOCK_HSI_FALLBACK, StatusFrame,
)


def status_frame(sequence, queue_overruns=0, time_gaps=0):
    """ESP: MSG_STATUS con contadores elegidos y tiempos de una placa sana.
    ENG: MSG_STATUS with chosen counters and the times of a healthy board.
    """
    return StatusFrame(sequence, 0, 1000, 84_000_000, 78, queue_overruns, 0,
                       time_gaps, 0, 116_719, 110_000, 130_000, 260_960,
                       250_000, 270_000)


class MainWindowTests(unittest.TestCase):
    """ESP: Ejercita recepción, pausa, timeout, clipping y formato.
    ENG: Exercises reception, pause, timeout, clipping and format.
    """

    @classmethod
    def setUpClass(cls):
        cls.app = QApplication.instance() or QApplication([])

    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(); settings = QSettings(os.path.join(self.directory.name, "test.ini"), QSettings.Format.IniFormat)
        self.window = MainWindow(AppConfig(settings)); self.window.show(); self.app.processEvents()

    def tearDown(self):
        self.window.close(); self.app.processEvents(); self.directory.cleanup()

    def append_measurement(self, frame):
        sample = SampleFrame(frame.sequence - 1, frame.timestamp_us, 1000, 1, 1, 12, (100,))
        self.window._append_block(sample); self.window._append_block(frame); self.window._flush_measurement()

    def test_status_frame_counts_as_received_not_lost_or_corrupt(self):
        """ESP: El MSG_STATUS consume su secuencia: no deja un salto.
        ENG: MSG_STATUS uses its sequence number: it leaves no jump.
        """
        self.window._append_block(SampleFrame(1, 0, 1000, 1, 1, 12, (100,)))
        self.window._append_block(status_frame(2))
        self.window._append_block(SampleFrame(3, 1000, 1000, 1, 1, 12, (101,)))
        self.assertEqual(self.window.stats.lost, 0)
        self.assertEqual(self.window.stats.corrupt, 0)
        self.assertEqual(self.window.stats.received, 3)
        self.assertEqual(self.window.last_status, status_frame(2))

    def test_status_counter_increase_is_logged(self):
        """ESP: Un descarte o un hueco nuevos en el firmware se avisan una vez;
        un estado igual al anterior no llena el monitor.
        ENG: A new drop or gap in the firmware is warned once; a status equal to the previous one
        does not fill the monitor.
        """
        self.window._append_block(status_frame(1))
        self.window._append_block(status_frame(2))
        self.assertNotIn("[WARNING]", self.window.uart_monitor.toPlainText())
        self.assertEqual(self.window.uart_monitor.toPlainText().count("MSG_STATUS"), 1)
        self.window._append_block(status_frame(3, queue_overruns=1, time_gaps=2))
        monitor = self.window.uart_monitor.toPlainText()
        self.assertIn("1 bloque(s) descartado(s) por cola llena", monitor)
        self.assertIn("2 hueco(s) de adquisición", monitor)
        self.assertEqual(monitor.count("MSG_STATUS"), 2)

    def test_firmware_reset_breaks_the_curve(self):
        """ESP: Un reinicio del firmware vuelve la secuencia y el timestamp a 0:
        el visor no une el último bloque anterior con el primero nuevo.
        ENG: A firmware restart returns the sequence and timestamp to 0: the viewer does not join
        the last old block with the first new one.
        """
        self.window._append_block(SampleFrame(500, 6_400_000, 10000, 2, 1, 12, (100, 101)))
        self.window._append_block(SampleFrame(0, 0, 10000, 2, 1, 12, (102, 103)))
        breaks = self.window.break_buffers[0].tail(4)
        self.assertTrue(breaks[2])
        self.assertFalse(breaks[3])
        self.assertEqual(self.window.stats.lost, 0)

    def test_initial_disconnected(self):
        self.assertEqual(self.window.state, AcquisitionState.DISCONNECTED)
        self.assertEqual(self.window.connect_button.text(), "Conectar")
        self.assertIn("GPL-3.0", self.window.license_notice.text())
        self.assertNotIn("ac", self.window.metric_values)
        self.assertEqual(self.window.metric_values["d"].text(), "— var")

    def test_reactive_power_card_is_next_to_active_power(self):
        cards = {card.property("metricKey"): card for card in self.window.metric_cards}
        p_position = self.window.metrics_layout.getItemPosition(
            self.window.metrics_layout.indexOf(cards["p"])
        )
        q_position = self.window.metrics_layout.getItemPosition(
            self.window.metrics_layout.indexOf(cards["q"])
        )
        self.assertEqual(p_position[:2], (1, 0))
        self.assertEqual(q_position[:2], (1, 1))

    def test_valid_frame_starts_acquisition(self):
        frame = SampleFrame(3, 10, 1000, 2, 1, 12, (100, 200)); self.window._append_block(frame)
        self.assertEqual(self.window.state, AcquisitionState.ACQUIRING); self.assertEqual(self.window.last_sequence, 3)

    def test_monitor_identifies_each_binary_frame_type(self):
        sample = SampleFrame(1, 10, 1000, 1, 1, 12, (100,))
        legacy = MeasurementFrame(2, 10, 1.5, 1.4, 0.1, 50.0)
        power = PowerMeasurementFrame(
            3, 10, 230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0,
            1000.0, 1150.0, 0.87, 0.05, 0.12, 0,
        )
        for frame in (sample, legacy, power):
            self.window._append_block(frame)
        monitor = self.window.uart_monitor.toPlainText()
        self.assertIn("RX MSG_SAMPLES (0x01)", monitor)
        self.assertIn("RX MSG_MEASUREMENTS (0x02)", monitor)
        self.assertIn("RX MSG_POWER_MEASUREMENTS (0x06)", monitor)

    def test_pause_and_resume_are_visual_only(self):
        self.window._append_block(SampleFrame(1, 1, 1000, 1, 1, 12, (100,))); self.window.pause_button.setChecked(True)
        self.assertEqual(self.window.state, AcquisitionState.PAUSED); received = self.window.stats.received; self.window._append_block(SampleFrame(2, 2, 1000, 1, 1, 12, (101,)))
        self.assertEqual(self.window.stats.received, received + 1); self.window.pause_button.setChecked(False); self.assertEqual(self.window.state, AcquisitionState.ACQUIRING)

    def test_frequency_above_limit_is_shown_and_warned(self):
        self.append_measurement(MeasurementFrame(2, 1, 1.541, 1.5, .1, 300.0))
        self.assertIn("300,00 Hz", self.window.metric_values["frequency"].text()); self.assertIn("fuera del rango", self.window.banner.text())

    def test_magnitude_format(self):
        self.append_measurement(MeasurementFrame(2, 1, 1.54149, 1.2, .1, 50.126))
        self.assertEqual(self.window.metric_values["rms"].text(), "1,541 V"); self.assertEqual(self.window.metric_values["frequency"].text(), "50,13 Hz")

    def test_power_measurement_populates_new_cards(self):
        frame = PowerMeasurementFrame(
            2, 1, 230.0, 5.0, 229.0, 4.9, 1.65, 1.64, 50.0,
            1000.0, 1150.0, 0.8695652, 0.05, 0.12, 0,
        )
        self.append_measurement(frame)
        self.assertEqual(self.window.metric_values["rms"].text(), "Total 230,000 V\nAC    229,000 V")
        self.assertEqual(self.window.metric_values["current"].text(), "Total 5,000 A\nAC    4,900 A")
        self.assertEqual(self.window.metric_values["p"].text(), "1000,00 W")
        self.assertEqual(self.window.metric_values["s"].text(), "1150,00 VA")
        self.assertEqual(self.window.metric_values["pf"].text(), "0,870")
        self.assertEqual(self.window.metric_values["thd"].text(), "V 5,00 %\nI 12,00 %")

    def power_v2(self, flags, q1=-575.0, n=575.0, d=12.5, voltage_ac=229.0):
        return PowerMeasurementFrame(
            2, 1, 230.0, 5.0, voltage_ac, 4.9, 0.0, 0.0, 50.0,
            995.9, 1150.0, 0.866, 0.05, 0.12, flags, q1, n, d,
        )

    def voltage_danger_label(self):
        return self.window.findChild(QLabel, "voltageDangerWarning")

    def test_voltage_danger_warning_uses_ac_rms_and_hysteresis(self):
        label = self.voltage_danger_label()
        self.assertIsNotNone(label)
        range_100v = 4 << 8
        with patch("adc_viewer.main_window.time.monotonic",
                   side_effect=(10.0, 10.5, 12.1, 12.2)):
            self.append_measurement(
                self.power_v2(range_100v, voltage_ac=30.0))
            self.assertTrue(label.isVisible())
            self.assertFalse(self.card("rms").property("warning"))
            self.append_measurement(
                self.power_v2(range_100v, voltage_ac=28.0))
            self.assertTrue(label.isVisible())
            self.append_measurement(
                self.power_v2(range_100v, voltage_ac=26.0))
            self.assertFalse(label.isVisible())
            self.append_measurement(
                self.power_v2(range_100v, voltage_ac=29.0))
            self.assertFalse(label.isVisible())

    def test_voltage_danger_warning_hides_when_measurement_is_invalid(self):
        label = self.voltage_danger_label()
        self.assertIsNotNone(label)
        range_100v = 4 << 8
        self.append_measurement(self.power_v2(range_100v, voltage_ac=230.0))
        self.assertTrue(label.isVisible())

        self.append_measurement(self.power_v2(
            range_100v | POWER_FLAG_VOLTAGE_CLIPPED, voltage_ac=230.0))
        self.assertFalse(label.isVisible())

        self.append_measurement(self.power_v2(
            range_100v | POWER_FLAG_ADC_DISCONTINUITY, voltage_ac=230.0))
        self.assertFalse(label.isVisible())

        self.append_measurement(self.power_v2(
            range_100v | POWER_FLAG_RANGE_UNSTABLE, voltage_ac=230.0))
        self.assertFalse(label.isVisible())

        self.append_measurement(self.power_v2(
            POWER_FLAG_INVALID, voltage_ac=230.0))
        self.assertFalse(label.isVisible())
        self.append_measurement(self.power_v2(0, voltage_ac=230.0))
        self.assertFalse(label.isVisible())

    def test_voltage_danger_warning_clears_on_capture_reset_and_disconnect(self):
        label = self.voltage_danger_label()
        self.assertIsNotNone(label)
        range_100v = 4 << 8
        self.append_measurement(self.power_v2(range_100v, voltage_ac=230.0))
        self.assertTrue(label.isVisible())
        self.window._clear_capture()
        self.assertFalse(label.isVisible())

        self.append_measurement(self.power_v2(range_100v, voltage_ac=230.0))
        self.assertTrue(label.isVisible())
        self.window.config.values["acquisition"]["preserve_capture"] = True
        self.window._set_state(AcquisitionState.DISCONNECTED)
        self.assertFalse(label.isVisible())

    def test_power_v2_shows_signed_q1_distortion_and_nonactive(self):
        self.append_measurement(self.power_v2(0))
        self.assertEqual(self.window.metric_values["q"].text(), "-575,00 var")
        self.assertEqual(self.window.metric_values["d"].text(), "D 12,50 var\nN 575,00 var")

    def test_q1_sign_is_marked_provisional_without_phase_calibration(self):
        self.append_measurement(self.power_v2(POWER_FLAG_PHASE_UNCALIBRATED))
        self.assertEqual(self.window.metric_values["q"].text(), "-575,00 var\nsigno provisorio")

    def test_invalid_fundamental_hides_q1_and_d_but_keeps_n(self):
        flags = POWER_FLAG_FUNDAMENTAL_INVALID | POWER_FLAG_PHASE_UNCALIBRATED | POWER_FLAG_INVALID
        self.append_measurement(self.power_v2(flags, 0.0, 575.0, 0.0))
        self.assertEqual(self.window.metric_values["q"].text(), "— var")
        self.assertEqual(self.window.metric_values["d"].text(), "D — var\nN 575,00 var")

    def test_power_v1_has_no_q1_d_or_n(self):
        frame = PowerMeasurementFrame(
            2, 1, 230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0,
            1000.0, 1150.0, 0.87, 0.05, 0.12, 0,
        )
        self.append_measurement(frame)
        self.assertEqual(self.window.metric_values["q"].text(), "— var")
        self.assertEqual(self.window.metric_values["d"].text(), "D — var\nN — var")

    def test_invalid_thd_is_not_displayed_as_zero(self):
        flags = POWER_FLAG_CURRENT_THD_INVALID | POWER_FLAG_CALIBRATION_IDENTITY | POWER_FLAG_INVALID
        frame = PowerMeasurementFrame(
            2, 1, 230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0,
            1000.0, 1150.0, 0.87, 0.05, 0.0, flags,
        )
        self.append_measurement(frame)
        self.assertEqual(self.window.metric_values["thd"].text(), "V 5,00 %\nI —")
        self.assertIn("medición no válida", self.window.banner.text())

    def test_invalid_thd_alone_does_not_raise_banner_warning(self):
        flags = POWER_FLAG_CURRENT_THD_INVALID
        frame = PowerMeasurementFrame(
            2, 1, 230.0, 0.0, 229.0, 0.0, 0.0, 0.0, 50.0,
            0.0, 0.0, 0.0, 0.05, 0.0, flags,
        )
        self.append_measurement(frame)
        self.assertEqual(self.window.metric_values["thd"].text(), "V 5,00 %\nI —")
        self.assertNotIn("THD", self.window.banner.text())

    def test_clipping_uses_margin_and_consecutive_samples(self):
        self.window._append_block(SampleFrame(1, 1, 1000, 3, 1, 12, (7, 8, 7)))
        self.assertIn("Clipping ADC", self.window.uart_monitor.toPlainText())

    def test_physical_disconnect_freezes_capture(self):
        self.window._append_block(SampleFrame(1, 1, 1000, 1, 1, 12, (100,))); self.window._disconnected("ReadFile failed", "technical traceback")
        self.assertEqual(self.window.state, AcquisitionState.ERROR); self.assertTrue(self.window.frozen_label.isVisible()); self.assertIn("technical traceback", self.window.uart_monitor.toPlainText())

    def test_stale_timeout(self):
        self.window._append_block(SampleFrame(1, 1, 1000, 1, 1, 12, (100,))); self.window.config.values["communication"]["stale_timeout_s"] = .1
        from datetime import datetime, timedelta
        self.window.last_valid_at = datetime.now() - timedelta(seconds=1); self.window._check_stale(); self.assertEqual(self.window.state, AcquisitionState.STALE)

    def test_open_port_without_data_becomes_stale(self):
        from datetime import datetime, timedelta
        self.window._set_state(AcquisitionState.CONNECTED); self.window.connection_open_at = datetime.now() - timedelta(seconds=3)
        self.window._check_stale(); self.assertEqual(self.window.state, AcquisitionState.STALE)

    def test_crc_error_counter(self):
        self.window._protocol_error("CRC incorrecto"); self.assertEqual(self.window.stats.corrupt, 1); self.assertIn("CRC inválido", self.window.banner.text())

    def test_valid_samples_do_not_immediately_hide_protocol_error(self):
        self.window._protocol_error("CRC incorrecto")
        self.window._append_block(SampleFrame(1, 1, 1000, 1, 1, 12, (100,)))
        self.assertIn("CRC inválido", self.window.banner.text())
        self.assertTrue(self.window.alert_timer.isActive())

    def test_measurement_waits_for_matching_timestamp(self):
        frame = MeasurementFrame(2, 77, 1.5, 1.4, .1, 50.0)
        self.window._append_block(frame); self.window._flush_measurement()
        self.assertEqual(self.window.metric_values["rms"].text(), "— V")
        self.window._append_block(SampleFrame(3, 77, 1000, 1, 1, 12, (100,))); self.window._flush_measurement()
        self.assertEqual(self.window.metric_values["rms"].text(), "1,500 V")

    def test_measurement_timestamp_may_be_inside_sample_block(self):
        sample = SampleFrame(1, 192000, 10000, 128, 1, 12, (100,) * 128)
        frame = MeasurementFrame(2, 200000, 1.5, 1.4, .1, 50.0)
        self.window._append_block(sample); self.window._append_block(frame)
        self.window._flush_measurement()
        self.assertEqual(self.window.metric_values["rms"].text(), "1,500 V")

    def test_multiple_protocol_errors_are_counted(self):
        self.window._protocol_error("CRC incorrecto", 3)
        self.assertEqual(self.window.stats.corrupt, 3)

    def test_paused_acquisition_can_become_stale(self):
        from datetime import datetime, timedelta
        self.window._append_block(SampleFrame(1, 1, 1000, 1, 1, 12, (100,)))
        self.window.pause_button.setChecked(True)
        self.window.config.values["communication"]["stale_timeout_s"] = .1
        self.window.last_valid_at = datetime.now() - timedelta(seconds=1)
        self.window._check_stale()
        self.assertEqual(self.window.state, AcquisitionState.STALE)

    def test_sample_diagnostics_are_throttled(self):
        for sequence in range(2, 102):
            self.window._append_block(SampleFrame(sequence, sequence, 1000, 1, 1, 12, (100,)))
        monitor = self.window.uart_monitor.toPlainText()
        self.assertEqual(monitor.count("RX MSG_SAMPLES"), 2)

    def test_reconnect_counter_resets_only_after_valid_frame(self):
        self.window.reconnect_attempts = 2; self.window._opened("COM_TEST", 921600)
        self.assertEqual(self.window.reconnect_attempts, 2)
        self.window._append_block(SampleFrame(1, 1, 1000, 1, 1, 12, (100,)))
        self.assertEqual(self.window.reconnect_attempts, 0)

    def test_capture_is_cleared_when_preference_is_disabled(self):
        self.window.config.values["acquisition"]["preserve_capture"] = False
        self.window._append_block(SampleFrame(1, 1, 1000, 2, 1, 12, (100, 200)))
        self.window._set_state(AcquisitionState.DISCONNECTED)
        self.assertEqual(len(self.window.buffers[0]), 0)

    def test_lost_warning_respects_threshold(self):
        self.window.config.values["alarms"]["lost_warning_threshold"] = 5
        self.window.stats.lost = 4; self.window._summary()
        self.assertNotIn("pérdida de paquetes", self.window.alert_summary.text())
        self.window.stats.lost = 5; self.window._summary()
        self.assertIn("pérdida de paquetes", self.window.alert_summary.text())

    def test_timeout_alarm_can_be_disabled(self):
        self.window.config.values["alarms"]["timeout_warning"] = False
        self.window._set_state(AcquisitionState.STALE); self.window._summary()
        self.assertNotIn("timeout", self.window.alert_summary.text())

    def test_configured_voltage_unit_is_used(self):
        self.window.config.values["magnitudes"]["voltage_unit"] = "mV"
        self.append_measurement(MeasurementFrame(2, 1, 1.5, 1.536, 0.124, 50.0))
        self.assertEqual(self.window.metric_values["rms"].text(), "1500,000 mV")
        self.assertEqual(self.window.metric_values["dc"].text(), "124,000 mV")
        self.assertEqual(self.window.metric_values["frequency"].text(), "50,00 Hz")

    def test_power_measurement_converts_voltage_and_current_units(self):
        self.window.config.values["magnitudes"].update({"voltage_unit": "mV", "current_unit": "mA"})
        frame = PowerMeasurementFrame(
            2, 1, 1.5, 0.25, 1.4, 0.2, 0.1, 0.05, 50.0,
            0.3, 0.375, 0.8, 0.0, 0.0, 0,
        )
        self.append_measurement(frame)
        self.assertEqual(self.window.metric_values["rms"].text(), "Total 1500,000 mV\nAC    1400,000 mV")
        self.assertEqual(self.window.metric_values["current"].text(), "Total 250,000 mA\nAC    200,000 mA")
        self.assertEqual(self.window.metric_values["dc"].text(), "V 100,000 mV\nI 50,000 mA")
        self.assertEqual(self.window.metric_values["p"].text(), "0,30 W")

    def test_power_measurement_auto_switches_voltage_range(self):
        frame = PowerMeasurementFrame(
            1, 100, 220.0, 1.0, 220.0, 1.0, 0.0, 0.0, 50.0,
            220.0, 220.0, 1.0, 0.0, 0.0, flags=(5 << 8),
        )
        self.append_measurement(frame)
        self.assertEqual(self.window.voltage_range_box.currentText(), "220 Vrms (±400 V)")
        self.assertEqual(self.window.config.values["scaling"]["voltage_range"], "220 Vrms (±400 V)")

        frame_zero = PowerMeasurementFrame(
            2, 200, 220.0, 1.0, 220.0, 1.0, 0.0, 0.0, 50.0,
            220.0, 220.0, 1.0, 0.0, 0.0, flags=0,
        )
        self.append_measurement(frame_zero)
        self.assertEqual(self.window.voltage_range_box.currentText(), "220 Vrms (±400 V)")

    def test_show_power_flags_displays_range_unstable_warning(self):
        with patch.object(self.window, "_show_alert") as mock_alert:
            self.window._show_power_flags(POWER_FLAG_RANGE_UNSTABLE | POWER_FLAG_INVALID)
            mock_alert.assert_called_once()
            alert_text = mock_alert.call_args[0][0]
            self.assertIn("selector de rango inestable", alert_text)

    def card(self, key):
        return next(item for item in self.window.metric_cards if item.property("metricKey") == key)

    def test_over_range_flag_raises_the_same_warning_as_the_display(self):
        """ESP: El visor no recalcula el umbral: sigue la bandera del firmware.
        ENG: The viewer does not recalculate the threshold: it follows the firmware flag.
        """
        range_10v = 3 << 8
        # ESP: 1000 V de alterna en el rango de 10 V sin la bandera: no hay aviso.
        # ENG: 1000 V AC in the 10 V range without the flag: no warning.
        frame = PowerMeasurementFrame(
            2, 1, 1000.0, 5.0, 1000.0, 4.9, 0.0, 0.0, 50.0,
            995.9, 1150.0, 0.866, 0.05, 0.12, range_10v, -575.0, 575.0, 12.5,
        )
        self.append_measurement(frame)
        self.assertNotIn("sobre-rango", self.window.banner.text())
        self.assertFalse(self.card("rms").property("warning"))

        # ESP: Con la bandera, aviso aunque la tensión informada sea chica.
        # ENG: With the flag, a warning even if the reported voltage is small.
        frame = PowerMeasurementFrame(
            4, 2, 1.0, 5.0, 1.0, 4.9, 0.0, 0.0, 50.0,
            995.9, 1150.0, 0.866, 0.05, 0.12,
            range_10v | POWER_FLAG_VOLTAGE_OVER_RANGE, -575.0, 575.0, 12.5,
        )
        self.append_measurement(frame)
        self.assertIn("sobre-rango de tensión", self.window.banner.text())
        self.assertTrue(self.card("rms").property("warning"))
        # ESP: Es un aviso, no una invalidez: los valores se siguen mostrando.
        # ENG: It is a warning, not an invalidity: the values are still shown.
        self.assertIn("1,0", self.window.metric_values["rms"].text())

    def test_calibration_flag_says_not_validated_for_active_range(self):
        """ESP: El bit 3 significa calibración no validada, no ganancia 1.
        ENG: Bit 3 means calibration not validated, not gain 1.
        """
        self.append_measurement(self.power_v2(POWER_FLAG_CALIBRATION_IDENTITY | POWER_FLAG_INVALID))
        self.assertIn(
            "calibración no validada para el rango activo (tensión o sensor de corriente)",
            self.window.banner.text(),
        )
        self.assertNotIn("identidad", self.window.banner.text())

    def test_hsi_fallback_warns_about_frequency(self):
        """ESP: Con el HSI de respaldo el visor advierte que la frecuencia no es confiable.
        ENG: With the backup HSI the viewer warns that the frequency is not reliable.
        """
        self.append_measurement(self.power_v2(0))
        self.assertNotIn("HSI", self.window.banner.text())
        self.assertFalse(self.card("frequency").property("warning"))

        flags = POWER_FLAG_CLOCK_HSI_FALLBACK | POWER_FLAG_INVALID
        frame = PowerMeasurementFrame(
            4, 2, 230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0,
            995.9, 1150.0, 0.866, 0.05, 0.12, flags, -575.0, 575.0, 12.5,
        )
        self.append_measurement(frame)
        self.assertIn("reloj HSI de respaldo", self.window.banner.text())
        self.assertIn("frecuencia no confiable", self.window.banner.text())
        self.assertTrue(self.card("frequency").property("warning"))
        # ESP: La tensión no depende de la escala de tiempo: no se marca.
        # ENG: The voltage does not depend on the time scale: it is not marked.
        self.assertFalse(self.card("rms").property("warning"))

    def plotted_voltage(self, blocks):
        for block in blocks: self.window._append_block(block)
        self.window._update_plot(); curve = self.window.curves[0]
        x, _ = curve.getData(); return x, np.asarray(curve.opts["connect"])

    def test_plot_preserves_timestamp_gap(self):
        """ESP: Caso del probe 2026-09-05: bloques en 0 y 12800 us no deben quedar contiguos.
        ENG: Case of the 2026-09-05 probe: blocks at 0 and 12800 us must not be contiguous.
        """
        x, connect = self.plotted_voltage([
            SampleFrame(1, 0, 10000, 2, 1, 12, (100, 101)),
            SampleFrame(2, 12800, 10000, 2, 1, 12, (200, 201))])
        np.testing.assert_allclose(x, [-12.9, -12.8, -0.1, 0.0])
        self.assertEqual(connect.tolist(), [True, False, True, False])

    def test_contiguous_blocks_are_joined_across_timestamp_wrap(self):
        start = (1 << 32) - 200
        x, connect = self.plotted_voltage([
            SampleFrame(1, start, 10000, 2, 1, 12, (100, 101)),
            SampleFrame(2, 0, 10000, 2, 1, 12, (102, 103))])
        np.testing.assert_allclose(x, [-0.3, -0.2, -0.1, 0.0])
        self.assertEqual(connect.tolist(), [True, True, True, False])

    def test_sequence_gap_and_rate_change_split_curve(self):
        _, connect = self.plotted_voltage([
            SampleFrame(1, 0, 10000, 2, 1, 12, (100, 101)),
            SampleFrame(3, 200, 10000, 2, 1, 12, (102, 103))])
        self.assertEqual(connect.tolist(), [True, False, True, False])
        self.window._clear_capture()
        _, connect = self.plotted_voltage([
            SampleFrame(1, 0, 10000, 2, 1, 12, (100, 101)),
            SampleFrame(2, 200, 5000, 2, 1, 12, (102, 103))])
        self.assertEqual(connect.tolist(), [True, False, True, False])

    def test_plot_axes_use_protocol_base_units(self):
        """ESP: El oscilograma grafica en V y A; pyqtgraph aplica el prefijo SI del eje.
        ENG: The oscillogram plots in V and A; pyqtgraph applies the SI prefix of the axis.
        """
        plot_item = self.window.plot.getPlotItem()
        self.assertEqual(plot_item.getAxis("left").labelUnits, "V")
        self.assertEqual(plot_item.getAxis("right").labelUnits, "A")

    def card_reading(self, key):
        """ESP: Número y unidad de la línea «Total» de una tarjeta.
        ENG: Number and unit of the «Total» line of a card.
        """
        _, number, unit = self.window.metric_values[key].text().splitlines()[0].split()
        return float(number.replace(",", ".")), unit

    @staticmethod
    def axis_reading(axis, physical):
        """ESP: Lo que el eje rotula en el lugar de un valor físico en V o en A.
        ENG: What the axis shows at the place of a physical value in V or A.
        """
        scale = axis.autoSIPrefixScale * axis.scale
        text = axis.tickStrings([physical], scale, abs(physical) / 4)[0]
        return float(text), axis.labelUnitPrefix + axis.labelUnits

    def test_cards_and_axes_agree_on_units(self):
        """ESP: Tarjeta y eje dan el mismo número en la misma unidad (issue #13).

        Las tarjetas convierten con UNIT_FACTORS y los ejes con el prefijo SI
        automático de pyqtgraph: cuando el eje pasa a mV o a mA, su factor
        tiene que ser el mismo de la tarjeta, y el rótulo del eje en el lugar
        del valor medido tiene que coincidir con el número de la tarjeta.
        ENG: Card and axis give the same number in the same unit.
        The cards convert with UNIT_FACTORS and the axes with the automatic SI prefix of pyqtgraph:
        both factors and numbers must match.
        """
        plot_item = self.window.plot.getPlotItem()
        left, right = plot_item.getAxis("left"), plot_item.getAxis("right")
        cases = (  # ESP: unidad, valor medido y semirrango del eje, en V y en A # ENG: unit, measured value and half range of the axis, in V and A
            ("mV", 0.0015, 0.002, "mA", 0.25, 0.5),
            ("V", 1.5, 2.0, "A", 0.25, 100.0),
        )
        for sequence, (v_unit, volts, v_span, i_unit, amps, i_span) in enumerate(cases, 1):
            with self.subTest(voltage_unit=v_unit, current_unit=i_unit):
                self.window.config.values["magnitudes"].update(
                    {"voltage_unit": v_unit, "current_unit": i_unit})
                self.append_measurement(PowerMeasurementFrame(
                    2 * sequence, 1, volts, amps, volts, amps, 0.0, 0.0, 50.0,
                    volts * amps, volts * amps, 1.0, 0.0, 0.0, 0))
                self.window.plot.setYRange(-v_span, v_span, padding=0)
                self.window.current_view.setYRange(-i_span, i_span, padding=0)
                self.app.processEvents()
                self.assertEqual(left.autoSIPrefixScale, UNIT_FACTORS[v_unit])
                self.assertEqual(right.autoSIPrefixScale, UNIT_FACTORS[i_unit])
                for key, axis, physical in (("rms", left, volts), ("current", right, amps)):
                    card_value, card_unit = self.card_reading(key)
                    axis_value, axis_unit = self.axis_reading(axis, physical)
                    self.assertEqual(card_unit, axis_unit)
                    self.assertAlmostEqual(card_value, axis_value, places=9)

    def test_plot_applies_independent_physical_scales(self):
        self.window.config.values["scaling"].update({
            "voltage_gain": 0.5, "voltage_offset": -1.0,
            "current_auto_zero": False,
            "current_gain": 0.01, "current_offset": -2.0,
        })
        samples = np.array([0, 100, 200], dtype=np.uint16)
        np.testing.assert_allclose(self.window._physical_samples(0, samples), [-1.0, 49.0, 99.0])
        np.testing.assert_allclose(self.window._physical_samples(1, samples), [-2.0, -1.0, 0.0])

    def test_default_physical_samples_center_adc_midpoint_at_zero(self):
        samples = np.array([0, 2048, 4095], dtype=np.uint16)
        v = self.window._physical_samples(0, samples)
        i = self.window._physical_samples(1, samples)
        self.assertAlmostEqual(float(v[0]), -10.0, places=4)
        self.assertAlmostEqual(float(v[1]), 0.0, delta=0.01)
        self.assertAlmostEqual(float(v[2]), 10.0, places=4)
        self.assertAlmostEqual(float(i[0]), -100.0, places=4)
        self.assertAlmostEqual(float(i[1]), 0.0, delta=0.05)
        self.assertAlmostEqual(float(i[2]), 100.0, places=4)

    def test_voltage_range_selector_updates_gain_offset_and_symmetric_y_limits(self):
        self.window.set_voltage_range("220 Vrms (±400 V)")
        scaling = self.window.config.values["scaling"]
        visual = self.window.config.values["visualization"]
        self.assertEqual(scaling["voltage_range"], "220 Vrms (±400 V)")
        self.assertAlmostEqual(scaling["voltage_gain"], 800.0 / 4095.0, places=9)
        self.assertAlmostEqual(scaling["voltage_offset"], -400.0, places=6)
        self.assertAlmostEqual(visual["y_min"], -400.0, places=6)
        self.assertAlmostEqual(visual["y_max"], 400.0, places=6)
        self.assertAlmostEqual(self.window.y_min_box.value(), -400.0, places=2)
        self.assertAlmostEqual(self.window.y_max_box.value(), 400.0, places=2)

        self.window.set_voltage_range("0,1 V")
        self.assertAlmostEqual(self.window.y_min_box.value(), -0.1, places=2)
        self.assertAlmostEqual(self.window.y_max_box.value(), 0.1, places=2)

    def test_fixed_y_range_keeps_current_view_centered_at_100a(self):
        self.window.autoscale_box.setChecked(False)
        self.window._update_y_range()
        v_y_min, v_y_max = self.window.plot.getPlotItem().vb.viewRange()[1]
        i_y_min, i_y_max = self.window.current_view.viewRange()[1]
        self.assertAlmostEqual(v_y_min, -10.0, places=2)
        self.assertAlmostEqual(v_y_max, 10.0, places=2)
        self.assertAlmostEqual(i_y_min, -100.0, places=2)
        self.assertAlmostEqual(i_y_max, 100.0, places=2)

    def test_tare_dc_centers_captured_idle_baselines_and_scales_with_voltage_range(self):
        self.window._append_block(SampleFrame(1, 0, 10000, 2, 2, 12, (3371, 1926, 3371, 1926)))
        self.assertTrue(self.window.tare_dc())
        samples = np.array([3371], dtype=np.uint16)
        current_samples = np.array([1926], dtype=np.uint16)
        self.assertAlmostEqual(float(self.window._physical_samples(0, samples)[0]), 0.0, places=4)
        self.assertAlmostEqual(float(self.window._physical_samples(1, current_samples)[0]), 0.0, places=4)
        # ESP: Al cambiar de rango de tensión, el cero tarado (en cuentas) sigue centrado en 0 V:
        # ENG: When the voltage range changes, the tared zero (in counts) stays centred at 0 V:
        self.window.set_voltage_range("220 Vrms (±400 V)")
        self.assertAlmostEqual(float(self.window._physical_samples(0, samples)[0]), 0.0, places=3)

    def test_apply_config_with_two_channel_curves_supports_set_symbol(self):
        from copy import deepcopy
        self.window._append_block(SampleFrame(1, 0, 10000, 2, 2, 12, (2048, 2048, 2048, 2048)))
        values = deepcopy(self.window.config.values)
        values["visualization"]["show_points"] = True
        self.window._apply_config(values)
        self.assertEqual(self.window.curves[1].opts["symbol"], "o")

    def test_current_channel_auto_zero_removes_dc_baseline_automatically(self):
        self.assertTrue(self.window.config.values["scaling"]["current_auto_zero"])
        self.window._append_block(SampleFrame(1, 0, 10000, 3, 2, 12, (2048, 1900, 2048, 1926, 2048, 1952)))
        samples = np.array([1900, 1926, 1952], dtype=np.uint16)
        current = self.window._physical_samples(1, samples)
        self.assertAlmostEqual(float(np.mean(current)), 0.0, places=6)
        self.assertAlmostEqual(float(current[1]), 0.0, places=6)

    def test_close_with_open_worker_requests_clean_stop(self):
        class Worker:
            stopped = False
            def stop(self): self.stopped = True
        class Thread:
            quit_called = False
            def quit(self): self.quit_called = True
            def wait(self, timeout): return True
        worker, thread = Worker(), Thread(); self.window.worker = worker; self.window.thread = thread
        self.assertTrue(self.window.close()); self.assertTrue(worker.stopped); self.assertTrue(thread.quit_called)
        self.window.worker = None; self.window.thread = None

    def test_license_button_and_dialog_show_project_and_third_party_notices(self):
        self.assertEqual(self.window.license_button.text(), "Licencia y avisos")
        dialog = LicenseDialog(self.window)
        self.assertEqual(dialog.tabs.count(), 2)
        self.assertEqual(dialog.tabs.tabText(0), "Licencia (GNU GPL-3.0)")
        self.assertEqual(dialog.tabs.tabText(1), "Avisos de terceros")
        self.assertIn("GNU GENERAL PUBLIC LICENSE", dialog.license_text.toPlainText())
        self.assertIn("<h1", dialog.license_text.toHtml())
        self.assertIn("Avisos de terceros", dialog.third_party_text.toPlainText())
        self.assertIn("PyQt6", dialog.third_party_text.toPlainText())
        self.assertIn("<table", dialog.third_party_text.toHtml())
        self.assertTrue(dialog.third_party_text.openExternalLinks())
        self.assertEqual(load_notice_text("ARCHIVO_INEXISTENTE.txt", "respaldo"), "respaldo")

    def test_app_self_test_verifies_window_and_embedded_notices(self):
        settings = QSettings(os.path.join(self.directory.name, "self_test.ini"), QSettings.Format.IniFormat)
        with patch.object(viewer_app, "MainWindow", side_effect=lambda: MainWindow(AppConfig(settings))):
            self.assertEqual(viewer_app.main(["--self-test"]), 0)
