#!/usr/bin/env python3
"""ESP: Pruebas del estimador de frecuencia de muestreo del smoke test de placa.

La propiedad que se verifica es la que motivó cada cambio: la frecuencia de
muestreo efectiva **no debe depender de cómo llegan las tramas a la PC**.

El 20/10 el defecto era contar bloques contra la duración total de la
corrida, que mezclaba el reloj de la placa con el instante en que el script
abrió y cerró el puerto. El 21/10 apareció el siguiente: medir entre la
primera y la última trama de muestras seguía sesgado, porque el puerto
entrega las tramas en tandas de una lectura de 4096 bytes —unos 97 ms— y
todas llevan la marca de la lectura. La primera trama de la corrida es la
primera de su tanda y esperó casi una lectura entera; la última es la última
de la suya y casi no esperó. El tramo queda unos 70 ms corto en cualquier
duración: 10 068 Hz en 10 s y 10 006 Hz en 120 s, con el reloj HSE.

El estimador actual usa sólo la última trama de cada lectura, que es la de
menor demora, ajusta con todas ellas una recta de llegada contra índice de
bloque y saca la incertidumbre de los residuos. Un hueco de secuencia parte
la recta en tramos con ordenada propia, así que la cuenta de bloques nunca
depende de adivinar el tipo de una trama perdida.
ENG: Tests of the sampling frequency estimator of the board smoke test.
Property checked: the effective sampling frequency must not depend on how the frames arrive at the
PC. The port delivers them in batches of 4096 bytes (about 97 ms) that share the mark of the read,
so measuring between the first and the last frame gives a stretch about 70 ms short.
The estimator uses only the last frame of each read, fits a line of arrival against block index and
takes the uncertainty from the residuals. A sequence gap splits the line into stretches with their
own intercept.
"""

import importlib.util
import random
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


# ESP: Un bloque son 128 muestras por canal; a 10 kHz exactos, 12,8 ms.
# ENG: A block is 128 samples per channel; at exactly 10 kHz, 12.8 ms.
BLOCK_PERIOD_S = 0.0128

# ESP: El firmware cierra una ventana de medición cada 2000 muestras, es decir
# cada 15,625 bloques. La captura sintética simple emite una trama de
# medición cada 16 bloques, que es el entero más cercano y alcanza para que
# el tramo tenga tramas de los dos tipos, que es lo que el estimador debe
# saber descontar.
# ENG: The firmware closes a measurement window every 2000 samples, 15.625 blocks. The simple
# synthetic capture sends a measurement frame every 16 blocks, so that the stretch has frames of
# both types.
BLOCKS_PER_MEASUREMENT = 16

# ESP: Modelo del enlace para la captura en tandas. Un bit de arranque, ocho de
# datos y uno de parada por byte a 921 600 baudios.
# ENG: Link model for the batched capture: one start bit, eight data bits and one stop bit per byte
# at 921,600 baud.
BYTE_PERIOD_S = 10.0 / 921_600.0
# ESP: MSG_SAMPLES mide 530 bytes; COBS le agrega tres de código y el
# delimitador uno más.
# ENG: MSG_SAMPLES has 530 bytes; COBS adds three code bytes and the delimiter one more.
SAMPLE_FRAME_BYTES = 534
# ESP: MSG_POWER_MEASUREMENTS v2 mide 74 bytes: uno de código y el delimitador.
# ENG: MSG_POWER_MEASUREMENTS v2 has 74 bytes: one code byte and the delimiter.
MEASUREMENT_FRAME_BYTES = 76
# ESP: Una ventana de medición son 2000 muestras.
# ENG: A measurement window is 2000 samples.
WINDOW_SAMPLES = 2000
# ESP: Demora entre el cierre de una ventana y su trama: el cálculo DSP.
# ENG: Delay between the end of a window and its frame: the DSP calculation.
MEASUREMENT_LATENCY_S = 1.0e-3
# ESP: Latencia del USB del ST-LINK sobre la llegada de los bytes: hasta una
# trama USB de 1 ms.
# ENG: USB latency of the ST-LINK: up to one USB frame of 1 ms.
USB_LATENCY_S = 1.0e-3
# ESP: Lo que pide cada lectura de board_smoke_test.py.
# ENG: What each read of board_smoke_test.py asks for.
READ_SIZE_BYTES = 4096


