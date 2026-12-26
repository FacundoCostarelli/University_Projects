#!/usr/bin/env python3
"""ESP: acquire_signals.py — Adquisición y caracterización de señales simultáneas (Power Meter).

Permite capturar señales en tiempo real desde la placa NUCLEO-F446RE vía UART (COBS/CRC),
guardar las muestras crudas ADC (CH0=V, CH1=I) y las tramas de potencia IEEE 1459 en CSV/JSON,
y realizar el análisis metrológico de simultaneidad, desfase (skew temporal Delta t) e
identidad de canales.

Uso:
    # Adquirir señal senoidal durante 5 segundos en COM6:
    python software/acquire_signals.py --port COM6 --seconds 5 --waveform sine

    # Adquirir señal cuadrada durante 3 segundos:
    python software/acquire_signals.py --port COM6 --seconds 3 --waveform square

    # Adquirir señal triangular con etiqueta descriptiva:
    python software/acquire_signals.py --port COM6 --seconds 5 --waveform triangle --tag prueba_linealidad

    # Analizar una captura previa ya guardada:
    python software/acquire_signals.py --analyze software/captures/capture_sine_..._samples.csv
ENG: acquire_signals.py — Acquisition and characterization of simultaneous signals.
It captures from the NUCLEO-F446RE board by UART (COBS/CRC), saves the raw ADC samples (CH0=V,
CH1=I) and the IEEE 1459 power frames in CSV/JSON, and analyses simultaneity, skew and channel
identity.
Usage: --port COM6 --seconds 5 --waveform sine|square|triangle [--tag NAME] captures; --analyze
FILE_samples.csv analyses a saved capture.
"""

from __future__ import annotations

import argparse
from dataclasses import asdict, dataclass
from datetime import datetime
import json
import math
from pathlib import Path
import struct
import sys
import time

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    serial = None

# ESP: Permitir importación del módulo protocol del visor
# ENG: Allow importing the protocol module of the viewer
REPO_ROOT = Path(__file__).resolve().parent.parent
VIEWER_DIR = REPO_ROOT / "software" / "uart_adc_viewer"
if str(VIEWER_DIR) not in sys.path:
    sys.path.insert(0, str(VIEWER_DIR))

try:
    from adc_viewer.protocol import (
        MSG_POWER_MEASUREMENTS,
        MSG_SAMPLES,
        PowerMeasurementFrame,
        SampleFrame,
        StatusFrame,
        StreamDecoder,
    )
except ImportError:
    StreamDecoder = None
    SampleFrame = StatusFrame = None


SEQUENCE_MODULUS = 1 << 16


@dataclass
class FrameTally:
    """ESP: Cuenta bloques y saltos de secuencia entre todas las tramas válidas.

    La secuencia es una sola para todos los tipos de mensaje: un
    MSG_POWER_MEASUREMENTS o un MSG_STATUS entre dos bloques consume un
    número, y no es un salto. Guarda además el último MSG_STATUS, con los
    contadores de pérdidas del firmware.
    ENG: Counts blocks and sequence jumps among all valid frames.
    There is a single sequence for all message types: a MSG_POWER_MEASUREMENTS or MSG_STATUS between
    two blocks uses a number and is not a jump. It also keeps the last MSG_STATUS, with the loss
    counters of the firmware.
    """

    sample_blocks: int = 0
    sequence_gaps: int = 0
    lost_frames: int = 0
    previous_sequence: int | None = None
    last_status: object | None = None

    def add(self, frame) -> None:
        """ESP: Registra una trama válida de cualquier tipo.
        ENG: Records a valid frame of any type.
        """
        if self.previous_sequence is not None:
            delta = (frame.sequence - self.previous_sequence) % SEQUENCE_MODULUS
            if delta > 1:
                self.sequence_gaps += 1
                self.lost_frames += delta - 1
        self.previous_sequence = frame.sequence
        if isinstance(frame, SampleFrame):
            self.sample_blocks += 1
        elif isinstance(frame, StatusFrame):
            self.last_status = frame


ADC_VREF = 3.3
ADC_MAX_CODE = 4095.0

