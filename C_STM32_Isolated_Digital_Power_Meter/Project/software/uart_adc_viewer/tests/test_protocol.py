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

"""ESP: Pruebas unitarias del protocolo UART ADC.
ENG: Unit tests of the UART ADC protocol.
"""

import struct
import math
import unittest

from adc_viewer.protocol import (
    MSG_MEASUREMENTS, MSG_POWER_MEASUREMENTS, PROTOCOL_VERSION, MeasurementFrame,
    MAX_ENCODED_FRAME_SIZE, PowerMeasurementFrame, ProtocolError, SampleFrame,
    StreamDecoder, cobs_decode, cobs_encode, crc16_ccitt, decode_frame, encode_frame,
    encode_power_measurement, POWER_MEASUREMENTS_VERSION, MSG_STATUS,
    StatusFrame, encode_status,
)


def encode_measurement_for_test(frame: MeasurementFrame) -> bytes:
    """ESP: Construye una trama de medición como la emitida por el firmware.
    ENG: Builds a measurement frame like that of the firmware.
    """
    data = struct.pack(
        "<BBHIffff", PROTOCOL_VERSION, MSG_MEASUREMENTS, frame.sequence,
        frame.timestamp_us, frame.rms_volts, frame.ac_rms_volts,
        frame.dc_volts, frame.frequency_hz,
    )
    return cobs_encode(data + struct.pack("<H", crc16_ccitt(data))) + b"\x00"


