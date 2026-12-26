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

"""ESP: Pruebas del worker serie con un puerto simulado.
ENG: Tests of the serial worker with a simulated port.
"""

import unittest
from unittest.mock import patch

import serial

from adc_viewer.protocol import SampleFrame, encode_frame
from adc_viewer.serial_worker import (READ_SIZE, RX_BUFFER_BYTES, SerialWorker,
                                      enlarge_receive_buffer)


class FakeSerial:
    """ESP: Context manager mínimo que entrega una trama y finaliza.
    ENG: Minimal context manager that delivers one frame and ends.
    """

    worker = None

    def __init__(self, *args, **kwargs):
        self.sent = False

    def __enter__(self): return self
    def __exit__(self, *args): return False
    def reset_input_buffer(self): pass

    def read(self, size):
        if not self.sent:
            self.sent = True; FakeSerial.worker.running = False
            return encode_frame(SampleFrame(1, 1, 1000, 1, 1, 12, (42,)))
        return b""


class SerialWorkerTests(unittest.TestCase):
    """ESP: Valida conexión y clasificación de desconexión sin UART física.
    ENG: Checks the connection and the classification of a disconnection without a physical UART.
    """

    def test_successful_connection_and_frame(self):
        worker = SerialWorker("COM_TEST", 921600); FakeSerial.worker = worker; opened = []; blocks = []
        worker.opened.connect(lambda port, baud: opened.append((port, baud))); worker.block_received.connect(blocks.append)
        with patch("adc_viewer.serial_worker.serial.Serial", FakeSerial): worker.run()
        self.assertEqual(opened, [("COM_TEST", 921600)]); self.assertEqual(blocks[0].samples, (42,))

    def test_receive_buffer_is_enlarged_on_windows(self):
        class WindowsPort:
            buffer = None
            def set_buffer_size(self, rx_size=4096, tx_size=None): self.buffer = (rx_size, tx_size)
        port = WindowsPort(); enlarge_receive_buffer(port)
        self.assertEqual(port.buffer, (RX_BUFFER_BYTES, READ_SIZE))
        # ESP: Más de un segundo del caudal del firmware: 534 bytes cada 12,8 ms.
        # ENG: More than one second of firmware data: 534 bytes every 12.8 ms.
        self.assertGreater(RX_BUFFER_BYTES, 534 / 0.0128)

    def test_receive_buffer_without_set_buffer_size(self):
        enlarge_receive_buffer(object())  # ESP: Linux: no hay nada que pedir. # ENG: Linux: nothing to ask for.

    def test_windows_readfile_error_is_disconnect(self):
        error = serial.SerialException("ReadFile failed (PermissionError(13, 'Acceso denegado'))")
        self.assertTrue(SerialWorker._looks_like_disconnect(error))

    def test_unexpected_error_is_not_disconnect(self):
        self.assertFalse(SerialWorker._looks_like_disconnect(serial.SerialException("invalid setup")))