# ESP: Mapeo de ganancias nominales por ID de rango de tensión (1..5)
# ENG: Nominal gains by voltage range ID (1..5)
NOMINAL_GAINS = {
    1: {"name": "0.1 V", "gain": 0.10 / 1.65, "offset": -0.10},
    2: {"name": "1 V", "gain": 1.00 / 1.65, "offset": -1.00},
    3: {"name": "10 V", "gain": 10.0 / 1.65, "offset": -10.0},
    4: {"name": "100 V", "gain": 100.0 / 1.65, "offset": -100.0},
    5: {"name": "220 Vrms", "gain": 400.0 / 1.65, "offset": -400.0},
}

# ESP: Bytes que pide cada lectura del puerto.
# ENG: Bytes requested in each read of the port.
READ_SIZE = 4096

# ESP: Buffer de recepción que se le pide al driver al abrir el puerto. pyserial
# pide 4096 bytes en Windows, que con el caudal del firmware —unos 41,7 kB/s—
# son menos de 100 ms: una demora del script de ese orden alcanza para que el
# driver descarte bytes y una trama llegue truncada. 256 KiB cubren unos seis
# segundos. Es el mismo pedido que el smoke test de placa y el visor; el
# driver puede ignorarlo.
# ENG: Reception buffer requested when opening the port. pyserial asks for 4096 bytes on Windows,
# less than 100 ms at 41.7 kB/s: a delay of the script could lose bytes. 256 KiB cover about six
# seconds. The driver may ignore it.
RX_BUFFER_BYTES = 256 * 1024


def open_port(port: str, baud: int):
    """ESP: Abre el puerto y le pide al driver un buffer de recepción amplio.

    `set_buffer_size` existe sólo en la implementación de Windows de
    pyserial; en Linux el buffer lo fija el driver tty y no hay nada que
    pedir. El de transmisión se deja en los 4096 de siempre.
    ENG: Opens the port and asks the driver for a large reception buffer.
    `set_buffer_size` exists only in the Windows version of pyserial; on Linux the tty driver sets
    the buffer. The transmission one stays at 4096.
    """
    uart = serial.Serial(port, baud, timeout=0.1)
    if hasattr(uart, "set_buffer_size"):
        uart.set_buffer_size(rx_size=RX_BUFFER_BYTES, tx_size=READ_SIZE)
    return uart


def find_default_port() -> str:
    """ESP: Busca automáticamente el puerto COM del ST-LINK conectado.
    ENG: Looks for the COM port of the connected ST-LINK.
    """
    if serial is None:
        return "COM6"
    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        desc = (p.description or "") + (p.manufacturer or "")
        if "STLINK" in desc.upper() or "STMICROELECTRONICS" in desc.upper():
            return p.device
    return "COM6"


def fit_sine_wave(t: list[float], y: list[float], f_approx: float):
    """ESP: Ajusta una senoidal y(t) = A*cos(2*pi*f*t) + B*sin(2*pi*f*t) + C por mínimos cuadrados.
    
    Devuelve (amplitud, fase_rad, offset_dc).
    ENG: Fits y(t) = A*cos(2*pi*f*t) + B*sin(2*pi*f*t) + C by least squares. Returns (amplitude,
    phase_rad, dc_offset).
    """
    n = len(t)
    if n < 4:
        return 0.0, 0.0, 0.0
    omega = 2.0 * math.pi * f_approx
    
    # ESP: Matriz de diseño para mínimos cuadrados lineales de 3 parámetros
    # ENG: Design matrix for 3-parameter linear least squares
    sum_c = sum(math.cos(omega * ti) for ti in t)
    sum_s = sum(math.sin(omega * ti) for ti in t)
    sum_cc = sum(math.cos(omega * ti) ** 2 for ti in t)
    sum_ss = sum(math.sin(omega * ti) ** 2 for ti in t)
    sum_cs = sum(math.cos(omega * ti) * math.sin(omega * ti) for ti in t)
    sum_y = sum(y)
    sum_yc = sum(yi * math.cos(omega * ti) for yi, ti in zip(y, t))
    sum_ys = sum(yi * math.sin(omega * ti) for yi, ti in zip(y, t))

    # ESP: Sistema 3x3: M * [A, B, C]^T = Y
    # Resolvemos usando determinantes
    # ENG: 3x3 system: M * [A, B, C]^T = Y, solved with determinants
    m = [
        [sum_cc, sum_cs, sum_c],
        [sum_cs, sum_ss, sum_s],
        [sum_c, sum_s, float(n)],
    ]
    rhs = [sum_yc, sum_ys, sum_y]

    def det3(mat):
        return (
            mat[0][0] * (mat[1][1] * mat[2][2] - mat[1][2] * mat[2][1])
            - mat[0][1] * (mat[1][0] * mat[2][2] - mat[1][2] * mat[2][0])
            + mat[0][2] * (mat[1][0] * mat[2][1] - mat[1][1] * mat[2][0])
        )

    det_m = det3(m)
    if abs(det_m) < 1e-12:
        return 0.0, 0.0, sum_y / n

    def replace_col(mat, col, col_vals):
        res = [row[:] for row in mat]
        for i in range(3):
            res[i][col] = col_vals[i]
        return res

    a = det3(replace_col(m, 0, rhs)) / det_m
    b = det3(replace_col(m, 1, rhs)) / det_m
    c = det3(replace_col(m, 2, rhs)) / det_m

    amplitude = math.hypot(a, b)
    phase_rad = math.atan2(-b, a)
    return amplitude, phase_rad, c


