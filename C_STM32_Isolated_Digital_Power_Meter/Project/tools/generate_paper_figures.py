#!/usr/bin/env python3
"""Genera figuras vectoriales IEEE para docs/paper/power_meter_paper.tex.

Produce:
  - docs/paper/figures/fig01_arquitectura_general.pdf
  - docs/paper/figures/fig03_pipeline_firmware.pdf
  - docs/paper/figures/fig05_simultaneidad_dual_adc.pdf
  - docs/paper/figures/fig06_tiempos_ejecucion_cpu.pdf
  - docs/paper/figures/fig07_calibracion_tension_residuales.pdf
  - docs/paper/figures/fig08_calibracion_corriente_residuales.pdf
  - docs/paper/figures/fig09_compensacion_fase_fluke.pdf

Uso:
  python tools/generate_paper_figures.py
  python tools/generate_paper_figures.py --preview-dir <carpeta_png>
  python tools/generate_paper_figures.py --lang en   # rótulos en inglés -> figures/en/

--- English ---
Generates the IEEE vector figures of the paper. Use --lang en for English labels
(output in docs/paper/figures/en/) and --preview-dir for 300 dpi PNG previews.
Figure 5 needs the raw capture in software/captures/ and is skipped without it.
"""

import argparse
import json
import re
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.text as mtext
import matplotlib.ticker as mticker
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch, Patch
import numpy as np
import openpyxl


REPO_ROOT = Path(__file__).resolve().parent.parent
FIGURES_DIR = REPO_ROOT / "docs" / "paper" / "figures"
CALIBRATION_XLSX = (
    REPO_ROOT
    / "docs"
    / "calibration"
    / "planillas"
    / "planilla-calibracion-vatimetro-fluke-435II.xlsx"
)
CAPTURE_CSV = (
    REPO_ROOT
    / "software"
    / "captures"
    / "capture_sine_banco_50hz_20261019_180855_samples.csv"
)
CAPTURE_SUMMARY = (
    REPO_ROOT
    / "software"
    / "captures"
    / "capture_sine_banco_50hz_20261019_180855_summary.json"
)


# Idioma de los rótulos: "es" o "en". // Label language: "es" or "en".
LANG = "es"

# Traducción de los rótulos de las figuras. // Translation of the figure labels.
LABELS_EN = {
    "Frente Analógico Aislado (AFE R01)": "Isolated Analog Front End (AFE R01)",
    "Dominio HOT (GND1)": "HOT domain (GND1)",
    "Dominio COLD (GND2)": "COLD domain (GND2)",
    "Barrera galvánica": "Galvanic barrier",
    "Red / generador\n4 esc. act. (≤100 V)\n(30–100 Hz)": "Mains / generator\n4 ranges (≤100 V)\n(30–100 Hz)",
    "Pinza corriente\nYHDC SCT013-100\n(100 A / 1 V)": "Current clamp\nYHDC SCT013-100\n(100 A / 1 V)",
    "Divisor V (J18)\n(4 act., R15 DNP)\n+ OP77": "V divider (J18)\n(4 act., R15 DNP)\n+ OP77",
    "Doble IL300\n(óptico +\nOP77)": "Double IL300\n(optical +\nOP77)",
    "Offset +1,65 V\ny LPF 4,95 kHz\n(etapa U7)": "Offset +1.65 V\nLPF 4.95 kHz\n(stage U7)",
    "Acondic. I (etapa U11)\nOffset +1,65 V + LPF\n(fc ≈ 4,95 kHz)": "I condit. (stage U11)\nOffset +1.65 V + LPF\n(fc ≈ 4.95 kHz)",
    "2× URA2415YMD (±15 V aisl.)\n+ LM7805 / AMS1117-3.3": "2× URA2415YMD (isol. ±15 V)\n+ LM7805 / AMS1117-3.3",
    "DMA2_S0 32 bits\nCola 3 bloques\n+ TIM5 (1 MHz)": "DMA2_S0 32 bits\n3-block queue\n+ TIM5 (1 MHz)",
    "Motor DSP (CMSIS-DSP, ventana coherente)\nRMS, f, IEEE 1459 (P, S, Q1, N, FP1), FP, D\nTHD V/I y armónicos h2–h15 (RFFT 2048)": "DSP engine (CMSIS-DSP, coherent window)\nRMS, f, IEEE 1459 (P, S, Q1, N, PF1), PF, D\nV/I THD and harmonics h2–h15 (RFFT 2048)",
    "Selector 5 rangos\nGPIO pull-up\n(D2, D4–D7)": "5-range selector\nGPIO pull-up\n(D2, D4–D7)",
    "Registro Cal. v2\n+ FIR 63 taps\n(100 V / 220 V)": "Cal. record v2\n+ 63-tap FIR\n(100 V / 220 V)",
    "Display TFT ILI9341\n240×320, 3 páginas\n(≤ 3000 px / etapa)": "ILI9341 TFT display\n240×320, 3 pages\n(≤ 3000 px / stage)",
    "Pulsador externo\nNA/NC (PB8/PB9)\nDetección de fallas": "External button\nNO/NC (PB8/PB9)\nFault detection",
    "Visor PC (PyQt6)\nuart_adc_viewer\nOsciloscopio + IEEE 1459": "PC viewer (PyQt6)\nuart_adc_viewer\nOscilloscope + IEEE 1459",
    "Señal aislada → J19": "Isolated signal → J19",
    "Sondeo": "Polling",
    "CONTEXTO HARDWARE / ISR (Prioridad máxima)": "HARDWARE / ISR CONTEXT (Highest priority)",
    "TIM2_TRGO (10 kHz exactos, Ts = 100 µs)": "TIM2_TRGO (exactly 10 kHz, Ts = 100 µs)",
    "DMA2_Stream0 circular (pri. MUY ALTA, 128 pares / 12,8 ms)": "Circular DMA2_Stream0 (VERY HIGH pri., 128 pairs / 12.8 ms)",
    "ISR Half/Full: captura TIM5 (1 MHz) y marca hueco (>100 µs)": "Half/Full ISR: captures TIM5 (1 MHz), marks gaps (>100 µs)",
    "Cola fija de 3 bloques estables\n(128 pares V/I + timestamp TIM5 + bandera gap_before)": "Fixed queue of 3 stable blocks\n(128 V/I pairs + TIM5 timestamp + gap_before flag)",
    "BUCLE PRINCIPAL": "MAIN LOOP",
    "No bloqueante (DWT->CYCCNT)": "Non-blocking (DWT->CYCCNT)",
    "measurement_window\n(reinicio exacto en gap_before + clipping muestra a muestra)": "measurement_window\n(exact restart at gap_before + sample-by-sample clipping)",
    "signal_processor (CMSIS-DSP)\nCal. v2 + FIR 63 taps + ventana coherente + RFFT 2048\nRMS, f, IEEE 1459 (P, S, Q1, N, FP1), FP, D, THD, h2–h15": "signal_processor (CMSIS-DSP)\nCal. v2 + 63-tap FIR + coherent window + RFFT 2048\nRMS, f, IEEE 1459 (P, S, Q1, N, PF1), PF, D, THD, h2–h15",
    "Telemetría USART2\nDMA1_Stream6 (doble búfer)\nCOBS + CRC-16, 921,6 kbaud\nSAMPLES / POWER v2 / STATUS": "USART2 telemetry\nDMA1_Stream6 (double buffer)\nCOBS + CRC-16, 921.6 kbaud\nSAMPLES / POWER v2 / STATUS",
    "TFT ILI9341 + Botón\nSPI1 DMA2_S3 (pri. BAJA)\n≤ 3000 px/etapa, 1 barra/ciclo\nSondeo NA/NC (PB8/PB9)": "ILI9341 TFT + button\nSPI1 DMA2_S3 (LOW pri.)\n≤ 3000 px/stage, 1 bar/cycle\nNO/NC polling (PB8/PB9)",
    "Tensión ADC [V]": "ADC voltage [V]",
    "Tiempo [ms]": "Time [ms]",
    "Período de bloque\n(12,80 ms)": "Block period\n(12.80 ms)",
    "Margen sin FIR:\n0,93 ms": "Margin, no FIR:\n0.93 ms",
    "Tiempo de ejecución por bloque [ms]": "Execution time per block [ms]",
    "Bloque intermedio\n(sin FIR)": "Intermediate block\n(without FIR)",
    "Bloque intermedio\n(con FIR activo)": "Intermediate block\n(with FIR active)",
    "Cierre de ventana\n(50 Hz, sin FIR)": "End of window\n(50 Hz, without FIR)",
    "Cierre 50 Hz + FIR\n63 taps (medido, 30 min)": "End 50 Hz + 63-tap\nFIR (measured, 30 min)",
    "Medido sin FIR (19/11)": "Measured, no FIR (Nov. 19)",
    "Medido c/FIR activo (0 overruns)": "Measured, FIR active (0 overruns)",
    "Release (-Os), 84 MHz. Cola de 3 bloques (≤38,4 ms): 0 overruns en 144 121 bloques.": "Release (-Os), 84 MHz. 3-block queue (≤38.4 ms): 0 overruns in 144 121 blocks.",
    "$V_{\\mathrm{captura}}$ nominal [$\\mathrm{V}_{\\mathrm{rms}}$]": "Nominal $V_{\\mathrm{capture}}$ [$\\mathrm{V}_{\\mathrm{rms}}$]",
    "$V_{\\mathrm{ref}}$ patrón [$\\mathrm{V}_{\\mathrm{rms}}$]": "Reference $V_{\\mathrm{ref}}$ [$\\mathrm{V}_{\\mathrm{rms}}$]",
    "Punto de calibración por escala": "Calibration point per range",
    "Tope lineal ADC ≈ 8,6 A": "ADC linear limit ≈ 8.6 A",
    "$V_{\\mathrm{pin,ac}}$ en PA1 [$\\mathrm{V}_{\\mathrm{rms}}$]": "$V_{\\mathrm{pin,ac}}$ at PA1 [$\\mathrm{V}_{\\mathrm{rms}}$]",
    "Ajuste OLS": "OLS fit",
    "Mediciones P1–P6 (n = 18)": "Measurements P1–P6 (n = 18)",
    "Corriente patrón $I_{\\mathrm{ref}}$ [$\\mathrm{A}_{\\mathrm{rms}}$]": "Reference current $I_{\\mathrm{ref}}$ [$\\mathrm{A}_{\\mathrm{rms}}$]",
    "Banda ±1,0 %": "±1.0 % band",
    "Límite |En| = 1": "Limit |En| = 1",
    "(a) Error normalizado $|E_n|$ (criterio $\\leq 1{,}0$)": "(a) Normalized error $|E_n|$ (criterion $\\leq 1.0$)",
    "Amoladora R1 (100 V)": "Grinder R1 (100 V)",
    "Amoladora R2 (100 V)": "Grinder R2 (100 V)",
    "Bomba vacío (100 V)": "Vacuum pump (100 V)",
    "Cap. 10 V R1 (sin comp.)": "Cap. 10 V R1 (no comp.)",
    "Cap. 10 V R2 (sin comp.)": "Cap. 10 V R2 (no comp.)",
    "Cap. 10 V R3 (sin comp.)": "Cap. 10 V R3 (no comp.)",
    "$|E_n(\\mathrm{FP})|$ 100 V comp.": "$|E_n(\\mathrm{PF})|$ 100 V comp.",
    "$|E_n(\\mathrm{FP})|$ 10 V sin comp.": "$|E_n(\\mathrm{PF})|$ 10 V no comp.",
    "(b) Desvío $e_{\\mathrm{FP}} = \\mathrm{FP}_{\\mathrm{vat}} - \\mathrm{FP}_{\\mathrm{ref}}$ ($\\pm U_{\\mathrm{comb}}$)": "(b) Deviation $e_{\\mathrm{PF}} = \\mathrm{PF}_{\\mathrm{meter}} - \\mathrm{PF}_{\\mathrm{ref}}$ ($\\pm U_{\\mathrm{comb}}$)",
    "Amol.\nR1": "Grinder\nR1",
    "Amol.\nR2": "Grinder\nR2",
    "Bomba\nvacío": "Vac.\npump",
    "$e_{\\mathrm{FP}}$ [adim.]": "$e_{\\mathrm{PF}}$ [–]",
    "Meta ±0,010": "Goal ±0.010",
    "10 V sin comp.": "10 V no comp.",
}


