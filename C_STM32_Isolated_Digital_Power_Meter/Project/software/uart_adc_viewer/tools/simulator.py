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

"""ESP: Generador de señales ADC para validar el visor sin hardware.
ENG: ADC signal generator to test the viewer without hardware.
"""

import argparse
import math
import os
import pty
import time

import serial

from adc_viewer.protocol import (
    PowerMeasurementFrame, SampleFrame, encode_frame,
    encode_power_measurement,
)


SAMPLE_RATE_HZ = 2000
BLOCK_SAMPLES = 100
ADC_MIDPOINT = 2048
ADC_AMPLITUDE = 1600
CHANNEL_COUNT = 3


def create_output(port: str | None):
    """ESP: Abre un puerto indicado o crea un pseudoterminal Unix.
    ENG: Opens the given port or creates a Unix pseudoterminal.
    """
    if port:
        return serial.Serial(port, 921600), port
    master, slave = pty.openpty()
    return os.fdopen(master, "wb", buffering=0), os.ttyname(slave)


def main() -> None:
    """ESP: Transmite tres senoidales en tiempo aproximadamente real.
    ENG: Sends three sine waves in approximately real time.
    """
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", help="puerto transmisor; se omite para crear un PTY")
    arguments = parser.parse_args()
    output, port_name = create_output(arguments.port)
    print(f"Conectar el visor a: {port_name}", flush=True)
    sequence = 0
    sample_index = 0
    measurement_timestamp = None
    try:
        while True:
            samples = tuple(
                int(ADC_MIDPOINT + ADC_AMPLITUDE * math.sin(
                    2.0 * math.pi * (50.0 + channel * 5.0)
                    * (sample_index + index) / SAMPLE_RATE_HZ
                ))
                for index in range(BLOCK_SAMPLES)
                for channel in range(CHANNEL_COUNT)
            )
            frame = SampleFrame(
                sequence, int(time.monotonic() * 1_000_000) & 0xFFFFFFFF,
                SAMPLE_RATE_HZ, BLOCK_SAMPLES, CHANNEL_COUNT, 12, samples,
            )
            if measurement_timestamp is None:
                measurement_timestamp = frame.timestamp_us
            output.write(encode_frame(frame))
            sequence = (sequence + 1) & 0xFFFF
            sample_index += BLOCK_SAMPLES
            if sample_index % 2000 == 0:
                measurement = PowerMeasurementFrame(
                    sequence, measurement_timestamp, 230.0, 5.0, 230.0, 5.0, 0.0, 0.0,
                    50.0, 1000.0, 1150.0, 0.8695652, 0.05, 0.12, 0,
                    # ESP: Q1, N y D coherentes con P y S: N² = S² - P² = Q1² + D².
                    # ENG: Q1, N and D consistent with P and S: N² = S² - P² = Q1² + D².
                    500.0, 567.8908, 269.2582,
                )
                output.write(encode_power_measurement(measurement))
                sequence = (sequence + 1) & 0xFFFF
                measurement_timestamp = None
            time.sleep(BLOCK_SAMPLES / SAMPLE_RATE_HZ)
    except KeyboardInterrupt:
        output.close()


if __name__ == "__main__":
    main()