def estimate_signal_frequency(samples: list[float], sample_rate: float) -> float:
    """ESP: Estima la frecuencia fundamental mediante cruces por cero con histéresis.
    ENG: Estimates the fundamental frequency by zero crossings with hysteresis.
    """
    n = len(samples)
    if n < 100:
        return 50.0
    mean_val = sum(samples) / n
    centered = [s - mean_val for s in samples]
    rms = math.sqrt(sum(s * s for s in centered) / n)
    hysteresis = 0.15 * rms

    crossings = []
    state = 0  # ESP: 1 = arriba, -1 = abajo # ENG: 1 = high, -1 = low
    for i, val in enumerate(centered):
        if state <= 0 and val > hysteresis:
            if state == -1 and i > 0:
                # ESP: Interpolación lineal del cruce
                # ENG: Linear interpolation of the crossing
                prev_val = centered[i - 1]
                dx = -prev_val / (val - prev_val) if (val - prev_val) != 0 else 0.5
                crossings.append((i - 1) + dx)
            state = 1
        elif state >= 0 and val < -hysteresis:
            state = -1

    if len(crossings) >= 2:
        periods = [crossings[k] - crossings[k - 1] for k in range(1, len(crossings))]
        avg_period_samples = sum(periods) / len(periods)
        if avg_period_samples > 0:
            return sample_rate / avg_period_samples
    return 50.0