def translate_label(text):
    """Traduce un rótulo y usa punto decimal. // Translates a label, with decimal points."""
    text = LABELS_EN.get(text, text)
    text = re.sub(r"(?<=\d)(?:\{,\}|,)(?=\d)", ".", text)
    return text.replace("máx |", "max |")


def localize(fig):
    """Pasa la figura al inglés si LANG es "en". // Switches the figure to English if LANG is "en"."""
    if LANG != "en":
        return
    for ax in fig.axes:
        for axis in (ax.xaxis, ax.yaxis):
            names = [tick.get_text() for tick in axis.get_ticklabels()]
            if any(name in LABELS_EN for name in names):
                axis.set_ticklabels([translate_label(name) for name in names])
    for item in fig.findobj(mtext.Text):
        item.set_text(translate_label(item.get_text()))


def comma_formatter(decimals=1):
    """ESP: Formatea etiquetas numéricas de ejes usando coma decimal.
    ENG: Formats the numeric axis labels with a decimal comma.
    """
    fmt = f"{{:.{decimals}f}}"
    return mticker.FuncFormatter(
        lambda val, _pos: ("0" if abs(val) < 1e-12 else fmt.format(val)).replace(
            ".", "." if LANG == "en" else ","
        )
    )


def configure_ieee_style():
    """ESP: Configura tipografía y trazos vectoriales compatibles con IEEEtran.
    ENG: Sets fonts and vector lines compatible with IEEEtran.
    """
    plt.rcParams.update(
        {
            "pdf.fonttype": 42,
            "ps.fonttype": 42,
            "font.family": "sans-serif",
            "font.sans-serif": ["DejaVu Sans", "Arial", "Helvetica"],
            "font.size": 8.0,
            "axes.titlesize": 8.5,
            "axes.labelsize": 8.0,
            "xtick.labelsize": 7.5,
            "ytick.labelsize": 7.5,
            "legend.fontsize": 7.2,
            "axes.linewidth": 0.7,
            "xtick.major.width": 0.65,
            "ytick.major.width": 0.65,
            "axes.spines.top": False,
            "axes.spines.right": False,
        }
    )


def find_clean_sine_window(ch0_raw, window_samples=400):
    """ESP: Ubica una ventana continua de 40 ms sin saltos de secuencia UART.
    ENG: Finds a continuous 40 ms window without UART sequence jumps.
    """
    diffs = np.abs(np.diff(ch0_raw))
    breaks = np.where(diffs > 90)[0]
    starts = np.concatenate(([0], breaks + 1))
    ends = np.concatenate((breaks + 1, [len(ch0_raw)]))
    best_idx = int(np.argmax(ends - starts))
    seg_start = int(starts[best_idx])
    seg_end = int(ends[best_idx])
    if seg_end - seg_start < window_samples:
        raise RuntimeError(
            f"Tramo continuo insuficiente ({seg_end - seg_start} < {window_samples})"
        )

    mean_raw = float(np.mean(ch0_raw[seg_start:seg_end]))
    sub = ch0_raw[seg_start : seg_end - window_samples]
    sub_next = ch0_raw[seg_start + 1 : seg_end - window_samples + 1]
    crossings = np.where((sub < mean_raw) & (sub_next >= mean_raw))[0]
    start = seg_start + (int(crossings[0]) if len(crossings) else 0)
    return start, start + window_samples