def synthesize_capture(blocks, rate_hz=10_000.0, first_sequence=0,
                       dropped_sequences=(), jitter=None):
    """ESP: Arma una captura sintética con una lectura por trama.

    @param blocks Bloques de muestras que emite el firmware.
    @param rate_hz Frecuencia de muestreo real de la placa.
    @param first_sequence Secuencia de la primera trama emitida.
    @param dropped_sequences Índices de emisión que el script no recibe, sin
           distinguir el tipo de trama.
    @param jitter Función índice de bloque -> retardo de llegada en segundos.
    @return Tupla (llegadas de muestras, secuencias de mediciones) con la
            forma en que las acumula el bucle de recepción.
    ENG: Builds a synthetic capture with one read per frame.
    blocks: sample blocks sent. rate_hz: real sampling frequency. first_sequence: sequence of the
    first frame. dropped_sequences: frames that the script does not receive. jitter: function block
    index -> arrival delay in seconds. Returns (sample arrivals, measurement sequences).
    """
    block_period = 128.0 / rate_hz
    sample_arrivals = []
    measurement_sequences = []
    sequence = first_sequence
    emitted = 0

    for block in range(blocks):
        arrival = block * block_period
        if jitter is not None:
            arrival += jitter(block)
        if emitted not in dropped_sequences:
            sample_arrivals.append((sequence, arrival))
        sequence += 1
        emitted += 1
        if (block + 1) % BLOCKS_PER_MEASUREMENT == 0:
            if emitted not in dropped_sequences:
                measurement_sequences.append(sequence)
            sequence += 1
            emitted += 1

    return sample_arrivals, measurement_sequences


def emit_frames(duration_s, rate_hz):
    """ESP: Lista las tramas que manda el firmware, en orden de secuencia.

    @return Lista de (tipo, posición del último byte, instante del último
            byte), con la posición contada en bytes desde el arranque.
    ENG: Lists the frames sent by the firmware, in sequence order: (type, position of the last byte,
    instant of the last byte).
    """
    ready = []
    block_period = 128.0 / rate_hz
    block = 0
    while (block + 1) * block_period < duration_s:
        ready.append(((block + 1) * block_period, "S"))
        windows = (block + 1) * 128 // WINDOW_SAMPLES
        if windows > block * 128 // WINDOW_SAMPLES:
            ready.append((windows * WINDOW_SAMPLES / rate_hz
                          + MEASUREMENT_LATENCY_S, "M"))
        block += 1
    ready.sort()

    frames = []
    line_free = 0.0
    position = 0
    for instant, kind in ready:
        size = SAMPLE_FRAME_BYTES if kind == "S" else MEASUREMENT_FRAME_BYTES
        line_free = max(instant, line_free) + size * BYTE_PERIOD_S
        position += size
        frames.append((kind, position, line_free))
    return frames


def synthesize_batched_capture(duration_s, rate_hz=10_000.0, seed=0):
    """ESP: Arma una captura como la entrega el puerto: en tandas de una lectura.

    Cada lectura vuelve cuando el buffer junta READ_SIZE_BYTES, más la
    latencia del USB, y todas las tramas que completó llevan esa marca. El
    script arranca a mitad de una trama, que se descarta.
    ENG: Builds a capture as the port delivers it: in batches of one read.
    Each read returns when the buffer has READ_SIZE_BYTES, plus the USB latency, and all the frames
    it completed share that mark. The script starts in the middle of a frame, which is discarded.
    """
    rng = random.Random(seed)
    frames = emit_frames(duration_s, rate_hz)
    start_byte = rng.uniform(0.0, SAMPLE_FRAME_BYTES)
    boundary = start_byte + READ_SIZE_BYTES
    sample_arrivals = []
    measurement_sequences = []
    pending = []

    for sequence, (kind, position, instant) in enumerate(frames):
        if position - SAMPLE_FRAME_BYTES < start_byte:
            continue
        while position > boundary:
            # ESP: La lectura vuelve cuando llega el byte `boundary`, que es de la
            # trama que se está transmitiendo.
            # ENG: The read returns when byte `boundary` arrives, which belongs to the frame being
            # sent.
            read_at = (instant - (position - boundary) * BYTE_PERIOD_S
                       + rng.uniform(0.0, USB_LATENCY_S))
            sample_arrivals += [(item, read_at) for item in pending]
            pending = []
            boundary += READ_SIZE_BYTES
        if kind == "S":
            pending.append(sequence)
        else:
            measurement_sequences.append(sequence)

    return sample_arrivals, measurement_sequences


