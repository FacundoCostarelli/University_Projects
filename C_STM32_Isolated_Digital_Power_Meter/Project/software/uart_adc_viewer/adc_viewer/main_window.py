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

"""ESP: Interfaz robusta del monitor de adquisición Power Meter.
ENG: Interface of the Power Meter acquisition monitor.
"""

from collections import defaultdict
from copy import deepcopy
from datetime import datetime
import math
import time

import pyqtgraph as pg
import numpy as np
from PyQt6.QtCore import QPointF, Qt, QThread, QTimer
from PyQt6.QtGui import QColor, QCloseEvent, QIcon, QPainter, QPainterPath, QPen, QPixmap
from PyQt6.QtWidgets import (QCheckBox, QComboBox, QDoubleSpinBox, QFrame,
    QApplication, QGridLayout, QHBoxLayout, QLabel, QMainWindow, QPlainTextEdit, QPushButton,
    QSizePolicy, QSpinBox, QVBoxLayout, QWidget)
from serial.tools import list_ports

from .acquisition import AcquisitionState, AcquisitionStats, triggered_window
from .config import (
    ADC_MID_CODE, CURRENT_FULL_SCALE_A, UNIT_FACTORS, VOLTAGE_RANGES,
    VOLTAGE_RANGE_BY_ID, AppConfig,
)
from .protocol import (
    MeasurementFrame, PowerMeasurementFrame, SampleFrame, StatusFrame,
    POWER_FLAG_ADC_DISCONTINUITY, POWER_FLAG_CALIBRATION_IDENTITY,
    POWER_FLAG_CLOCK_HSI_FALLBACK, POWER_FLAG_CURRENT_CLIPPED,
    POWER_FLAG_CURRENT_THD_INVALID, POWER_FLAG_FUNDAMENTAL_INVALID,
    POWER_FLAG_INVALID, POWER_FLAG_PHASE_UNCALIBRATED,
    POWER_FLAG_RANGE_UNSTABLE,
    POWER_FLAG_VOLTAGE_CLIPPED, POWER_FLAG_VOLTAGE_OVER_RANGE,
    POWER_FLAG_VOLTAGE_RANGE_MASK, POWER_FLAG_VOLTAGE_THD_INVALID,
)
from .license_dialog import LicenseDialog
from .ring_buffer import SampleRingBuffer
from .serial_worker import SerialWorker
from .settings_dialog import SettingsDialog

MAX_BUFFER_SAMPLES = 500_000
MAX_TIMESTAMP_ASSOCIATIONS = 4096
SAMPLE_LOG_INTERVAL = 100
TIMESTAMP_MODULUS = 1 << 32
MAX_TIMING_ERROR_PERIODS = 0.5
ALERT_DISPLAY_MS = 5000
VOLTAGE_DANGER_ON_V = 30.0
VOLTAGE_DANGER_OFF_V = 27.0
VOLTAGE_DANGER_HOLD_S = 2.0
POWER_FLAGS_CAUSES_MASK = (
    POWER_FLAG_VOLTAGE_CLIPPED | POWER_FLAG_CURRENT_CLIPPED |
    POWER_FLAG_ADC_DISCONTINUITY | POWER_FLAG_CALIBRATION_IDENTITY |
    POWER_FLAG_PHASE_UNCALIBRATED | POWER_FLAG_VOLTAGE_THD_INVALID |
    POWER_FLAG_CURRENT_THD_INVALID | POWER_FLAG_FUNDAMENTAL_INVALID |
    POWER_FLAG_RANGE_UNSTABLE | POWER_FLAG_CLOCK_HSI_FALLBACK
)
POWER_FLAGS_DEFINED_MASK = (
    POWER_FLAGS_CAUSES_MASK | POWER_FLAG_VOLTAGE_RANGE_MASK |
    POWER_FLAG_VOLTAGE_OVER_RANGE | POWER_FLAG_INVALID
)
STATE_UI = {
    AcquisitionState.DISCONNECTED: ("Desconectado", "#647582", "Sin conexión. Seleccione un puerto para comenzar."),
    AcquisitionState.CONNECTING: ("Conectando", "#1677B8", "Conectando…"),
    AcquisitionState.CONNECTED: ("Conectado", "#1677B8", "Puerto abierto. Esperando datos válidos."),
    AcquisitionState.ACQUIRING: ("Adquiriendo", "#23875D", "Adquiriendo correctamente"),
    AcquisitionState.PAUSED: ("Pausado", "#647582", "Adquisición pausada · La recepción continúa"),
    AcquisitionState.STALE: ("Sin datos", "#D88716", "No se reciben tramas válidas"),
    AcquisitionState.ERROR: ("Error", "#C43D3D", "Error de adquisición"),
}
STATE_BACKGROUND = {
    AcquisitionState.DISCONNECTED: "#E8EDF1", AcquisitionState.CONNECTING: "#E7F2F8",
    AcquisitionState.CONNECTED: "#E7F2F8", AcquisitionState.ACQUIRING: "#E7F4EE",
    AcquisitionState.PAUSED: "#E8EDF1", AcquisitionState.STALE: "#FFF4DE",
    AcquisitionState.ERROR: "#FDECEC",
}


