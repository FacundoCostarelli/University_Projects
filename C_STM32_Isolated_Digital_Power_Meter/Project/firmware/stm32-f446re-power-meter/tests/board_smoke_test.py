#!/usr/bin/env python3
"""ESP: Smoke test del streaming UART V/I de la NUCLEO-F446RE.

Además de contar tramas válidas y saltos de secuencia, clasifica las
pérdidas: cuenta las ventanas de medición que llegan con cada bandera de
`telemetry.h`, y en particular con ADC_DISCONTINUITY, que es la que el
firmware activa cuando desborda la cola de bloques del ADC. Con eso el
ensayo distingue una pérdida de MUESTRAS en la adquisición de una pérdida
de TRAMAS camino a la PC, que se ven igual desde el otro extremo del cable
porque el firmware consume un número de secuencia en los dos casos.

Separa también las pérdidas de tramas en dos: un salto de secuencia pegado a
una trama inválida es pérdida de bytes camino a la PC, y un salto limpio,
entre tramas enteras, es descarte de tramas en el firmware.

Informa además la **frecuencia de muestreo efectiva**, medida contra el reloj
de la PC con una recta de tiempo de llegada contra índice de bloque, ajustada
sobre la última trama de cada lectura del puerto, con su incertidumbre. El
error de escala de la base de tiempo se traslada a la frecuencia de línea
estimada y a toda magnitud integrada en el tiempo, así
que lo que importa es poder distinguir un error de escala real del ruido de
la medición: la lectura equivalente de una línea de 50 Hz se informa sólo
cuando el desvío supera la incertidumbre.

Desde el issue #12 informa además los cortes de la adquisición que no saltan
la secuencia —con TIM2 detenido no se produce ningún bloque y no se pierde
ninguna trama—: un hueco en las llegadas parte la recta y queda fuera del
cálculo de la frecuencia, y un salto del timestamp de MSG_SAMPLES entre dos
bloques sin tramas perdidas en el medio es un hueco que midió el firmware.
Lee también el MSG_STATUS: contadores de pérdidas del firmware y tiempo de
process_adc_block.

Con un firmware que emite MSG_STATUS, un hueco en las llegadas sin salto de
timestamp se informa como demora del transporte y no hace fallar la corrida:
el firmware siguió fechando los bloques de corrido. Del mínimo y del máximo
de cada canal informa la trama que los trajo y, si caen junto a un hueco que
midió el firmware, en qué bloque o ventana.
ENG: Smoke test of the V/I UART streaming of the NUCLEO-F446RE.
It counts valid frames and sequence jumps, and classifies the losses:
- Samples lost in the acquisition: windows that arrive with ADC_DISCONTINUITY.
- Bytes lost on the way to the PC: sequence jump next to an invalid frame.
- Frames dropped by the firmware: clean jump between whole frames.
- Acquisition stopped without a sequence jump: gap in the arrivals or jump of the MSG_SAMPLES
timestamp. With a firmware that sends MSG_STATUS, a gap in the arrivals without a timestamp jump is
a transport delay and does not make the run fail.
It also reports the effective sampling frequency, measured against the PC clock with a line of
arrival time against block index, with its uncertainty; the loss counters and process_adc_block
times of MSG_STATUS; and the frame that brought the minimum and maximum of each channel.
"""

import argparse
import csv
import math
import statistics
import struct
import sys
import time
from typing import Dict, List, NamedTuple, Optional, Sequence, Tuple

import serial


MSG_SAMPLES = 0x01
MSG_STATUS = 0x03
MSG_POWER_MEASUREMENTS = 0x06
# ESP: MSG_STATUS v1 (#12): cabecera de 8 bytes, 13 enteros de 32 bits y el CRC.
# ENG: MSG_STATUS v1: 8-byte header, 13 32-bit integers and the CRC.
STATUS_FORMAT = "<BBHI13I"
STATUS_FRAME_BYTES = struct.calcsize(STATUS_FORMAT) + 2
# ESP: Mínimo de una clase de bloques que todavía no se midió.
# ENG: Minimum of a class of blocks not measured yet.
STATUS_NO_SAMPLE = 0xFFFFFFFF
TIMESTAMP_MODULUS = 1 << 32
EXPECTED_VERSION = 1
EXPECTED_CHANNELS = 2
EXPECTED_SAMPLES_PER_CHANNEL = 128
EXPECTED_SAMPLE_RATE = 10_000

