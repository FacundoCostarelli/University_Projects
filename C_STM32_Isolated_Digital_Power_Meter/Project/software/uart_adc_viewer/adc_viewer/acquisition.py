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

"""ESP: Estado y estadísticas de la adquisición UART.
ENG: State and statistics of the UART acquisition.
"""

from dataclasses import dataclass
from enum import Enum, auto


SEQUENCE_MODULUS = 1 << 16
MAX_PLAUSIBLE_SEQUENCE_GAP = 4096
TRIGGER_POSITION = 0.2
MIN_TRIGGER_SPAN = 4.0


def triggered_window(values, count, trigger_position=TRIGGER_POSITION):
    """ESP: Devuelve una ventana estable disparada por flanco ascendente.

    El disparo se calcula únicamente sobre el canal de referencia. Los índices
    devueltos se reutilizan para todos los canales y preservan la fase relativa.
    ENG: Returns a stable window triggered by a rising edge.
    The trigger is calculated only on the reference channel; the indexes are reused for all
    channels, which keeps the relative phase.
    """
    length = len(values)
    if count <= 1 or length <= count:
        return max(0, length - count), length
    recent_start = max(0, length - count * 4)
    recent = values[recent_start:]
    minimum = min(recent)
    maximum = max(recent)
    if maximum - minimum < MIN_TRIGGER_SPAN:
        return length - count, length
    level = (minimum + maximum) / 2.0
    before = max(1, int(count * trigger_position))
    after = count - before
    latest = length - after
    for index in range(latest, max(recent_start + 1, before), -1):
        if values[index - 1] < level <= values[index]:
            start = index - before
            return start, start + count
    return length - count, length


class AcquisitionState(Enum):
    """ESP: Estados mutuamente excluyentes del monitor.
    ENG: Mutually exclusive states of the monitor.
    """

    DISCONNECTED = auto()
    CONNECTING = auto()
    CONNECTED = auto()
    ACQUIRING = auto()
    PAUSED = auto()
    STALE = auto()
    ERROR = auto()


@dataclass
class AcquisitionStats:
    """ESP: Contadores temporales; nunca se persisten como preferencias.
    ENG: Temporary counters; they are never saved as preferences.
    """

    received: int = 0
    lost: int = 0
    corrupt: int = 0
    sequence_jumps: int = 0
    last_sequence: int | None = None

    def accept(self, sequence: int) -> int:
        """ESP: Registra una secuencia y devuelve las tramas faltantes.
        ENG: Records a sequence number and returns the missing frames.
        """
        missing = 0
        if self.last_sequence is not None:
            delta = (sequence - self.last_sequence) % SEQUENCE_MODULUS
            if 1 < delta <= MAX_PLAUSIBLE_SEQUENCE_GAP:
                missing = delta - 1
                self.lost += missing
                self.sequence_jumps += 1
            elif delta > MAX_PLAUSIBLE_SEQUENCE_GAP:
                # ESP: Reinicio del emisor: establece una nueva referencia.
                # ENG: Sender restart: sets a new reference.
                self.last_sequence = sequence
                self.received += 1
                return 0
        self.last_sequence = sequence
        self.received += 1
        return missing

    def reset_sequence(self) -> None:
        """ESP: Evita mezclar sesiones durante una reconexión.
        ENG: Avoids mixing sessions during a reconnection.
        """
        self.last_sequence = None