def generate_fig05(out_pdf, preview_png=None):
    """ESP: Genera fig05_simultaneidad_dual_adc a partir de la captura Etapa 1.
    ENG: Generates fig05_simultaneidad_dual_adc from the Stage 1 capture.
    """
    data = np.genfromtxt(CAPTURE_CSV, delimiter=",", names=True)
    with CAPTURE_SUMMARY.open("r", encoding="utf-8") as fh:
        summary = json.load(fh)

    ch0_raw = data["ch0_raw"]
    w0, w1 = find_clean_sine_window(ch0_raw, window_samples=400)
    fs_hz = float(summary["sample_rate_nominal_hz"])
    t_ms = np.arange(w1 - w0, dtype=float) * (1000.0 / fs_hz)

    ch0_v = data["ch0_v_adc"][w0:w1]
    ch1_v = data["ch1_v_adc"][w0:w1]
    diff_lsb = data["diff_raw"][w0:w1]
    sigma_win = float(np.std(diff_lsb))

    comp = summary["comparison"]
    r_val = f"{comp['pearson_correlation']:.6f}".replace(".", ",")
    dphi = f"{comp['phase_diff_deg']:+.4f}".replace(".", ",")
    dt_ns = round(comp["temporal_skew_us"] * 1000.0)

    fig, (ax_v, ax_d) = plt.subplots(
        2,
        1,
        figsize=(3.5, 2.95),
        sharex=True,
        gridspec_kw={"height_ratios": [1.55, 1.05], "hspace": 0.14},
    )

    ax_v.axhline(1.65, color="#888888", linestyle=":", linewidth=0.75, zorder=1)
    ax_v.plot(
        t_ms,
        ch0_v,
        color="#0072B2",
        linewidth=1.5,
        label="CH0: PA0 / ADC1",
        zorder=2,
    )
    ax_v.plot(
        t_ms,
        ch1_v,
        color="#D55E00",
        linewidth=1.05,
        dashes=(3.5, 2.0),
        label="CH1: PA1 / ADC2",
        zorder=3,
    )
    ax_v.set_ylim(0.55, 2.95)
    ax_v.set_yticks([0.6, 1.1, 1.65, 2.2, 2.7])
    ax_v.yaxis.set_major_formatter(comma_formatter(2))
    ax_v.set_ylabel("Tensión ADC [V]")
    ax_v.grid(True, linestyle=":", linewidth=0.5, alpha=0.45)
    ax_v.legend(
        loc="lower center",
        bbox_to_anchor=(0.5, 1.01),
        ncol=2,
        frameon=False,
        handlelength=2.1,
        columnspacing=1.2,
    )

    ax_d.axhspan(-sigma_win, sigma_win, color="#009E73", alpha=0.14, zorder=1)
    ax_d.axhline(0.0, color="#666666", linestyle="--", linewidth=0.75, zorder=2)
    ax_d.plot(t_ms, diff_lsb, color="#009E73", linewidth=0.85, zorder=3)
    ax_d.set_ylim(-10.5, 14.8)
    ax_d.set_yticks([-8, -4, 0, 4, 8])
    ax_d.set_xlim(0.0, 40.0)
    ax_d.set_xticks(np.arange(0, 41, 5))
    ax_d.set_xlabel("Tiempo [ms]")
    ax_d.set_ylabel("CH0 − CH1 [LSB]")
    ax_d.grid(True, linestyle=":", linewidth=0.5, alpha=0.45)

    n_fmt = f"{int(summary['total_samples']):,}".replace(",", " ")
    metrics_txt = (
        f"{n_fmt} pares: r = {r_val}  |  "
        f"Δφ = {dphi}°  |  Δt = +{dt_ns} ns"
    )
    ax_d.text(
        0.5,
        0.96,
        metrics_txt,
        transform=ax_d.transAxes,
        ha="center",
        va="top",
        fontsize=6.5,
        color="#222222",
        bbox={
            "boxstyle": "round,pad=0.22",
            "facecolor": "white",
            "edgecolor": "#CCCCCC",
            "linewidth": 0.55,
            "alpha": 0.94,
        },
        zorder=5,
    )

    fig.subplots_adjust(left=0.17, right=0.97, top=0.90, bottom=0.14)
    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def generate_fig06(out_pdf, preview_png=None):
    """ESP: Genera fig06_tiempos_ejecucion_cpu desde mediciones DWT->CYCCNT (Release).
    ENG: Generates fig06_tiempos_ejecucion_cpu from DWT->CYCCNT measurements (Release).
    """
    labels = [
        "Bloque intermedio\n(sin FIR)",
        "Bloque intermedio\n(con FIR activo)",
        "Cierre de ventana\n(50 Hz, sin FIR)",
        "Cierre 50 Hz + FIR\n63 taps (medido, 30 min)",
    ]
    measured_ms = np.array([1.573, 3.419, 11.870, 14.488])
    colors = ["#4C72B0", "#3B82A6", "#1F4E79", "#D55E00"]
    edgecolors = ["#163656", "#163656", "#163656", "#8C2D04"]

    period_ms = 12.80

    fig, ax = plt.subplots(figsize=(3.5, 2.7))
    y_pos = np.arange(len(labels))
    bar_h = 0.54

    # ESP: Barras medidas por DWT->CYCCNT
    # ENG: Bars measured by DWT->CYCCNT
    ax.barh(
        y_pos,
        measured_ms,
        height=bar_h,
        color=colors,
        edgecolor=edgecolors,
        linewidth=0.5,
        zorder=3,
    )

    # ESP: Línea de presupuesto del período de bloque
    # ENG: Budget line of the block period
    ax.axvline(
        period_ms,
        color="#C44E52",
        linestyle="--",
        linewidth=1.15,
        zorder=5,
    )
    ax.text(
        period_ms + 0.25,
        0.15,
        "Período de bloque\n(12,80 ms)",
        color="#C44E52",
        fontsize=6.8,
        fontweight="bold",
        va="center",
        ha="left",
        zorder=6,
    )

    # ESP: Valores numéricos claros
    # ENG: Clear numeric values
    ax.text(
        measured_ms[0] + 0.25,
        y_pos[0],
        "1,57 ms",
        va="center",
        ha="left",
        fontsize=7.0,
        color="#222222",
    )
    ax.text(
        measured_ms[1] + 0.25,
        y_pos[1],
        "1,69–3,42 ms",
        va="center",
        ha="left",
        fontsize=7.0,
        color="#222222",
    )
    ax.text(
        measured_ms[2] - 0.35,
        y_pos[2],
        "11,87 ms",
        va="center",
        ha="right",
        fontsize=7.0,
        fontweight="bold",
        color="white",
        zorder=6,
    )
    ax.text(
        measured_ms[3] + 0.25,
        y_pos[3],
        "14,15–14,49 ms",
        va="center",
        ha="left",
        fontsize=6.8,
        fontweight="bold",
        color="#8C2D04",
    )

    # ESP: Anotación del margen medido sin FIR (0,93 ms) entre barra 3 y 12,80 ms
    # ENG: Note of the margin measured without FIR (0.93 ms) between bar 3 and 12.80 ms
    ax.annotate(
        "Margen sin FIR:\n0,93 ms",
        xy=(12.34, y_pos[2] - 0.16),
        xytext=(13.45, 1.38),
        fontsize=6.6,
        color="#1F4E79",
        fontweight="bold",
        ha="left",
        va="center",
        arrowprops={
            "arrowstyle": "->",
            "color": "#1F4E79",
            "lw": 0.85,
            "connectionstyle": "arc3,rad=-0.18",
        },
        zorder=6,
    )

    ax.set_yticks(y_pos)
    ax.set_yticklabels(labels)
    ax.invert_yaxis()
    ax.set_xlim(0.0, 21.0)
    ax.set_xticks(np.arange(0, 21, 2))
    ax.xaxis.set_major_formatter(comma_formatter(0))
    ax.set_xlabel("Tiempo de ejecución por bloque [ms]")
    ax.grid(True, axis="x", linestyle=":", linewidth=0.5, alpha=0.45, zorder=0)

    legend_handles = [
        Patch(
            facecolor="#1F4E79",
            edgecolor="#163656",
            linewidth=0.4,
            label="Medido sin FIR (19/11)",
        ),
        Patch(
            facecolor="#D55E00",
            edgecolor="#8C2D04",
            linewidth=0.5,
            label="Medido c/FIR activo (0 overruns)",
        ),
    ]
    ax.legend(
        handles=legend_handles,
        loc="lower center",
        bbox_to_anchor=(0.45, 1.02),
        ncol=2,
        frameon=False,
        handlelength=1.4,
        columnspacing=0.9,
        fontsize=6.7,
    )

    fig.text(
        0.55,
        0.01,
        "Release (-Os), 84 MHz. Cola de 3 bloques (≤38,4 ms): 0 overruns en 144 121 bloques.",
        ha="center",
        va="bottom",
        fontsize=6.0,
        color="#555555",
    )

    fig.subplots_adjust(left=0.35, right=0.98, top=0.86, bottom=0.22)
    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def draw_box(
    ax,
    x,
    y,
    w,
    h,
    text,
    facecolor="#FFFFFF",
    edgecolor="#1F4E79",
    linewidth=0.8,
    linestyle="-",
    fontsize=6.4,
    fontweight="normal",
    textcolor="#111111",
    pad=0.3,
    zorder=3,
):
    """ESP: Dibuja un bloque rectangular redondeado con texto centrado.
    ENG: Draws a rounded block with centred text.
    """
    box = FancyBboxPatch(
        (x, y),
        w,
        h,
        boxstyle=f"round,pad={pad},rounding_size=0.9",
        facecolor=facecolor,
        edgecolor=edgecolor,
        linewidth=linewidth,
        linestyle=linestyle,
        zorder=zorder,
    )
    ax.add_patch(box)
    ax.text(
        x + w / 2.0,
        y + h / 2.0,
        text,
        ha="center",
        va="center",
        fontsize=fontsize,
        fontweight=fontweight,
        color=textcolor,
        linespacing=1.18,
        zorder=zorder + 1,
    )
    return box


def draw_arrow(
    ax,
    start,
    end,
    color="#333333",
    linewidth=0.85,
    connectionstyle="arc3,rad=0.0",
    zorder=4,
):
    """ESP: Dibuja una flecha direccional limpia entre dos coordenadas.
    ENG: Draws a clean arrow between two coordinates.
    """
    arr = FancyArrowPatch(
        start,
        end,
        arrowstyle="-|>,head_length=3.2,head_width=2.0",
        color=color,
        linewidth=linewidth,
        connectionstyle=connectionstyle,
        zorder=zorder,
    )
    ax.add_patch(arr)
    return arr


