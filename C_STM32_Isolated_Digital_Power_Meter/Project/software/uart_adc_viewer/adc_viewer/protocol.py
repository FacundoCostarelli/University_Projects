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

"""Codec del protocolo binario para muestras ADC y mediciones RMS."""

from dataclasses import dataclass
import math
import struct


PROTOCOL_VERSION = 1
MSG_SAMPLES = 0x01
MSG_MEASUREMENTS = 0x02
MSG_STATUS = 0x03
MSG_CONFIG = 0x04
MSG_ERROR = 0x05
MSG_POWER_MEASUREMENTS = 0x06
MAX_SAMPLES = 4096
MAX_CHANNELS = 16
MIN_ADC_BITS = 1
MAX_ADC_BITS = 16
HEADER_FORMAT = "<BBHIIHBB"
HEADER_SIZE = struct.calcsize(HEADER_FORMAT)
MEASUREMENTS_FORMAT = "<BBHIffff"
MEASUREMENTS_DATA_SIZE = struct.calcsize(MEASUREMENTS_FORMAT)
# MSG_POWER_MEASUREMENTS versión 2 (F06): agrega Q1, N y D después de flags.
# La versión 1 (60 bytes, sin Q1/N/D) queda supersedida pero se sigue aceptando.
POWER_MEASUREMENTS_VERSION = 2
POWER_MEASUREMENTS_V1_VERSION = 1
POWER_MEASUREMENTS_FORMAT = "<BBHI12fI3f"
POWER_MEASUREMENTS_DATA_SIZE = struct.calcsize(POWER_MEASUREMENTS_FORMAT)
POWER_MEASUREMENTS_V1_FORMAT = "<BBHI12fI"
POWER_MEASUREMENTS_V1_DATA_SIZE = struct.calcsize(POWER_MEASUREMENTS_V1_FORMAT)
# MSG_STATUS (0x03), versión 1, desde el issue #12: contadores de huecos y
# descartes del firmware y tiempo de process_adc_block en ciclos de CPU.
STATUS_VERSION = 1
STATUS_FORMAT = "<BBHI13I"
STATUS_DATA_SIZE = struct.calcsize(STATUS_FORMAT)
# Mínimo de una clase de bloques que todavía no se midió.
STATUS_NO_SAMPLE = 0xFFFFFFFF
CRC_SIZE = 2
MAX_PACKET_SIZE = HEADER_SIZE + MAX_SAMPLES * MAX_CHANNELS * 2 + CRC_SIZE
COBS_BLOCK_SIZE = 254
MAX_ENCODED_FRAME_SIZE = MAX_PACKET_SIZE + MAX_PACKET_SIZE // COBS_BLOCK_SIZE + 1

POWER_FLAG_VOLTAGE_CLIPPED = 1 << 0
POWER_FLAG_CURRENT_CLIPPED = 1 << 1
POWER_FLAG_ADC_DISCONTINUITY = 1 << 2
POWER_FLAG_CALIBRATION_IDENTITY = 1 << 3
POWER_FLAG_PHASE_UNCALIBRATED = 1 << 4
POWER_FLAG_VOLTAGE_THD_INVALID = 1 << 5
POWER_FLAG_CURRENT_THD_INVALID = 1 << 6
# Q1 y D no determinables (fundamental fuera de 30-100 Hz, V1 < 1 mV o
# I1 < 1 mA); se transmiten como 0.0. Q_sign_valid equivale a no tener
# POWER_FLAG_PHASE_UNCALIBRATED.
POWER_FLAG_FUNDAMENTAL_INVALID = 1 << 7
POWER_FLAG_VOLTAGE_RANGE_SHIFT = 8
POWER_FLAG_VOLTAGE_RANGE_MASK = 0x7 << POWER_FLAG_VOLTAGE_RANGE_SHIFT
POWER_FLAG_RANGE_UNSTABLE = 1 << 11
# RMS de alterna de la tensión >= 0,95 · V_FS/√2 del rango activo, evaluado
# por el firmware sólo con posición válida. Es un aviso sobre el rango
# elegido: no acompaña a POWER_FLAG_INVALID ni invalida magnitudes.
POWER_FLAG_VOLTAGE_OVER_RANGE = 1 << 12
# El firmware cayó al HSI de respaldo: la frecuencia de muestreo, y con ella
# la de línea, hereda el error del HSI (±1 % a 25 °C, hasta ±4 % en
# temperatura, según la hoja de datos). Viene con POWER_FLAG_INVALID.
POWER_FLAG_CLOCK_HSI_FALLBACK = 1 << 13
POWER_FLAG_INVALID = 1 << 31


