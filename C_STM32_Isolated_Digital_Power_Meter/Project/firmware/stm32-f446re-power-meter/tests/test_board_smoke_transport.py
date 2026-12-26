#!/usr/bin/env python3
"""ESP: Pruebas del transporte en el smoke test de placa.

Cubren dos cosas que salieron de la corrida B1 de 120 s del 21/10, con una
trama inválida (COBS truncada) y un salto de 8 tramas:

- el diagnóstico tiene que distinguir un salto pegado a una trama inválida,
  que es pérdida de bytes camino a la PC, de un salto limpio entre tramas
  enteras, que es descarte de tramas en el firmware;
- el puerto se abre pidiéndole al driver un buffer de recepción mayor que
  los 4096 bytes que pyserial pide por defecto en Windows, que a este
  caudal son menos de 100 ms.
ENG: Tests of the transport in the board smoke test.
- The diagnosis must tell a jump next to an invalid frame (bytes lost on the way to the PC) from a
clean jump (frames dropped by the firmware).
- The port is opened asking for a reception buffer larger than the 4096 bytes of pyserial on
Windows, less than 100 ms at this data rate.
"""

import importlib.util
import struct
import sys
from pathlib import Path


TESTS_DIR = Path(__file__).resolve().parent


def load_smoke_test_module():
    """ESP: Carga board_smoke_test.py como módulo sin instalarlo como paquete.
    ENG: Loads board_smoke_test.py as a module without installing it as a package.
    """
    path = TESTS_DIR / "board_smoke_test.py"
    spec = importlib.util.spec_from_file_location("board_smoke_test", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


smoke = load_smoke_test_module()


def feed(events):
    """ESP: Pasa una lista de secuencias, o None por trama inválida, al tracker.
    ENG: Passes a list of sequences, or None for an invalid frame, to the tracker.
    """
    tracker = smoke.SequenceTracker()
    for event in events:
        if event is None:
            tracker.on_invalid()
        else:
            tracker.on_valid(event)
    return tracker


def test_salto_limpio_es_descarte_del_firmware():
    """ESP: Entre dos tramas enteras faltan secuencias: las descartó el firmware.
    ENG: Sequences are missing between two whole frames: the firmware dropped them.
    """
    tracker = feed([10, 11, 14, 15])

    assert tracker.clean_gaps == 1
    assert tracker.clean_frames == 2
    assert tracker.byte_loss_gaps == 0
    assert tracker.gaps == 1
    assert tracker.lost_frames == 2


def test_salto_pegado_a_una_trama_invalida_es_perdida_de_bytes():
    """ESP: La corrida del 21/10: una trama truncada y 8 faltantes.
    ENG: A real run: one truncated frame and 8 missing.
    """
    tracker = feed([10, 11, None, 20, 21])

    assert tracker.byte_loss_gaps == 1
    assert tracker.byte_loss_frames == 8
    assert tracker.clean_gaps == 0
    assert tracker.lost_frames == 8


def test_los_dos_casos_en_la_misma_corrida():
    """ESP: Cada salto se clasifica por su cuenta.
    ENG: Each jump is classified on its own.
    """
    tracker = feed([1, 2, None, 6, 7, 9, None, None, 12])

    assert (tracker.byte_loss_gaps, tracker.byte_loss_frames) == (2, 5)
    assert (tracker.clean_gaps, tracker.clean_frames) == (1, 1)


def test_la_trama_invalida_no_contamina_el_salto_siguiente():
    """ESP: Una trama válida en el medio cierra la ventana de la inválida.
    ENG: A valid frame in between closes the window of the invalid one.
    """
    tracker = feed([1, None, 3, 4, 7])

    assert (tracker.byte_loss_gaps, tracker.byte_loss_frames) == (1, 1)
    assert (tracker.clean_gaps, tracker.clean_frames) == (1, 2)


def test_secuencia_desenvuelta_y_vuelta_de_16_bits():
    """ESP: La vuelta de 65 535 a 0 no es un salto, y el total sigue creciendo.
    ENG: The wrap from 65,535 to 0 is not a jump, and the total keeps growing.
    """
    tracker = smoke.SequenceTracker()
    totals = [tracker.on_valid(sequence) for sequence in (65_534, 65_535, 0, 1)]

    assert totals == [0, 1, 2, 3]
    assert tracker.gaps == 0


class FakeWindowsSerial:
    """ESP: Puerto con la API de Windows de pyserial.
    ENG: Port with the Windows API of pyserial.
    """

    def __init__(self, *args, **kwargs):
        self.args = args
        self.buffer = None

    def set_buffer_size(self, rx_size=4096, tx_size=None):
        self.buffer = (rx_size, tx_size)


class FakePosixSerial:
    """ESP: Puerto sin `set_buffer_size`, como en Linux.
    ENG: Port without `set_buffer_size`, as on Linux.
    """

    def __init__(self, *args, **kwargs):
        self.args = args


def test_open_port_agranda_el_buffer_en_windows(monkeypatch):
    monkeypatch.setattr(smoke.serial, "Serial", FakeWindowsSerial)
    uart = smoke.open_port("COM6", 921_600)

    assert uart.args == ("COM6", 921_600)
    assert uart.buffer == (smoke.RX_BUFFER_BYTES, smoke.READ_SIZE)
    # ESP: Más de un segundo de caudal: 534 bytes cada 12,8 ms son 41,7 kB/s.
    # ENG: More than one second of data: 534 bytes every 12.8 ms is 41.7 kB/s.
    assert smoke.RX_BUFFER_BYTES > 534 / 0.0128


def test_open_port_sin_set_buffer_size(monkeypatch):
    monkeypatch.setattr(smoke.serial, "Serial", FakePosixSerial)
    uart = smoke.open_port("/dev/ttyACM0", 921_600)

    assert uart.args == ("/dev/ttyACM0", 921_600)


def test_llegadas_guardadas_reproducen_la_estimacion(tmp_path):
    """ESP: El CSV de --guardar-llegadas da la misma estimación con --analizar.
    ENG: The CSV of --guardar-llegadas gives the same estimate with --analizar.
    """
    arrivals = [(sequence, 0.0128 * sequence + 0.001 * (sequence % 3))
                for sequence in range(0, 400) if sequence % 17 != 16]
    measurements = [sequence for sequence in range(0, 400)
                    if sequence % 17 == 16]
    path = tmp_path / "llegadas.csv"

    smoke.save_arrivals(str(path), arrivals, measurements)
    loaded = smoke.load_arrivals(str(path))

    assert loaded[1] == measurements
    original = smoke.estimate_sample_rate(arrivals, measurements)
    reloaded = smoke.estimate_sample_rate(*loaded)
    assert abs(original.rate_hz - reloaded.rate_hz) < 1e-6


def test_saltos_de_timestamp_sin_trama_perdida():
    """ESP: Con el #12 el firmware salta el timestamp de MSG_SAMPLES lo que estuvo
    detenida la adquisición. Entre dos bloques sin tramas perdidas en el
    medio, todo lo que no sea 12 800 µs es un hueco de la adquisición.
    ENG: The firmware makes the MSG_SAMPLES timestamp jump by the time the acquisition was stopped.
    Between two blocks without lost frames, anything other than 12,800 µs is an acquisition gap.
    """
    tracker = smoke.SampleTimestampTracker()
    tracker.on_sample(0, 0, frames_lost=0)
    tracker.on_sample(1, 12_800, frames_lost=0)
    tracker.on_sample(3, 25_600, frames_lost=0)   # ESP: medición en el medio # ENG: measurement in between
    tracker.on_sample(4, 25_600 + 12_800 + 5_245_000, frames_lost=0)

    assert tracker.jumps == [(3, 4, 5_245_000)]


def test_tramas_perdidas_explican_solo_sus_bloques():
    """ESP: Con n tramas perdidas desde el bloque anterior, sólo se aceptan pasos
    de 1 a n + 1 bloques: las perdidas pudieron ser bloques. Un bloque
    descartado por cola llena justo antes de una trama perdida por la UART
    se sigue viendo, como en el descarte forzado de la placa.
    ENG: With n frames lost since the previous block, only steps of 1 to n + 1 blocks are accepted.
    A block discarded by a full queue just before a frame lost by the UART is still seen.
    """
    tracker = smoke.SampleTimestampTracker()
    tracker.on_sample(0, 0, frames_lost=0)
    tracker.on_sample(2, 2 * 12_800, frames_lost=1)       # ESP: explicado # ENG: explained
    tracker.on_sample(4, 3 * 12_800, frames_lost=1)       # ESP: medición perdida # ENG: lost measurement
    tracker.on_sample(6, 6 * 12_800, frames_lost=1)       # ESP: 1 bloque de más # ENG: 1 block too many

    assert tracker.jumps == [(4, 6, 12_800)]


def test_salto_de_timestamp_a_traves_del_desborde():
    tracker = smoke.SampleTimestampTracker()
    tracker.on_sample(0, 0xFFFFFFFF - 6_000, frames_lost=0)
    tracker.on_sample(1, 6_799, frames_lost=0)

    assert tracker.jumps == []


def test_msg_status_se_decodifica():
    """ESP: El MSG_STATUS (0x03) del #12: 62 bytes, contadores y ciclos.
    ENG: MSG_STATUS (0x03): 62 bytes, counters and cycles.
    """
    raw = struct.pack("<BBHI13I", 1, 0x03, 9, 1_280_000, 61_000, 84_000_000,
                      4_700, 2, 1, 3, 5, 116_719, 110_000, 130_000,
                      260_960, 250_000, 270_000)
    raw += struct.pack("<H", smoke.crc16_ccitt(raw))
    status = smoke.decode_status(raw)

    assert status.queue_overruns == 2
    assert status.adc_restarts == 1
    assert status.time_gaps == 3
    assert status.telemetry_dropped_frames == 5
    assert abs(smoke.cycles_to_ms(status, status.window_cycles_max)
               - 270_000 / 84_000) < 1e-12
    lines = "\n".join(smoke.format_status_report(status))
    assert "cola llena: 2" in lines
    assert "3.214 ms" in lines


def cobs_encode(raw):
    """ESP: COBS como el del firmware, para armar tramas de prueba.
    ENG: COBS like that of the firmware, to build test frames.
    """
    encoded = bytearray([0])
    code_index = 0
    code = 1
    for value in raw:
        if value == 0:
            encoded[code_index] = code
            code_index = len(encoded)
            encoded.append(0)
            code = 1
            continue
        encoded.append(value)
        code += 1
        if code == 0xFF:
            encoded[code_index] = code
            code_index = len(encoded)
            encoded.append(0)
            code = 1
    encoded[code_index] = code
    return bytes(encoded) + b"\x00"


def frame(raw):
    return cobs_encode(raw + struct.pack("<H", smoke.crc16_ccitt(raw)))


def sample_frame(sequence, timestamp_us):
    header = struct.pack("<BBHIIHBB", 1, 0x01, sequence, timestamp_us,
                         10_000, 128, 2, 12)
    return frame(header + struct.pack("<256H", *([2048] * 256)))


def power_frame(sequence, flags):
    return frame(struct.pack("<BBHI12fI3f", 2, 0x06, sequence, 0,
                             *([1.0] * 12), flags, 0.0, 0.0, 0.0))


def status_frame_bytes(sequence):
    return frame(struct.pack("<BBHI13I", 1, 0x03, sequence, 0, 1000,
                             84_000_000, 10, 0, 0, 1, 0, 116_719, 110_000,
                             130_000, 260_960, 250_000, 270_000))


class FakePort:
    """ESP: Puerto que entrega una trama por lectura y después nada.
    ENG: Port that delivers one frame per read and then nothing.
    """

    def __init__(self, frames):
        self.frames = list(frames)
        self.in_waiting = 0

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        return False

    def reset_input_buffer(self):
        pass

    def read(self, size):
        return self.frames.pop(0) if self.frames else b""


def test_main_lee_msg_status_y_saltos_de_timestamp(monkeypatch, capsys,
                                                  tmp_path):
    """ESP: De punta a punta: el MSG_STATUS no es una trama inválida ni deja un
    salto de secuencia; su secuencia queda con las de las tramas que no son
    de muestras, también en el CSV de llegadas, así que el ajuste de la
    frecuencia no la toma por perdida; y un salto de timestamp sin tramas
    perdidas, solo, hace fallar la corrida (la medición viene sin banderas).
    ENG: End to end: MSG_STATUS is neither an invalid frame nor a sequence jump, also in the CSV of
    arrivals; and a timestamp jump without lost frames, by itself, makes the run fail.
    """
    frames = [b"\x00" + sample_frame(0, 0), sample_frame(1, 12_800),
              power_frame(2, 0) + status_frame_bytes(3),
              sample_frame(4, 25_600 + 5_245_000)]
    path = tmp_path / "llegadas.csv"
    monkeypatch.setattr(smoke, "open_port", lambda port, baud: FakePort(frames))
    monkeypatch.setattr(sys, "argv", ["board_smoke_test.py", "COM5",
                                      "--seconds", "0.05",
                                      "--guardar-llegadas", str(path)])

    assert smoke.main() == 1
    assert smoke.load_arrivals(str(path))[1] == [2, 3]
    output = capsys.readouterr()
    assert "Tramas inválidas: 0; saltos de secuencia: 0" in output.out
    assert "MSG_STATUS válidas: 1" in output.out
    assert "huecos de adquisición: 1" in output.out
    assert "+5.245000 s entre las secuencias 1 y 4" in output.out
    assert "1 salto(s) de timestamp" in output.err


def test_msg_status_con_otro_largo_es_invalido():
    raw = struct.pack("<BBHI12I", 1, 0x03, 9, 0, *range(12))
    raw += struct.pack("<H", smoke.crc16_ccitt(raw))
    try:
        smoke.decode_status(raw)
    except ValueError:
        return
    raise AssertionError("se esperaba ValueError")
