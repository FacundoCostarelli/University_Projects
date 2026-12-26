# Power Meter — Visor de adquisición ADC por UART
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

"""Pruebas unitarias para las rutinas de análisis y adquisición de señales."""

import math
from pathlib import Path
import sys

REPO_ROOT = Path(__file__).resolve().parent.parent.parent.parent
SOFTWARE_DIR = REPO_ROOT / "software"
if str(SOFTWARE_DIR) not in sys.path:
    sys.path.insert(0, str(SOFTWARE_DIR))

import acquire_signals
from acquire_signals import (
    FrameTally,
    analyze_dataset,
    estimate_signal_frequency,
    fit_sine_wave,
    print_diagnostic_report,
)
from adc_viewer.protocol import PowerMeasurementFrame, SampleFrame, StatusFrame


def sample(sequence):
    return SampleFrame(sequence, sequence * 12_800, 10_000, 1, 2, 12, (1, 2))


def power(sequence):
    return PowerMeasurementFrame(sequence, 0, *([0.0] * 12), 0)


def status(sequence):
    return StatusFrame(sequence, 0, 1000, 84_000_000, *([0] * 11))


def test_tally_follows_sequence_across_all_frame_types():
    """Las mediciones y el MSG_STATUS consumen secuencia: entre dos bloques
    con una de ellas en el medio no hay salto. Antes, cada medición contaba
    como un salto, porque sólo se miraban los bloques."""
    tally = FrameTally()
    for frame in (sample(1), power(2), sample(3), status(4), sample(5)):
        tally.add(frame)

    assert tally.sample_blocks == 3
    assert tally.sequence_gaps == 0
    assert tally.lost_frames == 0
    assert tally.last_status == status(4)


def test_tally_counts_real_gaps_and_wraparound():
    """Un salto real se cuenta con sus tramas faltantes, también al dar la
    vuelta en 65 535."""
    tally = FrameTally()
    for frame in (sample(65_534), sample(65_535), sample(0), sample(3)):
        tally.add(frame)

    assert tally.sequence_gaps == 1
    assert tally.lost_frames == 2


def test_fit_sine_wave_synthetic():
    """Verifica que el ajuste de 3 parámetros recupere amplitud, fase y offset."""
    f = 50.0
    a_in = 1.0
    phi_in = math.radians(30.0)  # +30 grados
    dc_in = 1.65
    rate = 10000.0
    t = [i / rate for i in range(2000)]
    y = [a_in * math.cos(2.0 * math.pi * f * ti + phi_in) + dc_in for ti in t]

    a_out, phi_out, dc_out = fit_sine_wave(t, y, f)

    assert abs(a_out - a_in) < 1e-4
    assert abs(phi_out - phi_in) < 1e-4
    assert abs(dc_out - dc_in) < 1e-4


def test_estimate_signal_frequency():
    """Verifica la estimación de frecuencia con cruces por cero e histéresis."""
    f_in = 50.0
    rate = 10000.0
    t = [i / rate for i in range(2000)]
    y = [1.0 * math.sin(2.0 * math.pi * f_in * ti) for ti in t]

    f_est = estimate_signal_frequency(y, rate)
    assert abs(f_est - 50.0) < 0.5


def test_analyze_dataset_identical_channels():
    """Verifica métricas de simultaneidad perfecta entre canales idénticos."""
    f = 50.0
    rate = 10000.0
    # Señal senoidal centrada en 2048 cuentas con amplitud de 1000 cuentas
    raw_ideal = [int(2048 + 1000 * math.sin(2.0 * math.pi * f * (i / rate))) for i in range(2000)]

    metrics = analyze_dataset(raw_ideal, raw_ideal, rate, "sine")

    assert metrics["total_samples"] == 2000
    assert abs(metrics["estimated_frequency_hz"] - 50.0) < 0.5
    assert metrics["comparison"]["pearson_correlation"] > 0.9999
    assert metrics["comparison"]["max_abs_diff_raw_counts"] == 0
    assert metrics["comparison"]["rms_diff_volts_adc"] == 0.0
    assert abs(metrics["comparison"]["temporal_skew_us"]) < 0.1


