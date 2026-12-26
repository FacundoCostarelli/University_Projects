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

"""ESP: Lectura UART ejecutada fuera del hilo de la interfaz.
ENG: UART reading outside the interface thread.
"""

import traceback

from PyQt6.QtCore import QObject, pyqtSignal, pyqtSlot
import serial

from .protocol import StreamDecoder


READ_SIZE = 4096
READ_TIMEOUT_SECONDS = 0.1
# ESP: Buffer de recepción que se le pide al driver. pyserial pide 4096 bytes en
# Windows, que con el caudal del firmware —unos 41,7 kB/s— son menos de
# 100 ms: una demora de la interfaz de ese orden alcanza para que el driver
# descarte bytes y una trama llegue truncada. 256 KiB cubren unos seis
# segundos. El driver puede ignorar el pedido.
# ENG: Reception buffer requested from the driver. pyserial asks for 4096 bytes on Windows, less
# than 100 ms at 41.7 kB/s: a delay of the interface could lose bytes. 256 KiB cover about six
# seconds. The driver may ignore it.
RX_BUFFER_BYTES = 256 * 1024


def enlarge_receive_buffer(connection) -> None:
    """ESP: Pide al driver un buffer de recepción de RX_BUFFER_BYTES.

    `set_buffer_size` existe sólo en la implementación de Windows de
    pyserial; en Linux el buffer lo fija el driver tty. El de transmisión
    queda en los 4096 bytes de siempre.
    ENG: Asks the driver for a reception buffer of RX_BUFFER_BYTES.
    `set_buffer_size` exists only in the Windows version of pyserial; on Linux the tty driver sets
    it. The transmission one stays at 4096 bytes.
    """
    if hasattr(connection, "set_buffer_size"):
        connection.set_buffer_size(rx_size=RX_BUFFER_BYTES, tx_size=READ_SIZE)


class SerialWorker(QObject):
    """ESP: Lee y decodifica la UART hasta recibir una solicitud de detención.
    ENG: Reads and decodes the UART until it is asked to stop.
    """

    block_received = pyqtSignal(object)
    raw_received = pyqtSignal(bytes)
    protocol_error = pyqtSignal(str, int)
    opened = pyqtSignal(str, int)
    disconnected = pyqtSignal(str, str)
    failed = pyqtSignal(str, str)
    finished = pyqtSignal()

    def __init__(self, port: str, baudrate: int,
                 read_timeout_s: float = READ_TIMEOUT_SECONDS) -> None:
        super().__init__()
        self.port = port
        self.baudrate = baudrate
        self.read_timeout_s = read_timeout_s
        self.running = False
        self.connection = None

    @pyqtSlot()
    def run(self) -> None:
        """ESP: Abre el puerto y procesa datos hasta detenerse o fallar.
        ENG: Opens the port and processes data until it stops or fails.
        """
        decoder = StreamDecoder()
        self.running = True
        try:
            with serial.Serial(self.port, self.baudrate,
                               timeout=self.read_timeout_s) as connection:
                self.connection = connection
                enlarge_receive_buffer(connection)
                connection.reset_input_buffer()
                self.opened.emit(self.port, self.baudrate)
                while self.running:
                    data = connection.read(READ_SIZE)
                    if data:
                        self.raw_received.emit(data)
                    previous_errors = decoder.errors
                    for block in decoder.feed(data):
                        self.block_received.emit(block)
                    if decoder.errors != previous_errors:
                        self.protocol_error.emit(
                            decoder.last_error, decoder.errors - previous_errors
                        )
        except (serial.SerialException, OSError, PermissionError) as error:
            detail = traceback.format_exc()
            if self._looks_like_disconnect(error):
                self.disconnected.emit(str(error), detail)
            else:
                self.failed.emit(str(error), detail)
        except Exception as error:  # ESP: Una falla de software no debe parecer desconexión. # ENG: A software fault must not look like a disconnection.
            self.failed.emit(str(error), traceback.format_exc())
        finally:
            self.running = False
            self.connection = None
            self.finished.emit()

    @staticmethod
    def _looks_like_disconnect(error: BaseException) -> bool:
        """ESP: Clasifica errores habituales del dispositivo retirado físicamente.
        ENG: Classifies the usual errors of a physically removed device.
        """
        message = str(error).lower()
        markers = ("readfile failed", "device disconnected", "device not configured",
                   "input/output error", "clearcommerror", "permissionerror(13")
        return any(marker in message for marker in markers)

    @pyqtSlot()
    def stop(self) -> None:
        """ESP: Solicita finalizar la lectura en el siguiente timeout.
        ENG: Asks the reading to end at the next timeout.
        """
        self.running = False