class ProtocolError(ValueError):
    """Indica que una trama no cumple el protocolo."""


@dataclass(frozen=True)
class SampleFrame:
    """Representa una ventana multicanal de muestras ADC."""

    sequence: int
    timestamp_us: int
    sample_rate_hz: int
    samples_per_channel: int
    channel_count: int
    adc_bits: int
    samples: tuple[int, ...]


@dataclass(frozen=True)
class MeasurementFrame:
    """Representa las mediciones calculadas para un bloque ADC."""

    sequence: int
    timestamp_us: int
    rms_volts: float
    ac_rms_volts: float
    dc_volts: float
    frequency_hz: float


@dataclass(frozen=True)
class PowerMeasurementFrame:
    """Representa magnitudes eléctricas y sus indicadores de validez."""

    sequence: int
    timestamp_us: int
    voltage_rms_v: float
    current_rms_a: float
    voltage_ac_rms_v: float
    current_ac_rms_a: float
    voltage_dc_v: float
    current_dc_a: float
    frequency_hz: float
    active_power_w: float
    apparent_power_va: float
    power_factor: float
    voltage_thd: float
    current_thd: float
    flags: int
    fundamental_reactive_power_var: float | None = None
    nonactive_power_var: float | None = None
    distortion_power_var: float | None = None

    @property
    def has_nonactive_powers(self) -> bool:
        """Indica si la trama transporta Q1, N y D (versión 2)."""
        return self.nonactive_power_var is not None

    @property
    def voltage_range_id(self) -> int:
        """Identificador de rango de tensión (0..5) codificado en flags."""
        return (self.flags & POWER_FLAG_VOLTAGE_RANGE_MASK) >> POWER_FLAG_VOLTAGE_RANGE_SHIFT


def crc16_ccitt(data: bytes) -> int:
    """Calcula CRC-16/CCITT-FALSE."""
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def cobs_encode(data: bytes) -> bytes:
    """Codifica bytes mediante COBS, sin agregar el delimitador final."""
    output = bytearray([0])
    code_index = 0
    code = 1
    for value in data:
        if value == 0:
            output[code_index] = code
            code_index = len(output)
            output.append(0)
            code = 1
        else:
            output.append(value)
            code += 1
            if code == 0xFF:
                output[code_index] = code
                code_index = len(output)
                output.append(0)
                code = 1
    output[code_index] = code
    return bytes(output)


def cobs_decode(data: bytes) -> bytes:
    """Decodifica una trama COBS sin delimitador final."""
    if not data:
        raise ProtocolError("trama COBS vacía")
    output = bytearray()
    index = 0
    while index < len(data):
        code = data[index]
        if code == 0:
            raise ProtocolError("cero dentro de trama COBS")
        index += 1
        end = index + code - 1
        if end > len(data):
            raise ProtocolError("longitud COBS inválida")
        output.extend(data[index:end])
        index = end
        if code != 0xFF and index < len(data):
            output.append(0)
    return bytes(output)