def first_to_last_rate(sample_arrivals):
    """ESP: El estimador del 20/10: bloques entre la primera y la última trama.

    @return Tupla (frecuencia, cuánto más corto que el nominal es el tramo).
    ENG: The old estimator: blocks between the first and the last frame. Returns (frequency, how
    much shorter than nominal the stretch is).
    """
    first_arrival = sample_arrivals[0][1]
    last_arrival = sample_arrivals[-1][1]
    blocks = len(sample_arrivals) - 1
    span = last_arrival - first_arrival
    return blocks * 128.0 / span, blocks * BLOCK_PERIOD_S - span


def compatible(estimate, rate_hz):
    """ESP: Indica si la estimación cubre la frecuencia real con k = 2.
    ENG: Tells whether the estimate covers the real frequency with k = 2.
    """
    tolerance = smoke.K_EXPANSION * estimate.uncertainty_hz
    return abs(estimate.rate_hz - rate_hz) <= tolerance


def test_corrida_limpia():
    """ESP: Una corrida sin pérdidas da la frecuencia real de la placa.
    ENG: A run without losses gives the real frequency of the board.
    """
    arrivals, measurements = synthesize_capture(800, rate_hz=10_000.0)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)

    assert estimate is not None
    # ESP: 799 bloques entre la primera y la última trama de muestras.
    # ENG: 799 blocks between the first and the last sample frame.
    assert estimate.blocks == 799
    assert estimate.reads == 800
    assert estimate.segments == 1
    assert estimate.lost_frames == 0
    assert abs(estimate.rate_hz - 10_000.0) < 1e-6
    # ESP: Sin dispersión de llegadas la incertidumbre se apoya en la resolución
    # del reloj, no en cero: la recta nunca se conoce exactamente.
    # ENG: Without spread in the arrivals the uncertainty is the clock resolution, not zero.
    assert estimate.uncertainty_hz > 0.0


def test_no_depende_de_los_bordes():
    """ESP: Perder bloques en los bordes no cambia la frecuencia informada.

    Es el defecto del 20/10: el script empieza a leer después del primer
    bloque y corta antes del último, y el método de la duración total
    adjudicaba esa falta al reloj de la placa.
    ENG: Losing blocks at the edges does not change the reported frequency.
    """
    completa, mediciones = synthesize_capture(800)
    referencia = smoke.estimate_sample_rate(completa, mediciones)

    # ESP: Tres bloques menos al principio y dos al final, como en una corrida
    # real: la ventana de observación del script es más corta que la
    # transmisión, pero el tramo medido sigue siendo coherente.
    # ENG: Three blocks fewer at the start and two at the end, as in a real run.
    recortada = completa[3:-2]
    primera = recortada[0][0]
    ultima = recortada[-1][0]
    mediciones_recortada = [
        sequence for sequence in mediciones
        if primera < sequence <= ultima
    ]
    recorte = smoke.estimate_sample_rate(recortada, mediciones_recortada)

    assert recorte is not None
    assert recorte.lost_frames == 0
    assert abs(recorte.rate_hz - referencia.rate_hz) < 1e-6
    assert abs(recorte.rate_hz - 10_000.0) < 1e-6


def test_detecta_un_reloj_corrido():
    """ESP: Un error de escala real del reloj sí se informa como tal.

    Los 10 041 Hz son los que midió la repetición de B2 con el PLL en HSI, y
    son el dato que respaldó el paso a HSE.
    ENG: A real scale error of the clock is reported as such. 10,041 Hz is what was measured with
    the PLL on the HSI.
    """
    arrivals, measurements = synthesize_capture(800, rate_hz=10_041.0)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)

    assert abs(estimate.rate_hz - 10_041.0) < 1e-3
    assert smoke.is_scale_error(estimate)