def test_analyze_dataset_known_skew():
    """Verifica detección de desfase temporal conocido entre canales."""
    f = 50.0
    rate = 10000.0
    # Desfase de exactamente 1 muestra = 100 us = 1.8 grados a 50 Hz
    delay_samples = 1
    delay_us_expected = delay_samples * (1e6 / rate)  # 100 us

    t = [i / rate for i in range(3000)]
    ch0 = [int(2048 + 1000 * math.cos(2.0 * math.pi * f * ti)) for ti in t]
    ch1 = [int(2048 + 1000 * math.cos(2.0 * math.pi * f * (ti - delay_samples / rate))) for ti in t]

    metrics = analyze_dataset(ch0, ch1, rate, "sine")
    skew_measured = metrics["comparison"]["temporal_skew_us"]

    # CH1 está retrasada respecto a CH0 (ti - delay), por lo que skew_measured = -100 us
    assert abs(skew_measured - (-delay_us_expected)) < 1.0
    assert abs(abs(skew_measured) - delay_us_expected) < 1.0
    # El valor a cargar en el JSON de calibración es el opuesto: con la
    # corriente retrasada, current_channel_delay_us es positivo (D4).
    delay_to_load = metrics["comparison"]["current_channel_delay_us"]
    assert abs(delay_to_load - delay_us_expected) < 1.0
    assert delay_to_load == -skew_measured


def test_analyze_dataset_delay_to_load_with_current_ahead():
    """Con la corriente adelantada, el retardo a cargar es negativo."""
    f = 50.0
    rate = 10000.0
    t = [i / rate for i in range(3000)]
    ch0 = [int(2048 + 1000 * math.cos(2.0 * math.pi * f * ti)) for ti in t]
    ch1 = [int(2048 + 1000 * math.cos(2.0 * math.pi * f * (ti + 2.0 / rate))) for ti in t]

    metrics = analyze_dataset(ch0, ch1, rate, "sine")

    assert abs(metrics["comparison"]["current_channel_delay_us"] - (-200.0)) < 1.0


def test_report_prints_delay_to_load(capsys):
    """La consola muestra el retardo a cargar, con su signo, junto al skew."""
    f = 50.0
    rate = 10000.0
    t = [i / rate for i in range(3000)]
    ch0 = [int(2048 + 1000 * math.cos(2.0 * math.pi * f * ti)) for ti in t]
    ch1 = [int(2048 + 1000 * math.cos(2.0 * math.pi * f * (ti - 1.0 / rate))) for ti in t]

    print_diagnostic_report(analyze_dataset(ch0, ch1, rate, "sine"))

    output = capsys.readouterr().out
    assert "current_channel_delay_us" in output
    assert "+100.0" in output


class FakeWindowsSerial:
    """Puerto con la API de Windows de pyserial."""

    def __init__(self, *args, **kwargs):
        self.args = args
        self.buffer = None

    def set_buffer_size(self, rx_size=4096, tx_size=None):
        self.buffer = (rx_size, tx_size)


class FakePosixSerial:
    """Puerto sin `set_buffer_size`, como en Linux."""

    def __init__(self, *args, **kwargs):
        self.args = args


def test_open_port_agranda_el_buffer_en_windows(monkeypatch):
    """Pide el mismo buffer de recepción que el smoke test y el visor."""
    monkeypatch.setattr(acquire_signals.serial, "Serial", FakeWindowsSerial)
    uart = acquire_signals.open_port("COM6", 921_600)

    assert uart.args == ("COM6", 921_600)
    assert uart.buffer == (acquire_signals.RX_BUFFER_BYTES,
                           acquire_signals.READ_SIZE)
    # Más de un segundo de caudal: 534 bytes cada 12,8 ms son 41,7 kB/s.
    assert acquire_signals.RX_BUFFER_BYTES > 534 / 0.0128


def test_open_port_sin_set_buffer_size(monkeypatch):
    """En Linux no hay buffer que pedir y el puerto se abre igual."""
    monkeypatch.setattr(acquire_signals.serial, "Serial", FakePosixSerial)
    uart = acquire_signals.open_port("/dev/ttyACM0", 921_600)

    assert uart.args == ("/dev/ttyACM0", 921_600)
