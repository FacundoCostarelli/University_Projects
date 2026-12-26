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

"""ESP: Pruebas del disparo temporal compartido del oscilograma.
ENG: Tests of the shared time trigger of the oscillogram.
"""

import math
import unittest

from adc_viewer.acquisition import triggered_window


class TriggerTests(unittest.TestCase):
    """ESP: Comprueba estabilidad y fallback del trigger.
    ENG: Checks the stability and fallback of the trigger.
    """

    def test_rising_edge_is_kept_at_fixed_position(self):
        values = [100.0 * math.sin(2 * math.pi * index / 20) for index in range(200)]
        start, end = triggered_window(values, 50)
        crossing = start + 10
        self.assertLess(values[crossing - 1], 0.0)
        self.assertGreaterEqual(values[crossing], 0.0)
        self.assertEqual(end - start, 50)

    def test_flat_signal_uses_latest_samples(self):
        self.assertEqual(triggered_window([100.0] * 100, 20), (80, 100))

    def test_short_buffer_is_safe(self):
        self.assertEqual(triggered_window([1.0, 2.0], 10), (0, 2))