def test_tramas_perdidas_en_el_tramo():
    """ESP: Un hueco parte la recta en dos tramos, sin adivinar tipos.

    Las tres tramas perdidas son dos de muestras y una de medición, pero
    eso el script no lo sabe. Con una ordenada propia para cada tramo la
    pendiente no depende del reparto, y la frecuencia sale exacta.
    ENG: A gap splits the line into two stretches, without guessing types. With an intercept per
    stretch the slope is exact.
    """
    arrivals, measurements = synthesize_capture(
        800, dropped_sequences={100, 101, 102})
    estimate = smoke.estimate_sample_rate(arrivals, measurements)

    assert estimate.lost_frames == 3
    assert estimate.segments == 2
    # ESP: Los bloques de cada tramo, sin los dos que cruzan el hueco ni el que
    # se perdió con él.
    # ENG: The blocks of each stretch, without the two that cross the gap or the one lost with it.
    assert estimate.blocks == 796
    assert abs(estimate.rate_hz - 10_000.0) < 1e-6


def test_usa_la_ultima_trama_de_cada_lectura():
    """ESP: Las tramas de una tanda comparten marca: vale sólo la última.

    Tandas de ocho bloques, todas con la llegada del octavo, que es la
    única marca verdadera. Medir entre la primera y la última trama de la
    corrida daría un tramo siete bloques corto; la recta de las últimas,
    la frecuencia exacta.
    ENG: The frames of a batch share the mark: only the last one is valid. Batches of eight blocks,
    all with the arrival of the eighth.
    """
    arrivals, measurements = synthesize_capture(800)
    # ESP: La marca de la lectura es una sola: la de la última trama.
    # ENG: The mark of the read is a single one: that of the last frame.
    arrivals = [
        (sequence, arrivals[min(index - index % 8 + 7,
                                len(arrivals) - 1)][1])
        for index, (sequence, _) in enumerate(arrivals)
    ]
    estimate = smoke.estimate_sample_rate(arrivals, measurements)

    assert estimate.reads == 100
    assert abs(estimate.rate_hz - 10_000.0) < 1e-3
    sesgado, _ = first_to_last_rate(arrivals)
    assert sesgado > 10_080.0


def test_la_demora_de_la_lectura_ensancha_la_incertidumbre():
    """ESP: La dispersión de la demora es lo que limita el resultado.

    Con una demora aleatoria de hasta una trama la incertidumbre crece,
    y la estimación sigue cubriendo la frecuencia real.
    ENG: The spread of the delay limits the result. With a random delay of up to one frame the
    uncertainty grows and the estimate still covers the real frequency.
    """
    rng = random.Random(7)
    limpia, mediciones = synthesize_capture(800)
    estimate_limpia = smoke.estimate_sample_rate(limpia, mediciones)

    demoras = [rng.uniform(0.0, BLOCK_PERIOD_S) for _ in range(800)]
    ruidosa, mediciones_ruidosa = synthesize_capture(
        800, jitter=lambda block: demoras[block])
    estimate_ruidosa = smoke.estimate_sample_rate(ruidosa, mediciones_ruidosa)

    assert estimate_ruidosa.uncertainty_hz > \
        10.0 * estimate_limpia.uncertainty_hz
    assert compatible(estimate_ruidosa, 10_000.0)


def test_llegadas_en_tandas_sin_sesgo():
    """ESP: Con el puerto entregando tandas de 4096 bytes no hay sesgo.

    Es la prueba del defecto del 21/10, con el modelo del enlace: varias
    semillas y las dos duraciones de las corridas, a 10 kHz y a los
    10 041 Hz del HSI. El estimador tiene que cubrir la frecuencia real
    cada vez, y el desvío medio quedar muy por debajo de la incertidumbre.
    ENG: With the port delivering batches of 4096 bytes there is no bias. Several seeds and both
    durations, at 10 kHz and at the 10,041 Hz of the HSI.
    """
    for rate_hz in (10_000.0, 10_041.0):
        for duration_s in (10.0, 120.0):
            desvios = []
            for seed in range(5):
                arrivals, measurements = synthesize_batched_capture(
                    duration_s, rate_hz, seed)
                estimate = smoke.estimate_sample_rate(arrivals, measurements)
                assert compatible(estimate, rate_hz), (rate_hz, duration_s,
                                                       seed, estimate)
                desvios.append(estimate.rate_hz - rate_hz)
            sesgo = sum(desvios) / len(desvios)
            assert abs(sesgo) < estimate.uncertainty_hz