# ESP: Período de un bloque de muestras: 128 muestras por canal a 10 kHz.
# ENG: Period of a sample block: 128 samples per channel at 10 kHz.
BLOCK_PERIOD_S = EXPECTED_SAMPLES_PER_CHANNEL / EXPECTED_SAMPLE_RATE
BLOCK_PERIOD_US = (EXPECTED_SAMPLES_PER_CHANNEL * 1_000_000
                   // EXPECTED_SAMPLE_RATE)

# ESP: Hueco en las llegadas: entre dos lecturas consecutivas, el tiempo que
# pasó supera en esto lo que predicen sus bloques. En la B8 del 04/11 las
# lecturas se apartaron a lo sumo 20 ms de esa predicción (desvío típico de
# 3 ms), y el corte con TIM2 detenido dio 5,22 s. 0,1 s, unos ocho bloques,
# está cinco veces por encima de lo normal.
# ENG: Gap in the arrivals: the time between two reads exceeds what their blocks predict by more
# than this. In a normal run the reads deviated at most 20 ms, and the cut with TIM2 stopped gave
# 5.22 s: 0.1 s is five times above normal.
ARRIVAL_GAP_S = 0.1

# ESP: Período de una ventana de medición: 2000 muestras a 10 kHz.
# ENG: Period of a measurement window: 2000 samples at 10 kHz.
WINDOW_PERIOD_S = 2000 / EXPECTED_SAMPLE_RATE

# ESP: Banderas de telemetry.h. Las dos primeras columnas de la tabla de abajo
# son lo que distingue una pérdida en la adquisición de una pérdida en el
# camino a la PC: ADC_DISCONTINUITY la pone el firmware cuando la cola de
# bloques del ADC desborda, es decir cuando se perdieron MUESTRAS. Un salto
# de secuencia sin ninguna ventana con esa bandera significa que las
# muestras se adquirieron bien y lo que se perdió fue una TRAMA.
# ENG: Flags of telemetry.h. ADC_DISCONTINUITY is set when the ADC block queue overflows, that is,
# when SAMPLES were lost. A sequence jump without that flag means that a FRAME was lost on the way
# to the PC.
MEAS_FLAGS = (
    ("ADC_DISCONTINUITY", 1 << 2),
    ("VOLTAGE_CLIPPED", 1 << 0),
    ("CURRENT_CLIPPED", 1 << 1),
    ("CALIBRATION_IDENTITY", 1 << 3),
    ("PHASE_UNCALIBRATED", 1 << 4),
    ("VOLTAGE_THD_INVALID", 1 << 5),
    ("CURRENT_THD_INVALID", 1 << 6),
    ("FUNDAMENTAL_INVALID", 1 << 7),
    ("RANGE_UNSTABLE", 1 << 11),
    ("VOLTAGE_OVER_RANGE", 1 << 12),
    ("CLOCK_HSI_FALLBACK", 1 << 13),
    ("INVALID", 1 << 31),
)

MEAS_FLAG_ADC_DISCONTINUITY = 1 << 2

# ESP: Frecuencia de línea de referencia, sólo para expresar el error de escala de
# la base de tiempo en Hz leídos.
# ENG: Reference line frequency, only to express the scale error of the time base in Hz read.
NOMINAL_LINE_FREQUENCY_HZ = 50.0

# ESP: Factor de cobertura de la incertidumbre informada, k = 2: con una
# distribución normal cubre alrededor del 95 % de los casos. El desvío
# respecto de los 10 kHz nominales se declara error de escala sólo cuando
# supera esa incertidumbre expandida más la tolerancia de los relojes de
# referencia, REFERENCE_CLOCK_TOLERANCE_PPM.
# ENG: Coverage factor of the reported uncertainty, k = 2 (about 95 %). The deviation from the
# nominal 10 kHz is a scale error only if it exceeds the expanded uncertainty plus
# REFERENCE_CLOCK_TOLERANCE_PPM.
K_EXPANSION = 2.0

# ESP: Tolerancia de los relojes de referencia, en ppm. La frecuencia de muestreo
# se mide contra el reloj de la PC, y la de la placa sale del cristal del
# ST-LINK por MCO: cada uno puede estar corrido unas decenas de ppm, y su
# diferencia no es un error de la placa. 100 ppm de una línea de 50 Hz son
# 0,005 Hz, la mitad del último dígito de la frecuencia en la pantalla: un
# desvío dentro de esta tolerancia no se puede notar en lo que se muestra.
# Es un margen de decisión, no una incertidumbre estimada de esos relojes.
# ENG: Tolerance of the reference clocks, in ppm. The PC clock and the ST-LINK crystal can each be
# off by tens of ppm, and their difference is not a board error. 100 ppm of a 50 Hz line is 0.005
# Hz, half of the last digit shown. It is a decision margin, not an estimated uncertainty.
REFERENCE_CLOCK_TOLERANCE_PPM = 100.0

# ESP: Piso del desvío de los residuos, en segundos. Aun con llegadas
# perfectamente regulares la recta no se conoce exactamente: lo limita la
# resolución del reloj con que se marcan las llegadas. `time.perf_counter()`
# resuelve bastante mejor que un microsegundo en las plataformas de interés,
# así que este piso es conservador y a la vez evita informar incertidumbre
# nula, que sería una afirmación más fuerte que la medición.
# ENG: Floor of the residual deviation, in seconds: it is limited by the resolution of the arrival
# clock. It avoids reporting a zero uncertainty.
ARRIVAL_CLOCK_RESOLUTION_S = 1e-6

# ESP: Lecturas mínimas para estimar: dos fijan la recta y la tercera es el primer
# grado de libertad de los residuos, de donde sale la incertidumbre.
# ENG: Minimum reads for an estimate: two define the line and the third gives the first degree of
# freedom of the residuals.
MIN_FITTED_READS = 3

# ESP: Buffer de recepción que se le pide al driver al abrir el puerto. pyserial
# pide 4096 bytes en Windows (`SetupComm` en `serialwin32.py`), que a 921 600
# baudios con el caudal del firmware —unos 41,7 kB/s— son menos de 100 ms:
# una demora del script de ese orden alcanza para que el driver descarte
# bytes. 256 KiB cubren unos seis segundos. Es una recomendación: la
# documentación de pyserial avisa que el driver puede ignorarla.
# ENG: Reception buffer requested from the driver when opening the port. pyserial asks for 4096
# bytes on Windows, less than 100 ms at the firmware data rate (about 41.7 kB/s). 256 KiB cover
# about six seconds. The driver may ignore it.
RX_BUFFER_BYTES = 256 * 1024

# ESP: Bytes que pide cada lectura como mínimo. Si hay más esperando en el buffer
# se leen todos de una vez, para que la última trama de la lectura sea
# siempre la más reciente y no una que quedó atrasada en el buffer.
# ENG: Minimum bytes per read. If more are waiting they are all read at once, so that the last frame
# of the read is always the newest.
READ_SIZE = 4096


class ArrivalGap(NamedTuple):
    """ESP: Hueco en las llegadas sin salto de secuencia.

    `excess_s` es lo que tardó la lectura siguiente por encima de lo que
    predicen sus bloques; `at_s`, la llegada de la última lectura antes del
    hueco, y las secuencias, las de las tramas de muestras de los dos lados.
    ENG: Gap in the arrivals without a sequence jump.
    `excess_s`: how much later the next read arrived than its blocks predict. `at_s`: arrival of the
    last read before the gap. The sequences are those of the sample frames on both sides.
    """

    before_sequence: int
    after_sequence: int
    at_s: float
    excess_s: float


class SampleRateEstimate(NamedTuple):
    """ESP: Frecuencia de muestreo efectiva medida y su incertidumbre.

    `reads` son las lecturas del puerto que entran en el ajuste, una por
    lectura, y `segments` los tramos sin huecos en que se parte la captura,
    de secuencia o de llegadas. `blocks` es la suma de los bloques que abarca
    cada tramo, que sale de los números de secuencia y no de la duración de
    la corrida; `span_s`, el tiempo entre la primera y la última lectura
    ajustada; `lost_frames`, las tramas que faltan entre la primera y la
    última trama de muestras, y `arrival_gaps`, los huecos en las llegadas
    que no saltaron la secuencia, que quedan fuera del ajuste.
    ENG: Measured effective sampling frequency and its uncertainty.
    `reads`: port reads used in the fit. `segments`: stretches without gaps. `blocks`: sum of blocks
    of the stretches, from the sequence numbers. `span_s`: time between the first and last read.
    `lost_frames`: missing frames. `arrival_gaps`: gaps in the arrivals without a sequence jump,
    left out of the fit.
    """

    rate_hz: float
    uncertainty_hz: float
    blocks: float
    span_s: float
    reads: int
    segments: int
    first_sequence: int
    last_sequence: int
    lost_frames: int
    arrival_gaps: Tuple[ArrivalGap, ...] = ()


class FittedLine(NamedTuple):
    """ESP: Pendiente común de una recta ajustada por tramos y su desvío.
    ENG: Common slope of a line fitted by stretches, and its deviation.
    """

    slope: float
    slope_uncertainty: float
    sxx: float
    degrees_of_freedom: int


def index_sample_blocks(
    sample_arrivals: Sequence[Tuple[int, float]],
    measurement_sequences: Sequence[int],
) -> Tuple[List[List[Tuple[float, float]]], int]:
    """ESP: Numera los bloques de muestras y parte la captura en sus huecos.

    @param sample_arrivals Pares (secuencia desenvuelta, instante de llegada)
           de cada MSG_SAMPLES válida, en orden de llegada.
    @param measurement_sequences Secuencias desenvueltas de las tramas que
           no son de muestras: mediciones y MSG_STATUS.
    @return Tupla (tramos, tramas perdidas). Cada tramo es la lista de pares
            (bloque, llegada) de las tramas de muestras entre dos huecos.

    Dentro de un tramo cada trama de muestras es un bloque más y cada trama
    de medición no suma, así que el índice de bloque es exacto. Un hueco de
    secuencia no dice de qué tipo eran las tramas que faltan, y por eso no se
    cruza: el tramo siguiente arranca con su propio origen y el ajuste le da
    una ordenada propia. Así la cuenta de bloques nunca depende de adivinar
    el tipo de una trama perdida.
    ENG: Numbers the sample blocks and splits the capture at its gaps.
    sample_arrivals: pairs (unwrapped sequence, arrival) of each valid MSG_SAMPLES.
    measurement_sequences: sequences of the other frames. Returns (stretches, lost frames); each
    stretch is a list of pairs (block, arrival).
    A sequence gap does not tell the type of the missing frames, so it is not crossed: the next
    stretch has its own origin and its own intercept.
    """
    first_sequence = sample_arrivals[0][0]
    last_sequence = sample_arrivals[-1][0]
    measurements = {
        sequence for sequence in measurement_sequences
        if first_sequence < sequence < last_sequence
    }
    arrivals = dict(sample_arrivals)
    segments = [[]]
    block = 0.0
    previous = first_sequence - 1
    lost = 0

    for sequence in sorted(set(arrivals) | measurements):
        if sequence - previous > 1 and previous >= first_sequence:
            lost += sequence - previous - 1
            segments.append([])
            block = 0.0
        if sequence in arrivals:
            if segments[-1]:
                block += 1.0
            segments[-1].append((block, arrivals[sequence]))
        previous = sequence

    return segments, lost


def last_frame_of_each_read(
    segment: Sequence[Tuple[float, float]]
) -> List[Tuple[float, float]]:
    """ESP: Se queda con la última trama de muestras de cada lectura del puerto.

    Las tramas de una misma lectura comparten la marca de llegada, que es la
    de la lectura. Esa marca le corresponde de verdad sólo a la última: las
    anteriores se emitieron antes y esperaron en el buffer, la primera de la
    tanda más que ninguna. Tomar la primera y la última trama de la corrida,
    como antes, restaba al tramo la espera de la primera, y de ahí salía un
    desfasaje fijo de unos 70 ms que el script leía como error de reloj.
    ENG: Keeps the last sample frame of each port read.
    The frames of one read share its arrival mark, which is only right for the last one: the others
    waited in the buffer. Using the first and last frame of the run gave a fixed offset of about 70
    ms, read as a clock error.
    """
    return [
        point for index, point in enumerate(segment)
        if index + 1 == len(segment) or segment[index + 1][1] != point[1]
    ]


def split_arrival_gaps(
    reads: Sequence[Tuple[float, float]]
) -> Tuple[List[List[Tuple[float, float]]], List[Tuple[Tuple[float, float],
                                                        Tuple[float, float]]]]:
    """ESP: Parte un tramo de lecturas donde las llegadas se cortan.

    Con TIM2 detenido no se produce ningún bloque y la secuencia no salta,
    pero la lectura siguiente llega tarde: el tiempo entre dos lecturas
    supera lo que predicen sus bloques. Si lo supera en más de
    ARRIVAL_GAP_S, el tramo se parte ahí y cada parte se ajusta con su
    propia ordenada, como ante un hueco de secuencia.
    @return Tupla (tramos, huecos); cada hueco es el par de lecturas
            (bloque, llegada) de sus dos lados.
    ENG: Splits a stretch of reads where the arrivals are cut.
    With TIM2 stopped no block is produced and the sequence does not jump, but the next read arrives
    late. If the delay exceeds ARRIVAL_GAP_S the stretch is split there. Returns (stretches, gaps).
    """
    segments = [[]]
    gaps = []
    for index, point in enumerate(reads):
        if index > 0:
            previous = reads[index - 1]
            excess = ((point[1] - previous[1])
                      - (point[0] - previous[0]) * BLOCK_PERIOD_S)
            if excess > ARRIVAL_GAP_S:
                gaps.append((previous, point))
                segments.append([])
        segments[-1].append(point)
    return segments, gaps


def describe_arrival_gap(
    sample_arrivals: Sequence[Tuple[int, float]],
    before: Tuple[float, float],
    after: Tuple[float, float],
) -> ArrivalGap:
    """ESP: Pone las secuencias a un hueco: la primera trama después del hueco es
    la primera de la lectura que llegó tarde, y la anterior a ella es la
    última de antes.
    ENG: Gives a gap its sequences: the first frame after it is the first one of the late read, and
    the previous one is the last from before.
    """
    first_after = next(index for index, (_, arrival)
                       in enumerate(sample_arrivals) if arrival == after[1])
    return ArrivalGap(
        before_sequence=sample_arrivals[first_after - 1][0],
        after_sequence=sample_arrivals[first_after][0],
        at_s=before[1],
        excess_s=(after[1] - before[1]) - (after[0] - before[0]) * BLOCK_PERIOD_S,
    )


def fit_common_slope(
    segments: Sequence[Sequence[Tuple[float, float]]]
) -> Optional[FittedLine]:
    """ESP: Ajusta llegada contra bloque con una pendiente común a los tramos.

    Cada tramo tiene su propia ordenada, porque su origen de bloques es
    arbitrario. La pendiente sale de las sumas centradas de todos los tramos
    juntos y su incertidumbre del desvío de los residuos, con un grado de
    libertad menos por la pendiente y uno por cada ordenada.
    ENG: Fits arrival against block with a slope common to all stretches.
    Each stretch has its own intercept. The slope comes from the centred sums of all the stretches
    and its uncertainty from the residuals.
    """
    sxx = 0.0
    sxy = 0.0
    points = 0
    fitted = []

    for segment in segments:
        if len(segment) < 2:
            continue
        mean_x = statistics.fmean(x for x, _ in segment)
        mean_y = statistics.fmean(y for _, y in segment)
        centered = [(x - mean_x, y - mean_y) for x, y in segment]
        sxx += sum(dx * dx for dx, _ in centered)
        sxy += sum(dx * dy for dx, dy in centered)
        points += len(segment)
        fitted.append(centered)

    degrees_of_freedom = points - len(fitted) - 1
    if sxx <= 0.0 or sxy <= 0.0 or degrees_of_freedom < 1:
        return None

    slope = sxy / sxx
    squared_residuals = sum(
        (dy - slope * dx) ** 2 for centered in fitted for dx, dy in centered
    )
    deviation = max(math.sqrt(squared_residuals / degrees_of_freedom),
                    ARRIVAL_CLOCK_RESOLUTION_S)
    return FittedLine(slope, deviation / math.sqrt(sxx), sxx,
                      degrees_of_freedom)


def estimate_sample_rate(
    sample_arrivals: Sequence[Tuple[int, float]],
    measurement_sequences: Sequence[int],
) -> Optional[SampleRateEstimate]:
    """ESP: Mide la frecuencia de muestreo efectiva con una recta de llegadas.

    @param sample_arrivals Pares (secuencia desenvuelta, instante de llegada)
           de cada MSG_SAMPLES válida, en orden de llegada. Las tramas de una
           misma lectura del puerto llevan la misma marca, la de la lectura.
    @param measurement_sequences Secuencias desenvueltas de las tramas que
           no son de muestras: mediciones y MSG_STATUS.
    @return La estimación, o None si no hay con qué ajustar.

    El puerto entrega las tramas en tandas, y la marca de una tanda llega con
    una demora distinta para cada trama. De cada lectura se usa sólo la
    última trama completa, que es la de menor demora, y con todas ellas se
    ajusta una recta de tiempo de llegada contra índice de bloque. La
    pendiente es el período de bloque medido contra el reloj de la PC, y su
    incertidumbre sale de los residuos: la demora que queda —hasta una trama
    de espera más la latencia del USB— entra como dispersión y no como
    sesgo, porque no crece con la duración de la corrida.

    Un hueco en las llegadas sin salto de secuencia (split_arrival_gaps)
    parte el tramo igual que un hueco de secuencia y se informa aparte.
    ENG: Measures the effective sampling frequency with a line of arrivals.
    Returns the estimate, or None if there is not enough data. Only the last whole frame of each
    read is used, the one with the smallest delay. The slope is the block period against the PC
    clock; the remaining delay appears as spread, not as bias, because it does not grow with the
    length of the run. Gaps in the arrivals split the stretch and are reported apart.
    """
    if len(sample_arrivals) < 2:
        return None

    segments, lost = index_sample_blocks(sample_arrivals,
                                         measurement_sequences)
    reads = []
    gaps = []
    for segment in segments:
        parts, segment_gaps = split_arrival_gaps(
            last_frame_of_each_read(segment))
        reads.extend(parts)
        gaps.extend(segment_gaps)
    reads = [segment for segment in reads if segment]
    read_count = sum(len(segment) for segment in reads)
    if read_count < MIN_FITTED_READS:
        return None

    line = fit_common_slope(reads)
    if line is None:
        return None

    rate = EXPECTED_SAMPLES_PER_CHANNEL / line.slope
    return SampleRateEstimate(
        rate_hz=rate,
        uncertainty_hz=rate * line.slope_uncertainty / line.slope,
        blocks=sum(segment[-1][0] - segment[0][0] for segment in reads),
        span_s=reads[-1][-1][1] - reads[0][0][1],
        reads=read_count,
        segments=len(reads),
        first_sequence=sample_arrivals[0][0],
        last_sequence=sample_arrivals[-1][0],
        lost_frames=lost,
        arrival_gaps=tuple(describe_arrival_gap(sample_arrivals, before, after)
                           for before, after in gaps),
    )


def scale_error_threshold_hz(estimate: SampleRateEstimate) -> float:
    """ESP: Desvío a partir del cual se declara un error de escala, en Hz.

    Es la incertidumbre expandida más la tolerancia de los relojes de
    referencia, sumadas en el peor caso: un desvío por debajo puede ser
    ruido de la medición o diferencia entre el cristal de la PC y el del
    ST-LINK, y en ninguno de los dos casos se notaría en la frecuencia
    mostrada.
    ENG: Deviation from which a scale error is declared, in Hz: expanded uncertainty plus tolerance
    of the reference clocks, in the worst case.
    """
    tolerance_hz = REFERENCE_CLOCK_TOLERANCE_PPM * 1e-6 * EXPECTED_SAMPLE_RATE
    return K_EXPANSION * estimate.uncertainty_hz + tolerance_hz


def is_scale_error(estimate: SampleRateEstimate) -> bool:
    """ESP: Indica si el desvío de los 10 kHz nominales es un error de escala.
    ENG: Tells whether the deviation from the nominal 10 kHz is a scale error.
    """
    deviation = estimate.rate_hz - EXPECTED_SAMPLE_RATE
    return abs(deviation) > scale_error_threshold_hz(estimate)


def format_sample_rate_report(
    estimate: SampleRateEstimate,
    gap_labels: Optional[Dict[Tuple[int, int], str]] = None,
) -> List[str]:
    """ESP: Arma las líneas del informe de frecuencia de muestreo efectiva.

    El desvío respecto de los 10 kHz nominales se informa siempre como
    número. La lectura equivalente de una línea de 50 Hz, en cambio, se
    informa sólo cuando el desvío supera la incertidumbre expandida más la
    tolerancia de los relojes de referencia: por debajo no hay un error de
    escala que se pueda atribuir a la placa ni notar en la pantalla, y
    escribir la cifra igual sería afirmar un corrimiento que la corrida no
    sostiene.

    `gap_labels` agrega a cada hueco en las llegadas su causa, por el par de
    secuencias de sus dos lados (classify_arrival_gaps).
    ENG: Builds the report lines of the effective sampling frequency.
    The deviation is always given as a number. The equivalent reading of a 50 Hz line is given only
    if the deviation exceeds the uncertainty plus the clock tolerance. `gap_labels` adds the cause
    of each gap.
    """
    expanded = K_EXPANSION * estimate.uncertainty_hz
    deviation = estimate.rate_hz - EXPECTED_SAMPLE_RATE
    deviation_ppm = 1e6 * deviation / EXPECTED_SAMPLE_RATE
    significant = is_scale_error(estimate)

    if significant:
        verdict = "error de escala"
    elif abs(deviation) > expanded:
        verdict = (f"mayor que la incertidumbre pero dentro de la tolerancia "
                   f"de los relojes de referencia "
                   f"(±{REFERENCE_CLOCK_TOLERANCE_PPM:.0f} ppm): no se nota "
                   f"en la frecuencia mostrada")
    else:
        verdict = "dentro de la incertidumbre: no hay error de escala medido"

    lines = [
        f"Frecuencia de muestreo efectiva: {estimate.rate_hz:.2f} "
        f"± {expanded:.2f} Hz (k={K_EXPANSION:.0f})",
        f"  recta de llegadas sobre {estimate.reads} lecturas en "
        f"{estimate.span_s:.4f} s: {estimate.blocks:.0f} bloques x "
        f"{EXPECTED_SAMPLES_PER_CHANNEL} muestras en {estimate.segments} "
        f"tramo(s) sin huecos, entre las tramas de secuencia "
        f"{estimate.first_sequence} y {estimate.last_sequence} "
        f"({estimate.lost_frames} tramas perdidas en el medio)",
        f"  desvío de los {EXPECTED_SAMPLE_RATE} Hz nominales: "
        f"{deviation:+.2f} Hz ({deviation_ppm:+.1f} ppm), {verdict}",
        f"  umbral de error de escala: ±"
        f"{scale_error_threshold_hz(estimate):.2f} Hz, la incertidumbre más "
        f"±{REFERENCE_CLOCK_TOLERANCE_PPM:.0f} ppm de los relojes de la PC "
        f"y del ST-LINK",
    ]

    if significant:
        read_frequency = (NOMINAL_LINE_FREQUENCY_HZ * EXPECTED_SAMPLE_RATE
                          / estimate.rate_hz)
        lines.append(
            f"  con ese error de escala, una línea de "
            f"{NOMINAL_LINE_FREQUENCY_HZ:.2f} Hz se leería "
            f"{read_frequency:.2f} Hz "
            f"({read_frequency - NOMINAL_LINE_FREQUENCY_HZ:+.2f} Hz)"
        )

    if estimate.arrival_gaps:
        lines.append(
            f"  {len(estimate.arrival_gaps)} hueco(s) en las llegadas sin "
            f"salto de secuencia, fuera del ajuste:")
        labels = gap_labels or {}
        for gap in estimate.arrival_gaps:
            label = labels.get((gap.before_sequence, gap.after_sequence))
            lines.append(
                f"    {gap.excess_s:.2f} s entre las secuencias "
                f"{gap.before_sequence} y {gap.after_sequence}, a los "
                f"{gap.at_s:.2f} s de la corrida"
                + (f": {label}" if label else ""))

    return lines


class StatusFrame(NamedTuple):
    """ESP: Último MSG_STATUS (#12): contadores desde el arranque y tiempo de
    process_adc_block en ciclos de CPU.
    ENG: Last MSG_STATUS: counters since start-up and time of process_adc_block in CPU cycles.
    """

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


def decode_status(raw: bytes) -> StatusFrame:
    """ESP: Decodifica un MSG_STATUS ya validado por CRC.
    ENG: Decodes a MSG_STATUS already validated by CRC.
    """
    if len(raw) != STATUS_FRAME_BYTES:
        raise ValueError(f"MSG_STATUS mide {len(raw)}, esperado "
                         f"{STATUS_FRAME_BYTES}")
    values = struct.unpack_from(STATUS_FORMAT, raw)
    return StatusFrame(*values[3:])


def cycles_to_ms(status: StatusFrame, cycles: int) -> Optional[float]:
    """ESP: Pasa ciclos de CPU a milisegundos; None si no hay medición.
    ENG: Converts CPU cycles to milliseconds; None if there is no measurement.
    """
    if cycles == STATUS_NO_SAMPLE or status.core_clock_hz <= 0:
        return None
    return 1000.0 * cycles / status.core_clock_hz


def format_status_report(status: StatusFrame) -> List[str]:
    """ESP: Arma las líneas del informe del último MSG_STATUS.
    ENG: Builds the report lines of the last MSG_STATUS.
    """
    def times(last: int, minimum: int, maximum: int) -> str:
        values = [cycles_to_ms(status, value)
                  for value in (last, minimum, maximum)]
        if values[2] is None or values[1] is None:
            return "sin medir"
        return (f"último {values[0]:.3f} ms, mínimo {values[1]:.3f} ms, "
                f"máximo {values[2]:.3f} ms")

    return [
        f"Estado del firmware (último MSG_STATUS, a los "
        f"{status.uptime_ms / 1000.0:.1f} s del arranque, núcleo a "
        f"{status.core_clock_hz / 1e6:.1f} MHz):",
        f"  bloques adquiridos: {status.blocks_acquired}; cola llena: "
        f"{status.queue_overruns}; reinicios del ADC: {status.adc_restarts}; "
        f"huecos de adquisición: {status.time_gaps}; tramas descartadas por "
        f"la UART: {status.telemetry_dropped_frames}",
        "  process_adc_block, bloques intermedios: "
        + times(status.block_cycles_last, status.block_cycles_min,
                status.block_cycles_max),
        "  process_adc_block, bloques que cierran ventana: "
        + times(status.window_cycles_last, status.window_cycles_min,
                status.window_cycles_max)
        + f" (período de bloque: {BLOCK_PERIOD_S * 1000.0:.1f} ms)",
    ]


class SampleTimestampTracker:
    """ESP: Busca saltos del timestamp entre bloques sin tramas perdidas.

    Con el #12 el firmware fecha cada bloque con TIM5 y, si la adquisición
    se interrumpió, el timestamp salta lo medido. Entre dos MSG_SAMPLES sin
    tramas perdidas en el medio tiene que avanzar 12 800 µs; si no, es un
    hueco de la adquisición, aunque la secuencia no haya saltado. Con n
    tramas perdidas en el medio, que pudieron ser bloques, se aceptan pasos
    de 1 a n + 1 bloques y cualquier otro se cuenta: un bloque descartado
    por cola llena se sigue viendo aunque la UART haya perdido otra trama al
    lado.
    ENG: Looks for timestamp jumps between blocks without lost frames.
    Between two consecutive MSG_SAMPLES the timestamp must advance 12,800 µs; otherwise there is an
    acquisition gap. With n lost frames in between, steps of 1 to n + 1 blocks are accepted.
    """

    def __init__(self) -> None:
        self.previous: Optional[Tuple[int, int]] = None
        self.jumps: List[Tuple[int, int, int]] = []

    def on_sample(self, sequence: int, timestamp_us: int,
                  frames_lost: int) -> None:
        """ESP: Registra un MSG_SAMPLES válido.

        @param frames_lost Tramas perdidas desde el MSG_SAMPLES anterior.
        ENG: Registers a valid MSG_SAMPLES. frames_lost: frames lost since the previous one.
        """
        if self.previous is not None:
            step = (timestamp_us - self.previous[1]) % TIMESTAMP_MODULUS
            explained = {BLOCK_PERIOD_US * (1 + lost)
                         for lost in range(frames_lost + 1)}
            if step not in explained:
                # ESP: Lo que no explican ni el bloque siguiente ni las tramas
                # perdidas, aun suponiendo que todas fueran bloques.
                # ENG: What is explained neither by the next block nor by the lost frames, even if
                # all of them were blocks.
                self.jumps.append((self.previous[0], sequence,
                                   step - BLOCK_PERIOD_US * (1 + frames_lost)))
        self.previous = (sequence, timestamp_us)


# ESP: Bloques que entran enteros en la primera ventana de medición después del
# bloque marcado con un hueco: una ventana son 2000 muestras, 15,625 bloques
# de 128. El bloque siguiente cae en el borde con la segunda ventana.
# ENG: Blocks that fit whole in the first measurement window after the block marked with a gap: a
# window is 2000 samples, 15.625 blocks of 128.
WINDOW_FULL_BLOCKS = 2000 // EXPECTED_SAMPLES_PER_CHANNEL


class ArrivalGapCauses(NamedTuple):
    """ESP: Huecos en las llegadas, separados por su causa.

    `interruptions` son cortes de la adquisición; `transport_delays`, demoras
    del camino a la PC con la adquisición corriendo de corrido.
    ENG: Gaps in the arrivals, separated by cause.
    `interruptions`: cuts of the acquisition. `transport_delays`: delays on the way to the PC with
    the acquisition running.
    """

    interruptions: Tuple[ArrivalGap, ...]
    transport_delays: Tuple[ArrivalGap, ...]


def classify_arrival_gaps(
    arrival_gaps: Sequence[ArrivalGap],
    timestamp_jumps: Sequence[Tuple[int, int, int]],
    status_seen: bool,
) -> ArrivalGapCauses:
    """ESP: Separa los huecos en las llegadas en cortes de la adquisición y
    demoras del transporte.

    Un firmware que emite MSG_STATUS (#12) fecha cada bloque con TIM5: si la
    adquisición se interrumpió, el timestamp de MSG_SAMPLES salta lo medido
    entre los dos bloques del hueco. Un hueco en las llegadas sin un salto de
    timestamp entre sus dos lados es entonces una demora del camino a la PC
    —el ST-LINK atendiendo una conexión por SWD, por ejemplo— con los bloques
    fechados de corrido: no se perdió nada. Sin MSG_STATUS el timestamp no
    mide huecos y no se puede distinguir: todos cuentan como cortes, como
    antes.
    @param timestamp_jumps Saltos de SampleTimestampTracker: (secuencia
           antes, secuencia después, salto en µs).
    ENG: Separates the gaps in the arrivals into acquisition cuts and transport delays.
    With a firmware that sends MSG_STATUS, a gap without a timestamp jump is a delay on the way to
    the PC: nothing was lost. Without MSG_STATUS they cannot be told apart and all count as cuts.
    timestamp_jumps: (sequence before, sequence after, jump in µs).
    """
    if not status_seen:
        return ArrivalGapCauses(tuple(arrival_gaps), ())
    interruptions = []
    delays = []
    for gap in arrival_gaps:
        covered = any(gap.before_sequence <= before and
                      after <= gap.after_sequence
                      for before, after, _ in timestamp_jumps)
        (interruptions if covered else delays).append(gap)
    return ArrivalGapCauses(tuple(interruptions), tuple(delays))


class Extreme(NamedTuple):
    """ESP: Un código extremo de un canal y la trama de muestras que lo trajo.
    ENG: An extreme code of a channel and the sample frame that brought it.
    """

    code: int
    sequence: int
    arrival_s: float


class ChannelExtremes:
    """ESP: Mínimo y máximo de un canal, con la trama en que aparecieron por
    primera vez.
    ENG: Minimum and maximum of a channel, with the frame where they first appeared.
    """

    def __init__(self) -> None:
        self.minimum: Optional[Extreme] = None
        self.maximum: Optional[Extreme] = None

    def on_block(self, codes: Sequence[int], sequence: int,
                 arrival_s: float) -> None:
        """ESP: Registra los códigos de un canal en una MSG_SAMPLES.
        ENG: Registers the codes of a channel in a MSG_SAMPLES.
        """
        if not codes:
            return
        low = min(codes)
        high = max(codes)
        if self.minimum is None or low < self.minimum.code:
            self.minimum = Extreme(low, sequence, arrival_s)
        if self.maximum is None or high > self.maximum.code:
            self.maximum = Extreme(high, sequence, arrival_s)


def position_after_gap(
    sequence: int,
    sample_sequences: Sequence[int],
    timestamp_jumps: Sequence[Tuple[int, int, int]],
) -> str:
    """ESP: Dice si una trama de muestras cae junto a un hueco que midió el
    firmware, y dónde.

    El bloque marcado es el primero después del salto de timestamp: con TIM2
    detenido tiene muestras de los dos lados del corte y no entra en ninguna
    ventana. La primera ventana después del hueco, la que lleva
    ADC_DISCONTINUITY, arranca en el bloque siguiente. Sin el retardo
    fraccionario cubre los WINDOW_FULL_BLOCKS bloques siguientes enteros; con
    el retardo activo arranca 62 muestras después, medio bloque.
    @return Texto para el informe, o vacío si no cae junto a ningún hueco.
    ENG: Tells whether a sample frame is next to a gap measured by the firmware, and where.
    The marked block is the first one after the timestamp jump and enters no window. The first
    window after the gap, with ADC_DISCONTINUITY, starts at the next block (62 samples later with
    the fractional delay). Returns text for the report, or an empty string.
    """
    index = {value: position for position, value in enumerate(sample_sequences)}
    if sequence not in index:
        return ""
    for before, after, _ in timestamp_jumps:
        if after not in index:
            continue
        blocks = index[sequence] - index[after]
        where = f"del hueco entre las secuencias {before} y {after}"
        if blocks == 0:
            return (f"en el bloque marcado {where}, que no entra en ninguna "
                    "ventana")
        if 1 <= blocks <= WINDOW_FULL_BLOCKS:
            return (f"a {blocks} bloque(s) del bloque marcado {where}: en la "
                    "primera ventana después del hueco, la que lleva "
                    "ADC_DISCONTINUITY")
        if blocks == WINDOW_FULL_BLOCKS + 1:
            return (f"a {blocks} bloques del bloque marcado {where}: en el "
                    "borde entre la primera y la segunda ventana después del "
                    "hueco")
    return ""


def format_extreme(extreme: Optional[Extreme],
                   sample_sequences: Sequence[int],
                   timestamp_jumps: Sequence[Tuple[int, int, int]]) -> str:
    """ESP: Código extremo con su trama, su llegada y, si corresponde, su lugar
    respecto de un hueco.
    ENG: Extreme code with its frame, its arrival and, if applicable, its place with respect to a
    gap.
    """
    if extreme is None:
        return "-"
    details = [f"secuencia {extreme.sequence}",
               f"a los {extreme.arrival_s:.2f} s"]
    position = position_after_gap(extreme.sequence, sample_sequences,
                                  timestamp_jumps)
    if position:
        details.append(position)
    return f"{extreme.code} ({', '.join(details)})"


def cobs_decode(encoded: bytes) -> bytes:
    decoded = bytearray()
    index = 0
    while index < len(encoded):
        code = encoded[index]
        if code == 0:
            raise ValueError("código COBS cero")
        index += 1
        end = index + code - 1
        if end > len(encoded):
            raise ValueError("trama COBS truncada")
        decoded.extend(encoded[index:end])
        index = end
        if code != 0xFF and index < len(encoded):
            decoded.append(0)
    return bytes(decoded)


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


class SequenceTracker:
    """ESP: Sigue la secuencia de las tramas válidas y clasifica cada salto.

    Las dos pérdidas de tramas posibles se ven distinto en el flujo:
     - un salto **pegado a una trama inválida** —entre la última trama válida
       y ésta llegó al menos una que no pasó COBS o el CRC— es pérdida de
       bytes camino a la PC: el hueco partió una trama, o unió el principio
       de una con el final de otra, y lo que quedó no decodifica;
     - un salto **limpio**, entre dos tramas enteras, es una trama que el
       firmware no llegó a mandar: telemetry.c consume un número de
       secuencia cuando la descarta por buffer UART ocupado.
    El criterio falla sólo si el driver pierde exactamente tramas enteras,
    de delimitador a delimitador, lo que es improbable con un desborde de
    buffer, que corta donde cae.
    ENG: Follows the sequence of the valid frames and classifies each jump.
    - A jump next to an invalid frame (COBS or CRC error) is a loss of bytes on the way to the PC.
    - A clean jump between two whole frames is a frame that the firmware did not send: telemetry.c
    uses a sequence number when it drops it.
    The rule fails only if the driver loses exactly whole frames, which is unlikely.
    """

    def __init__(self) -> None:
        self.previous: Optional[int] = None
        # ESP: Secuencia desenvuelta: el campo de la trama tiene 16 bits y da la
        # vuelta cada 65 536 tramas, que son unos 14 minutos de muestras. Se
        # acumulan los incrementos para que el tramo medido no se parta ahí.
        # ENG: Unwrapped sequence: the field has 16 bits and wraps every 65,536 frames, about 14
        # minutes. The increments are accumulated so that the stretch is not split there.
        self.total = 0
        self.invalid_since_valid = False
        self.byte_loss_gaps = 0
        self.byte_loss_frames = 0
        self.clean_gaps = 0
        self.clean_frames = 0

    def on_invalid(self) -> None:
        """ESP: Registra una trama que no decodificó.
        ENG: Registers a frame that did not decode.
        """
        self.invalid_since_valid = True

    def on_valid(self, sequence: int) -> int:
        """ESP: Registra una trama válida y devuelve su secuencia desenvuelta.
        ENG: Registers a valid frame and returns its unwrapped sequence.
        """
        if self.previous is not None:
            advance = (sequence - self.previous) & 0xFFFF
            missing = (advance - 1) & 0xFFFF
            if missing and self.invalid_since_valid:
                self.byte_loss_gaps += 1
                self.byte_loss_frames += missing
            elif missing:
                self.clean_gaps += 1
                self.clean_frames += missing
            self.total += advance
        self.previous = sequence
        self.invalid_since_valid = False
        return self.total

    @property
    def gaps(self) -> int:
        """ESP: Saltos de secuencia de los dos tipos.
        ENG: Sequence jumps of both types.
        """
        return self.byte_loss_gaps + self.clean_gaps

    @property
    def lost_frames(self) -> int:
        """ESP: Tramas faltantes de los dos tipos.
        ENG: Missing frames of both types.
        """
        return self.byte_loss_frames + self.clean_frames


def open_port(port: str, baud: int) -> serial.Serial:
    """ESP: Abre el puerto y le pide al driver un buffer de recepción amplio.

    `set_buffer_size` existe sólo en la implementación de Windows de
    pyserial, que es donde el buffer por defecto es de 4096 bytes; en Linux
    el buffer lo fija el driver tty y no hay nada que pedir. El de
    transmisión se deja en los 4096 de siempre: el script no transmite.
    ENG: Opens the port and asks the driver for a large reception buffer.
    `set_buffer_size` exists only in the Windows version of pyserial, whose default buffer is 4096
    bytes.
    """
    uart = serial.Serial(port, baud, timeout=0.1)
    if hasattr(uart, "set_buffer_size"):
        uart.set_buffer_size(rx_size=RX_BUFFER_BYTES, tx_size=READ_SIZE)
    return uart


def save_arrivals(path: str, sample_arrivals: Sequence[Tuple[int, float]],
                  measurement_sequences: Sequence[int]) -> None:
    """ESP: Guarda secuencias y llegadas para repetir el análisis sin la placa.
    ENG: Saves sequences and arrivals to repeat the analysis without the board.
    """
    rows = [(sequence, "S", f"{arrival:.9f}")
            for sequence, arrival in sample_arrivals]
    rows += [(sequence, "M", "") for sequence in measurement_sequences]
    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(("secuencia", "tipo", "llegada_s"))
        writer.writerows(sorted(rows))


def load_arrivals(path: str) -> Tuple[List[Tuple[int, float]], List[int]]:
    """ESP: Lee un archivo escrito por `save_arrivals`.
    ENG: Reads a file written by `save_arrivals`.
    """
    sample_arrivals = []
    measurement_sequences = []
    with open(path, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            if row["tipo"] == "S":
                sample_arrivals.append((int(row["secuencia"]),
                                        float(row["llegada_s"])))
            else:
                measurement_sequences.append(int(row["secuencia"]))
    return sample_arrivals, measurement_sequences


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("port", nargs="?",
                        help="puerto del ST-LINK, por ejemplo /dev/ttyACM0 o COM5")
    parser.add_argument("--seconds", type=float, default=10.0)
    parser.add_argument("--baud", type=int, default=921600)
    parser.add_argument("--guardar-llegadas", metavar="ARCHIVO",
                        help="guarda en CSV la secuencia y la llegada de "
                             "cada trama válida")
    parser.add_argument("--analizar", metavar="ARCHIVO",
                        help="sin placa: estima la frecuencia de muestreo "
                             "de un CSV de --guardar-llegadas")
    args = parser.parse_args()
    if args.port is None and args.analizar is None:
        parser.error("hace falta el puerto o --analizar")
    return args


def analyze_file(path: str) -> int:
    """ESP: Repite la estimación de frecuencia de muestreo sobre un CSV guardado.
    ENG: Repeats the sampling frequency estimate on a saved CSV.
    """
    sample_arrivals, measurement_sequences = load_arrivals(path)
    estimate = estimate_sample_rate(sample_arrivals, measurement_sequences)
    if estimate is None:
        print("No hay lecturas suficientes para estimar.", file=sys.stderr)
        return 1
    for line in format_sample_rate_report(estimate):
        print(line)
    return 0


def main() -> int:
    args = parse_args()
    if args.analizar is not None:
        return analyze_file(args.analizar)
    # ESP: `perf_counter` y no `monotonic`: en Windows el segundo resuelve en
    # saltos de unos 16 ms, que es más que un bloque de muestras, y acá las
    # marcas de llegada sostienen una medición de frecuencia.
    # ENG: `perf_counter` and not `monotonic`: on Windows the second one has steps of about 16 ms,
    # more than a sample block.
    deadline = time.perf_counter() + args.seconds
    encoded = bytearray()
    sample_frames = 0
    measurement_frames = 0
    invalid_frames = 0
    tracker = SequenceTracker()
    extremes = [ChannelExtremes() for _ in range(EXPECTED_CHANNELS)]
    channel_sum = [0, 0]
    channel_samples = [0, 0]
    last_measurement = None
    last_status = None
    status_frames = 0
    timestamps = SampleTimestampTracker()
    lost_at_last_sample = 0
    flag_windows = {name: 0 for name, _ in MEAS_FLAGS}
    synchronized = False
    sample_arrivals = []
    measurement_sequences = []

    with open_port(args.port, args.baud) as uart:
        uart.reset_input_buffer()
        started = time.perf_counter()
        while time.perf_counter() < deadline:
            # ESP: Se vacía todo lo que espera en el buffer: así la última trama
            # de la lectura es la más reciente, que es la que usa la
            # estimación de la frecuencia de muestreo.
            # ENG: Everything waiting in the buffer is read: the last frame of the read is then the
            # newest, the one used by the estimate.
            chunk = uart.read(max(READ_SIZE, uart.in_waiting))
            # ESP: Una lectura devuelve varias tramas juntas, así que la marca de
            # llegada es la de la lectura y no la del momento en que el bucle
            # llega a cada trama, que mediría la velocidad del parser.
            # ENG: A read returns several frames together, so the arrival mark is that of the read,
            # not the moment when the loop reaches each frame.
            chunk_arrival = time.perf_counter() - started
            for value in chunk:
                # ESP: La lectura puede empezar a mitad de una trama. Ese resto no
                # tiene principio, así que se descarta hasta el primer
                # delimitador en vez de contarlo como trama inválida.
                # ENG: The read can start in the middle of a frame. That part is discarded up to the
                # first delimiter instead of counting it as an invalid frame.
                if not synchronized:
                    synchronized = value == 0
                    continue
                if value != 0:
                    encoded.append(value)
                    continue
                if not encoded:
                    continue
                tracked = False
                try:
                    raw = cobs_decode(bytes(encoded))
                    if len(raw) < 4:
                        raise ValueError("trama demasiado corta")
                    received_crc = struct.unpack_from("<H", raw, len(raw) - 2)[0]
                    if received_crc != crc16_ccitt(raw[:-2]):
                        raise ValueError("CRC incorrecto")
                    version, message_type, sequence = struct.unpack_from("<BBH", raw)
                    if version not in (1, 2):
                        raise ValueError(f"versión inesperada {version}")
                    sequence_total = tracker.on_valid(sequence)
                    tracked = True

                    if message_type == MSG_SAMPLES:
                        if len(raw) != 530:
                            raise ValueError(f"MSG_SAMPLES mide {len(raw)}, esperado 530")
                        timestamp_us, rate, samples_per_channel, channels, bits = struct.unpack_from("<IIHBB", raw, 4)
                        if (rate, samples_per_channel, channels, bits) != (
                            EXPECTED_SAMPLE_RATE,
                            EXPECTED_SAMPLES_PER_CHANNEL,
                            EXPECTED_CHANNELS,
                            12,
                        ):
                            raise ValueError("metadatos ADC inesperados")
                        samples = struct.unpack_from("<256H", raw, 16)
                        for channel in range(EXPECTED_CHANNELS):
                            codes = samples[channel::EXPECTED_CHANNELS]
                            extremes[channel].on_block(
                                codes, sequence_total, chunk_arrival)
                            channel_sum[channel] += sum(codes)
                            channel_samples[channel] += len(codes)
                        sample_frames += 1
                        sample_arrivals.append((sequence_total, chunk_arrival))
                        timestamps.on_sample(
                            sequence_total, timestamp_us,
                            frames_lost=tracker.lost_frames - lost_at_last_sample)
                        lost_at_last_sample = tracker.lost_frames
                    elif message_type == MSG_STATUS:
                        last_status = decode_status(raw)
                        status_frames += 1
                        # ESP: Como las mediciones, es una trama que no es de
                        # muestras: el ajuste no la toma por perdida ni
                        # corta el tramo en ella.
                        # ENG: Like the measurements, it is not a sample frame: the fit does not
                        # take it as lost and does not cut the stretch.
                        measurement_sequences.append(sequence_total)
                    elif message_type == MSG_POWER_MEASUREMENTS:
                        if version == 1 and len(raw) == 62:
                            values = struct.unpack_from("<12fI", raw, 8)
                        elif version == 2 and len(raw) == 74:
                            values = struct.unpack_from("<12fI3f", raw, 8)
                        else:
                            raise ValueError(f"MSG_POWER mide {len(raw)} para versión {version}")
                        last_measurement = values
                        measurement_frames += 1
                        measurement_sequences.append(sequence_total)
                        for name, mask in MEAS_FLAGS:
                            if values[12] & mask:
                                flag_windows[name] += 1
                except (ValueError, struct.error) as error:
                    invalid_frames += 1
                    # ESP: Una trama con CRC válido y contenido inesperado ya
                    # consumió su secuencia: no es un hueco de bytes.
                    # ENG: A frame with valid CRC and unexpected content already used its sequence:
                    # it is not a gap of bytes.
                    if not tracked:
                        tracker.on_invalid()
                    print(f"trama inválida: {error}", file=sys.stderr)
                finally:
                    encoded.clear()

    elapsed = time.perf_counter() - started
    expected_samples = round(elapsed / BLOCK_PERIOD_S)
    expected_measurements = round(elapsed / WINDOW_PERIOD_S)
    discontinuities = flag_windows["ADC_DISCONTINUITY"]

    print(f"Duración: {elapsed:.2f} s")
    print(f"MSG_SAMPLES válidas: {sample_frames} (esperadas ~{expected_samples})")
    print(
        f"MSG_POWER_MEASUREMENTS válidas: {measurement_frames} "
        f"(esperadas ~{expected_measurements})"
    )
    print(
        f"Tramas inválidas: {invalid_frames}; saltos de secuencia: "
        f"{tracker.gaps}; tramas faltantes: {tracker.lost_frames}"
    )
    print(
        f"  pegados a una trama inválida: {tracker.byte_loss_gaps} saltos, "
        f"{tracker.byte_loss_frames} tramas; limpios: {tracker.clean_gaps} "
        f"saltos, {tracker.clean_frames} tramas"
    )
    print(f"Ventanas con ADC_DISCONTINUITY: {discontinuities} de {measurement_frames}")
    print(f"MSG_STATUS válidas: {status_frames}")
    jumps_s = sum(jump for _, _, jump in timestamps.jumps) / 1e6
    print(
        f"Saltos de timestamp en MSG_SAMPLES sin tramas perdidas: "
        f"{len(timestamps.jumps)} ({jumps_s:.6f} s en total)"
    )
    for before, after, jump in timestamps.jumps:
        print(f"  {jump / 1e6:+.6f} s entre las secuencias {before} y {after}")

    # ESP: Las cuentas esperadas de arriba se comparan contra la duración total de
    # la corrida, así que les faltan las tramas de los bordes: el script abre
    # el puerto a mitad de una trama y corta en otra. Son una verificación
    # gruesa de continuidad, no una medición de la base de tiempo; para eso
    # está la estimación de abajo, que ajusta una recta a las llegadas.
    # ENG: The expected counts are compared with the total time of the run, so the frames at the
    # edges are missing. They are a rough continuity check, not a measurement of the time base.
    estimate = estimate_sample_rate(sample_arrivals, measurement_sequences)
    arrival_gaps = estimate.arrival_gaps if estimate is not None else ()
    causes = classify_arrival_gaps(arrival_gaps, timestamps.jumps,
                                   status_frames > 0)
    gap_labels = {}
    if status_frames:
        gap_labels.update(
            ((gap.before_sequence, gap.after_sequence),
             "la adquisición se interrumpió (salto de timestamp)")
            for gap in causes.interruptions)
        gap_labels.update(
            ((gap.before_sequence, gap.after_sequence),
             "demora del transporte (sin salto de timestamp)")
            for gap in causes.transport_delays)
    if estimate is not None:
        for line in format_sample_rate_report(estimate, gap_labels):
            print(line)
    if last_status is not None:
        for line in format_status_report(last_status):
            print(line)
    if args.guardar_llegadas:
        save_arrivals(args.guardar_llegadas, sample_arrivals,
                      measurement_sequences)
        print(f"Llegadas guardadas en {args.guardar_llegadas}")
    if measurement_frames:
        print("Banderas por ventana:")
        for name, _ in MEAS_FLAGS:
            print(f"  {name}: {flag_windows[name]}")

    # ESP: Las pérdidas posibles no son la misma cosa y no se arreglan igual:
    #  - ADC_DISCONTINUITY > 0: se perdieron MUESTRAS en la adquisición. Con
    #    el #12 la lleva la primera ventana después del hueco, que ya no
    #    mezcla los dos lados; la causa la dicen los contadores del
    #    MSG_STATUS (cola llena, reinicio del ADC o disparo interrumpido).
    #  - hueco en las llegadas o salto de timestamp sin salto de secuencia:
    #    la adquisición se detuvo sin perder tramas (TIM2 detenido, pausa
    #    del depurador). El primero lo ve cualquier firmware; el segundo,
    #    sólo el del #12.
    #  - hueco en las llegadas SIN salto de timestamp, con un firmware que
    #    emite MSG_STATUS: los bloques se fecharon de corrido y lo que se
    #    demoró fue el camino a la PC. Se informa, pero no hace fallar la
    #    corrida: no se perdió nada.
    #  - saltos pegados a una trama inválida: las muestras se adquirieron y
    #    se mandaron, y lo que se perdió fueron BYTES camino a la PC.
    #  - saltos limpios: el firmware descartó la TRAMA entera por buffer
    #    UART ocupado (telemetry.c consume un número de secuencia al
    #    descartar).
    # ENG: The possible losses are different and are solved differently:
    # - ADC_DISCONTINUITY > 0: SAMPLES were lost in the acquisition; the MSG_STATUS counters tell
    # the cause.
    # - Gap in the arrivals or timestamp jump without a sequence jump: the acquisition stopped
    # without losing frames (TIM2 stopped, debugger pause).
    # - Gap in the arrivals WITHOUT a timestamp jump, with MSG_STATUS: transport delay. It is
    # reported but does not make the run fail.
    # - Jumps next to an invalid frame: BYTES lost on the way to the PC.
    # - Clean jumps: the firmware dropped the whole FRAME because the UART buffer was busy.
    if discontinuities:
        print(
            "DIAGNÓSTICO: se perdieron muestras en la adquisición "
            "(cola de bloques llena, reinicio del ADC o disparo "
            "interrumpido; ver el estado del firmware).",
            file=sys.stderr,
        )
    if causes.interruptions or timestamps.jumps:
        print(
            "DIAGNÓSTICO: la adquisición se interrumpió sin saltar la "
            f"secuencia: {len(causes.interruptions)} hueco(s) en las "
            f"llegadas, {len(timestamps.jumps)} salto(s) de timestamp.",
            file=sys.stderr,
        )
    if causes.transport_delays:
        print(
            "DIAGNÓSTICO: demora del transporte, no de la adquisición: "
            f"{len(causes.transport_delays)} hueco(s) en las llegadas sin "
            "salto de timestamp; el firmware fechó los bloques de corrido. "
            "No hace fallar la corrida.",
            file=sys.stderr,
        )
    if tracker.byte_loss_gaps:
        print(
            "DIAGNÓSTICO: se perdieron bytes camino a la PC: "
            f"{tracker.byte_loss_gaps} saltos pegados a tramas inválidas, "
            f"{tracker.byte_loss_frames} tramas.",
            file=sys.stderr,
        )
    if tracker.clean_gaps:
        print(
            "DIAGNÓSTICO: el firmware descartó tramas enteras: "
            f"{tracker.clean_gaps} saltos limpios, {tracker.clean_frames} "
            "tramas.",
            file=sys.stderr,
        )
    sample_sequences = [sequence for sequence, _ in sample_arrivals]
    for channel, name in enumerate(("V/CH0", "I/CH1")):
        count = channel_samples[channel]
        mean = channel_sum[channel] / count if count else float("nan")
        low = format_extreme(extremes[channel].minimum, sample_sequences,
                             timestamps.jumps)
        high = format_extreme(extremes[channel].maximum, sample_sequences,
                              timestamps.jumps)
        print(f"{name}: min={low} max={high} media={mean:.2f}")
    if last_measurement is not None:
        labels = ("Vrms", "Irms", "Vrms-AC", "Irms-AC", "Vdc", "Idc", "Hz", "P", "S", "PF", "THD-V", "THD-I")
        print("Última medición:")
        print("  " + ", ".join(f"{label}={value:.6g}" for label, value in zip(labels, last_measurement[:12])))
        print(f"  flags=0x{last_measurement[12]:08X}")
        if len(last_measurement) > 13:
            print(f"  Q1={last_measurement[13]:.6g} var, N={last_measurement[14]:.6g} var, D={last_measurement[15]:.6g} var")

    if (
        sample_frames == 0
        or measurement_frames == 0
        or invalid_frames != 0
        or tracker.gaps != 0
        or discontinuities != 0
        or causes.interruptions
        or timestamps.jumps
    ):
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
