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

"""ESP: Pruebas del buffer circular de muestras.
ENG: Tests of the circular buffer of samples.
"""

import unittest

import numpy as np

from adc_viewer.ring_buffer import SampleRingBuffer


class SampleRingBufferTests(unittest.TestCase):
    """ESP: Valida orden, rollover, recorte y limpieza.
    ENG: Checks order, rollover, trimming and clearing.
    """

    def test_tail_before_wrap(self):
        buffer = SampleRingBuffer(5); buffer.extend((1, 2, 3))
        np.testing.assert_array_equal(buffer.tail(2), (2, 3))

    def test_wrap_preserves_recent_order(self):
        buffer = SampleRingBuffer(5); buffer.extend((1, 2, 3, 4)); buffer.extend((5, 6, 7))
        np.testing.assert_array_equal(buffer.tail(5), (3, 4, 5, 6, 7))

    def test_large_append_keeps_capacity(self):
        buffer = SampleRingBuffer(3); buffer.extend((1, 2, 3, 4, 5))
        self.assertEqual(len(buffer), 3); np.testing.assert_array_equal(buffer.tail(3), (3, 4, 5))

    def test_clear(self):
        buffer = SampleRingBuffer(3); buffer.extend((1, 2)); buffer.clear()
        self.assertEqual(len(buffer), 0); self.assertEqual(buffer.tail(3).size, 0)