def test_la_ultima_de_cada_lectura_achica_la_incertidumbre():
    """ESP: Usar todas las tramas no sesga la recta, pero la dispersa.

    La demora dentro de una tanda va de casi una lectura entera a casi
    nada, y se repite en cada tanda: la recta la promedia, pero los
    residuos la cargan. La última trama de cada lectura espera como mucho
    una trama, y la incertidumbre baja en la misma proporción.
    ENG: Using all the frames does not bias the line, but it increases its spread. The last frame of
    each read waits one frame at most.
    """
    arrivals, measurements = synthesize_batched_capture(10.0)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)
    segments, _ = smoke.index_sample_blocks(arrivals, measurements)
    todas = smoke.fit_common_slope(segments)
    incertidumbre_todas = (smoke.EXPECTED_SAMPLES_PER_CHANNEL
                           * todas.slope_uncertainty / todas.slope ** 2)

    assert estimate.uncertainty_hz < incertidumbre_todas / 3.0


def test_tandas_detectan_el_reloj_del_hsi():
    """ESP: Las tandas no esconden un error de escala real.
    ENG: The batches do not hide a real scale error.
    """
    arrivals, measurements = synthesize_batched_capture(10.0, 10_041.0, 0)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)

    assert smoke.is_scale_error(estimate)


def test_las_corridas_del_21_10_se_explican_con_10_khz():
    """ESP: Las dos corridas del 21/10 son compatibles con un reloj de 10 kHz.

    El script no guardaba las llegadas, así que no se pueden reprocesar.
    Lo que sí se comprueba es que el modelo de tandas, con un reloj de
    10 kHz exactos, reproduce lo que informó el estimador viejo: un tramo
    unos 70 ms corto en las dos duraciones —67,6 ms y 75,6 ms medidos— y
    las dos frecuencias, 10 068,1 ± 66,7 Hz y 10 005,8 ± 7,4 Hz, dentro de
    sus propias incertidumbres. Sobre las mismas capturas, el estimador
    nuevo da 10 kHz.
    ENG: Both real runs are compatible with a 10 kHz clock. The batch model reproduces what the old
    estimator reported (a stretch about 70 ms short); on the same captures the new estimator gives
    10 kHz.
    """
    corridas = ((10.0, 10_068.1, 66.7), (120.0, 10_005.8, 7.4))
    for duration_s, informada_hz, expandida_hz in corridas:
        arrivals, measurements = synthesize_batched_capture(duration_s)
        viejo_hz, corto_s = first_to_last_rate(arrivals)
        estimate = smoke.estimate_sample_rate(arrivals, measurements)

        assert 0.060 < corto_s < 0.090
        assert abs(viejo_hz - informada_hz) < expandida_hz
        assert compatible(estimate, 10_000.0)


def test_captura_demasiado_corta():
    """ESP: Sin tres lecturas no hay residuos con que estimar.
    ENG: Without three reads there are no residuals for an estimate.
    """
    assert smoke.estimate_sample_rate([], []) is None
    assert smoke.estimate_sample_rate([(5, 0.0)], []) is None
    # ESP: Dos tramas en la misma lectura son un solo punto.
    # ENG: Two frames in the same read are a single point.
    assert smoke.estimate_sample_rate([(5, 1.0), (6, 1.0)], []) is None
    # ESP: Dos lecturas fijan la recta pero no dejan residuos.
    # ENG: Two reads define the line but leave no residuals.
    assert smoke.estimate_sample_rate([(5, 1.0), (6, 1.1)], []) is None


def test_secuencia_desenvuelta():
    """ESP: Las secuencias llegan ya desenvueltas, así que la vuelta de los 16
    bits no parte el tramo en dos.
    ENG: The sequences arrive already unwrapped, so the 16-bit wrap does not split the stretch.
    """
    arrivals, measurements = synthesize_capture(
        800, first_sequence=65_000)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)

    assert estimate.blocks == 799
    assert estimate.segments == 1
    assert abs(estimate.rate_hz - 10_000.0) < 1e-6


def test_reporte_calla_la_linea_dentro_de_la_incertidumbre():
    """ESP: La lectura de una línea de 50 Hz sólo se afirma si el desvío supera la
    incertidumbre: es la afirmación falsa que el script venía imprimiendo.
    ENG: The reading of a 50 Hz line is stated only if the deviation exceeds the uncertainty.
    """
    arrivals, measurements = synthesize_batched_capture(10.0)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)
    report = "\n".join(smoke.format_sample_rate_report(estimate))

    assert "Frecuencia de muestreo efectiva" in report
    assert "se leería" not in report
    assert "incertidumbre" in report
    assert "relojes de la PC" in report


