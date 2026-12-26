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

"""ESP: Pruebas de estados, secuencias y alertas independientes del hardware.
ENG: Tests of states, sequences and alerts, independent of the hardware.
"""

import unittest

from adc_viewer.acquisition import AcquisitionStats


class AcquisitionStatsTests(unittest.TestCase):
    """ESP: Valida pérdidas, rollover y reinicio del emisor.
    ENG: Checks losses, rollover and sender restart.
    """

    def test_valid_sequence(self):
        stats = AcquisitionStats()
        self.assertEqual(stats.accept(10), 0)
        self.assertEqual(stats.accept(11), 0)
        self.assertEqual(stats.received, 2)

    def test_sequence_jump(self):
        stats = AcquisitionStats(last_sequence=10)
        self.assertEqual(stats.accept(14), 3)
        self.assertEqual(stats.lost, 3)
        self.assertEqual(stats.sequence_jumps, 1)

    def test_sequence_rollover(self):
        stats = AcquisitionStats(last_sequence=65535)
        self.assertEqual(stats.accept(0), 0)
        self.assertEqual(stats.lost, 0)

    def test_transmitter_reset_is_not_massive_loss(self):
        stats = AcquisitionStats(last_sequence=50000)
        self.assertEqual(stats.accept(2), 0)
        self.assertEqual(stats.lost, 0)