class ProtocolTests(unittest.TestCase):
    """ESP: Valida vectores conocidos, ida y vuelta y recuperación de errores.
    ENG: Checks known vectors, round trip and error recovery.
    """

    def test_crc_known_vector(self) -> None:
        self.assertEqual(crc16_ccitt(b"123456789"), 0x29B1)

    def test_cobs_round_trip(self) -> None:
        raw = b"\x00uno\x00dos\x00\xff"
        self.assertEqual(cobs_decode(cobs_encode(raw)), raw)

    def test_block_round_trip(self) -> None:
        expected = SampleFrame(42, 123456, 10000, 2, 2, 12, (0, 1, 2048, 4095))
        encoded = encode_frame(expected)
        self.assertEqual(decode_frame(encoded[:-1]), expected)

    def test_stream_accepts_fragmented_data(self) -> None:
        expected = SampleFrame(1, 2, 1000, 3, 1, 12, (10, 20, 30))
        encoded = encode_frame(expected)
        decoder = StreamDecoder()
        self.assertEqual(decoder.feed(encoded[:5]), [])
        self.assertEqual(decoder.feed(encoded[5:]), [expected])

    def test_incomplete_frame_remains_buffered(self) -> None:
        expected = SampleFrame(2, 3, 1000, 2, 1, 12, (10, 20))
        decoder = StreamDecoder()
        self.assertEqual(decoder.feed(encode_frame(expected)[:-1]), [])
        self.assertGreater(len(decoder.buffer), 0)

    def test_noise_before_delimiter_does_not_hide_next_frame(self) -> None:
        expected = SampleFrame(2, 3, 1000, 2, 1, 12, (10, 20))
        decoder = StreamDecoder()
        self.assertEqual(decoder.feed(b"noise\x00" + encode_frame(expected)), [expected])
        self.assertEqual(decoder.errors, 1)

    def test_buffer_without_delimiter_is_bounded(self) -> None:
        decoder = StreamDecoder()
        for _ in range(16):
            decoder.feed(b"\x55" * 65536)
        self.assertLessEqual(len(decoder.buffer), MAX_ENCODED_FRAME_SIZE)
        self.assertEqual(decoder.errors, 1)
        self.assertIn("máximo", decoder.last_error)

    def test_decoder_resynchronizes_after_oversized_frame(self) -> None:
        expected = SampleFrame(5, 6, 1000, 2, 1, 12, (10, 20))
        decoder = StreamDecoder()
        decoder.feed(b"\x55" * (MAX_ENCODED_FRAME_SIZE + 1))
        tail = b"\x55" * 100 + b"\x00"
        self.assertEqual(decoder.feed(tail + encode_frame(expected)), [expected])
        self.assertEqual(decoder.errors, 1)

    def test_oversized_frame_in_single_chunk_is_rejected(self) -> None:
        expected = SampleFrame(5, 6, 1000, 2, 1, 12, (10, 20))
        decoder = StreamDecoder()
        oversized = b"\x55" * (MAX_ENCODED_FRAME_SIZE + 1) + b"\x00"
        self.assertEqual(decoder.feed(oversized + encode_frame(expected)), [expected])
        self.assertEqual(decoder.errors, 1)

    def test_largest_protocol_frame_is_accepted(self) -> None:
        expected = SampleFrame(9, 10, 10000, 4096, 16, 12, tuple([1] * 4096 * 16))
        encoded = encode_frame(expected)
        self.assertLessEqual(len(encoded) - 1, MAX_ENCODED_FRAME_SIZE)
        self.assertEqual(StreamDecoder().feed(encoded), [expected])

    def test_measurement_frame_is_decoded(self) -> None:
        expected = MeasurementFrame(7, 123456, 230.5, 229.25, 24.0, 50.0)
        encoded = encode_measurement_for_test(expected)
        self.assertEqual(decode_frame(encoded[:-1]), expected)

    def test_interleaved_messages_are_preserved(self) -> None:
        samples = SampleFrame(8, 123456, 1000, 2, 1, 12, (10, 20))
        measurement = MeasurementFrame(9, 123456, 230.5, 229.25, 24.0, 50.0)
        decoder = StreamDecoder()
        received = decoder.feed(encode_frame(samples) + encode_measurement_for_test(measurement))
        self.assertEqual(received, [samples, measurement])

    def test_power_measurement_reference_vector(self) -> None:
        data = struct.pack(
            "<BBHI12fI", PROTOCOL_VERSION, MSG_POWER_MEASUREMENTS,
            0x1234, 0x01020304, 230.0, 5.0, 229.0, 4.9, 1.65, 1.64,
            50.0, 1000.0, 1145.0, 0.8733624, 0.05, 0.12, 0x80000018,
        )
        encoded = cobs_encode(data + struct.pack("<H", crc16_ccitt(data)))
        self.assertEqual(len(data) + 2, 62)
        frame = decode_frame(encoded)
        self.assertIsInstance(frame, PowerMeasurementFrame)
        self.assertEqual(frame.sequence, 0x1234)
        self.assertEqual(frame.timestamp_us, 0x01020304)
        self.assertAlmostEqual(frame.voltage_rms_v, 230.0)
        self.assertAlmostEqual(frame.voltage_ac_rms_v, 229.0)
        self.assertAlmostEqual(frame.active_power_w, 1000.0)
        self.assertAlmostEqual(frame.voltage_thd, 0.05)
        self.assertEqual(frame.flags, 0x80000018)

    def test_power_measurement_round_trip(self) -> None:
        expected = PowerMeasurementFrame(
            10, 2000, 230.0, 5.0, 229.0, 4.9, 0.1, -0.02, 50.0,
            -1000.0, 1150.0, -0.869, 0.05, 0.12, 0,
        )
        decoded = decode_frame(encode_power_measurement(expected)[:-1])
        self.assertEqual(decoded.sequence, expected.sequence)
        self.assertEqual(decoded.timestamp_us, expected.timestamp_us)
        self.assertEqual(decoded.flags, expected.flags)
        for actual, wanted in zip(decoded.__dict__.values(), expected.__dict__.values()):
            if isinstance(wanted, float):
                self.assertAlmostEqual(actual, wanted, places=5)

    def test_power_measurement_v1_has_no_nonactive_powers(self) -> None:
        data = struct.pack(
            "<BBHI12fI", 1, MSG_POWER_MEASUREMENTS, 1, 2,
            230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0, 1000.0, 1150.0,
            0.87, 0.05, 0.12, 0,
        )
        frame = decode_frame(cobs_encode(data + struct.pack("<H", crc16_ccitt(data))))
        self.assertFalse(frame.has_nonactive_powers)
        self.assertIsNone(frame.fundamental_reactive_power_var)
        self.assertIsNone(frame.distortion_power_var)

    def test_power_measurement_v2_reference_vector(self) -> None:
        # ESP: Bytes UART de firmware/stm32-f446re-power-meter/PROTOCOL.md (versión 2).
        # ENG: UART bytes of firmware/stm32-f446re-power-meter/PROTOCOL.md (version 2).
        uart = bytes.fromhex(
            "09 02 06 34 12 04 03 02 01 01 03 66 43 01 03 a0"
            "40 01 0f 65 43 cd cc 9c 40 33 33 d3 3f 85 eb d1"
            "3f 01 03 48 42 01 03 7a 44 11 c0 8f 44 d3 9b 5e"
            "3f cd cc 4c 3d 8f c2 f5 3d 18 01 02 80 01 0d fa"
            "43 03 f9 0d 44 0e a1 86 43 67 68 00"
        )
        self.assertEqual(len(uart), 76)
        frame = decode_frame(uart[:-1])
        self.assertTrue(frame.has_nonactive_powers)
        self.assertEqual(frame.flags, 0x80000018)
        self.assertAlmostEqual(frame.fundamental_reactive_power_var, 500.0, places=3)
        self.assertAlmostEqual(frame.nonactive_power_var, 567.8908, places=3)
        self.assertAlmostEqual(frame.distortion_power_var, 269.2582, places=3)
        self.assertEqual(encode_power_measurement(frame), uart)

    def test_power_measurement_v2_round_trip_keeps_q1_sign(self) -> None:
        expected = PowerMeasurementFrame(
            11, 4000, 230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0,
            995.9, 1150.0, 0.866, 0.05, 0.3, 0, -575.0, 575.0, 0.0,
        )
        encoded = encode_power_measurement(expected)
        self.assertEqual(cobs_decode(encoded[:-1])[0], POWER_MEASUREMENTS_VERSION)
        decoded = decode_frame(encoded[:-1])
        self.assertAlmostEqual(decoded.fundamental_reactive_power_var, -575.0, places=3)
        self.assertAlmostEqual(decoded.nonactive_power_var, 575.0, places=3)
        self.assertAlmostEqual(decoded.distortion_power_var, 0.0)

    def test_power_measurement_v2_rejects_negative_n_or_d(self) -> None:
        for n, d in ((-1.0, 0.0), (1.0, -1.0)):
            data = struct.pack(
                "<BBHI12fI3f", 2, MSG_POWER_MEASUREMENTS, 1, 2,
                230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0, 1000.0, 1150.0,
                0.87, 0.05, 0.12, 0, 10.0, n, d,
            )
            with self.assertRaises(ProtocolError):
                decode_frame(cobs_encode(data + struct.pack("<H", crc16_ccitt(data))))

    def test_power_measurement_version_and_length_must_match(self) -> None:
        values = (230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0, 1000.0, 1150.0,
                  0.87, 0.05, 0.12)
        cases = (
            struct.pack("<BBHI12fI", 2, MSG_POWER_MEASUREMENTS, 1, 2, *values, 0),
            struct.pack("<BBHI12fI3f", 1, MSG_POWER_MEASUREMENTS, 1, 2, *values, 0, 1.0, 1.0, 1.0),
            struct.pack("<BBHI12fI3f", 3, MSG_POWER_MEASUREMENTS, 1, 2, *values, 0, 1.0, 1.0, 1.0),
        )
        for data in cases:
            with self.assertRaises(ProtocolError):
                decode_frame(cobs_encode(data + struct.pack("<H", crc16_ccitt(data))))

    def test_power_measurement_requires_all_nonactive_powers(self) -> None:
        frame = PowerMeasurementFrame(
            1, 2, 230.0, 5.0, 229.0, 4.9, 0.0, 0.0, 50.0,
            1000.0, 1150.0, 0.87, 0.05, 0.12, 0, 10.0, None, None,
        )
        with self.assertRaises(ProtocolError):
            encode_power_measurement(frame)

    def test_measurement_length_is_validated(self) -> None:
        data = struct.pack("<BBHI", PROTOCOL_VERSION, MSG_MEASUREMENTS, 1, 2)
        encoded = cobs_encode(data + struct.pack("<H", crc16_ccitt(data)))
        with self.assertRaises(ProtocolError):
            decode_frame(encoded)

    def test_measurement_bad_crc_is_rejected(self) -> None:
        measurement = MeasurementFrame(9, 123456, 230.5, 229.25, 24.0, 50.0)
        damaged = bytearray(encode_measurement_for_test(measurement))
        damaged[5] ^= 0x20
        decoder = StreamDecoder()
        self.assertEqual(decoder.feed(damaged), [])
        self.assertEqual(decoder.errors, 1)

    def test_bad_crc_is_rejected_and_next_frame_survives(self) -> None:
        block = SampleFrame(1, 2, 1000, 3, 1, 12, (10, 20, 30))
        damaged = bytearray(encode_frame(block))
        damaged[4] ^= 0x40
        decoder = StreamDecoder()
        self.assertEqual(decoder.feed(bytes(damaged) + encode_frame(block)), [block])
        self.assertEqual(decoder.errors, 1)

    def test_empty_sample_block_is_rejected(self) -> None:
        with self.assertRaises(ProtocolError):
            encode_frame(SampleFrame(0, 0, 1000, 0, 1, 12, ()))

    def test_interleaved_length_is_validated(self) -> None:
        with self.assertRaises(ProtocolError):
            encode_frame(SampleFrame(0, 0, 1000, 2, 2, 12, (1, 2, 3)))

    def test_sample_above_adc_resolution_is_rejected(self) -> None:
        with self.assertRaises(ProtocolError):
            encode_frame(SampleFrame(0, 0, 1000, 1, 1, 12, (4096,)))

    def test_invalid_adc_resolution_is_rejected(self) -> None:
        with self.assertRaises(ProtocolError):
            encode_frame(SampleFrame(0, 0, 1000, 1, 1, 0, (0,)))

    def test_non_finite_measurement_is_rejected(self) -> None:
        for value in (math.nan, math.inf, -math.inf):
            encoded = encode_measurement_for_test(MeasurementFrame(1, 1, value, 1.0, 0.0, 50.0))
            with self.assertRaises(ProtocolError):
                decode_frame(encoded[:-1])

    def test_negative_rms_and_frequency_are_rejected(self) -> None:
        for frame in (MeasurementFrame(1, 1, -1.0, 1.0, 0.0, 50.0),
                      MeasurementFrame(1, 1, 1.0, 1.0, 0.0, -50.0)):
            with self.assertRaises(ProtocolError):
                decode_frame(encode_measurement_for_test(frame)[:-1])

    def status_example(self, sequence: int = 7) -> StatusFrame:
        return StatusFrame(
            sequence, 1_280_000, 61_000, 84_000_000, 4_700, 2, 1, 3, 5,
            116_719, 110_000, 130_000, 260_960, 250_000, 270_000,
        )

    def test_status_reference_vector(self) -> None:
        """ESP: MSG_STATUS (0x03) v1: cabecera de 8 bytes, 13 enteros de 32 bits
        y el CRC: 62 bytes antes de COBS (PROTOCOL.md).
        ENG: MSG_STATUS (0x03) v1: 8-byte header, 13 32-bit integers and the CRC: 62 bytes before
        COBS (PROTOCOL.md).
        """
        data = struct.pack(
            "<BBHI13I", 1, MSG_STATUS, 7, 1_280_000, 61_000, 84_000_000,
            4_700, 2, 1, 3, 5, 116_719, 110_000, 130_000, 260_960, 250_000,
            270_000,
        )
        self.assertEqual(len(data) + 2, 62)
        packet = data + struct.pack("<H", crc16_ccitt(data))
        self.assertEqual(decode_frame(cobs_encode(packet)), self.status_example())

    def test_status_round_trip(self) -> None:
        frame = self.status_example()
        self.assertEqual(decode_frame(encode_status(frame)[:-1]), frame)

    def test_status_cycles_in_microseconds(self) -> None:
        frame = self.status_example()
        self.assertAlmostEqual(frame.cycles_to_us(frame.window_cycles_max),
                               270_000 / 84.0)
        self.assertIsNone(frame.cycles_to_us(0xFFFFFFFF))

    def test_status_has_its_own_version(self) -> None:
        """ESP: La versión del MSG_STATUS es propia del mensaje: una versión
        desconocida se rechaza como versión de estado.
        ENG: The version of MSG_STATUS belongs to the message: an unknown one is rejected as a
        status version.
        """
        data = struct.pack("<BBHI13I", 2, MSG_STATUS, 7, 0, *range(13))
        packet = data + struct.pack("<H", crc16_ccitt(data))
        with self.assertRaisesRegex(ProtocolError, "MSG_STATUS"):
            decode_frame(cobs_encode(packet))

    def test_status_length_is_validated(self) -> None:
        data = struct.pack("<BBHI12I", 1, MSG_STATUS, 7, 0, *range(12))
        packet = data + struct.pack("<H", crc16_ccitt(data))
        with self.assertRaises(ProtocolError):
            decode_frame(cobs_encode(packet))

    def test_status_is_not_a_stream_error(self) -> None:
        """ESP: Un MSG_STATUS entre dos bloques no es una trama corrupta.
        ENG: A MSG_STATUS between two blocks is not a corrupt frame.
        """
        decoder = StreamDecoder()
        sample = SampleFrame(6, 0, 10000, 1, 1, 12, (1,))
        after = SampleFrame(8, 100, 10000, 1, 1, 12, (2,))
        frames = decoder.feed(encode_frame(sample)
                              + encode_status(self.status_example())
                              + encode_frame(after))
        self.assertEqual(frames, [sample, self.status_example(), after])
        self.assertEqual(decoder.errors, 0)

    def test_voltage_range_id_from_flags(self) -> None:
        frame = PowerMeasurementFrame(
            1, 100, 230.0, 5.0, 230.0, 5.0, 0.0, 0.0, 50.0,
            1150.0, 1150.0, 1.0, 0.01, 0.01, flags=(4 << 8),
        )
        self.assertEqual(frame.voltage_range_id, 4)


if __name__ == "__main__":
    unittest.main()