def generate_fig01(out_pdf, preview_png=None):
    """ESP: Genera fig01_arquitectura_general (2 columnas IEEE: 7,16 in).
    ENG: Generates fig01_arquitectura_general (2 IEEE columns: 7.16 in).
    """
    fig = plt.figure(figsize=(7.16, 3.45))
    ax = fig.add_axes([0.005, 0.01, 0.99, 0.98])
    ax.set_xlim(0.0, 100.0)
    ax.set_ylim(0.0, 52.0)
    ax.axis("off")

    # ESP: Contenedores de subsistemas principales
    # ENG: Containers of the main subsystems
    afe_zone = FancyBboxPatch(
        (16.2, 1.8),
        32.2,
        48.2,
        boxstyle="round,pad=0.3,rounding_size=1.2",
        facecolor="#FBF9F6",
        edgecolor="#8C6D46",
        linewidth=0.85,
        zorder=1,
    )
    ax.add_patch(afe_zone)
    ax.text(
        32.3,
        48.1,
        "Frente Analógico Aislado (AFE R01)",
        ha="center",
        va="center",
        fontsize=6.7,
        fontweight="bold",
        color="#5C4326",
        zorder=2,
    )

    mcu_zone = FancyBboxPatch(
        (52.4, 1.8),
        27.4,
        48.2,
        boxstyle="round,pad=0.3,rounding_size=1.2",
        facecolor="#F4F8FC",
        edgecolor="#1F4E79",
        linewidth=0.85,
        zorder=1,
    )
    ax.add_patch(mcu_zone)
    ax.text(
        66.1,
        48.1,
        "STM32F446RE (NUCLEO, 84 MHz HSE)",
        ha="center",
        va="center",
        fontsize=6.0,
        fontweight="bold",
        color="#1F4E79",
        zorder=2,
    )

    # ESP: Barrera galvánica dentro de AFE R01
    # ENG: Galvanic barrier inside AFE R01
    ax.plot(
        [32.1, 32.1],
        [2.6, 46.2],
        color="#C44E52",
        linestyle="--",
        linewidth=1.1,
        zorder=2,
    )
    ax.text(
        24.1,
        45.2,
        "Dominio HOT (GND1)",
        ha="center",
        va="center",
        fontsize=5.8,
        fontweight="bold",
        color="#9E2A2B",
    )
    ax.text(
        40.2,
        45.2,
        "Dominio COLD (GND2)",
        ha="center",
        va="center",
        fontsize=5.8,
        fontweight="bold",
        color="#1F4E79",
    )
    ax.text(
        32.1,
        30.6,
        "Barrera galvánica",
        ha="center",
        va="center",
        fontsize=5.5,
        fontweight="bold",
        color="#C44E52",
        bbox={
            "boxstyle": "round,pad=0.18",
            "facecolor": "#FDF2F2",
            "edgecolor": "#C44E52",
            "linewidth": 0.5,
        },
        zorder=5,
    )

    # ESP: Zona 1: Entradas / Sensores
    # ENG: Zone 1: Inputs / Sensors
    draw_box(
        ax,
        0.8,
        33.8,
        12.4,
        9.0,
        "Red / generador\n4 esc. act. (≤100 V)\n(30–100 Hz)",
        facecolor="#FFF4E6",
        edgecolor="#B86B11",
        fontsize=5.7,
        fontweight="bold",
    )
    draw_box(
        ax,
        0.8,
        18.2,
        12.4,
        9.0,
        "Pinza corriente\nYHDC SCT013-100\n(100 A / 1 V)",
        facecolor="#FFF4E6",
        edgecolor="#B86B11",
        fontsize=5.8,
        fontweight="bold",
    )

    # ESP: Zona 2: Cadena V, Cadena I y Fuentes aisladas en AFE R01
    # ENG: Zone 2: V chain, I chain and isolated supplies in AFE R01
    draw_box(
        ax,
        17.1,
        33.8,
        8.6,
        9.0,
        "Divisor V (J18)\n(4 act., R15 DNP)\n+ OP77",
        facecolor="#FFFFFF",
        edgecolor="#9E2A2B",
        fontsize=5.4,
    )
    draw_box(
        ax,
        27.5,
        33.8,
        9.2,
        9.0,
        "Doble IL300\n(óptico +\nOP77)",
        facecolor="#FFF0F0",
        edgecolor="#C44E52",
        linewidth=0.9,
        fontsize=5.7,
        fontweight="bold",
        zorder=4,
    )
    draw_box(
        ax,
        38.5,
        33.8,
        8.9,
        9.0,
        "Offset +1,65 V\ny LPF 4,95 kHz\n(etapa U7)",
        facecolor="#FFFFFF",
        edgecolor="#1F4E79",
        fontsize=5.5,
    )
    draw_box(
        ax,
        34.6,
        18.2,
        12.8,
        9.0,
        "Acondic. I (etapa U11)\nOffset +1,65 V + LPF\n(fc ≈ 4,95 kHz)",
        facecolor="#FFFFFF",
        edgecolor="#1F4E79",
        fontsize=5.6,
    )
    draw_box(
        ax,
        19.0,
        3.8,
        26.5,
        8.2,
        "2× URA2415YMD (±15 V aisl.)\n+ LM7805 / AMS1117-3.3",
        facecolor="#F2F4F7",
        edgecolor="#555555",
        fontsize=5.6,
        zorder=4,
    )

    # ESP: Zona 3: NUCLEO-F446RE
    # ENG: Zone 3: NUCLEO-F446RE
    draw_box(
        ax,
        53.5,
        33.8,
        11.8,
        9.0,
        "Dual ADC1+ADC2\n12 bits, 10 kS/s\n(TIM2_TRGO)",
        facecolor="#FFFFFF",
        edgecolor="#0072B2",
        fontsize=5.7,
        fontweight="bold",
    )
    draw_box(
        ax,
        67.1,
        33.8,
        11.6,
        9.0,
        "DMA2_S0 32 bits\nCola 3 bloques\n+ TIM5 (1 MHz)",
        facecolor="#FFFFFF",
        edgecolor="#0072B2",
        fontsize=5.7,
    )
    draw_box(
        ax,
        53.5,
        17.6,
        25.2,
        10.2,
        "Motor DSP (CMSIS-DSP, ventana coherente)\n"
        "RMS, f, IEEE 1459 (P, S, Q1, N, FP1), FP, D\n"
        "THD V/I y armónicos h2–h15 (RFFT 2048)",
        facecolor="#E8F1FA",
        edgecolor="#1F4E79",
        linewidth=0.9,
        fontsize=5.0,
        fontweight="bold",
    )
    draw_box(
        ax,
        53.5,
        3.8,
        11.2,
        8.2,
        "Selector 5 rangos\nGPIO pull-up\n(D2, D4–D7)",
        facecolor="#FFFFFF",
        edgecolor="#4C72B0",
        fontsize=5.6,
    )
    draw_box(
        ax,
        66.5,
        3.8,
        12.2,
        8.2,
        "Registro Cal. v2\n+ FIR 63 taps\n(100 V / 220 V)",
        facecolor="#FFFFFF",
        edgecolor="#4C72B0",
        fontsize=5.6,
    )

    # ESP: Zona 4: Interfaz local y PC
    # ENG: Zone 4: Local interface and PC
    draw_box(
        ax,
        85.2,
        33.8,
        14.0,
        9.0,
        "Display TFT ILI9341\n240×320, 3 páginas\n(≤ 3000 px / etapa)",
        facecolor="#EEF7F2",
        edgecolor="#009E73",
        fontsize=5.6,
        fontweight="bold",
    )
    draw_box(
        ax,
        85.2,
        18.6,
        14.0,
        8.2,
        "Pulsador externo\nNA/NC (PB8/PB9)\nDetección de fallas",
        facecolor="#EEF7F2",
        edgecolor="#009E73",
        fontsize=5.6,
    )
    draw_box(
        ax,
        85.2,
        3.8,
        14.0,
        8.8,
        "Visor PC (PyQt6)\nuart_adc_viewer\nOsciloscopio + IEEE 1459",
        facecolor="#EEF7F2",
        edgecolor="#009E73",
        fontsize=5.4,
        fontweight="bold",
    )

    # ESP: Flechas de flujo de señal y control
    # ENG: Signal and control flow arrows
    draw_arrow(ax, (13.2, 38.3), (17.1, 38.3), color="#9E2A2B")
    draw_arrow(ax, (25.7, 38.3), (27.5, 38.3), color="#9E2A2B")
    draw_arrow(ax, (36.7, 38.3), (38.5, 38.3), color="#1F4E79")

    # ESP: Corriente: pinza aislada directo a J19 en COLD
    # ENG: Current: isolated clamp straight to J19 on the COLD side
    draw_arrow(ax, (13.2, 22.7), (34.6, 22.7), color="#1F4E79")
    ax.text(
        22.5,
        24.0,
        "Señal aislada → J19",
        ha="center",
        va="bottom",
        fontsize=5.5,
        color="#1F4E79",
        bbox={"boxstyle": "round,pad=0.12", "facecolor": "#FBF9F6", "edgecolor": "none"},
        zorder=5,
    )

    # ESP: Salidas analógicas PA0 y PA1 hacia Dual ADC
    # ENG: PA0 and PA1 analog outputs to the dual ADC
    draw_arrow(ax, (47.4, 38.3), (53.5, 38.3), color="#1F4E79")
    ax.text(50.4, 39.4, "PA0", ha="center", va="bottom", fontsize=5.6, fontweight="bold", color="#1F4E79")

    ax.plot([47.4, 50.2, 50.2], [22.7, 22.7, 35.8], color="#1F4E79", lw=0.85, zorder=4)
    draw_arrow(ax, (50.2, 35.8), (53.5, 35.8), color="#1F4E79")
    ax.text(50.4, 21.0, "PA1", ha="center", va="top", fontsize=5.6, fontweight="bold", color="#1F4E79")

    # ESP: Flujo interno en MCU
    # ENG: Internal flow in the MCU
    draw_arrow(ax, (65.3, 38.3), (67.1, 38.3), color="#0072B2")
    draw_arrow(ax, (72.9, 33.8), (72.9, 27.8), color="#0072B2")
    draw_arrow(ax, (64.7, 7.9), (66.5, 7.9), color="#4C72B0")
    draw_arrow(ax, (72.6, 12.0), (72.6, 17.6), color="#4C72B0")

    # ESP: Salidas hacia TFT, entrada desde pulsador y salida UART a PC (pasillo x=79.8..85.2)
    # ENG: Outputs to the TFT, input from the button and UART output to the PC (corridor
    # x=79.8..85.2)
    ax.plot([78.7, 81.2, 81.2], [25.6, 25.6, 38.3], color="#009E73", lw=0.85, zorder=4)
    draw_arrow(ax, (81.2, 38.3), (85.2, 38.3), color="#009E73")
    ax.text(
        82.2,
        32.5,
        "SPI1\nDMA",
        ha="center",
        va="center",
        fontsize=5.1,
        fontweight="bold",
        color="#007A59",
        bbox={"boxstyle": "round,pad=0.14", "facecolor": "white", "edgecolor": "none"},
        zorder=5,
    )

    draw_arrow(ax, (85.2, 22.7), (78.7, 22.7), color="#007A59")
    ax.text(
        82.2,
        24.0,
        "Sondeo",
        ha="center",
        va="bottom",
        fontsize=5.1,
        color="#007A59",
        bbox={"boxstyle": "round,pad=0.1", "facecolor": "white", "edgecolor": "none"},
        zorder=5,
    )

    ax.plot([78.7, 81.2, 81.2], [19.8, 19.8, 8.2], color="#009E73", lw=0.85, zorder=4)
    draw_arrow(ax, (81.2, 8.2), (85.2, 8.2), color="#009E73")
    ax.text(
        82.2,
        14.2,
        "USART2\n921,6k",
        ha="center",
        va="center",
        fontsize=5.0,
        fontweight="bold",
        color="#007A59",
        bbox={"boxstyle": "round,pad=0.14", "facecolor": "white", "edgecolor": "none"},
        zorder=5,
    )

    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def generate_fig03(out_pdf, preview_png=None):
    """ESP: Genera fig03_pipeline_firmware (1 columna IEEE: 3,5 in).
    ENG: Generates fig03_pipeline_firmware (1 IEEE column: 3.5 in).
    """
    fig = plt.figure(figsize=(3.5, 4.35))
    ax = fig.add_axes([0.01, 0.01, 0.98, 0.98])
    ax.set_xlim(0.0, 100.0)
    ax.set_ylim(0.0, 124.0)
    ax.axis("off")

    # ESP: 1. Contenedor Contexto Hardware / ISR
    # ENG: 1. Hardware / ISR context container
    isr_zone = FancyBboxPatch(
        (3.0, 69.5),
        94.0,
        52.0,
        boxstyle="round,pad=0.3,rounding_size=1.4",
        facecolor="#FDF4F4",
        edgecolor="#C44E52",
        linewidth=0.9,
        linestyle="--",
        zorder=1,
    )
    ax.add_patch(isr_zone)
    ax.text(
        50.0,
        118.8,
        "CONTEXTO HARDWARE / ISR (Prioridad máxima)",
        ha="center",
        va="center",
        fontsize=6.4,
        fontweight="bold",
        color="#9E2A2B",
        zorder=2,
    )

    draw_box(
        ax,
        8.0,
        106.8,
        84.0,
        8.4,
        "TIM2_TRGO (10 kHz exactos, Ts = 100 µs)",
        facecolor="#FFFFFF",
        edgecolor="#C44E52",
        fontsize=6.3,
        fontweight="bold",
    )
    draw_box(
        ax,
        8.0,
        94.8,
        84.0,
        8.4,
        "Dual ADC1+ADC2 (REGSIMULT → ADC_CDR 32 bits)",
        facecolor="#FFFFFF",
        edgecolor="#C44E52",
        fontsize=6.2,
    )
    draw_box(
        ax,
        8.0,
        82.8,
        84.0,
        8.4,
        "DMA2_Stream0 circular (pri. MUY ALTA, 128 pares / 12,8 ms)",
        facecolor="#FFFFFF",
        edgecolor="#C44E52",
        fontsize=6.1,
    )
    draw_box(
        ax,
        8.0,
        71.3,
        84.0,
        8.0,
        "ISR Half/Full: captura TIM5 (1 MHz) y marca hueco (>100 µs)",
        facecolor="#FFF0F0",
        edgecolor="#C44E52",
        fontsize=6.0,
        fontweight="bold",
    )

    draw_arrow(ax, (50.0, 106.8), (50.0, 103.2), color="#9E2A2B")
    draw_arrow(ax, (50.0, 94.8), (50.0, 91.2), color="#9E2A2B")
    draw_arrow(ax, (50.0, 82.8), (50.0, 79.3), color="#9E2A2B")

    # ESP: 2. Frontera desacoplada: Cola de 3 bloques
    # ENG: 2. Decoupled boundary: queue of 3 blocks
    draw_arrow(ax, (50.0, 71.3), (50.0, 64.2), color="#333333", linewidth=1.0)
    draw_box(
        ax,
        6.0,
        55.0,
        88.0,
        9.2,
        "Cola fija de 3 bloques estables\n"
        "(128 pares V/I + timestamp TIM5 + bandera gap_before)",
        facecolor="#E8F1FA",
        edgecolor="#1F4E79",
        linewidth=1.1,
        fontsize=6.2,
        fontweight="bold",
        textcolor="#123456",
        zorder=4,
    )

    # ESP: 3. Contenedor Bucle Principal
    # ENG: 3. Main loop container
    main_zone = FancyBboxPatch(
        (3.0, 2.0),
        94.0,
        48.5,
        boxstyle="round,pad=0.3,rounding_size=1.4",
        facecolor="#F4F8FC",
        edgecolor="#1F4E79",
        linewidth=0.9,
        zorder=1,
    )
    ax.add_patch(main_zone)
    ax.text(
        6.0,
        48.0,
        "BUCLE PRINCIPAL",
        ha="left",
        va="center",
        fontsize=6.2,
        fontweight="bold",
        color="#1F4E79",
        zorder=2,
    )
    ax.text(
        94.0,
        48.0,
        "No bloqueante (DWT->CYCCNT)",
        ha="right",
        va="center",
        fontsize=6.0,
        fontweight="bold",
        color="#1F4E79",
        zorder=2,
    )

    draw_arrow(ax, (50.0, 55.0), (50.0, 44.8), color="#1F4E79", linewidth=1.0)
    draw_box(
        ax,
        7.5,
        36.0,
        85.0,
        8.8,
        "measurement_window\n"
        "(reinicio exacto en gap_before + clipping muestra a muestra)",
        facecolor="#FFFFFF",
        edgecolor="#0072B2",
        fontsize=6.1,
    )
    draw_arrow(ax, (50.0, 36.0), (50.0, 32.6), color="#1F4E79")
    draw_box(
        ax,
        7.5,
        20.6,
        85.0,
        12.0,
        "signal_processor (CMSIS-DSP)\n"
        "Cal. v2 + FIR 63 taps + ventana coherente + RFFT 2048\n"
        "RMS, f, IEEE 1459 (P, S, Q1, N, FP1), FP, D, THD, h2–h15",
        facecolor="#E8F1FA",
        edgecolor="#1F4E79",
        linewidth=0.9,
        fontsize=5.65,
        fontweight="bold",
    )

    # ESP: Bifurcación inferior: Telemetría y Display + Botón
    # ENG: Lower branch: telemetry and display + button
    draw_arrow(ax, (31.0, 20.6), (27.0, 16.2), color="#0072B2")
    draw_arrow(ax, (69.0, 20.6), (73.0, 16.2), color="#009E73")

    draw_box(
        ax,
        5.5,
        3.6,
        42.5,
        12.6,
        "Telemetría USART2\n"
        "DMA1_Stream6 (doble búfer)\n"
        "COBS + CRC-16, 921,6 kbaud\n"
        "SAMPLES / POWER v2 / STATUS",
        facecolor="#FFFFFF",
        edgecolor="#0072B2",
        fontsize=5.7,
    )
    draw_box(
        ax,
        52.0,
        3.6,
        42.5,
        12.6,
        "TFT ILI9341 + Botón\n"
        "SPI1 DMA2_S3 (pri. BAJA)\n"
        "≤ 3000 px/etapa, 1 barra/ciclo\n"
        "Sondeo NA/NC (PB8/PB9)",
        facecolor="#EEF7F2",
        edgecolor="#009E73",
        fontsize=5.7,
    )

    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def _load_voltage_calibration_rows():
    """ESP: Lee la hoja 'Tensión' de la planilla consolidada (filas P1..P4).
    ENG: Reads the 'Tensión' (voltage) sheet of the consolidated spreadsheet (rows P1..P4).
    """
    wb = openpyxl.load_workbook(CALIBRATION_XLSX, data_only=True)
    ws = wb["Tensión"]
    rows = []
    for row_idx in range(14, ws.max_row + 1):
        scale = ws.cell(row_idx, 1).value
        point = ws.cell(row_idx, 2).value
        v_ref = ws.cell(row_idx, 7).value
        v_cap = ws.cell(row_idx, 9).value
        if scale is None or point in (None, "P0"):
            continue
        if v_ref is None or v_cap is None:
            continue
        rows.append((row_idx, str(scale), str(point), float(v_ref), float(v_cap)))
    return rows