def analyze_dataset(
    ch0_raw: list[int],
    ch1_raw: list[int],
    sample_rate: float = 10000.0,
    waveform: str = "sine",
) -> dict:
    """ESP: Calcula estadísticas metrológicas de simultaneidad y calidad de señal.
    ENG: Calculates simultaneity and signal quality statistics.
    """
    total_samples = min(len(ch0_raw), len(ch1_raw))
    if total_samples == 0:
        return {}

    ch0 = ch0_raw[:total_samples]
    ch1 = ch1_raw[:total_samples]

    ch0_v = [c * (ADC_VREF / ADC_MAX_CODE) for c in ch0]
    ch1_v = [c * (ADC_VREF / ADC_MAX_CODE) for c in ch1]
    diff_raw = [c0 - c1 for c0, c1 in zip(ch0, ch1)]
    diff_v = [v0 - v1 for v0, v1 in zip(ch0_v, ch1_v)]

    # ESP: Estadísticas básicas
    # ENG: Basic statistics
    mean_ch0 = sum(ch0) / total_samples
    mean_ch1 = sum(ch1) / total_samples
    std_ch0 = math.sqrt(sum((c - mean_ch0) ** 2 for c in ch0) / total_samples)
    std_ch1 = math.sqrt(sum((c - mean_ch1) ** 2 for c in ch1) / total_samples)
    min_ch0, max_ch0 = min(ch0), max(ch0)
    min_ch1, max_ch1 = min(ch1), max(ch1)
    ptp_ch0 = max_ch0 - min_ch0
    ptp_ch1 = max_ch1 - min_ch1

    # ESP: Correlación de Pearson
    # ENG: Pearson correlation
    cov = sum((c0 - mean_ch0) * (c1 - mean_ch1) for c0, c1 in zip(ch0, ch1)) / total_samples
    correlation = cov / (std_ch0 * std_ch1) if (std_ch0 * std_ch1) > 0 else 0.0

    # ESP: Estimación de frecuencia
    # ENG: Frequency estimate
    f_est = estimate_signal_frequency(ch0_v, sample_rate)

    # ESP: Análisis de Skew si la señal es senoidal
    # ENG: Skew analysis if the signal is a sine wave
    skew_us = None
    phase_diff_deg = None
    if ptp_ch0 > 50 and ptp_ch1 > 50:
        # ESP: Tomar hasta 2000 muestras para el ajuste
        # ENG: Take up to 2000 samples for the fit
        fit_len = min(total_samples, 2000)
        t_fit = [i / sample_rate for i in range(fit_len)]
        a0, phi0, dc0 = fit_sine_wave(t_fit, ch0_v[:fit_len], f_est)
        a1, phi1, dc1 = fit_sine_wave(t_fit, ch1_v[:fit_len], f_est)
        
        delta_phi = phi1 - phi0
        # ESP: Normalizar a [-pi, pi]
        # ENG: Normalize to [-pi, pi]
        delta_phi = (delta_phi + math.pi) % (2.0 * math.pi) - math.pi
        phase_diff_deg = math.degrees(delta_phi)
        if f_est > 0:
            skew_us = (delta_phi / (2.0 * math.pi * f_est)) * 1e6

    rms_diff_v = math.sqrt(sum(dv * dv for dv in diff_v) / total_samples)
    max_abs_diff_raw = max(abs(d) for d in diff_raw)

    return {
        "total_samples": total_samples,
        "sample_rate_nominal_hz": sample_rate,
        "estimated_frequency_hz": round(f_est, 3),
        "waveform": waveform,
        "ch0_raw": {
            "min": min_ch0,
            "max": max_ch0,
            "mean": round(mean_ch0, 2),
            "std": round(std_ch0, 2),
            "peak_to_peak": ptp_ch0,
            "v_adc_mean": round(mean_ch0 * (ADC_VREF / ADC_MAX_CODE), 4),
            "v_adc_ptp": round(ptp_ch0 * (ADC_VREF / ADC_MAX_CODE), 4),
        },
        "ch1_raw": {
            "min": min_ch1,
            "max": max_ch1,
            "mean": round(mean_ch1, 2),
            "std": round(std_ch1, 2),
            "peak_to_peak": ptp_ch1,
            "v_adc_mean": round(mean_ch1 * (ADC_VREF / ADC_MAX_CODE), 4),
            "v_adc_ptp": round(ptp_ch1 * (ADC_VREF / ADC_MAX_CODE), 4),
        },
        "comparison": {
            "pearson_correlation": round(correlation, 6),
            "max_abs_diff_raw_counts": max_abs_diff_raw,
            "rms_diff_volts_adc": round(rms_diff_v, 5),
            "phase_diff_deg": round(phase_diff_deg, 4) if phase_diff_deg is not None else None,
            "temporal_skew_us": round(skew_us, 3) if skew_us is not None else None,
            # ESP: Valor a cargar en tension.<escala>.phase_delay_us del JSON de
            # calibración: d > 0 es la corriente tarde, el signo opuesto al
            # skew (D4 del plan de calibración por rango).
            # ENG: Value to load in tension.<range>.phase_delay_us of the calibration JSON: d > 0
            # means late current, the opposite sign of the skew.
            "current_channel_delay_us": (
                -round(skew_us, 3) if skew_us is not None else None
            ),
        },
    }