def encode_frame(frame: SampleFrame) -> bytes:
    """Serializa una ventana, aplica CRC y devuelve COBS más delimitador."""
    if not 1 <= frame.samples_per_channel <= MAX_SAMPLES:
        raise ProtocolError("cantidad de muestras fuera de rango")
    if not 1 <= frame.channel_count <= MAX_CHANNELS:
        raise ProtocolError("cantidad de canales fuera de rango")
    if not MIN_ADC_BITS <= frame.adc_bits <= MAX_ADC_BITS:
        raise ProtocolError("resolución ADC fuera de rango")
    if frame.sample_rate_hz <= 0:
        raise ProtocolError("frecuencia de muestreo inválida")
    expected_values = frame.samples_per_channel * frame.channel_count
    if len(frame.samples) != expected_values:
        raise ProtocolError("cantidad de datos intercalados incoherente")
    adc_maximum = (1 << frame.adc_bits) - 1
    if any(value < 0 or value > adc_maximum for value in frame.samples):
        raise ProtocolError("muestra incompatible con la resolución ADC")
    header = struct.pack(
        HEADER_FORMAT, PROTOCOL_VERSION, MSG_SAMPLES, frame.sequence,
        frame.timestamp_us, frame.sample_rate_hz, frame.samples_per_channel,
        frame.channel_count, frame.adc_bits,
    )
    payload = struct.pack(f"<{expected_values}H", *frame.samples)
    packet = header + payload
    packet += struct.pack("<H", crc16_ccitt(packet))
    return cobs_encode(packet) + b"\x00"


def encode_power_measurement(frame: PowerMeasurementFrame) -> bytes:
    """Serializa una medición de potencia para simulación y validación.

    Genera la versión 2 si la trama tiene Q1, N y D; si no, la versión 1.
    """
    measurements = (frame.voltage_rms_v, frame.current_rms_a,
                    frame.voltage_ac_rms_v, frame.current_ac_rms_a,
                    frame.voltage_dc_v, frame.current_dc_a,
                    frame.frequency_hz, frame.active_power_w,
                    frame.apparent_power_va, frame.power_factor,
                    frame.voltage_thd, frame.current_thd)
    extra = (frame.fundamental_reactive_power_var, frame.nonactive_power_var,
             frame.distortion_power_var)
    present = [value for value in extra if value is not None]
    if present and len(present) != len(extra):
        raise ProtocolError("Q1, N y D deben enviarse juntas")
    if not all(math.isfinite(value) for value in (*measurements, *present)):
        raise ProtocolError("medición de potencia no finita")
    if present:
        data = struct.pack(
            POWER_MEASUREMENTS_FORMAT, POWER_MEASUREMENTS_VERSION, MSG_POWER_MEASUREMENTS,
            frame.sequence, frame.timestamp_us, *measurements, frame.flags, *extra,
        )
    else:
        data = struct.pack(
            POWER_MEASUREMENTS_V1_FORMAT, POWER_MEASUREMENTS_V1_VERSION,
            MSG_POWER_MEASUREMENTS, frame.sequence, frame.timestamp_us,
            *measurements, frame.flags,
        )
    return cobs_encode(data + struct.pack("<H", crc16_ccitt(data))) + b"\x00"


def _decode_sample_data(data: bytes) -> SampleFrame:
    """Valida y decodifica el contenido de un mensaje de muestras."""
    if len(data) < HEADER_SIZE:
        raise ProtocolError("paquete de muestras demasiado corto")
    version, kind, sequence, timestamp, rate, count, channels, bits = struct.unpack(
        HEADER_FORMAT, data[:HEADER_SIZE]
    )
    if version != PROTOCOL_VERSION or kind != MSG_SAMPLES:
        raise ProtocolError("versión o tipo de mensaje no soportado")
    if not 1 <= count <= MAX_SAMPLES or not 1 <= channels <= MAX_CHANNELS:
        raise ProtocolError("dimensiones de muestras fuera de rango")
    if not MIN_ADC_BITS <= bits <= MAX_ADC_BITS:
        raise ProtocolError("resolución ADC fuera de rango")
    if rate == 0:
        raise ProtocolError("frecuencia de muestreo inválida")
    value_count = count * channels
    if len(data) != HEADER_SIZE + value_count * 2:
        raise ProtocolError("longitud de muestras incoherente")
    samples = struct.unpack(f"<{value_count}H", data[HEADER_SIZE:])
    adc_maximum = (1 << bits) - 1
    if any(value > adc_maximum for value in samples):
        raise ProtocolError("muestra incompatible con la resolución ADC")
    return SampleFrame(sequence, timestamp, rate, count, channels, bits, samples)