def generate_fig07(out_pdf, preview_png=None):
    """ESP: Genera fig07_calibracion_tension_residuales desde la planilla 30/11/2026.
    ENG: Generates fig07_calibracion_tension_residuales from the 30/11/2026 spreadsheet.
    """
    rows = _load_voltage_calibration_rows()
    scale_specs = [
        ("0,1 V", "0,1 V (UT-61E)", "#0072B2", "o", -0.15),
        ("1 V", "1 V (UT-61E)", "#E69F00", "s", -0.05),
        ("10 V", "10 V (UT-61E/Fluke)", "#009E73", "^", 0.05),
        ("100 V", "100 V (Fluke)", "#CC79A7", "D", 0.15),
    ]
    point_x = {"P1": 1.0, "P2": 2.0, "P3": 3.0, "P4": 4.0}

    fig, (ax_t, ax_r) = plt.subplots(
        2,
        1,
        figsize=(3.5, 3.45),
        gridspec_kw={"height_ratios": [1.35, 1.0], "hspace": 0.34},
    )

    # ESP: Línea de identidad y = x (ganancia nominal 1,00 sin desvío as-built)
    # ENG: Identity line y = x (nominal gain 1.00 without as-built deviation)
    x_id = np.logspace(-2.35, 1.9, 100)
    ax_t.plot(
        x_id,
        x_id,
        color="#777777",
        linestyle=":",
        linewidth=0.85,
        label="Nominal (y = x)",
        zorder=1,
    )

    outlier_pt = None
    stats_100v = None

    for scale_key, label_txt, color, marker, dx in scale_specs:
        all_scale = [r for r in rows if r[1] == scale_key]
        clean = [r for r in all_scale if not (scale_key == "0,1 V" and r[0] == 25)]
        if scale_key == "0,1 V":
            outliers = [r for r in all_scale if r[0] == 25]
            if outliers:
                outlier_pt = outliers[0]

        x_cap = np.array([r[4] for r in clean], dtype=float)
        y_ref = np.array([r[3] for r in clean], dtype=float)
        slope, intercept = np.polyfit(x_cap, y_ref, 1)
        y_hat = slope * x_cap + intercept
        rel_err = (y_hat - y_ref) / y_ref * 100.0
        ss_res = float(np.sum((y_hat - y_ref) ** 2))
        ss_tot = float(np.sum((y_ref - np.mean(y_ref)) ** 2))
        r2 = 1.0 - ss_res / ss_tot

        if scale_key == "100 V":
            stats_100v = (float(np.max(np.abs(rel_err))), r2)

        x_line = np.linspace(float(np.min(x_cap)) * 0.92, float(np.max(x_cap)) * 1.08, 40)
        y_line = slope * x_line + intercept
        ax_t.plot(x_line, y_line, color=color, linewidth=1.0, zorder=2)
        ax_t.scatter(
            x_cap,
            y_ref,
            color=color,
            marker=marker,
            s=16,
            edgecolors="white",
            linewidths=0.35,
            label=label_txt,
            zorder=4,
        )

        # ESP: Residuales agrupados por punto P1..P4 con leve desplazamiento horizontal
        # ENG: Residuals grouped by point P1..P4 with a small horizontal shift
        x_pts = np.array([point_x[r[2]] + dx for r in clean], dtype=float)
        ax_r.scatter(
            x_pts,
            rel_err,
            color=color,
            marker=marker,
            s=14,
            edgecolors="white",
            linewidths=0.3,
            zorder=4,
        )

    if outlier_pt is not None:
        ax_t.scatter(
            [outlier_pt[4]],
            [outlier_pt[3]],
            facecolors="none",
            edgecolors="#0072B2",
            marker="o",
            s=26,
            linewidths=0.9,
            zorder=5,
        )
        ax_t.annotate(
            "R25 excl.",
            xy=(outlier_pt[4], outlier_pt[3]),
            xytext=(outlier_pt[4] * 1.85, outlier_pt[3] * 0.52),
            fontsize=5.8,
            color="#0072B2",
            arrowprops={"arrowstyle": "->", "color": "#0072B2", "lw": 0.65},
            zorder=5,
        )

    ax_t.set_xscale("log")
    ax_t.set_yscale("log")
    ax_t.set_xlim(5e-3, 1e2)
    ax_t.set_ylim(5e-3, 1.3e2)
    ax_t.set_xlabel(r"$V_{\mathrm{captura}}$ nominal [$\mathrm{V}_{\mathrm{rms}}$]")
    ax_t.set_ylabel(r"$V_{\mathrm{ref}}$ patrón [$\mathrm{V}_{\mathrm{rms}}$]")
    ax_t.grid(True, which="major", linestyle=":", linewidth=0.5, alpha=0.45)
    ax_t.legend(
        loc="upper left",
        frameon=True,
        facecolor="white",
        edgecolor="#DDDDDD",
        framealpha=0.92,
        fontsize=6.1,
        handlelength=1.4,
        borderpad=0.3,
        labelspacing=0.22,
    )

    # ESP: Panel inferior: residuales relativos [%]
    # ENG: Lower panel: relative residuals [%]
    ax_r.axhspan(-0.5, 0.5, color="#009E73", alpha=0.14, zorder=1)
    ax_r.axhline(0.0, color="#666666", linestyle="-", linewidth=0.65, zorder=2)
    ax_r.axhline(0.5, color="#009E73", linestyle="--", linewidth=0.75, zorder=2)
    ax_r.axhline(-0.5, color="#009E73", linestyle="--", linewidth=0.75, zorder=2)

    ax_r.set_xlim(0.55, 4.45)
    ax_r.set_xticks([1.0, 2.0, 3.0, 4.0])
    ax_r.set_xticklabels(["P1 (25 %)", "P2 (50 %)", "P3 (75 %)", "P4 (100 %)"])
    ax_r.set_ylim(-2.1, 2.55)
    ax_r.set_yticks([-2.0, -1.0, 0.0, 1.0, 2.0])
    ax_r.yaxis.set_major_formatter(comma_formatter(1))
    ax_r.set_xlabel("Punto de calibración por escala")
    ax_r.set_ylabel("Residual [%]")
    ax_r.grid(True, axis="y", linestyle=":", linewidth=0.5, alpha=0.45)

    if stats_100v is not None:
        max_100, r2_100 = stats_100v
        info_txt = (
            f"100 V: máx |e| = {max_100:.2f} %, "
            f"R² = {r2_100:.6f}"
        ).replace(".", ",")
        ax_r.text(
            0.98,
            0.95,
            info_txt,
            transform=ax_r.transAxes,
            ha="right",
            va="top",
            fontsize=6.1,
            color="#222222",
            bbox={
                "boxstyle": "round,pad=0.2",
                "facecolor": "white",
                "edgecolor": "#CCCCCC",
                "linewidth": 0.55,
                "alpha": 0.94,
            },
            zorder=5,
        )

    fig.subplots_adjust(left=0.18, right=0.97, top=0.97, bottom=0.12)
    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def _load_current_calibration_rows():
    """ESP: Lee la hoja 'Corriente' (bloque ×13,5) de la planilla consolidada.
    ENG: Reads the 'Corriente' (current) sheet, ×13.5 block, of the consolidated spreadsheet.
    """
    wb = openpyxl.load_workbook(CALIBRATION_XLSX, data_only=True)
    ws = wb["Corriente"]
    rows = []
    for row_idx in range(12, ws.max_row + 1):
        blk = ws.cell(row_idx, 1).value
        point = ws.cell(row_idx, 2).value
        i_ref = ws.cell(row_idx, 10).value
        v_pin = ws.cell(row_idx, 12).value
        if blk != "×13,5" or point in (None, "P0"):
            continue
        if i_ref is None or v_pin is None:
            continue
        rows.append((str(point), float(i_ref), float(v_pin)))
    return rows