def test_diferencia_de_cristales_no_es_error_de_escala():
    """ESP: 30 ppm medidos con precisión no son un error de la placa.

    Es lo que va a dar una corrida real de 120 s: ±0,03 Hz de incertidumbre
    son unos 3 ppm, y el cristal de la PC y el del ST-LINK pueden diferir en
    decenas de ppm. El desvío supera la incertidumbre, se informa como
    número, pero no se declara error de escala: en una línea de 50 Hz son
    0,0015 Hz, que no se notan en la pantalla.
    ENG: 30 ppm measured precisely are not a board error: the PC and ST-LINK crystals can differ by
    tens of ppm. The deviation is reported as a number, not as a scale error.
    """
    arrivals, measurements = synthesize_batched_capture(120.0, 10_000.3)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)
    deviation = estimate.rate_hz - smoke.EXPECTED_SAMPLE_RATE
    report = "\n".join(smoke.format_sample_rate_report(estimate))

    assert abs(deviation) > smoke.K_EXPANSION * estimate.uncertainty_hz
    assert not smoke.is_scale_error(estimate)
    # ESP: El desvío se informa igual, como número en ppm.
    # ENG: The deviation is still reported, as a number in ppm.
    assert abs(1e6 * deviation / smoke.EXPECTED_SAMPLE_RATE - 30.0) < 3.0
    assert "ppm)" in report
    assert "dentro de la tolerancia" in report
    assert "se leería" not in report


def test_mas_alla_de_la_tolerancia_es_error_de_escala():
    """ESP: 150 ppm superan la tolerancia de 100 ppm y se declaran.
    ENG: 150 ppm exceed the 100 ppm tolerance and are declared.
    """
    arrivals, measurements = synthesize_batched_capture(120.0, 10_001.5)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)
    report = "\n".join(smoke.format_sample_rate_report(estimate))

    assert smoke.is_scale_error(estimate)
    assert "error de escala" in report
    assert "se leería" in report


def test_tolerancia_es_medio_digito_de_la_pantalla():
    """ESP: 100 ppm de 50 Hz son 0,005 Hz: medio dígito de 50,00 Hz.
    ENG: 100 ppm of 50 Hz is 0.005 Hz: half a digit of 50.00 Hz.
    """
    tolerancia_hz = (smoke.REFERENCE_CLOCK_TOLERANCE_PPM * 1e-6
                     * smoke.NOMINAL_LINE_FREQUENCY_HZ)

    assert abs(tolerancia_hz - 0.005) < 1e-12


def test_reporte_informa_la_linea_cuando_el_desvio_es_real():
    """ESP: Con un error de escala mayor que la incertidumbre, sí se informa.
    ENG: With a scale error larger than the uncertainty, it is reported.
    """
    arrivals, measurements = synthesize_capture(800, rate_hz=10_041.0)
    estimate = smoke.estimate_sample_rate(arrivals, measurements)
    report = "\n".join(smoke.format_sample_rate_report(estimate))

    assert "se leería" in report
    # ESP: 50 Hz leídos con una base de tiempo 0,41 % rápida dan 49,80 Hz.
    # ENG: 50 Hz read with a time base 0.41 % fast gives 49.80 Hz.
    assert "49.80" in report


def delay_after(arrivals, block, seconds):
    """ESP: Corre las llegadas desde un bloque, como si la adquisición se hubiera
    detenido ese tiempo sin perder ninguna trama.
    ENG: Shifts the arrivals from a block on, as if the acquisition had stopped for that time
    without losing any frame.
    """
    return [(sequence, arrival + (seconds if index >= block else 0.0))
            for index, (sequence, arrival) in enumerate(arrivals)]