class MainWindow(QMainWindow):
    """ESP: Coordina una única máquina de estados, worker, alarmas y widgets.
    ENG: Coordinates a single state machine, worker, alarms and widgets.
    """

    def __init__(self, config=None):
        super().__init__()
        self.config = config or AppConfig(); self.thread = None; self.worker = None
        self.state = AcquisitionState.DISCONNECTED; self.stats = AcquisitionStats()
        self.buffers = defaultdict(lambda: SampleRingBuffer(MAX_BUFFER_SAMPLES)); self.rates = {}; self.curves = {}
        # ESP: Tiempo reconstruido (us, sin desborde) y corte de curva por muestra: evita unir bloques no contiguos.
        # ENG: Rebuilt time (us, without overflow) and curve cut per sample: it avoids joining
        # non-contiguous blocks.
        self.time_buffers = defaultdict(lambda: SampleRingBuffer(MAX_BUFFER_SAMPLES, np.float64))
        self.break_buffers = defaultdict(lambda: SampleRingBuffer(MAX_BUFFER_SAMPLES, np.bool_))
        self.next_sample_us = {}; self.last_raw_timestamp = None; self.last_unwrapped_us = 0.0
        self.last_valid_at = None; self.connection_open_at = None; self.last_sequence = None; self.last_measurement = None; self.last_status = None
        self.sample_timestamps = {}; self.unmatched_measurements = {}; self.queued_measurement = None
        self.sample_frame_count = 0
        self.manual_disconnect = False; self.reconnect_attempts = 0; self._closing = False; self.compact = None
        self.voltage_danger_active = False; self.voltage_danger_last_active_at = None
        self.logo_pixmap = self._logo(); self.setWindowTitle("Power Meter · Monitor de adquisición"); self.setWindowIcon(QIcon(self.logo_pixmap))
        self.resize(960, 680); self.setMinimumSize(720, 560); self._build_ui(); self._style(); self._apply_config(self.config.values)
        self.alert_timer = QTimer(self); self.alert_timer.setSingleShot(True); self.alert_timer.timeout.connect(self._restore_state_banner)
        self._refresh_ports(); [self._log("WARNING", item) for item in self.config.warnings]
        self.plot_timer = QTimer(self); self.plot_timer.timeout.connect(self._update_plot); self.plot_timer.start(self.config.values["acquisition"]["plot_refresh_ms"])
        self.stale_timer = QTimer(self); self.stale_timer.timeout.connect(self._check_stale); self.stale_timer.start(200)
        self.metric_timer = QTimer(self); self.metric_timer.timeout.connect(self._flush_measurement); self.metric_timer.start(self.config.values["magnitudes"]["card_refresh_ms"])
        self.reconnect_timer = QTimer(self); self.reconnect_timer.setSingleShot(True); self.reconnect_timer.timeout.connect(self._connect)
        self._set_state(AcquisitionState.DISCONNECTED)
        if self.config.values["communication"]["auto_connect"] and self.port_box.currentText():
            QTimer.singleShot(0, self._connect)

    def _build_ui(self):
        root = QWidget(); layout = QVBoxLayout(root); layout.setContentsMargins(20, 16, 20, 16); layout.setSpacing(10)
        layout.addLayout(self._header()); self.banner = QLabel(); self.banner.setObjectName("statusBanner"); layout.addWidget(self.banner)
        self.voltage_danger_banner = QLabel("TENSIÓN PELIGROSA · V RMS AC ≥ 30 V")
        self.voltage_danger_banner.setObjectName("voltageDangerWarning")
        self.voltage_danger_banner.hide(); layout.addWidget(self.voltage_danger_banner)
        self.frozen_label = QLabel(); self.frozen_label.setObjectName("frozenBanner"); self.frozen_label.hide(); layout.addWidget(self.frozen_label)
        layout.addWidget(self._controls()); layout.addLayout(self._metrics()); layout.addWidget(self._plot(), 1)
        self.alert_summary = QLabel("Alertas: ninguna · Recibidos 0 · Perdidos 0 · Corruptos 0"); self.alert_summary.setObjectName("alertSummary"); layout.addWidget(self.alert_summary)
        license_row = QHBoxLayout()
        self.license_notice = QLabel("Visor UART · Licencia GNU GPL-3.0 · Sin garantía · © 2026 Grupo 5 UTN FRBA"); self.license_notice.setObjectName("licenseNotice")
        self.license_button = QPushButton("Licencia y avisos"); self.license_button.setObjectName("licenseButton"); self.license_button.clicked.connect(self._show_license)
        license_row.addWidget(self.license_notice); license_row.addStretch(); license_row.addWidget(self.license_button); layout.addLayout(license_row)
        row = QHBoxLayout(); title = QLabel("MONITOR UART · EVENTOS TÉCNICOS"); title.setObjectName("sectionCaption"); row.addWidget(title); row.addStretch()
        self.toggle_log = QPushButton("Mostrar UART"); self.toggle_log.clicked.connect(self._toggle_monitor); row.addWidget(self.toggle_log)
        clear = QPushButton("Limpiar UART"); clear.clicked.connect(lambda: self.uart_monitor.clear()); row.addWidget(clear); layout.addLayout(row)
        self.uart_monitor = QPlainTextEdit(); self.uart_monitor.setReadOnly(True); self.uart_monitor.setMaximumHeight(150); self.uart_monitor.hide(); layout.addWidget(self.uart_monitor)
        self.setCentralWidget(root); self._responsive(self.width())

    def _header(self):
        row = QHBoxLayout(); logo = QLabel(); logo.setPixmap(self.logo_pixmap.scaledToHeight(48)); logo.setFixedSize(52, 52); row.addWidget(logo)
        names = QVBoxLayout(); title = QLabel("POWER METER"); title.setObjectName("appTitle"); self.subtitle = QLabel("Adquisición y medición eléctrica en tiempo real"); self.subtitle.setObjectName("appSubtitle"); names.addWidget(title); names.addWidget(self.subtitle); row.addLayout(names); row.addStretch()
        self.sample_rate = QLabel("Muestreo: —"); self.sample_rate.setObjectName("sampleRateStatus"); row.addWidget(self.sample_rate)
        settings = QPushButton("⚙  Configuración"); settings.clicked.connect(self._show_settings); row.addWidget(settings)
        self.status_label = QLabel(); self.status_label.setObjectName("connectionStatus"); row.addWidget(self.status_label); return row

    def _controls(self):
        panel = QFrame(); panel.setObjectName("controlPanel"); self.controls_layout = QGridLayout(panel)
        self.port_box = QComboBox(); self.baud_box = QComboBox(); self.baud_box.addItems(["115200", "460800", "921600", "2000000"])
        self.voltage_range_box = QComboBox(); self.voltage_range_box.addItems(list(VOLTAGE_RANGES.keys()))
        self.history_box = QDoubleSpinBox(); self.history_box.setRange(.0002, 60); self.history_box.setDecimals(4); self.history_box.setSuffix(" s")
        self.y_min_box = QDoubleSpinBox(); self.y_min_box.setRange(-1_000_000, 1_000_000); self.y_min_box.setDecimals(2)
        self.y_max_box = QDoubleSpinBox(); self.y_max_box.setRange(-1_000_000, 1_000_000); self.y_max_box.setDecimals(2)
        self.autoscale_box = QCheckBox("Autoescala"); self.autoscale_box.toggled.connect(self._update_y_range)
        self.tare_button = QPushButton("Cero DC"); self.tare_button.clicked.connect(self.tare_dc)
        self.refresh_button = QPushButton("Actualizar puertos"); self.refresh_button.clicked.connect(self._refresh_ports)
        self.pause_button = QPushButton("Pausar"); self.pause_button.setCheckable(True); self.pause_button.toggled.connect(self._toggle_pause)
        self.connect_button = QPushButton("Conectar"); self.connect_button.setObjectName("primaryButton"); self.connect_button.setMinimumWidth(112); self.connect_button.clicked.connect(self._toggle_connection)
        fields = (("Puerto", self.port_box), ("Baud", self.baud_box), ("Rango V", self.voltage_range_box), ("Ventana", self.history_box), ("V mín", self.y_min_box), ("V máx", self.y_max_box)); self.fields = [(QLabel(a), b) for a, b in fields]
        self.voltage_range_box.currentTextChanged.connect(self.set_voltage_range)
        self.y_min_box.valueChanged.connect(self._update_y_range); self.y_max_box.valueChanged.connect(self._update_y_range); return panel

    def _metrics(self):
        self.metrics_layout = QGridLayout(); self.metric_cards = []; self.metric_values = {}
        definitions = (("rms", "TENSIÓN RMS", "V", True), ("current", "CORRIENTE RMS", "A", True), ("dc", "COMPONENTE DC", "V", True), ("frequency", "FRECUENCIA", "Hz", True), ("p", "P ACTIVA", "W", True), ("q", "Q₁ REACTIVA FUNDAMENTAL", "var", True), ("s", "S APARENTE", "VA", True), ("d", "D DISTORSIÓN · N NO ACTIVA", "var", True), ("pf", "FACTOR DE POTENCIA", "", True), ("thd", "THD", "%", True))
        for key, caption, unit, available in definitions:
            card = QFrame(); card.setObjectName("metricCard" if available else "futureCard"); card.setProperty("metricKey", key); box = QVBoxLayout(card); label = QLabel(caption); label.setObjectName("metricCaption"); label.setWordWrap(True); value = QLabel(f"— {unit}" if available else "—"); value.setObjectName("metricValue" if available else "futureValue"); value.setWordWrap(True); box.addWidget(label); box.addWidget(value)
            if not available: note = QLabel("Pendiente de integración"); note.setObjectName("futureNote"); box.addWidget(note)
            card.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Fixed); self.metric_cards.append(card); self.metric_values[key] = value
        self.measurement_status = QLabel("Esperando MSG_POWER_MEASUREMENTS"); self.measurement_status.setObjectName("measurementStatus"); return self.metrics_layout

    def _plot(self):
        self.plot = pg.PlotWidget(); self.plot.setBackground("white"); self.plot.setTitle("OSCILOGRAMA  ·  Tensión / corriente  ·  Trigger: tensión ↑"); self.plot.setLabel("bottom", "Tiempo", "ms"); self.plot.setLabel("left", "Tensión", "V"); self.plot.showAxis("right"); self.plot.setLabel("right", "Corriente", "A"); self.plot.showGrid(x=True, y=True, alpha=.25)
        self.current_view = pg.ViewBox(); plot_item = self.plot.getPlotItem(); plot_item.scene().addItem(self.current_view); plot_item.getAxis("right").linkToView(self.current_view); self.current_view.setXLink(plot_item.vb); plot_item.vb.sigResized.connect(self._sync_current_view); self.legend = self.plot.addLegend(); self._sync_current_view(); return self.plot

    def _sync_current_view(self):
        """ESP: Mantiene superpuestos los ejes de tensión y corriente.
        ENG: Keeps the voltage and current axes overlapped.
        """
        voltage_view = self.plot.getPlotItem().vb
        self.current_view.setGeometry(voltage_view.sceneBoundingRect())
        self.current_view.linkedViewChanged(voltage_view, self.current_view.XAxis)

    @staticmethod
    def _logo():
        pixmap = QPixmap(128, 128); pixmap.fill(Qt.GlobalColor.transparent); painter = QPainter(pixmap); painter.setRenderHint(QPainter.RenderHint.Antialiasing); painter.setBrush(Qt.BrushStyle.NoBrush); painter.setPen(QPen(QColor("#12344D"), 7)); painter.drawEllipse(11, 11, 106, 106)
        for color, start, end in (("#1677B8", 14, 59), ("#D88716", 69, 114)):
            middle = (start + end) / 2; path = QPainterPath(QPointF(start, 64)); path.cubicTo(start + 10, 64, start + 11, 44, middle, 44); path.cubicTo(end - 11, 44, end - 10, 84, end, 84); painter.setPen(QPen(QColor(color), 7, cap=Qt.PenCapStyle.RoundCap)); painter.drawPath(path)
        painter.end(); return pixmap

    def _style(self):
        self.setStyleSheet("""QMainWindow,QWidget{background:#F3F6F8;color:#1B2733;font-family:'DejaVu Sans'} QLabel#appTitle{font-size:22px;font-weight:800;letter-spacing:2px;color:#12344D} QLabel#appSubtitle{color:#617383;font-size:11px} QLabel#connectionStatus,QLabel#sampleRateStatus{border-radius:12px;padding:6px 12px;font-weight:700} QLabel#sampleRateStatus{background:#E7F2F8;color:#125F93;font-family:'DejaVu Sans Mono'} QLabel#statusBanner{border-radius:4px;padding:7px 12px;font-weight:700} QLabel#voltageDangerWarning{background:#FFF1CF;color:#6A3300;border:1px solid #D88716;border-radius:4px;padding:8px 12px;font-weight:800} QLabel#frozenBanner{background:#FFF4DE;color:#80500C;border:1px solid #E9BF78;border-radius:4px;padding:6px 10px;font-family:'DejaVu Sans Mono'} QFrame#controlPanel,QFrame#metricCard,QFrame#futureCard{background:white;border:1px solid #D8E0E6;border-radius:5px} QFrame#futureCard{background:#F8F9FA} QFrame[frozen='true']{background:#F0F2F3} QFrame[warning='true']{border:2px solid #D88716;background:#FFF8EB} QLabel#metricCaption,QLabel#sectionCaption{color:#667987;font-size:10px;font-weight:700;letter-spacing:1px} QLabel#metricValue{font-family:'DejaVu Sans Mono';font-size:20px;font-weight:700;color:#142B3B} QLabel#futureValue,QLabel#futureNote,QLabel#measurementStatus,QLabel#alertSummary,QLabel#licenseNotice{color:#71808A;font-size:10px} QPushButton#licenseButton{padding:2px 8px;font-size:10px;color:#125F93} QPushButton{background:white;border:1px solid #BCC9D2;border-radius:4px;padding:6px 10px} QPushButton#primaryButton{background:#1677B8;border-color:#1677B8;color:white;font-weight:700} QPushButton:checked{background:#FFF1D9;border-color:#D88716;color:#80500C} QPushButton:disabled{background:#E8EDF1;color:#8A98A3} QComboBox,QSpinBox,QDoubleSpinBox{background:white;border:1px solid #BCC9D2;border-radius:4px;padding:4px} QPlainTextEdit{background:#14212B;color:#B8D7C5;border:1px solid #293B48;font-family:'DejaVu Sans Mono'}""")

    def _responsive(self, width):
        compact = width < 900
        if compact == self.compact: return
        self.compact = compact; self.subtitle.setVisible(not compact); self.sample_rate.setVisible(not compact)
        for i, (label, widget) in enumerate(self.fields): row = i // 2 if compact else 0; col = (i % 2) * 2 if compact else i * 2; self.controls_layout.addWidget(label, row, col); self.controls_layout.addWidget(widget, row, col + 1)
        row = 3 if compact else 1; col = 0 if compact else 3; self.controls_layout.addWidget(self.autoscale_box, row, col); self.controls_layout.addWidget(self.tare_button, row, col + 1); self.controls_layout.addWidget(self.refresh_button, row, col + 2, 1, 2); self.controls_layout.addWidget(self.pause_button, row, col + 4); self.controls_layout.addWidget(self.connect_button, row, col + 5, 1, 2)
        columns = 2 if compact else 6
        for i, card in enumerate(self.metric_cards):
            row, column = (i // columns, i % columns) if compact else ((0, i) if i < 4 else (1, i - 4))
            self.metrics_layout.addWidget(card, row, column)
        status_row = (len(self.metric_cards) + columns - 1) // columns if compact else 2
        self.metrics_layout.addWidget(self.measurement_status, status_row, 0, 1, columns)

    def resizeEvent(self, event): super().resizeEvent(event); hasattr(self, "controls_layout") and self._responsive(event.size().width())

    def _set_state(self, state, message=None):
        self.state = state; label, color, default = STATE_UI[state]; background = STATE_BACKGROUND[state]; self.status_label.setText(f"●  {label}"); self.status_label.setStyleSheet(f"background:{background};color:{color}")
        critical = state in (AcquisitionState.DISCONNECTED, AcquisitionState.STALE, AcquisitionState.ERROR)
        if critical: self.alert_timer.stop()
        if critical: self._reset_voltage_danger_warning()
        if critical or not self.alert_timer.isActive(): self._set_banner(message or default, background, color)
        opened = state in (AcquisitionState.CONNECTED, AcquisitionState.ACQUIRING, AcquisitionState.PAUSED, AcquisitionState.STALE); busy = state == AcquisitionState.CONNECTING
        self.port_box.setEnabled(not opened and not busy); self.baud_box.setEnabled(not opened and not busy); self.refresh_button.setEnabled(not opened and not busy); self.pause_button.setEnabled(state in (AcquisitionState.ACQUIRING, AcquisitionState.PAUSED, AcquisitionState.STALE)); self.connect_button.setEnabled(not busy); self.connect_button.setText("Desconectar" if opened else ("Reconectar" if self.last_valid_at else "Conectar")); self._freeze(state in (AcquisitionState.DISCONNECTED, AcquisitionState.STALE, AcquisitionState.ERROR) and self.last_valid_at is not None)
        if state in (AcquisitionState.DISCONNECTED, AcquisitionState.ERROR) and not self.config.values["acquisition"]["preserve_capture"]:
            self._clear_capture()

    def _set_banner(self, message, background, color):
        """ESP: Presenta un mensaje con el estilo uniforme del banner.
        ENG: Shows a message with the common banner style.
        """
        self.banner.setText(message)
        self.banner.setStyleSheet(f"background:{background};color:{color};border-left:4px solid {color};padding:7px 12px")

    def _show_alert(self, message):
        """ESP: Mantiene una advertencia visible aunque sigan llegando muestras.
        ENG: Keeps a warning visible even if samples keep arriving.
        """
        self._set_banner(message, "#FFF4DE", "#80500C")
        self.alert_timer.start(ALERT_DISPLAY_MS)

    def _restore_state_banner(self):
        """ESP: Restaura el mensaje correspondiente al estado vigente.
        ENG: Restores the message of the current state.
        """
        _, color, message = STATE_UI[self.state]
        self._set_banner(message, STATE_BACKGROUND[self.state], color)

    def _freeze(self, frozen):
        self.frozen_label.setVisible(frozen)
        if frozen: self.frozen_label.setText(f"Datos congelados · Última recepción {self.last_valid_at:%H:%M:%S} · Secuencia {self.last_sequence}")
        for card in self.metric_cards: card.setProperty("frozen", frozen); card.style().unpolish(card); card.style().polish(card)
        for curve in self.curves.values(): curve.setOpacity(.35 if frozen else 1)

    def _clear_capture(self):
        for buffer in (*self.buffers.values(), *self.time_buffers.values(), *self.break_buffers.values()): buffer.clear()
        self.next_sample_us.clear(); self.last_raw_timestamp = None; self.last_unwrapped_us = 0.0
        for curve in self.curves.values(): curve.setData([], [])
        self.last_measurement = None; self.queued_measurement = None
        self.sample_frame_count = 0
        self.last_valid_at = None; self.last_sequence = None
        self.sample_timestamps.clear(); self.unmatched_measurements.clear()
        voltage_unit = self.config.values["magnitudes"]["voltage_unit"]
        self.metric_values["rms"].setText(f"— {voltage_unit}")
        for key in ("current", "dc", "p", "q", "s", "d", "pf", "thd"): self.metric_values[key].setText("—")
        self.metric_values["frequency"].setText("— Hz")
        self.measurement_status.setText("Esperando MSG_POWER_MEASUREMENTS")
        self.frozen_label.hide()
        self._reset_voltage_danger_warning()

    def _toggle_connection(self):
        if self.thread: self.manual_disconnect = True; self.worker.stop(); self.connect_button.setEnabled(False); self._log("INFO", "Desconexión solicitada por el operador.")
        else: self._connect()

    def _connect(self):
        port = self.port_box.currentText()
        if not port: self._set_state(AcquisitionState.DISCONNECTED, "No hay un puerto disponible. Actualice la lista."); return
        self.manual_disconnect = False; self.stats.reset_sequence(); self._set_state(AcquisitionState.CONNECTING, f"Conectando con {port}…"); self._log("INFO", f"Intento de conexión: {port} @ {self.baud_box.currentText()} baud.")
        self.thread = QThread(self); self.worker = SerialWorker(port, int(self.baud_box.currentText()), self.config.values["communication"]["read_timeout_s"]); self.worker.moveToThread(self.thread); self.thread.started.connect(self.worker.run); self.worker.block_received.connect(self._append_block); self.worker.raw_received.connect(self._append_raw); self.worker.protocol_error.connect(self._protocol_error); self.worker.opened.connect(self._opened); self.worker.disconnected.connect(self._disconnected); self.worker.failed.connect(self._failed); self.worker.finished.connect(self.thread.quit); self.worker.finished.connect(self.worker.deleteLater); self.thread.finished.connect(self._finished); self.thread.start()

    def _opened(self, port, baud): self.connection_open_at = datetime.now(); self._set_state(AcquisitionState.CONNECTED); self._log("INFO", f"Puerto abierto: {port} @ {baud} baud.")
    def _disconnected(self, summary, detail): self._set_state(AcquisitionState.ERROR, "Microcontrolador desconectado. No se reciben nuevas muestras."); self._log("ERROR", f"Microcontrolador desconectado: {summary}\n{detail}")
    def _failed(self, summary, detail): self._set_state(AcquisitionState.ERROR, "Error inesperado de adquisición. Consulte el monitor UART."); self._log("ERROR", f"Fallo UART o de software: {summary}\n{detail}")

    def _finished(self):
        was_manual = self.manual_disconnect
        if self.thread: self.thread.deleteLater()
        self.thread = None; self.worker = None; self.connection_open_at = None; self.connect_button.setEnabled(True)
        if self.manual_disconnect: self._set_state(AcquisitionState.DISCONNECTED, "Desconectado por el operador."); self.manual_disconnect = False
        elif self.state != AcquisitionState.ERROR: self._set_state(AcquisitionState.DISCONNECTED)
        if not self._closing and self.config.values["communication"]["auto_reconnect"] and not was_manual: self._schedule_reconnect()

    def _schedule_reconnect(self):
        cfg = self.config.values["communication"]
        if self.reconnect_attempts >= cfg["max_retries"]: return
        delay = min(cfg["retry_initial_s"] * 2 ** self.reconnect_attempts, cfg["retry_backoff_max_s"]); self.reconnect_attempts += 1; self._log("WARNING", f"Reintento {self.reconnect_attempts}/{cfg['max_retries']} en {delay:.1f} s."); self.reconnect_timer.start(int(delay * 1000))

    def _append_block(self, block):
        self.last_valid_at = datetime.now(); self.last_sequence = block.sequence; self.reconnect_attempts = 0; missing = self.stats.accept(block.sequence); paused = self.pause_button.isChecked(); self._set_state(AcquisitionState.PAUSED if paused else AcquisitionState.ACQUIRING)
        self._log_frame(block)
        alarm = self.config.values["alarms"]
        if missing and alarm["sequence_warning"] and self.stats.lost >= alarm["lost_warning_threshold"]:
            self._log("WARNING", f"Salto de secuencia: {missing} trama(s) perdida(s); recibida {block.sequence}."); self._beep_alarm()
        if isinstance(block, (MeasurementFrame, PowerMeasurementFrame)): self._associate_measurement(block)
        elif isinstance(block, SampleFrame): self._samples(block, missing > 0)
        elif isinstance(block, StatusFrame): self._status(block)
        self._summary()

    def _status(self, block):
        """ESP: Registra el MSG_STATUS sólo cuando cambia un contador de pérdidas, y avisa lo nuevo.
        ENG: Logs MSG_STATUS only when a loss counter changes, and warns about what is new.
        """
        counters = (("queue_overruns", "bloque(s) descartado(s) por cola llena"), ("adc_restarts", "reinicio(s) del ADC"),
                    ("time_gaps", "hueco(s) de adquisición"), ("telemetry_dropped_frames", "trama(s) descartada(s) por la UART"))
        previous = self.last_status; self.last_status = block
        if previous is not None and all(getattr(block, name) == getattr(previous, name) for name, _ in counters): return
        self._log("INFO", self._frame_diagnostic(block))
        if previous is None: return
        news = [f"{getattr(block, name) - getattr(previous, name)} {text}" for name, text in counters if getattr(block, name) > getattr(previous, name)]
        if news: self._log("WARNING", "Firmware: " + ", ".join(news) + ".")

    def _log_frame(self, block):
        """ESP: Registra mediciones y limita el volumen de bloques de muestras.
        ENG: Logs measurements and limits the volume of sample blocks.
        """
        if isinstance(block, StatusFrame):
            return
        if isinstance(block, SampleFrame):
            self.sample_frame_count += 1
            if self.sample_frame_count != 1 and self.sample_frame_count % SAMPLE_LOG_INTERVAL:
                return
        self._log("INFO", self._frame_diagnostic(block))

    @staticmethod
    def _frame_diagnostic(block):
        """ESP: Describe el tipo y los campos principales de una trama válida.
        ENG: Describes the type and main fields of a valid frame.
        """
        common = f"secuencia {block.sequence} · timestamp {block.timestamp_us}"
        if isinstance(block, SampleFrame):
            return (f"RX MSG_SAMPLES (0x01) · {common} · "
                    f"{block.channel_count} canal(es) × {block.samples_per_channel} muestras "
                    f"· {block.sample_rate_hz} S/s · ADC {block.adc_bits} bits")
        if isinstance(block, MeasurementFrame):
            return f"RX MSG_MEASUREMENTS (0x02) · {common}"
        if isinstance(block, StatusFrame):
            worst = block.cycles_to_us(block.window_cycles_max)
            worst_text = f"{worst:.0f} µs" if worst is not None else "sin medir"
            return (f"RX MSG_STATUS (0x03) · {common} · bloques {block.blocks_acquired} · "
                    f"cola llena {block.queue_overruns} · reinicios ADC {block.adc_restarts} · "
                    f"huecos {block.time_gaps} · tramas descartadas {block.telemetry_dropped_frames} · "
                    f"process_adc_block máx. con ventana {worst_text}")
        return f"RX MSG_POWER_MEASUREMENTS (0x06) · {common} · flags 0x{block.flags:08X}"

    def _associate_measurement(self, block):
        if self._has_sample_timestamp(block.timestamp_us):
            self.queued_measurement = block
        else:
            self.unmatched_measurements[block.timestamp_us] = block
            self.measurement_status.setText(f"Medición pendiente de muestras · timestamp {block.timestamp_us}")
            while len(self.unmatched_measurements) > MAX_TIMESTAMP_ASSOCIATIONS:
                self.unmatched_measurements.pop(next(iter(self.unmatched_measurements)))

    def _has_sample_timestamp(self, timestamp):
        """ESP: Indica si el instante pertenece a algún bloque recibido.
        ENG: Tells whether the instant belongs to a received block.
        """
        for start, duration_us in self.sample_timestamps.items():
            if ((timestamp - start) & 0xFFFFFFFF) < duration_us:
                return True
        return False

    def _flush_measurement(self):
        if self.queued_measurement is None:
            return
        block = self.queued_measurement; self.queued_measurement = None
        self._measurement(block)

    def _measurement(self, block):
        voltage_unit = self.config.values["magnitudes"]["voltage_unit"]
        self.last_measurement = block
        if isinstance(block, PowerMeasurementFrame):
            self._power_measurement(block, voltage_unit)
        else:
            self._reset_voltage_danger_warning()
            self.metric_values["rms"].setText(self._value(block.rms_volts, voltage_unit, "voltage_decimals")); self.metric_values["dc"].setText(self._value(block.dc_volts, voltage_unit, "voltage_decimals")); self.metric_values["frequency"].setText(self._value(block.frequency_hz, "Hz", "frequency_decimals")); self.measurement_status.setText(f"Última medición MSG 0x02 · secuencia {block.sequence} · timestamp {block.timestamp_us}")
        cfg = self.config.values["magnitudes"]; warning = not cfg["frequency_min_hz"] <= block.frequency_hz <= cfg["frequency_max_hz"]
        # ESP: Con el HSI de respaldo la frecuencia hereda hasta ±4 % de error aunque caiga dentro del rango operativo.
        # ENG: With the backup HSI the frequency has up to ±4 % of error even if it falls within the
        # operating range.
        clock_fallback = isinstance(block, PowerMeasurementFrame) and bool(block.flags & POWER_FLAG_CLOCK_HSI_FALLBACK)
        self._set_card_warning("frequency", warning or clock_fallback)
        if warning and self.config.values["alarms"]["frequency_warning"]: self._show_alert("Frecuencia fuera del rango operativo"); self._beep_alarm()

    def _power_measurement(self, block, voltage_unit):
        """ESP: Presenta MSG 0x06 respetando indicadores de validez del firmware.
        ENG: Shows MSG 0x06 respecting the validity flags of the firmware.
        """
        target_range = VOLTAGE_RANGE_BY_ID.get(block.voltage_range_id)
        if target_range and target_range != self.config.values["scaling"]["voltage_range"]:
            self.set_voltage_range(target_range)
            self._log("INFO", f"Escala física seleccionada: {target_range}")
        cfg = self.config.values["magnitudes"]
        voltage_total = self._value(block.voltage_rms_v, voltage_unit, "voltage_decimals")
        voltage_ac = self._value(block.voltage_ac_rms_v, voltage_unit, "voltage_decimals")
        current_total = self._value(block.current_rms_a, cfg["current_unit"], "current_decimals")
        current_ac = self._value(block.current_ac_rms_a, cfg["current_unit"], "current_decimals")
        self.metric_values["rms"].setText(f"Total {voltage_total}\nAC    {voltage_ac}")
        self.metric_values["current"].setText(f"Total {current_total}\nAC    {current_ac}")
        voltage_dc = self._value(block.voltage_dc_v, voltage_unit, "voltage_decimals")
        current_dc = self._value(block.current_dc_a, cfg["current_unit"], "current_decimals")
        self.metric_values["dc"].setText(f"V {voltage_dc}\nI {current_dc}")
        self.metric_values["frequency"].setText(self._value(block.frequency_hz, "Hz", "frequency_decimals"))
        self.metric_values["p"].setText(self._value(block.active_power_w, "W", "power_decimals"))
        self.metric_values["s"].setText(self._value(block.apparent_power_va, "VA", "power_decimals"))
        self.metric_values["pf"].setText(self._decimal(block.power_factor, cfg["pf_decimals"]))
        voltage_thd = "—" if block.flags & POWER_FLAG_VOLTAGE_THD_INVALID else self._decimal(block.voltage_thd * 100.0, 2) + " %"
        current_thd = "—" if block.flags & POWER_FLAG_CURRENT_THD_INVALID else self._decimal(block.current_thd * 100.0, 2) + " %"
        self.metric_values["thd"].setText(f"V {voltage_thd}\nI {current_thd}")
        self._nonactive_powers(block)
        self.measurement_status.setText(f"Última medición MSG 0x06 · secuencia {block.sequence} · timestamp {block.timestamp_us}")
        self._update_voltage_danger_warning(block)
        self._set_card_warning("rms", bool(block.flags & POWER_FLAG_VOLTAGE_OVER_RANGE))
        self._show_power_flags(block.flags)

    def _reset_voltage_danger_warning(self):
        """ESP: Oculta la advertencia y descarta su histéresis retenida.
        ENG: Hides the warning and discards its retained hysteresis.
        """
        self.voltage_danger_active = False
        self.voltage_danger_last_active_at = None
        self.voltage_danger_banner.hide()

    def _update_voltage_danger_warning(self, block):
        """ESP: Actualiza el aviso auxiliar sólo con RMS AC y una lectura utilizable.
        ENG: Updates the auxiliary warning only with AC RMS and a usable reading.
        """
        flags = block.flags
        invalid_without_cause = (
            bool(flags & POWER_FLAG_INVALID)
            and not bool(flags & POWER_FLAGS_CAUSES_MASK)
        )
        valid = (
            math.isfinite(block.voltage_ac_rms_v)
            and block.voltage_range_id in VOLTAGE_RANGE_BY_ID
            and not (flags & ~POWER_FLAGS_DEFINED_MASK)
            and not (flags & (POWER_FLAG_VOLTAGE_CLIPPED |
                              POWER_FLAG_ADC_DISCONTINUITY |
                              POWER_FLAG_RANGE_UNSTABLE))
            and not invalid_without_cause
        )
        if not valid:
            self._reset_voltage_danger_warning()
            return

        now = time.monotonic()
        if block.voltage_ac_rms_v >= VOLTAGE_DANGER_ON_V:
            self.voltage_danger_active = True
            self.voltage_danger_last_active_at = now
        elif (
            self.voltage_danger_active
            and block.voltage_ac_rms_v < VOLTAGE_DANGER_OFF_V
            and self.voltage_danger_last_active_at is not None
            and now - self.voltage_danger_last_active_at >= VOLTAGE_DANGER_HOLD_S
        ):
            self.voltage_danger_active = False
            self.voltage_danger_last_active_at = None
        self.voltage_danger_banner.setVisible(self.voltage_danger_active)

    def _set_card_warning(self, key, warning):
        """ESP: Resalta una tarjeta con el mismo criterio que la bandera del firmware.
        ENG: Highlights a card with the same criterion as the firmware flag.
        """
        card = next(item for item in self.metric_cards if item.property("metricKey") == key)
        card.setProperty("warning", warning); card.style().unpolish(card); card.style().polish(card)

    def _nonactive_powers(self, block):
        """ESP: Presenta Q1, N y D (IEEE 1459) de una trama v2; en v1 no hay dato.

        Q1 y D se ocultan con el bit FUNDAMENTAL_INVALID; N se muestra siempre.
        Sin calibración de fase (bit PHASE_UNCALIBRATED, negación de
        Q_sign_valid) el signo de Q1 se marca como provisorio.
        ENG: Shows Q1, N and D (IEEE 1459) of a v2 frame; v1 has no data.
        Q1 and D are hidden with the FUNDAMENTAL_INVALID bit; N is always shown. Without phase
        calibration (PHASE_UNCALIBRATED) the sign of Q1 is marked as provisional.
        """
        if not block.has_nonactive_powers:
            self.metric_values["q"].setText("— var"); self.metric_values["d"].setText("D — var\nN — var"); return
        fundamental_invalid = block.flags & POWER_FLAG_FUNDAMENTAL_INVALID
        q1 = "— var" if fundamental_invalid else self._value(block.fundamental_reactive_power_var, "var", "power_decimals")
        if not fundamental_invalid and block.flags & POWER_FLAG_PHASE_UNCALIBRATED:
            q1 += "\nsigno provisorio"
        distortion = "— var" if fundamental_invalid else self._value(block.distortion_power_var, "var", "power_decimals")
        self.metric_values["q"].setText(q1)
        self.metric_values["d"].setText(f"D {distortion}\nN {self._value(block.nonactive_power_var, 'var', 'power_decimals')}")

    def _show_power_flags(self, flags):
        """ESP: Expone advertencias del firmware sin confundir cero con dato inválido.
        ENG: Shows the firmware warnings without confusing zero with invalid data.
        """
        labels = ((POWER_FLAG_VOLTAGE_CLIPPED, "clipping de tensión"),
                  (POWER_FLAG_CURRENT_CLIPPED, "clipping de corriente"),
                  (POWER_FLAG_VOLTAGE_OVER_RANGE, "sobre-rango de tensión"),
                  (POWER_FLAG_CLOCK_HSI_FALLBACK, "reloj HSI de respaldo: frecuencia no confiable (hasta ±4 %)"),
                  (POWER_FLAG_ADC_DISCONTINUITY, "discontinuidad ADC"),
                  (POWER_FLAG_CALIBRATION_IDENTITY, "calibración no validada para el rango activo (tensión o sensor de corriente)"),
                  (POWER_FLAG_PHASE_UNCALIBRATED, "fase sin calibrar"),
                  (POWER_FLAG_RANGE_UNSTABLE, "selector de rango inestable"),
                  (POWER_FLAG_INVALID, "medición no válida para uso final"))
        warnings = [label for mask, label in labels if flags & mask]
        if warnings:
            self._show_alert("Firmware: " + ", ".join(warnings))

    def _unwrap_timestamp(self, timestamp_us):
        """ESP: Extiende el timestamp de 32 bits del firmware a una escala monótona.
        ENG: Extends the 32-bit firmware timestamp to a monotonic scale.
        """
        if self.last_raw_timestamp is not None:
            self.last_unwrapped_us += (timestamp_us - self.last_raw_timestamp) % TIMESTAMP_MODULUS
        else:
            self.last_unwrapped_us = float(timestamp_us)
        self.last_raw_timestamp = timestamp_us
        return self.last_unwrapped_us

    def _store_timing(self, channel, block, start_us, sequence_gap):
        """ESP: Guarda tiempos por muestra y marca corte ante salto de timestamp, secuencia o tasa.
        ENG: Saves the time per sample and marks a cut at a timestamp, sequence or rate jump.
        """
        period_us = 1_000_000 / block.sample_rate_hz
        expected_us = self.next_sample_us.get(channel)
        discontinuous = (expected_us is None or sequence_gap or self.rates.get(channel) != block.sample_rate_hz
                         or abs(start_us - expected_us) > MAX_TIMING_ERROR_PERIODS * period_us)
        breaks = np.zeros(block.samples_per_channel, dtype=np.bool_); breaks[0] = discontinuous
        self.time_buffers[channel].extend(start_us + np.arange(block.samples_per_channel) * period_us)
        self.break_buffers[channel].extend(breaks)
        self.next_sample_us[channel] = start_us + block.samples_per_channel * period_us

    def _samples(self, block, sequence_gap=False):
        start_us = self._unwrap_timestamp(block.timestamp_us)
        duration_us = max(1, (block.samples_per_channel * 1_000_000
                              + block.sample_rate_hz - 1) // block.sample_rate_hz)
        self.sample_timestamps[block.timestamp_us] = duration_us
        while len(self.sample_timestamps) > MAX_TIMESTAMP_ASSOCIATIONS:
            self.sample_timestamps.pop(next(iter(self.sample_timestamps)))
        self.sample_rate.setText(f"Muestreo: {block.sample_rate_hz / 1000:g} kS/s" if block.sample_rate_hz >= 1000 else f"Muestreo: {block.sample_rate_hz} S/s")
        for channel in range(block.channel_count):
            values = block.samples[channel::block.channel_count]; self._store_timing(channel, block, start_us, sequence_gap)
            self.rates[channel] = block.sample_rate_hz; self.buffers[channel].extend(values)
            if channel not in self.curves:
                visual = self.config.values["visualization"]; color = visual["voltage_color"] if channel == 0 else visual["current_color"] if channel == 1 else pg.intColor(channel, hues=12); name = ("Tensión", "Corriente")[channel] if channel < 2 else f"Canal {channel + 1}"; pen = pg.mkPen(color, width=visual["curve_width"])
                if channel == 1:
                    self.curves[channel] = pg.PlotDataItem(pen=pen); self.current_view.addItem(self.curves[channel]); self.legend.addItem(self.curves[channel], name)
                else:
                    self.curves[channel] = self.plot.plot(pen=pen, name=name)
            self._clipping(values, channel)
        for timestamp, measurement in tuple(self.unmatched_measurements.items()):
            if ((timestamp - block.timestamp_us) & 0xFFFFFFFF) < duration_us:
                self.queued_measurement = measurement
                del self.unmatched_measurements[timestamp]

    def _clipping(self, values, channel):
        cfg = self.config.values["alarms"]
        if not cfg["clipping_warning"]: return
        run = 0
        for value in values:
            run = run + 1 if value <= cfg["clip_low"] or value >= cfg["clip_high"] else 0
            if run >= cfg["clip_consecutive"]: self._log("WARNING", f"Clipping ADC en canal {channel + 1}: {run} muestras consecutivas."); self._beep_alarm(); return

    def _protocol_error(self, error, count=1):
        self.stats.corrupt += count; self._log("WARNING", f"{count} trama(s) descartada(s): {error}"); self._summary()
        if "crc" in error.lower() and self.config.values["alarms"]["crc_warning"]: self._show_alert("Error de protocolo: CRC inválido"); self._beep_alarm()

    def _check_stale(self):
        if self.state not in (AcquisitionState.CONNECTED, AcquisitionState.ACQUIRING, AcquisitionState.PAUSED): return
        reference = self.last_valid_at or self.connection_open_at
        if reference is None: return
        elapsed = (datetime.now() - reference).total_seconds()
        if elapsed >= self.config.values["communication"]["stale_timeout_s"]:
            enabled = self.config.values["alarms"]["timeout_warning"]
            self._set_state(AcquisitionState.STALE, f"Sin datos desde hace {self._decimal(elapsed, 1)} s")
            self._log("WARNING" if enabled else "INFO", f"Timeout: {elapsed:.1f} s sin tramas válidas.")
            if enabled: self._beep_alarm()
            self._summary()

    def _toggle_pause(self, paused):
        self.pause_button.setText("Reanudar" if paused else "Pausar")
        if paused: self._set_state(AcquisitionState.PAUSED)
        elif self.state == AcquisitionState.STALE: self._set_state(AcquisitionState.STALE)
        elif self.thread or self.last_valid_at: self._set_state(AcquisitionState.ACQUIRING if self.last_valid_at else AcquisitionState.CONNECTED)

    def _update_plot(self):
        if self.pause_button.isChecked(): return
        history = self.history_box.value(); self.plot.setXRange(-history * 1000, 0, padding=0); maximum = self.config.values["acquisition"]["max_visible_samples"]
        mode = self.config.values["acquisition"]["display_mode"]
        reference_rate = self.rates.get(0, 0)
        reference_count = min(len(self.buffers[0]), max(1, int(history * reference_rate)), maximum) if reference_rate else 0
        search_count = min(len(self.buffers[0]), reference_count * 4)
        reference_values = self.buffers[0].tail(search_count) if reference_count else np.empty(0, dtype=np.uint16)
        shared_window = triggered_window(reference_values, reference_count) if mode == "Fija (trigger)" and reference_count else None
        for channel, curve in self.curves.items():
            rate = self.rates.get(channel, 0); count = min(len(self.buffers[channel]), max(1, int(history * rate)), maximum) if rate else 0
            if count:
                tail = search_count if rate == reference_rate else count
                values = self.buffers[channel].tail(tail)
                if shared_window and rate == reference_rate and len(values) == len(reference_values):
                    window = slice(*shared_window)
                else:
                    window = slice(len(values) - count, len(values))
                times, connect = self._plot_timing(channel, tail, window)
                curve.setData(times, self._physical_samples(channel, values[window]), connect=connect)

    def _plot_timing(self, channel, tail, window):
        """ESP: Devuelve tiempos reales (ms, 0 = última muestra) y conexiones sin cruzar discontinuidades.
        ENG: Returns real times (ms, 0 = last sample) and connections without crossing
        discontinuities.
        """
        times_us = self.time_buffers[channel].tail(tail)[window]
        breaks = self.break_buffers[channel].tail(tail)[window]
        if not len(times_us):
            return np.empty(0), np.empty(0, dtype=np.bool_)
        connect = np.append(~breaks[1:], False)
        return (times_us - times_us[-1]) / 1000.0, connect

    def _physical_samples(self, channel, values):
        """ESP: Convierte cuentas ADC mediante la escala lineal configurada.
        ENG: Converts ADC counts with the configured linear scale.
        """
        scaling = self.config.values["scaling"]
        prefix = "voltage" if channel == 0 else "current"
        samples = values.astype(np.float64)
        if channel == 1 and scaling.get("current_auto_zero", True):
            tail = self.buffers[1].tail(2000)
            if len(tail):
                return (samples - float(np.mean(tail))) * scaling["current_gain"]
        return samples * scaling[f"{prefix}_gain"] + scaling[f"{prefix}_offset"]

    def set_voltage_range(self, range_name: str):
        """ESP: Aplica rango de tensión simétrico centrado en 0 V respetando el código de cero tarado.
        ENG: Applies a symmetrical voltage range centred at 0 V, respecting the tared zero code.
        """
        preset = VOLTAGE_RANGES.get(range_name)
        if not preset:
            return
        zero_code = float(self.config.values["scaling"].get("voltage_zero_code", ADC_MID_CODE))
        self.config.values["scaling"]["voltage_range"] = range_name
        self.config.values["scaling"]["voltage_gain"] = preset["gain"]
        self.config.values["scaling"]["voltage_offset"] = -zero_code * preset["gain"]
        self.config.values["visualization"]["y_min"] = preset["y_min"]
        self.config.values["visualization"]["y_max"] = preset["y_max"]
        if self.voltage_range_box.currentText() != range_name:
            self.voltage_range_box.blockSignals(True)
            self.voltage_range_box.setCurrentText(range_name)
            self.voltage_range_box.blockSignals(False)
        self.y_min_box.blockSignals(True); self.y_max_box.blockSignals(True)
        self.y_min_box.setValue(float(preset["y_min"]))
        self.y_max_box.setValue(float(preset["y_max"]))
        self.y_min_box.blockSignals(False); self.y_max_box.blockSignals(False)
        self._update_y_range()

    def tare_dc(self) -> bool:
        """ESP: Toma el nivel medio de cuentas actual como nuevo cero físico (0 V / 0 A).
        ENG: Takes the current mean level in counts as the new physical zero (0 V / 0 A).
        """
        scaling = self.config.values["scaling"]
        updated = False
        for channel, prefix in ((0, "voltage"), (1, "current")):
            samples = self.buffers[channel].tail(2000)
            if not len(samples):
                continue
            zero_code = float(np.mean(samples))
            scaling[f"{prefix}_zero_code"] = zero_code
            scaling[f"{prefix}_offset"] = -zero_code * float(scaling[f"{prefix}_gain"])
            updated = True
        if updated:
            self._update_plot()
            self._log(
                "INFO",
                f"Cero DC tarado: V_zero={scaling['voltage_zero_code']:.1f} cuentas, "
                f"I_zero={scaling['current_zero_code']:.1f} cuentas.",
            )
        return updated

    def _update_y_range(self):
        auto = self.autoscale_box.isChecked(); self.y_min_box.setEnabled(not auto); self.y_max_box.setEnabled(not auto)
        if auto:
            self.plot.enableAutoRange(axis="y")
            self.current_view.enableAutoRange(axis="y")
        else:
            self.current_view.disableAutoRange(axis="y")
            self.current_view.setYRange(-CURRENT_FULL_SCALE_A, CURRENT_FULL_SCALE_A, padding=0)
            if self.y_min_box.value() < self.y_max_box.value():
                self.plot.disableAutoRange(axis="y")
                self.plot.setYRange(self.y_min_box.value(), self.y_max_box.value(), padding=0)

    def _value(self, value, unit, key):
        """ESP: Convierte desde la unidad base del protocolo (V, A, Hz, W, VA) y formatea.
        ENG: Converts from the base unit of the protocol (V, A, Hz, W, VA) and formats.
        """
        return f"{self._decimal(value * UNIT_FACTORS.get(unit, 1.0), self.config.values['magnitudes'][key])} {unit}"
    def _decimal(self, value, digits): return f"{value:.{digits}f}".replace(".", self.config.values["magnitudes"]["decimal_separator"])
    def _summary(self):
        alarm = self.config.values["alarms"]
        alerts = (["pérdida de paquetes"] if self.stats.lost >= alarm["lost_warning_threshold"] else []) + (["tramas corruptas"] if self.stats.corrupt else []) + (["timeout"] if self.state == AcquisitionState.STALE and alarm["timeout_warning"] else []); self.alert_summary.setText(f"Alertas: {', '.join(alerts) or 'ninguna'} · Recibidos {self.stats.received} · Perdidos {self.stats.lost} · Corruptos {self.stats.corrupt}")
    def _beep_alarm(self):
        if self.config.values["alarms"]["sound"]: QApplication.beep()
    def _log(self, level, message):
        levels = {"INFO": 0, "WARNING": 1, "ERROR": 2}
        if levels[level] < levels.get(self.config.values["logging"]["minimum_level"], 0): return
        stamp = datetime.now().strftime("%H:%M:%S.%f")[:-3]
        for line in str(message).splitlines(): self.uart_monitor.appendPlainText(f"{stamp} [{level}] {line}")
    def _append_raw(self, data):
        if self.config.values["communication"]["show_uart"]:
            text = "".join(chr(value) for value in data if 32 <= value <= 126)
            if text: self._log("INFO", f"UART ASCII: {text}")
    def _toggle_monitor(self): visible = self.uart_monitor.isVisible(); self.uart_monitor.setVisible(not visible); self.toggle_log.setText("Mostrar UART" if visible else "Ocultar UART")

    def _refresh_ports(self):
        current = self.port_box.currentText() or self.config.values["communication"]["last_port"]; ports = [item.device for item in list_ports.comports()]; self.port_box.clear(); self.port_box.addItems(ports)
        if current in ports: self.port_box.setCurrentText(current)
        elif current: self._log("WARNING", f"El último puerto {current} ya no está disponible.")

    def _show_license(self): dialog = LicenseDialog(self); dialog.exec()
    def _show_settings(self): dialog = SettingsDialog(self.config, self); dialog.applied.connect(self._apply_config); dialog.exec()
    def _apply_config(self, values, reconnect=False):
        self.config.values = deepcopy(values); comm = values["communication"]; visual = values["visualization"]; scaling = values["scaling"]
        self.baud_box.setCurrentText(str(comm["baud_rate"]))
        self.voltage_range_box.blockSignals(True)
        self.voltage_range_box.setCurrentText(str(scaling.get("voltage_range", "ADC (±1,65 V)")))
        self.voltage_range_box.blockSignals(False)
        self.history_box.setValue(values["acquisition"]["history_s"])
        self.y_min_box.blockSignals(True); self.y_max_box.blockSignals(True)
        self.y_min_box.setValue(float(visual["y_min"])); self.y_max_box.setValue(float(visual["y_max"]))
        self.y_min_box.blockSignals(False); self.y_max_box.blockSignals(False)
        self.autoscale_box.setChecked(visual["autoscale"]); self._update_y_range()
        self.uart_monitor.setMaximumBlockCount(values["logging"]["max_visible_lines"]); self.uart_monitor.setVisible(comm["show_uart"])
        self.toggle_log.setText("Ocultar UART" if comm["show_uart"] else "Mostrar UART")
        for channel, curve in self.curves.items():
            color = visual["voltage_color"] if channel == 0 else visual["current_color"]
            curve.setPen(pg.mkPen(color, width=visual["curve_width"])); curve.setSymbol("o" if visual["show_points"] else None)
            curve.setVisible(visual["show_voltage"] if channel == 0 else visual["show_current"])
        if hasattr(self, "plot_timer"): self.plot_timer.start(values["acquisition"]["plot_refresh_ms"])
        if hasattr(self, "metric_timer"): self.metric_timer.start(values["magnitudes"]["card_refresh_ms"])
        mode = values["acquisition"]["display_mode"]
        suffix = "Trigger: tensión ↑" if mode == "Fija (trigger)" else "Tiempo real"
        self.plot.setTitle(f"OSCILOGRAMA  ·  Tensión / corriente  ·  {suffix}")
        if self.last_measurement: self.queued_measurement = self.last_measurement; self._flush_measurement()
        if reconnect and self.thread: self._log("WARNING", "Cambios pendientes: desconecte y reconecte para aplicar baud/timeout.")

    def closeEvent(self, event: QCloseEvent):
        self._closing = True; self.reconnect_timer.stop(); self.config.values["communication"]["last_port"] = self.port_box.currentText(); self.config.save()
        if self.worker: self.worker.stop(); self.thread.quit();
        if self.thread and not self.thread.wait(1500): self._log("ERROR", "El worker no finalizó dentro del plazo."); event.ignore(); self._closing = False; return
        event.accept()