def generate_fig08(out_pdf, preview_png=None):
    """ESP: Genera fig08_calibracion_corriente_residuales desde la planilla 30/11/2026.
    ENG: Generates fig08_calibracion_corriente_residuales from the 30/11/2026 spreadsheet.
    """
    rows = _load_current_calibration_rows()
    i_ref = np.array([r[1] for r in rows], dtype=float)
    v_pin = np.array([r[2] for r in rows], dtype=float)

    slope, intercept = np.polyfit(v_pin, i_ref, 1)
    i_hat = slope * v_pin + intercept
    resid_a = i_hat - i_ref
    rel_err = resid_a / i_ref * 100.0
    max_resid_a = float(np.max(np.abs(resid_a)))
    ss_res = float(np.sum(resid_a ** 2))
    ss_tot = float(np.sum((i_ref - np.mean(i_ref)) ** 2))
    r2 = 1.0 - ss_res / ss_tot

    fig, (ax_t, ax_r) = plt.subplots(
        2,
        1,
        figsize=(3.5, 3.25),
        gridspec_kw={"height_ratios": [1.3, 1.0], "hspace": 0.34},
    )

    v_line = np.linspace(0.0, 1.12, 80)
    ax_t.plot(
        v_line,
        slope * v_line + intercept,
        color="#1F4E79",
        linewidth=1.1,
        label="Ajuste OLS",
        zorder=2,
    )
    ax_t.scatter(
        v_pin,
        i_ref,
        color="#0072B2",
        marker="o",
        s=18,
        edgecolors="white",
        linewidths=0.35,
        label="Mediciones P1–P6 (n = 18)",
        zorder=4,
    )
    ax_t.axhline(8.6, color="#C44E52", linestyle="--", linewidth=0.85, zorder=1)
    ax_t.text(
        0.56,
        8.78,
        "Tope lineal ADC ≈ 8,6 A",
        fontsize=6.0,
        color="#C44E52",
        fontweight="bold",
        va="bottom",
        ha="left",
    )

    fit_txt = (
        f"m = {slope:.3f} A/V\n"
        f"R² = {r2:.5f}\n"
        f"máx |r| = {max_resid_a:.3f} A"
    ).replace(".", ",")
    ax_t.text(
        0.97,
        0.08,
        fit_txt,
        transform=ax_t.transAxes,
        ha="right",
        va="bottom",
        fontsize=6.2,
        color="#222222",
        bbox={
            "boxstyle": "round,pad=0.22",
            "facecolor": "white",
            "edgecolor": "#CCCCCC",
            "linewidth": 0.55,
            "alpha": 0.94,
        },
        zorder=5,
    )

    ax_t.set_xlim(0.0, 1.12)
    ax_t.set_ylim(0.0, 10.1)
    ax_t.xaxis.set_major_formatter(comma_formatter(1))
    ax_t.yaxis.set_major_formatter(comma_formatter(0))
    ax_t.set_xlabel(r"$V_{\mathrm{pin,ac}}$ en PA1 [$\mathrm{V}_{\mathrm{rms}}$]")
    ax_t.set_ylabel(r"$I_{\mathrm{ref}}$ Fluke [$\mathrm{A}_{\mathrm{rms}}$]")
    ax_t.grid(True, linestyle=":", linewidth=0.5, alpha=0.45)
    ax_t.legend(loc="upper left", frameon=False, fontsize=6.3)

    # ESP: Panel inferior: residual relativo vs. I_ref con envolvente de cuantización Fluke (0,1 A)
    # ENG: Lower panel: relative residual vs. I_ref with the Fluke quantization envelope (0.1 A)
    i_grid = np.linspace(0.45, 8.3, 200)
    q_env = (0.05 / i_grid) * 100.0
    ax_r.axhspan(-1.0, 1.0, color="#009E73", alpha=0.14, zorder=1, label="Banda ±1,0 %")
    ax_r.axhline(0.0, color="#666666", linestyle="-", linewidth=0.65, zorder=2)
    ax_r.axhline(1.0, color="#009E73", linestyle="--", linewidth=0.75, zorder=2)
    ax_r.axhline(-1.0, color="#009E73", linestyle="--", linewidth=0.75, zorder=2)
    ax_r.plot(
        i_grid,
        q_env,
        color="#D55E00",
        linestyle=":",
        linewidth=0.9,
        label="±0,05 A Fluke (NF=1)",
        zorder=3,
    )
    ax_r.plot(
        i_grid,
        -q_env,
        color="#D55E00",
        linestyle=":",
        linewidth=0.9,
        zorder=3,
    )
    ax_r.scatter(
        i_ref,
        rel_err,
        color="#0072B2",
        marker="o",
        s=16,
        edgecolors="white",
        linewidths=0.35,
        zorder=4,
    )

    ax_r.set_xlim(0.2, 8.4)
    ax_r.set_ylim(-11.5, 11.8)
    ax_r.set_xticks([0.5, 1.0, 2.0, 4.0, 6.0, 8.0])
    ax_r.xaxis.set_major_formatter(
        mticker.FuncFormatter(
            lambda val, _pos: (("0.5" if LANG == "en" else "0,5") if abs(val - 0.5) < 1e-6 else f"{int(round(val))}")
        )
    )
    ax_r.set_yticks([-10, -5, 0, 5, 10])
    ax_r.yaxis.set_major_formatter(comma_formatter(0))
    ax_r.set_xlabel(r"Corriente patrón $I_{\mathrm{ref}}$ [$\mathrm{A}_{\mathrm{rms}}$]")
    ax_r.set_ylabel("Residual [%]")
    ax_r.grid(True, linestyle=":", linewidth=0.5, alpha=0.45)
    ax_r.legend(loc="lower right", frameon=True, facecolor="white", edgecolor="#DDDDDD", fontsize=6.0)

    fig.subplots_adjust(left=0.18, right=0.97, top=0.97, bottom=0.12)
    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def _load_power_stage_b_rows():
    """ESP: Lee la hoja 'Potencia' (Etapa B) de la planilla consolidada.
    ENG: Reads the 'Potencia' (power) sheet, Stage B, of the consolidated spreadsheet.
    """
    wb = openpyxl.load_workbook(CALIBRATION_XLSX, data_only=True)
    ws = wb["Potencia"]
    rows = []
    for row_idx in range(14, 29):
        scale = ws.cell(row_idx, 1).value
        load = ws.cell(row_idx, 2).value
        rep = ws.cell(row_idx, 3).value
        p_vat = ws.cell(row_idx, 16).value
        if scale is None or load is None or p_vat is None:
            continue
        rows.append(
            {
                "row": row_idx,
                "scale": str(scale).strip(),
                "load": str(load).strip(),
                "rep": int(rep) if rep is not None else 1,
                "e_fp": ws.cell(row_idx, 28).value,
                "en_p": ws.cell(row_idx, 41).value,
                "u_fp_vat": ws.cell(row_idx, 44).value,
                "u_fp_ref": ws.cell(row_idx, 45).value,
                "en_fp": ws.cell(row_idx, 46).value,
            }
        )
    return rows