def _decode_measurement_data(data: bytes) -> MeasurementFrame:
    """Valida y decodifica el contenido de un mensaje de mediciones."""
    if len(data) != MEASUREMENTS_DATA_SIZE:
        packet_size = len(data) + CRC_SIZE
        expected_size = MEASUREMENTS_DATA_SIZE + CRC_SIZE
        raise ProtocolError(
            f"medición de {packet_size} bytes; se esperaban {expected_size}"
        )
    version, kind, sequence, timestamp, rms, ac_rms, dc, frequency = struct.unpack(
        MEASUREMENTS_FORMAT, data
    )
    if version != PROTOCOL_VERSION or kind != MSG_MEASUREMENTS:
        raise ProtocolError("versión o tipo de mensaje no soportado")
    if not all(math.isfinite(value) for value in (rms, ac_rms, dc, frequency)):
        raise ProtocolError("medición no finita")
    if rms < 0.0 or ac_rms < 0.0 or frequency < 0.0:
        raise ProtocolError("medición fuera de rango")
    return MeasurementFrame(sequence, timestamp, rms, ac_rms, dc, frequency)


def _decode_power_measurement_data(data: bytes) -> PowerMeasurementFrame:
    """Valida y decodifica una medición de tensión, corriente y potencia (v1 o v2)."""
    layouts = {
        POWER_MEASUREMENTS_VERSION: (POWER_MEASUREMENTS_FORMAT, POWER_MEASUREMENTS_DATA_SIZE),
        POWER_MEASUREMENTS_V1_VERSION: (POWER_MEASUREMENTS_V1_FORMAT, POWER_MEASUREMENTS_V1_DATA_SIZE),
    }
    if data[0] not in layouts or data[1] != MSG_POWER_MEASUREMENTS:
        raise ProtocolError("versión o tipo de mensaje no soportado")
    layout, size = layouts[data[0]]
    if len(data) != size:
        packet_size = len(data) + CRC_SIZE
        raise ProtocolError(
            f"medición de potencia v{data[0]} de {packet_size} bytes; "
            f"se esperaban {size + CRC_SIZE}"
        )
    values = struct.unpack(layout, data)
    sequence, timestamp = values[2:4]
    measurements = values[4:16]
    flags = values[16]
    extra = values[17:]
    if not all(math.isfinite(value) for value in (*measurements, *extra)):
        raise ProtocolError("medición de potencia no finita")
    # Q1 (extra[0]) tiene signo; N y D no pueden ser negativas.
    nonnegative = (*measurements[:4], measurements[6], measurements[8],
                   *measurements[10:12], *extra[1:])
    if any(value < 0.0 for value in nonnegative):
        raise ProtocolError("medición de potencia fuera de rango")
    return PowerMeasurementFrame(sequence, timestamp, *measurements, flags, *extra)


@dataclass(frozen=True)
class StatusFrame:
    """Estado del firmware (MSG_STATUS), una vez por segundo.

    Los contadores son desde el arranque. `timestamp_us` es el del último
    bloque procesado, en la misma base que MSG_SAMPLES. Los tiempos de
    process_adc_block van en ciclos de CPU, separados entre bloques
    intermedios y bloques que cierran ventana; `core_clock_hz` los pasa a
    microsegundos.
    """

    sequence: int
    timestamp_us: int
    uptime_ms: int
    core_clock_hz: int
    blocks_acquired: int
    queue_overruns: int
    adc_restarts: int
    time_gaps: int
    telemetry_dropped_frames: int
    block_cycles_last: int
    block_cycles_min: int
    block_cycles_max: int
    window_cycles_last: int
    window_cycles_min: int
    window_cycles_max: int

    def cycles_to_us(self, cycles: int) -> float | None:
        """Pasa ciclos a microsegundos; None si no hay medición."""
        if cycles == STATUS_NO_SAMPLE or self.core_clock_hz <= 0:
            return None
        return cycles * 1_000_000 / self.core_clock_hz


