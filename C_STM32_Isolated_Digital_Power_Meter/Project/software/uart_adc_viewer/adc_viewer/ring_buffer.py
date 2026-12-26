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

"""Buffer circular NumPy para muestras de adquisición."""

import numpy as np


class SampleRingBuffer:
    """Almacena muestras (uint16 por defecto) sin realocar ni copiar el historial completo."""

    def __init__(self, capacity: int, dtype=np.uint16) -> None:
        if capacity <= 0:
            raise ValueError("la capacidad debe ser positiva")
        self.capacity = capacity
        self._data = np.empty(capacity, dtype=dtype)
        self._size = 0
        self._write_index = 0

    def __len__(self) -> int:
        return self._size

    def extend(self, values) -> None:
        """Agrega valores conservando únicamente los más recientes."""
        incoming = np.asarray(values, dtype=self._data.dtype).reshape(-1)
        if incoming.size == 0:
            return
        if incoming.size >= self.capacity:
            incoming = incoming[-self.capacity:]
            self._data[:] = incoming
            self._size = self.capacity
            self._write_index = 0
            return
        first = min(incoming.size, self.capacity - self._write_index)
        self._data[self._write_index:self._write_index + first] = incoming[:first]
        remaining = incoming.size - first
        if remaining:
            self._data[:remaining] = incoming[first:]
        self._write_index = (self._write_index + incoming.size) % self.capacity
        self._size = min(self.capacity, self._size + incoming.size)

    def tail(self, count: int) -> np.ndarray:
        """Devuelve como máximo las últimas `count` muestras en orden temporal."""
        count = min(max(0, count), self._size)
        if count == 0:
            return np.empty(0, dtype=self._data.dtype)
        start = (self._write_index - count) % self.capacity
        if start + count <= self.capacity:
            return self._data[start:start + count]
        first = self._data[start:]
        second = self._data[:count - first.size]
        return np.concatenate((first, second))

    def clear(self) -> None:
        """Descarta lógicamente todas las muestras."""
        self._size = 0
        self._write_index = 0