def print_diagnostic_report(metrics: dict, output_dir: Path | None = None) -> None:
    """ESP: Imprime en consola un reporte metrológico formateado.
    ENG: Prints a formatted report on the console.
    """
    print("\n" + "=" * 70)
    print("        REPORTE METROLÓGICO DE SEÑALES SIMULTÁNEAS (DUAL ADC)")
    print("=" * 70)
    print(f"Total muestras adquiridas : {metrics['total_samples']:,} por canal")
    print(f"Frecuencia estimada       : {metrics['estimated_frequency_hz']:.2f} Hz")
    print(f"Forma de onda declarada   : {metrics.get('waveform', 'n/a')}")
    print("-" * 70)
    
    ch0 = metrics["ch0_raw"]
    ch1 = metrics["ch1_raw"]
    print(f"{'Métrica':<25} | {'CH0 (V / ADC1)':<20} | {'CH1 (I / ADC2)':<20}")
    print("-" * 70)
    print(f"{'Rango crudo (cuentas)':<25} | {ch0['min']} .. {ch0['max']:<13} | {ch1['min']} .. {ch1['max']}")
    print(f"{'Pico a pico (cuentas)':<25} | {ch0['peak_to_peak']:<20} | {ch1['peak_to_peak']}")
    print(f"{'Media cruda (cuentas)':<25} | {ch0['mean']:<20} | {ch1['mean']}")
    print(f"{'Tensión ADC media':<25} | {ch0['v_adc_mean']:.4f} V{'':<13} | {ch1['v_adc_mean']:.4f} V")
    print(f"{'Tensión ADC pico a pico':<25} | {ch0['v_adc_ptp']:.4f} V{'':<13} | {ch1['v_adc_ptp']:.4f} V")
    print("-" * 70)
    
    cmp = metrics["comparison"]
    print("ANÁLISIS DE SIMULTANEIDAD E IDENTIDAD:")
    print(f"  * Correlación de Pearson (r) : {cmp['pearson_correlation']:.6f}")
    if cmp.get("phase_diff_deg") is not None:
        print(f"  * Desfase angular (Delta-phi): {cmp['phase_diff_deg']:+.4f} deg")
    if cmp.get("temporal_skew_us") is not None:
        print(f"  * Skew temporal (Delta-t)    : {cmp['temporal_skew_us']:+.3f} us")
    if cmp.get("current_channel_delay_us") is not None:
        print(
            "  * Retardo a cargar           : current_channel_delay_us = "
            f"{cmp['current_channel_delay_us']:+.1f} us (phase_delay_us del JSON)"
        )
    print(f"  * RMS de diferencia (CH0-CH1): {cmp['rms_diff_volts_adc']:.5f} V (ADC)")
    print(f"  * Máxima diferencia puntual  : {cmp['max_abs_diff_raw_counts']} cuentas LSB")
    print("=" * 70)

    # ESP: Evaluación de criterios
    # ENG: Evaluation of the criteria
    corr = cmp["pearson_correlation"]
    if corr > 0.999:
        print(">>> CRITERIO DE IDENTIDAD: EXCELENTE (r > 0.999). Ambos canales siguen la misma señal.")
    elif corr > 0.95:
        print(">>> CRITERIO DE IDENTIDAD: BUENO (r > 0.95).")
    elif -0.1 < corr < 0.1:
        print(">>> AVISO: Señales no correlacionadas o sin señal conectada (ruido puro).")

    skew = cmp.get("temporal_skew_us")
    if skew is not None:
        if abs(skew) < 2.0:
            print(f">>> CRITERIO DE SKEW DUAL ADC: APROBADO (|Delta-t| = {abs(skew):.3f} us < 2.0 us). Apertura síncrona.")
        else:
            print(f">>> AVISO SKEW: Se observa un desfase de {skew:+.3f} us.")
    print("=" * 70 + "\n")