def test_hueco_en_las_llegadas_sin_salto_de_secuencia():
    """ESP: B8 del 04/11: TIM2 detenido 5,245 s no salta la secuencia, pero deja un
    hueco en las llegadas. Antes el ajuste lo metía en una sola recta y daba
    8836 Hz con «1 tramo sin huecos»; ahora el hueco parte la recta, se
    informa y la frecuencia sale de los dos tramos.
    ENG: TIM2 stopped for 5.245 s does not make the sequence jump, but leaves a gap in the arrivals:
    the gap splits the line, is reported, and the frequency comes from both stretches.
    """
    arrivals, measurements = synthesize_capture(4000)
    stopped = delay_after(arrivals, 1529, 5.245)
    estimate = smoke.estimate_sample_rate(stopped, measurements)

    assert estimate.segments == 2
    assert estimate.lost_frames == 0
    assert len(estimate.arrival_gaps) == 1
    gap = estimate.arrival_gaps[0]
    assert gap.before_sequence == arrivals[1528][0]
    assert gap.after_sequence == arrivals[1529][0]
    assert abs(gap.excess_s - 5.245) < 1e-9
    assert abs(estimate.rate_hz - 10_000.0) < 1e-6
    report = "\n".join(smoke.format_sample_rate_report(estimate))
    assert "1 hueco(s) en las llegadas" in report
    assert f"{gap.excess_s:.2f} s entre las secuencias" in report


def test_msg_status_durante_el_corte_no_es_perdida():
    """ESP: Con el firmware del #12 el lazo sigue emitiendo MSG_STATUS, uno por
    segundo, mientras TIM2 está detenido. Sus secuencias son de tramas que
    no son de muestras, como las mediciones: no son pérdidas ni cortan el
    tramo, y el hueco se sigue viendo en las llegadas.
    ENG: The loop keeps sending MSG_STATUS, one per second, while TIM2 is stopped. They are neither
    losses nor cuts of the stretch.
    """
    arrivals = []
    others = []
    sequence = 0
    arrival = 0.0
    for block in range(4000):
        if block == 1529:
            # ESP: TIM2 detenido 5,245 s: cinco MSG_STATUS en el medio.
            # ENG: TIM2 stopped for 5.245 s: five MSG_STATUS in between.
            for _ in range(5):
                others.append(sequence)
                sequence += 1
            arrival += 5.245
        arrivals.append((sequence, arrival))
        sequence += 1
        arrival += 0.0128
        if block % 16 == 15:
            others.append(sequence)
            sequence += 1
        if block % 78 == 77:
            others.append(sequence)
            sequence += 1
    estimate = smoke.estimate_sample_rate(arrivals, others)

    assert estimate.lost_frames == 0
    assert estimate.segments == 2
    assert len(estimate.arrival_gaps) == 1
    assert abs(estimate.arrival_gaps[0].excess_s - 5.245) < 1e-9
    assert abs(estimate.rate_hz - 10_000.0) < 1e-6


def test_hueco_en_tandas_como_en_la_placa():
    """ESP: Lo mismo con las llegadas en tandas de 4096 bytes: el hueco se ve y la
    frecuencia queda compatible con 10 kHz. La duración que dan las
    llegadas tiene el error de una lectura, unos 0,1 s (en la B8 del 04/11,
    5,22 s contra 5,245 s): la exacta la da el timestamp del firmware.
    ENG: The same with batches of 4096 bytes: the gap is seen and the frequency is compatible with
    10 kHz. The duration has the error of one read, about 0.1 s; the exact one comes from the
    firmware timestamp.
    """
    arrivals, measurements = synthesize_batched_capture(60.0, seed=4)
    stopped = delay_after(arrivals, len(arrivals) // 3, 5.245)
    estimate = smoke.estimate_sample_rate(stopped, measurements)

    assert len(estimate.arrival_gaps) == 1
    assert abs(estimate.arrival_gaps[0].excess_s - 5.245) < 0.1
    assert compatible(estimate, 10_000.0)


def test_las_tandas_normales_no_son_huecos():
    """ESP: La demora normal de las tandas, de unos milisegundos, no es un hueco:
    en la B8 del 04/11 las lecturas se apartaron a lo sumo 20 ms de lo que
    predecían sus bloques.
    ENG: The normal delay of the batches, of some milliseconds, is not a gap.
    """
    for seed in range(5):
        arrivals, measurements = synthesize_batched_capture(30.0, seed=seed)
        estimate = smoke.estimate_sample_rate(arrivals, measurements)
        assert estimate.arrival_gaps == ()
        assert estimate.segments == 1
    assert smoke.ARRIVAL_GAP_S >= 5 * 0.020


def main():
    tests = [value for name, value in sorted(globals().items())
             if name.startswith("test_") and callable(value)]
    for test in tests:
        test()
        print(f"{test.__name__}: APROBADO")
    print(f"\ntest_board_smoke_rate: {len(tests)} pruebas aprobadas")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
