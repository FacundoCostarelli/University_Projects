#!/usr/bin/env python3
"""ESP: Pruebas de los diagnósticos del smoke test de placa que salieron de los
ensayos en casa del 10/11/2026.

- **Demora del transporte.** En la corrida 1 del ensayo de TIM2 detenido,
  la conexión del CLI por SWD demoró el puente serie 0,10 s, sin salto de
  timestamp ni hueco de adquisición, y el script lo sumó a «la adquisición
  se interrumpió». Con MSG_STATUS presente, un hueco en las llegadas que
  ningún salto de timestamp cubre es demora del camino a la PC.
- **Extremos con su trama.** La misma corrida dio mínimos de 641 y 643 que
  no se pudieron ubicar, porque el script guardaba sólo el valor. Ahora
  informa la trama que los trajo y si cae junto a un hueco que midió el
  firmware.
ENG: Tests of the diagnostics of the board smoke test.
- Transport delay: with MSG_STATUS present, a gap in the arrivals not covered by a timestamp jump is
a delay on the way to the PC.
- Extremes with their frame: the report gives the frame that brought the minimum and maximum, and
whether it is next to a gap measured by the firmware.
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

BLOCK_US = smoke.BLOCK_PERIOD_US
BLOCK_S = smoke.BLOCK_PERIOD_S


def gap(before, after):
    return smoke.ArrivalGap(before_sequence=before, after_sequence=after,
                            at_s=1.0, excess_s=0.2)


# ESP: --- clasificación de los huecos en las llegadas -------------------------
# ENG: --- classification of the gaps in the arrivals

def test_hueco_con_salto_de_timestamp_es_corte_de_la_adquisicion():
    causes = smoke.classify_arrival_gaps(
        [gap(1729, 1735)], [(1729, 1735, 5_203_530)], status_seen=True)
    assert causes.interruptions == (gap(1729, 1735),)
    assert causes.transport_delays == ()


def test_hueco_sin_salto_de_timestamp_es_demora_del_transporte():
    """ESP: La corrida 1 del 10/11: 0,10 s entre 1284 y 1285 sin salto, y el
    corte de TIM2 entre 1285 y 1291 con su salto.
    ENG: Real run: 0.10 s between 1284 and 1285 without a jump, and the TIM2 cut between 1285 and
    1291 with its jump.
    """
    causes = smoke.classify_arrival_gaps(
        [gap(1284, 1285), gap(1285, 1291)], [(1285, 1291, 5_225_329)],
        status_seen=True)
    assert causes.interruptions == (gap(1285, 1291),)
    assert causes.transport_delays == (gap(1284, 1285),)


def test_salto_dentro_del_hueco_lo_explica():
    """ESP: Entre los dos lados de un hueco puede haber otras tramas de
    muestras de la misma lectura: alcanza con que el salto caiga adentro.
    ENG: There can be other sample frames of the same read between both sides of a gap: it is enough
    that the jump falls inside.
    """
    causes = smoke.classify_arrival_gaps(
        [gap(100, 110)], [(104, 105, 300_000)], status_seen=True)
    assert causes.interruptions == (gap(100, 110),)


def test_salto_fuera_del_hueco_no_lo_explica():
    causes = smoke.classify_arrival_gaps(
        [gap(100, 110)], [(200, 201, 300_000)], status_seen=True)
    assert causes.transport_delays == (gap(100, 110),)


def test_sin_msg_status_no_se_puede_distinguir():
    """ESP: Un firmware anterior al #12 no fecha los huecos: todo hueco en las
    llegadas sigue contando como corte, como antes.
    ENG: A firmware without MSG_STATUS does not date the gaps: every gap in the arrivals counts as a
    cut.
    """
    causes = smoke.classify_arrival_gaps([gap(1284, 1285)], [],
                                         status_seen=False)
    assert causes.interruptions == (gap(1284, 1285),)
    assert causes.transport_delays == ()


def test_el_informe_pone_la_causa_a_cada_hueco():
    arrivals = [(index, index * BLOCK_S) for index in range(20)]
    arrivals += [(index, index * BLOCK_S + 0.3) for index in range(20, 40)]
    estimate = smoke.estimate_sample_rate(arrivals, [])
    labels = {(19, 20): "demora del transporte (sin salto de timestamp)"}
    lines = "\n".join(smoke.format_sample_rate_report(estimate, labels))
    assert ("entre las secuencias 19 y 20, a los 0.24 s de la corrida: "
            "demora del transporte (sin salto de timestamp)") in lines
    plain = "\n".join(smoke.format_sample_rate_report(estimate))
    assert "de la corrida: " not in plain


# ESP: --- extremos de cada canal -----------------------------------------------
# ENG: --- extremes of each channel

def test_extremos_con_la_trama_que_los_trajo():
    extremes = smoke.ChannelExtremes()
    extremes.on_block([1200, 1300], 10, 0.5)
    extremes.on_block([641, 1450], 11, 0.6)
    extremes.on_block([641, 1450], 12, 0.7)      # ESP: empate: queda la primera # ENG: tie: the first one is kept
    extremes.on_block([], 13, 0.8)               # ESP: sin códigos: nada # ENG: no codes: nothing
    assert extremes.minimum == smoke.Extreme(641, 11, 0.6)
    assert extremes.maximum == smoke.Extreme(1450, 11, 0.6)


def test_posicion_respecto_del_bloque_marcado():
    sequences = list(range(100, 160))
    jumps = [(119, 120, 5_000_000)]
    marked = smoke.position_after_gap(120, sequences, jumps)
    assert marked.startswith("en el bloque marcado del hueco entre las "
                             "secuencias 119 y 120")
    first = smoke.position_after_gap(123, sequences, jumps)
    assert first.startswith("a 3 bloque(s) del bloque marcado")
    assert "primera ventana después del hueco" in first
    last_full = smoke.position_after_gap(120 + smoke.WINDOW_FULL_BLOCKS,
                                         sequences, jumps)
    assert "primera ventana después del hueco" in last_full
    border = smoke.position_after_gap(121 + smoke.WINDOW_FULL_BLOCKS,
                                      sequences, jumps)
    assert "borde entre la primera y la segunda ventana" in border
    assert smoke.position_after_gap(122 + smoke.WINDOW_FULL_BLOCKS,
                                    sequences, jumps) == ""
    assert smoke.position_after_gap(119, sequences, jumps) == ""
    assert smoke.position_after_gap(110, sequences, []) == ""


def test_la_posicion_cuenta_bloques_y_no_secuencias():
    """ESP: Entre dos tramas de muestras hay mediciones y MSG_STATUS que consumen
    secuencia: la distancia al bloque marcado se cuenta en bloques.
    ENG: Between two sample frames there are measurements and MSG_STATUS that use sequence numbers:
    the distance to the marked block is counted in blocks.
    """
    sequences = [10, 11, 13, 14, 16]      # ESP: 12 y 15 fueron mediciones # ENG: 12 and 15 were measurements
    jumps = [(11, 13, 300_000)]
    assert smoke.position_after_gap(16, sequences, jumps).startswith(
        "a 2 bloque(s) del bloque marcado")


def test_formato_del_extremo():
    extreme = smoke.Extreme(641, 120, 15.384)
    text = smoke.format_extreme(extreme, list(range(100, 130)),
                                [(119, 120, 5_000_000)])
    assert text.startswith("641 (secuencia 120, a los 15.38 s, en el bloque "
                           "marcado del hueco entre las secuencias 119 y 120")
    assert smoke.format_extreme(extreme, [], []) == (
        "641 (secuencia 120, a los 15.38 s)")
    assert smoke.format_extreme(None, [], []) == "-"


# ESP: --- de punta a punta, con un reloj simulado ------------------------------
# ENG: --- end to end, with a simulated clock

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


def sample_frame(sequence, timestamp_us, voltage=1250, current=980):
    header = struct.pack("<BBHIIHBB", 1, 0x01, sequence,
                         timestamp_us % smoke.TIMESTAMP_MODULUS,
                         10_000, 128, 2, 12)
    return frame(header + struct.pack("<256H", *([voltage, current] * 128)))


def power_frame(sequence, flags=0):
    return frame(struct.pack("<BBHI12fI3f", 2, 0x06, sequence, 0,
                             *([1.0] * 12), flags, 0.0, 0.0, 0.0))


def status_frame(sequence):
    return frame(struct.pack("<BBHI13I", 1, 0x03, sequence, 0, 1000,
                             84_000_000, 10, 0, 0, 0, 0, 116_719, 110_000,
                             130_000, 260_960, 250_000, 270_000))


class Clock:
    """ESP: Reloj de la corrida: lo adelanta el puerto en cada lectura.
    ENG: Clock of the run: the port advances it in each read.
    """

    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class ScheduledPort:
    """ESP: Puerto que entrega cada lectura en el instante indicado.
    ENG: Port that delivers each read at the given instant.
    """

    def __init__(self, clock, reads):
        self.clock = clock
        self.reads = list(reads)
        self.in_waiting = 0

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        return False

    def reset_input_buffer(self):
        pass

    def read(self, size):
        if self.reads:
            self.clock.now, data = self.reads.pop(0)
            return data
        self.clock.now += 1_000.0
        return b""


def next_sequence(block_count):
    """ESP: Secuencia que sigue a `block_count` bloques armados con blocks(): una
    por bloque y una por cada medición, cada 16 bloques.
    ENG: Sequence that follows `block_count` blocks built with blocks(): one per block and one per
    measurement, every 16 blocks.
    """
    return block_count + block_count // 16


def run_board(monkeypatch, capsys, reads, block_count, with_status=True):
    """ESP: Corre main() sobre lecturas programadas: (instante, bytes). Con
    `with_status`, una MSG_STATUS al final, con la secuencia que sigue.
    ENG: Runs main() on programmed reads: (instant, bytes). With `with_status`, a MSG_STATUS at the
    end.
    """
    clock = Clock()
    if with_status:
        last_time = reads[-1][0]
        reads = reads + [(last_time + 0.001,
                          status_frame(next_sequence(block_count)))]
    monkeypatch.setattr(smoke.time, "perf_counter", clock)
    monkeypatch.setattr(smoke, "open_port",
                        lambda port, baud: ScheduledPort(clock, reads))
    monkeypatch.setattr(sys, "argv", ["board_smoke_test.py", "COM5",
                                      "--seconds", "100"])
    code = smoke.main()
    return code, capsys.readouterr()


def blocks(first, count, arrival_offset=0.0, timestamp_offset_us=0,
           voltage_at=None):
    """ESP: Una trama de muestras por lectura, a 12,8 ms, con una medición cada
    16 bloques. `voltage_at` es (bloque, código) para poner un mínimo.
    ENG: One sample frame per read, every 12.8 ms, with a measurement every 16 blocks. `voltage_at`
    is (block, code) to set a minimum.
    """
    reads = []
    sequence = first + first // 16
    for index in range(first, first + count):
        voltage = 1250
        if voltage_at is not None and voltage_at[0] == index:
            voltage = voltage_at[1]
        data = sample_frame(sequence, index * BLOCK_US + timestamp_offset_us,
                            voltage=voltage)
        sequence += 1
        if index % 16 == 15:
            data += power_frame(sequence)
            sequence += 1
        reads.append((index * BLOCK_S + 0.002 + arrival_offset, data))
    reads[0] = (reads[0][0], b"\x00" + reads[0][1]) if first == 0 else reads[0]
    return reads


def test_demora_del_transporte_no_hace_fallar_la_corrida(monkeypatch,
                                                         capsys):
    """ESP: Las tramas se demoran 0,3 s en el camino y llegan juntas, con los
    timestamps de corrido: como la conexión del CLI por SWD del 10/11.
    ENG: The frames are delayed 0.3 s on the way and arrive together, with continuous timestamps.
    """
    reads = blocks(0, 40)
    late = blocks(40, 40, arrival_offset=0.3)
    burst_time = late[4][0]
    burst = b"".join(data for _, data in late[:5])
    reads += [(burst_time, burst)] + late[5:]

    code, output = run_board(monkeypatch, capsys, reads, 80)

    assert code == 0
    assert "saltos de secuencia: 0" in output.out
    assert "demora del transporte (sin salto de timestamp)" in output.out
    assert "DIAGNÓSTICO: demora del transporte" in output.err
    assert "se interrumpió" not in output.err


def test_corte_de_tim2_sigue_haciendo_fallar_la_corrida(monkeypatch, capsys):
    """ESP: El mismo hueco, pero con el timestamp saltando lo que duró: es un
    corte de la adquisición. Y el mínimo del canal, en el bloque marcado.
    ENG: The same gap, but the timestamp jumps by its duration: it is an acquisition cut. The
    minimum of the channel is in the marked block.
    """
    reads = blocks(0, 40)
    reads += blocks(40, 40, arrival_offset=0.5, timestamp_offset_us=500_000,
                    voltage_at=(40, 641))

    code, output = run_board(monkeypatch, capsys, reads, 80)

    assert code == 1
    assert "saltos de secuencia: 0" in output.out
    assert ("la adquisición se interrumpió (salto de timestamp)"
            in output.out)
    assert ("la adquisición se interrumpió sin saltar la secuencia: "
            "1 hueco(s) en las llegadas, 1 salto(s) de timestamp"
            in output.err)
    assert "demora del transporte" not in output.err
    assert "V/CH0: min=641 (secuencia 42, a los " in output.out
    assert ("en el bloque marcado del hueco entre las secuencias 41 y 42"
            in output.out)


def test_sin_msg_status_el_hueco_sigue_contando_como_corte(monkeypatch,
                                                           capsys):
    reads = blocks(0, 40)
    late = blocks(40, 40, arrival_offset=0.3)
    reads += [(late[4][0], b"".join(data for _, data in late[:5]))] + late[5:]

    code, output = run_board(monkeypatch, capsys, reads, 80,
                             with_status=False)

    assert code == 1
    assert "saltos de secuencia: 0" in output.out
    assert "1 hueco(s) en las llegadas, 0 salto(s) de timestamp" in output.err
    assert "demora del transporte" not in output.err
    assert "de la corrida: " not in output.out