def acquire(args) -> int:
    """ESP: Ejecuta la sesión de captura por UART y almacena los resultados.
    ENG: Runs the UART capture session and saves the results.
    """
    if serial is None or StreamDecoder is None:
        print("Error: Se requiere 'pyserial' y el módulo 'adc_viewer.protocol'.", file=sys.stderr)
        return 1

    port = args.port or find_default_port()
    baud = args.baud
    duration = args.seconds
    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    timestamp_str = datetime.now().strftime("%Y%m%d_%H%M%S")
    tag_prefix = f"_{args.tag}" if args.tag else ""
    base_name = f"capture_{args.waveform}{tag_prefix}_{timestamp_str}"
    samples_csv_path = output_dir / f"{base_name}_samples.csv"
    power_csv_path = output_dir / f"{base_name}_power.csv"
    summary_json_path = output_dir / f"{base_name}_summary.json"

    print("=" * 70)
    print("           POWER METER — ADQUISICIÓN DE SEÑALES SIMULTÁNEAS")
    print("=" * 70)
    print(f"Puerto serie        : {port} @ {baud} bps")
    print(f"Duración solicitada : {duration:.1f} s")
    print(f"Forma de onda       : {args.waveform}")
    print(f"Carpeta de salida   : {output_dir.resolve()}")
    print("-" * 70)

    try:
        uart = open_port(port, baud)
    except Exception as exc:
        print(f"Error al abrir {port}: {exc}", file=sys.stderr)
        return 1

    decoder = StreamDecoder()
    uart.reset_input_buffer()

    ch0_all: list[int] = []
    ch1_all: list[int] = []
    power_frames: list[dict] = []
    tally = FrameTally()

    t_start = time.monotonic()
    t_end = t_start + duration

    print("Adquiriendo datos de la placa...")
    try:
        while time.monotonic() < t_end:
            chunk = uart.read(READ_SIZE)
            if not chunk:
                continue
            frames = decoder.feed(chunk)
            for frame in frames:
                tally.add(frame)
                if isinstance(frame, SampleFrame):
                    # ESP: Desempaquetar muestras de 2 canales
                    # ENG: Unpack the samples of 2 channels
                    ch0 = frame.samples[0::2]
                    ch1 = frame.samples[1::2]
                    ch0_all.extend(ch0)
                    ch1_all.extend(ch1)
                    
                    # ESP: Progreso en consola cada 0.5s aprox
                    # ENG: Progress on the console about every 0.5 s
                    elapsed = time.monotonic() - t_start
                    pct = min(100.0, (elapsed / duration) * 100.0)
                    print(
                        f"\r  Progreso: [{pct:5.1f}%] {elapsed:.1f}s / {duration:.1f}s "
                        f"| Bloques: {tally.sample_blocks} | Muestras: {len(ch0_all):,} | Gaps: {tally.sequence_gaps}",
                        end="",
                        flush=True,
                    )
                elif isinstance(frame, PowerMeasurementFrame):
                    data = asdict(frame)
                    data["voltage_range_id"] = frame.voltage_range_id
                    power_frames.append(data)
    except KeyboardInterrupt:
        print("\nCaptura interrumpida por el usuario.")
    finally:
        uart.close()

    total_time = time.monotonic() - t_start
    print(f"\nCaptura completada en {total_time:.2f} s.")

    if not ch0_all:
        print("Error: No se recibieron muestras válidas de ADC.", file=sys.stderr)
        return 1

    # ESP: Guardar CSV de muestras crudas
    # ENG: Save the CSV of raw samples
    print(f"Guardando {len(ch0_all):,} muestras en {samples_csv_path.name}...")
    with open(samples_csv_path, "w", encoding="utf-8") as f:
        f.write("sample_idx,time_s,ch0_raw,ch1_raw,ch0_v_adc,ch1_v_adc,diff_raw\n")
        dt = 1.0 / 10000.0
        for i, (c0, c1) in enumerate(zip(ch0_all, ch1_all)):
            t_s = i * dt
            v0 = c0 * (ADC_VREF / ADC_MAX_CODE)
            v1 = c1 * (ADC_VREF / ADC_MAX_CODE)
            f.write(f"{i},{t_s:.6f},{c0},{c1},{v0:.5f},{v1:.5f},{c0 - c1}\n")

    # ESP: Guardar CSV de potencias
    # ENG: Save the CSV of powers
    if power_frames:
        print(f"Guardando {len(power_frames)} tramas de potencia en {power_csv_path.name}...")
        with open(power_csv_path, "w", encoding="utf-8") as f:
            headers = [
                "sequence", "timestamp_us", "voltage_rms_v", "current_rms_a",
                "voltage_ac_rms_v", "current_ac_rms_a", "voltage_dc_v", "current_dc_a",
                "frequency_hz", "active_power_w", "apparent_power_va", "power_factor",
                "voltage_thd", "current_thd", "flags", "voltage_range_id",
                "fundamental_reactive_power_var", "nonactive_power_var", "distortion_power_var"
            ]
            f.write(",".join(headers) + "\n")
            for p in power_frames:
                row = [str(p.get(h, "")) for h in headers]
                f.write(",".join(row) + "\n")

    # ESP: Analizar y guardar resumen JSON
    # ENG: Analyse and save the JSON summary
    metrics = analyze_dataset(ch0_all, ch1_all, 10000.0, args.waveform)
    metrics["capture_info"] = {
        "timestamp": timestamp_str,
        "port": port,
        "baud": baud,
        "duration_real_s": round(total_time, 3),
        "total_blocks": tally.sample_blocks,
        "sequence_gaps": tally.sequence_gaps,
        "lost_frames": tally.lost_frames,
        "decoder_errors": decoder.errors,
        "power_frames_count": len(power_frames),
    }
    if tally.last_status is not None:
        # ESP: Contadores de pérdidas del firmware y tiempo de process_adc_block.
        # ENG: Loss counters of the firmware and time of process_adc_block.
        metrics["firmware_status"] = asdict(tally.last_status)
    if power_frames:
        last_p = power_frames[-1]
        metrics["latest_power_measurement"] = {
            "v_rms": last_p["voltage_rms_v"],
            "i_rms": last_p["current_rms_a"],
            "v_dc": last_p["voltage_dc_v"],
            "hz": last_p["frequency_hz"],
            "p_w": last_p["active_power_w"],
            "flags_hex": f"0x{last_p['flags']:08X}",
            "voltage_range_id": last_p["voltage_range_id"],
        }

    with open(summary_json_path, "w", encoding="utf-8") as f:
        json.dump(metrics, f, indent=2, ensure_ascii=False)

    print_diagnostic_report(metrics, output_dir)
    print(f"Archivos guardados en: {output_dir.resolve()}/")
    print(f"  - Muestras crudas : {samples_csv_path.name}")
    if power_frames:
        print(f"  - Mediciones pot. : {power_csv_path.name}")
    print(f"  - Resumen JSON    : {summary_json_path.name}\n")
    return 0