def encode_status(frame: StatusFrame) -> bytes:
    """Serializa un MSG_STATUS para simulación y validación."""
    data = struct.pack(
        STATUS_FORMAT, STATUS_VERSION, MSG_STATUS, frame.sequence,
        frame.timestamp_us, frame.uptime_ms, frame.core_clock_hz,
        frame.blocks_acquired, frame.queue_overruns, frame.adc_restarts,
        frame.time_gaps, frame.telemetry_dropped_frames,
        frame.block_cycles_last, frame.block_cycles_min,
        frame.block_cycles_max, frame.window_cycles_last,
        frame.window_cycles_min, frame.window_cycles_max,
    )
    return cobs_encode(data + struct.pack("<H", crc16_ccitt(data))) + b"\x00"


def _decode_status_data(data: bytes) -> StatusFrame:
    """Valida y decodifica el contenido de un MSG_STATUS."""
    if data[0] != STATUS_VERSION:
        raise ProtocolError("versión de MSG_STATUS no soportada")
    if len(data) != STATUS_DATA_SIZE:
        raise ProtocolError("longitud de estado incoherente")
    values = struct.unpack(STATUS_FORMAT, data)
    return StatusFrame(*values[2:])


def decode_frame(frame: bytes) -> SampleFrame | MeasurementFrame | PowerMeasurementFrame | StatusFrame:
    """Decodifica y valida una trama COBS sin el delimitador 0x00."""
    packet = cobs_decode(frame)
    if len(packet) < HEADER_SIZE + CRC_SIZE:
        raise ProtocolError("paquete demasiado corto")
    data, received_crc = packet[:-CRC_SIZE], struct.unpack("<H", packet[-CRC_SIZE:])[0]
    if crc16_ccitt(data) != received_crc:
        raise ProtocolError("CRC incorrecto")
    if len(data) < 2:
        raise ProtocolError("cabecera de mensaje incompleta")
    if data[1] == MSG_POWER_MEASUREMENTS:
        # Versión propia del mensaje: acepta v1 (supersedida) y v2.
        return _decode_power_measurement_data(data)
    if data[1] == MSG_STATUS:
        # Versión propia del mensaje, como MSG_POWER_MEASUREMENTS.
        return _decode_status_data(data)
    if data[0] != PROTOCOL_VERSION:
        raise ProtocolError("versión de protocolo no soportada")
    if data[1] == MSG_SAMPLES:
        return _decode_sample_data(data)
    if data[1] == MSG_MEASUREMENTS:
        return _decode_measurement_data(data)
    raise ProtocolError("tipo de mensaje no soportado")


class StreamDecoder:
    """Separa un flujo UART en tramas y contabiliza errores.

    El buffer interno nunca retiene más de `MAX_ENCODED_FRAME_SIZE` bytes sin
    delimitador: al superarlo se descarta la trama en curso hasta el próximo
    `0x00`, se contabiliza un único error y luego se aceptan tramas válidas.
    """

    def __init__(self) -> None:
        self.buffer = bytearray()
        self.errors = 0
        self.last_error = ""
        self.discarding = False

    def feed(self, data: bytes) -> list[SampleFrame | MeasurementFrame | PowerMeasurementFrame]:
        """Agrega bytes y devuelve todos los bloques completos válidos."""
        blocks = []
        self.buffer.extend(data)
        while True:
            index = self.buffer.find(0)
            if index < 0:
                if len(self.buffer) > MAX_ENCODED_FRAME_SIZE:
                    self._discard_oversized()
                return blocks
            frame = bytes(self.buffer[:index])
            del self.buffer[:index + 1]
            if self.discarding:
                self.discarding = False
                continue
            if not frame:
                continue
            if len(frame) > MAX_ENCODED_FRAME_SIZE:
                self._record_error("trama COBS excede el máximo del protocolo")
                continue
            try:
                blocks.append(decode_frame(frame))
            except ProtocolError as error:
                self._record_error(str(error))

    def _discard_oversized(self) -> None:
        """Descarta bytes sin delimitador hasta resincronizar en el próximo 0x00."""
        if not self.discarding:
            self._record_error("trama COBS excede el máximo del protocolo")
        self.discarding = True
        self.buffer.clear()

    def _record_error(self, message: str) -> None:
        """Contabiliza una trama descartada y conserva su causa."""
        self.errors += 1
        self.last_error = message