def generate_fig09(out_pdf, preview_png=None):
    """ESP: Genera fig09_compensacion_fase_fluke desde la hoja 'Potencia' (03/12/2026).
    ENG: Generates fig09_compensacion_fase_fluke from the 'Potencia' sheet (03/12/2026).
    """
    rows = _load_power_stage_b_rows()
    by_row = {r["row"]: r for r in rows}

    # ESP: Etiquetas cortas para tomas con métricas comparables frente al Fluke 435-II
    # ENG: Short labels for readings with metrics comparable to the Fluke 435-II
    case_specs = [
        (14, "Amoladora R1 (100 V)"),
        (15, "Amoladora R2 (100 V)"),
        (17, "Bomba vacío (100 V)"),
        (23, "Cap. 100 V R1 (comp.)"),
        (25, "Cap. 10 V R1 (sin comp.)"),
        (26, "Cap. 10 V R2 (sin comp.)"),
        (27, "Cap. 10 V R3 (sin comp.)"),
    ]

    labels = []
    en_p_vals = []
    en_fp_vals = []
    is_comp = []
    for r_idx, lbl in case_specs:
        r = by_row.get(r_idx)
        if r is None:
            continue
        labels.append(lbl)
        en_p_vals.append(float(r["en_p"]) if r["en_p"] is not None else np.nan)
        en_fp_vals.append(abs(float(r["en_fp"])) if r["en_fp"] is not None else np.nan)
        is_comp.append(r["scale"] == "100 V")

    fig, (ax_en, ax_efp) = plt.subplots(
        2,
        1,
        figsize=(3.5, 3.75),
        gridspec_kw={"height_ratios": [1.22, 1.0], "hspace": 0.42},
    )

    # ESP: Panel (a): Error normalizado |E_n(P)| y |E_n(FP)| frente a criterio |E_n| <= 1
    # ENG: Panel (a): normalized error |E_n(P)| and |E_n(PF)| against |E_n| <= 1
    y = np.arange(len(labels))
    h = 0.34
    ax_en.axvspan(0.0, 1.0, color="#009E73", alpha=0.12, zorder=1)
    ax_en.axvline(1.0, color="#C44E52", linestyle="--", linewidth=1.05, zorder=2)

    for i in range(len(labels)):
        if not np.isnan(en_p_vals[i]):
            ax_en.barh(
                y[i] - h / 2,
                en_p_vals[i],
                height=h,
                color="#1F4E79",
                edgecolor="#12304A",
                linewidth=0.4,
                zorder=3,
                label=r"$|E_n(P)|$" if i == 0 else None,
            )
            ax_en.text(
                en_p_vals[i] + 0.04,
                y[i] - h / 2,
                f"{en_p_vals[i]:.2f}".replace(".", ","),
                va="center",
                ha="left",
                fontsize=6.1,
                color="#1F4E79",
            )
        if not np.isnan(en_fp_vals[i]):
            fp_color = "#009E73" if is_comp[i] else "#D55E00"
            fp_edge = "#00664B" if is_comp[i] else "#8C2D04"
            lbl_fp = (
                r"$|E_n(\mathrm{FP})|$ 100 V comp."
                if i == 0
                else (r"$|E_n(\mathrm{FP})|$ 10 V sin comp." if i == 4 else None)
            )
            ax_en.barh(
                y[i] + h / 2,
                en_fp_vals[i],
                height=h,
                color=fp_color,
                edgecolor=fp_edge,
                linewidth=0.4,
                zorder=3,
                label=lbl_fp,
            )
            ax_en.text(
                en_fp_vals[i] + 0.04,
                y[i] + h / 2,
                f"{en_fp_vals[i]:.2f}".replace(".", ","),
                va="center",
                ha="left",
                fontsize=6.1,
                fontweight="bold" if not is_comp[i] else "normal",
                color=fp_edge,
            )

    ax_en.set_yticks(y)
    ax_en.set_yticklabels(labels, fontsize=6.5)
    ax_en.invert_yaxis()
    ax_en.set_xlim(0.0, 2.5)
    ax_en.set_xticks([0.0, 0.5, 1.0, 1.5, 2.0, 2.5])
    ax_en.xaxis.set_major_formatter(comma_formatter(1))
    ax_en.set_xlabel(r"(a) Error normalizado $|E_n|$ (criterio $\leq 1{,}0$)", fontsize=7.4)
    ax_en.grid(True, axis="x", linestyle=":", linewidth=0.5, alpha=0.45, zorder=0)
    ax_en.text(
        1.03,
        2.95,
        "Límite |En| = 1",
        color="#C44E52",
        fontsize=6.0,
        fontweight="bold",
        va="center",
        ha="left",
    )
    ax_en.legend(
        loc="lower center",
        bbox_to_anchor=(0.35, 1.01),
        ncol=2,
        frameon=False,
        fontsize=5.9,
        handlelength=1.2,
        columnspacing=0.8,
    )

    # ESP: Panel (b): Desvío e_FP = FP_vat - FP_ref con barras de incertidumbre combinada
    # ENG: Panel (b): deviation e_PF = PF_meter - PF_ref with combined uncertainty bars
    efp_cases = [
        (14, "Amol.\nR1"),
        (15, "Amol.\nR2"),
        (17, "Bomba\nvacío"),
        (23, "Cap.\n100 V"),
        (25, "Cap.\n10V R1"),
        (27, "Cap.\n10V R3"),
    ]
    x_pos = np.arange(len(efp_cases))
    ax_efp.axhspan(-0.010, 0.010, color="#009E73", alpha=0.13, zorder=1, label="Meta ±0,010")
    ax_efp.axhline(0.0, color="#666666", linestyle="-", linewidth=0.65, zorder=2)
    ax_efp.axhline(0.010, color="#009E73", linestyle="--", linewidth=0.7, zorder=2)
    ax_efp.axhline(-0.010, color="#009E73", linestyle="--", linewidth=0.7, zorder=2)

    efp_labels = []
    for idx, (r_idx, short_lbl) in enumerate(efp_cases):
        r = by_row[r_idx]
        efp = float(r["e_fp"])
        u_comb = float(np.hypot(float(r["u_fp_vat"]), float(r["u_fp_ref"])))
        comp_flag = r["scale"] == "100 V"
        c = "#0072B2" if comp_flag else "#D55E00"
        m = "o" if comp_flag else "s"
        ax_efp.errorbar(
            x_pos[idx],
            efp,
            yerr=u_comb,
            fmt=m,
            color=c,
            ecolor=c,
            markersize=4.5,
            markeredgecolor="white",
            markeredgewidth=0.4,
            elinewidth=1.0,
            capsize=2.6,
            zorder=4,
            label=("100 V comp. (−42,29 µs)" if idx == 0 else ("10 V sin comp." if idx == 4 else None)),
        )
        y_off = 0.0055 if efp >= 0 else -0.0065
        if idx in (0, 1, 2):
            y_off = 0.0115
        elif idx == 3:
            y_off = -0.022
        elif not comp_flag:
            y_off = 0.022 if idx == 4 else 0.021
        ax_efp.text(
            x_pos[idx],
            efp + y_off,
            f"{efp:+.3f}".replace(".", ","),
            ha="center",
            va="bottom" if y_off > 0 else "top",
            fontsize=5.9,
            color=c,
            fontweight="bold",
        )
        efp_labels.append(short_lbl)

    ax_efp.axvline(3.5, color="#888888", linestyle=":", linewidth=0.8, zorder=2)
    ax_efp.set_xticks(x_pos)
    ax_efp.set_xticklabels(efp_labels, fontsize=6.2)
    ax_efp.set_ylim(-0.068, 0.028)
    ax_efp.set_yticks([-0.06, -0.04, -0.02, 0.0, 0.02])
    ax_efp.yaxis.set_major_formatter(comma_formatter(2))
    ax_efp.set_ylabel(r"$e_{\mathrm{FP}}$ [adim.]", fontsize=7.2)
    ax_efp.set_xlabel(r"(b) Desvío $e_{\mathrm{FP}} = \mathrm{FP}_{\mathrm{vat}} - \mathrm{FP}_{\mathrm{ref}}$ ($\pm U_{\mathrm{comb}}$)", fontsize=7.4)
    ax_efp.grid(True, axis="y", linestyle=":", linewidth=0.5, alpha=0.45, zorder=0)
    ax_efp.legend(
        loc="lower left",
        frameon=True,
        facecolor="white",
        edgecolor="#DDDDDD",
        fontsize=5.7,
        borderpad=0.25,
        labelspacing=0.2,
        handlelength=1.3,
    )

    fig.subplots_adjust(left=0.31, right=0.97, top=0.92, bottom=0.11)
    localize(fig)
    fig.savefig(out_pdf, bbox_inches="tight", pad_inches=0.04)
    if preview_png is not None:
        fig.savefig(preview_png, dpi=300, bbox_inches="tight", pad_inches=0.04)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(
        description="Genera las figuras vectoriales del paper Power Meter."
    )
    parser.add_argument(
        "--preview-dir",
        type=Path,
        default=None,
        help="Carpeta opcional para exportar vistas previas PNG a 300 dpi.",
    )
    parser.add_argument(
        "--lang",
        choices=("es", "en"),
        default="es",
        help="Idioma de los rótulos (label language): es o en.",
    )
    args = parser.parse_args()

    global LANG
    LANG = args.lang
    figures_dir = FIGURES_DIR / "en" if LANG == "en" else FIGURES_DIR

    configure_ieee_style()
    figures_dir.mkdir(parents=True, exist_ok=True)
    if args.preview_dir is not None:
        args.preview_dir.mkdir(parents=True, exist_ok=True)

    jobs = [
        ("fig01_arquitectura_general", generate_fig01),
        ("fig03_pipeline_firmware", generate_fig03),
        ("fig05_simultaneidad_dual_adc", generate_fig05),
        ("fig06_tiempos_ejecucion_cpu", generate_fig06),
        ("fig07_calibracion_tension_residuales", generate_fig07),
        ("fig08_calibracion_corriente_residuales", generate_fig08),
        ("fig09_compensacion_fase_fluke", generate_fig09),
    ]
    for base, fn in jobs:
        # La figura 5 necesita la captura cruda. // Figure 5 needs the raw capture.
        if fn is generate_fig05 and not CAPTURE_CSV.is_file():
            print(f"Omitida (falta la captura / capture not found): {CAPTURE_CSV.name}")
            continue
        out_pdf = figures_dir / f"{base}.pdf"
        out_png = (
            args.preview_dir / f"{base}.png"
            if args.preview_dir is not None
            else None
        )
        fn(out_pdf, out_png)
        print(f"Generado: {out_pdf}")


if __name__ == "__main__":
    main()