def analyze_file(csv_path_str: str) -> int:
    """ESP: Lee un CSV de muestras previamente capturado y emite el reporte diagnóstico.
    ENG: Reads a CSV of saved samples and prints the diagnostic report.
    """
    path = Path(csv_path_str)
    if not path.is_file():
        print(f"Error: No existe el archivo {path}", file=sys.stderr)
        return 1

    ch0_raw = []
    ch1_raw = []
    print(f"Cargando {path}...")
    with open(path, "r", encoding="utf-8") as f:
        header = f.readline()
        for line in f:
            parts = line.strip().split(",")
            if len(parts) >= 4:
                ch0_raw.append(int(parts[2]))
                ch1_raw.append(int(parts[3]))

    metrics = analyze_dataset(ch0_raw, ch1_raw, 10000.0, "csv_reloaded")
    print_diagnostic_report(metrics)
    return 0


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        try:
            sys.stdout.reconfigure(encoding="utf-8", errors="replace")
            sys.stderr.reconfigure(encoding="utf-8", errors="replace")
        except Exception:
            pass
    parser = argparse.ArgumentParser(
        description="Herramienta de adquisición y análisis de señales simultáneas (Power Meter)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("--port", help="Puerto serie (ej. COM6 o /dev/ttyACM0). Auto-detectado si se omite.")
    parser.add_argument("--baud", type=int, default=921600, help="Baudrate UART (default: 921600)")
    parser.add_argument("--seconds", type=float, default=5.0, help="Duración de la captura en segundos (default: 5.0)")
    parser.add_argument(
        "--waveform",
        default="sine",
        choices=["sine", "square", "triangle", "dc", "other"],
        help="Forma de onda inyectada (sine, square, triangle, dc, other; default: sine)",
    )
    parser.add_argument("--tag", default="", help="Etiqueta opcional para el nombre del archivo (ej. test_skew)")
    parser.add_argument(
        "--output-dir",
        default="software/captures",
        help="Directorio de guardado (default: software/captures)",
    )
    parser.add_argument("--analyze", help="Analiza un archivo CSV de muestras previamente capturado y sale")

    args = parser.parse_args()

    if args.analyze:
        return analyze_file(args.analyze)
    return acquire(args)


if __name__ == "__main__":
    sys.exit(main())
