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

"""ESP: Diálogo de preferencias operativas y perfiles.
ENG: Dialog of operating preferences and profiles.
"""

from copy import deepcopy

from PyQt6.QtCore import pyqtSignal
from PyQt6.QtGui import QColor
from PyQt6.QtWidgets import (
    QCheckBox, QColorDialog, QComboBox, QDialog, QDialogButtonBox,
    QDoubleSpinBox, QFileDialog, QFormLayout, QHBoxLayout, QInputDialog,
    QLabel, QMessageBox, QPushButton, QSpinBox, QTabWidget, QVBoxLayout,
    QWidget,
)

from .config import ADC_MID_CODE, AppConfig, DEFAULTS, VOLTAGE_RANGES


class SettingsDialog(QDialog):
    """ESP: Edita una copia de preferencias y solo persiste al guardar.
    ENG: Edits a copy of the preferences and saves only when requested.
    """

    applied = pyqtSignal(dict, bool)
    BUILTIN_PROFILES = ("Laboratorio", "Simulación")

    def __init__(self, config: AppConfig, parent=None) -> None:
        super().__init__(parent)
        self.config = config
        self.draft = deepcopy(config.values)
        self.setWindowTitle("Configuración · Power Meter")
        self.resize(650, 560)
        self._build_ui()
        self._load_widgets()

    def _build_ui(self) -> None:
        layout = QVBoxLayout(self)
        profile_row = QHBoxLayout()
        self.profile_box = QComboBox()
        self.profile_box.addItems(self.config.profiles().keys())
        self.profile_box.addItem("Personalizado")
        self.profile_box.currentTextChanged.connect(self._select_profile)
        profile_row.addWidget(QLabel("Perfil"))
        profile_row.addWidget(self.profile_box, 1)
        for text, slot in (("Crear", self._create_profile), ("Duplicar", self._duplicate_profile),
                           ("Renombrar", self._rename_profile), ("Eliminar", self._delete_profile),
                           ("Importar…", self._import_profile), ("Exportar…", self._export_profile)):
            button = QPushButton(text)
            button.clicked.connect(slot)
            profile_row.addWidget(button)
        layout.addLayout(profile_row)
        self.tabs = QTabWidget()
        layout.addWidget(self.tabs)
        self.widgets = {}
        self._communication_tab()
        self._acquisition_tab()
        self._visualization_tab()
        self._magnitudes_tab()
        self._alarms_tab()
        self._logging_tab()
        self._advanced_tab()
        note = QLabel("Los cambios de puerto, baud rate y timeout de lectura requieren reconectar.")
        note.setWordWrap(True)
        note.setStyleSheet("color: #80500C; padding: 4px;")
        layout.addWidget(note)
        row = QHBoxLayout()
        reset = QPushButton("Restaurar valores predeterminados")
        reset.clicked.connect(self._reset_defaults)
        row.addWidget(reset)
        row.addStretch()
        self.buttons = QDialogButtonBox()
        apply_button = self.buttons.addButton("Aplicar", QDialogButtonBox.ButtonRole.ApplyRole)
        save_button = self.buttons.addButton("Guardar", QDialogButtonBox.ButtonRole.AcceptRole)
        cancel_button = self.buttons.addButton("Cancelar", QDialogButtonBox.ButtonRole.RejectRole)
        apply_button.clicked.connect(self._apply)
        save_button.clicked.connect(self._save)
        cancel_button.clicked.connect(self.reject)
        row.addWidget(self.buttons)
        layout.addLayout(row)

    def _tab(self, title: str) -> QFormLayout:
        page = QWidget()
        form = QFormLayout(page)
        form.setFieldGrowthPolicy(QFormLayout.FieldGrowthPolicy.ExpandingFieldsGrow)
        self.tabs.addTab(page, title)
        return form

    def _spin(self, section, key, minimum, maximum, decimals=0, suffix=""):
        widget = QDoubleSpinBox() if decimals else QSpinBox()
        widget.setRange(minimum, maximum)
        if decimals:
            widget.setDecimals(decimals)
        widget.setSuffix(suffix)
        self.widgets[(section, key)] = widget
        return widget

    def _check(self, section, key):
        widget = QCheckBox()
        self.widgets[(section, key)] = widget
        return widget

    def _combo(self, section, key, items):
        widget = QComboBox()
        widget.addItems(items)
        self.widgets[(section, key)] = widget
        return widget

    def _communication_tab(self):
        form = self._tab("Comunicación")
        form.addRow("Baud rate *", self._spin("communication", "baud_rate", 1200, 4000000))
        form.addRow("Timeout de lectura *", self._spin("communication", "read_timeout_s", .01, 5, 2, " s"))
        form.addRow("Datos obsoletos", self._spin("communication", "stale_timeout_s", .1, 60, 1, " s"))
        form.addRow("Reconexión automática", self._check("communication", "auto_reconnect"))
        form.addRow("Reintentos máximos", self._spin("communication", "max_retries", 0, 100))
        form.addRow("Intervalo inicial", self._spin("communication", "retry_initial_s", .1, 60, 1, " s"))
        form.addRow("Backoff máximo", self._spin("communication", "retry_backoff_max_s", .1, 300, 1, " s"))
        form.addRow("Conectar al iniciar", self._check("communication", "auto_connect"))
        form.addRow("Mostrar monitor UART", self._check("communication", "show_uart"))

    def _acquisition_tab(self):
        form = self._tab("Adquisición")
        form.addRow("Ventana temporal", self._spin("acquisition", "history_s", .0002, 60, 4, " s"))
        form.addRow("Actualización del gráfico", self._spin("acquisition", "plot_refresh_ms", 10, 2000, 0, " ms"))
        form.addRow("Máximo de muestras visibles", self._spin("acquisition", "max_visible_samples", 10, 500000))
        form.addRow("Modo del oscilograma", self._combo("acquisition", "display_mode", ["Fija (trigger)", "Tiempo real"]))
        form.addRow("Conservar última captura", self._check("acquisition", "preserve_capture"))

    def _visualization_tab(self):
        form = self._tab("Visualización")
        range_box = self._combo("scaling", "voltage_range", list(VOLTAGE_RANGES.keys()))
        form.addRow("Rango de tensión", range_box)
        form.addRow("Autoescala", self._check("visualization", "autoscale"))
        form.addRow("Y mínima", self._spin("visualization", "y_min", -1000000, 1000000, 2))
        form.addRow("Y máxima", self._spin("visualization", "y_max", -1000000, 1000000, 2))
        form.addRow("Mostrar tensión", self._check("visualization", "show_voltage"))
        form.addRow("Mostrar corriente", self._check("visualization", "show_current"))
        form.addRow("Grosor", self._spin("visualization", "curve_width", .5, 8, 1))
        form.addRow("Mostrar puntos", self._check("visualization", "show_points"))
        form.addRow("Ganancia tensión [V/cuenta]", self._spin("scaling", "voltage_gain", -1000000, 1000000, 9))
        form.addRow("Offset tensión [V]", self._spin("scaling", "voltage_offset", -1000000, 1000000, 6))
        form.addRow("Cero DC automático corriente (AC)", self._check("scaling", "current_auto_zero"))
        form.addRow("Ganancia corriente [A/cuenta]", self._spin("scaling", "current_gain", -1000000, 1000000, 9))
        form.addRow("Offset corriente [A]", self._spin("scaling", "current_offset", -1000000, 1000000, 6))
        range_box.currentTextChanged.connect(self._on_voltage_range_changed)

    def _on_voltage_range_changed(self, range_name: str):
        preset = VOLTAGE_RANGES.get(range_name)
        if not preset:
            return
        zero_code = float(self.draft["scaling"].get("voltage_zero_code", ADC_MID_CODE))
        self.widgets[("scaling", "voltage_gain")].setValue(preset["gain"])
        self.widgets[("scaling", "voltage_offset")].setValue(-zero_code * preset["gain"])
        self.widgets[("visualization", "y_min")].setValue(preset["y_min"])
        self.widgets[("visualization", "y_max")].setValue(preset["y_max"])

    def _magnitudes_tab(self):
        form = self._tab("Magnitudes")
        for label, key, maximum in (("Decimales de tensión", "voltage_decimals", 6),
                ("Decimales de corriente", "current_decimals", 6),
                ("Decimales de potencia", "power_decimals", 6),
                ("Decimales de frecuencia", "frequency_decimals", 6),
                ("Decimales del factor de potencia", "pf_decimals", 6)):
            form.addRow(label, self._spin("magnitudes", key, 0, maximum))
        form.addRow("Separador decimal", self._combo("magnitudes", "decimal_separator", [",", "."]))
        form.addRow("Frecuencia mínima", self._spin("magnitudes", "frequency_min_hz", 0, 100000, 1, " Hz"))
        form.addRow("Frecuencia máxima", self._spin("magnitudes", "frequency_max_hz", .1, 100000, 1, " Hz"))

    def _alarms_tab(self):
        form = self._tab("Alarmas")
        form.addRow("Clipping inferior", self._spin("alarms", "clip_low", 0, 65535))
        form.addRow("Clipping superior", self._spin("alarms", "clip_high", 0, 65535))
        form.addRow("Muestras consecutivas", self._spin("alarms", "clip_consecutive", 1, 4096))
        form.addRow("Pérdidas para advertir", self._spin("alarms", "lost_warning_threshold", 1, 100000))
        for label, key in (("Avisar CRC inválido", "crc_warning"), ("Avisar salto de secuencia", "sequence_warning"),
                           ("Avisar frecuencia fuera de rango", "frequency_warning"), ("Avisar clipping", "clipping_warning"),
                           ("Avisar timeout", "timeout_warning"), ("Sonido (desactivado por defecto)", "sound")):
            form.addRow(label, self._check("alarms", key))

    def _logging_tab(self):
        form = self._tab("Registro")
        form.addRow("Nivel mínimo", self._combo("logging", "minimum_level", ["INFO", "WARNING", "ERROR"]))
        form.addRow("Máximo de líneas", self._spin("logging", "max_visible_lines", 100, 100000))
        note = QLabel("El guardado y la exportación de ensayos se habilitarán cuando exista el backend de sesiones.")
        note.setWordWrap(True)
        form.addRow(note)

    def _advanced_tab(self):
        form = self._tab("Avanzado")
        label = QLabel("La calibración metrológica se almacena por separado y no se modifica desde este diálogo. Las opciones sin backend operativo permanecen ocultas.\n* Requiere reconectar el puerto.")
        label.setWordWrap(True)
        form.addRow(label)

    def _load_widgets(self):
        for (section, key), widget in self.widgets.items():
            value = self.draft[section][key]
            widget.blockSignals(True)
            if isinstance(widget, QCheckBox): widget.setChecked(value)
            elif isinstance(widget, QComboBox): widget.setCurrentText(str(value))
            else: widget.setValue(value)
            widget.blockSignals(False)

    def _read_widgets(self):
        for (section, key), widget in self.widgets.items():
            if isinstance(widget, QCheckBox): value = widget.isChecked()
            elif isinstance(widget, QComboBox): value = widget.currentText()
            else: value = widget.value()
            self.draft[section][key] = value
        warnings = []
        self.draft = AppConfig.validate(self.draft, warnings)
        if warnings:
            QMessageBox.warning(self, "Valores corregidos", "\n".join(warnings))

    def _requires_reconnect(self):
        keys = ("baud_rate", "read_timeout_s")
        return any(self.draft["communication"][key] != self.config.values["communication"][key] for key in keys)

    def _apply(self):
        self._read_widgets()
        reconnect = self._requires_reconnect()
        self.config.values = deepcopy(self.draft)
        self.applied.emit(deepcopy(self.draft), reconnect)

    def _save(self):
        self._read_widgets()
        reconnect = self._requires_reconnect()
        self.config.values = deepcopy(self.draft)
        self.config.save()
        self.applied.emit(deepcopy(self.draft), reconnect)
        self.accept()

    def _reset_defaults(self):
        if QMessageBox.question(self, "Restaurar preferencias", "¿Restaurar solo la configuración general? La calibración no se modificará.") == QMessageBox.StandardButton.Yes:
            self.draft = deepcopy(DEFAULTS)
            self._load_widgets()

    def _profile_name(self, title):
        name, ok = QInputDialog.getText(self, title, "Nombre del perfil")
        return name.strip() if ok else ""

    def _select_profile(self, name):
        profiles = self.config.profiles()
        if name in profiles:
            self.draft = deepcopy(profiles[name])
            self._load_widgets()

    def _create_profile(self):
        name = self._profile_name("Crear perfil")
        if name: self._store_profile(name, self.draft)

    def _duplicate_profile(self): self._create_profile()

    def _rename_profile(self):
        old = self.profile_box.currentText()
        if old in self.BUILTIN_PROFILES: return
        name = self._profile_name("Renombrar perfil")
        profiles = self.config.profiles()
        if name and old in profiles:
            value = profiles.pop(old); profiles[name] = value
            self.config.save_profiles(profiles); self._reload_profiles(name)

    def _delete_profile(self):
        name = self.profile_box.currentText()
        if name in self.BUILTIN_PROFILES: return
        profiles = self.config.profiles(); profiles.pop(name, None)
        self.config.save_profiles(profiles); self._reload_profiles("Laboratorio")

    def _store_profile(self, name, values):
        if name in self.BUILTIN_PROFILES: return
        profiles = self.config.profiles(); profiles[name] = deepcopy(values)
        self.config.save_profiles(profiles); self._reload_profiles(name)

    def _reload_profiles(self, selected):
        self.profile_box.clear(); self.profile_box.addItems(self.config.profiles().keys()); self.profile_box.addItem("Personalizado")
        self.profile_box.setCurrentText(selected)

    def _export_profile(self):
        path, _ = QFileDialog.getSaveFileName(self, "Exportar perfil", "power-meter-profile.json", "JSON (*.json)")
        if path: self.config.export_profile(path, self.profile_box.currentText())

    def _import_profile(self):
        path, _ = QFileDialog.getOpenFileName(self, "Importar perfil", "", "JSON (*.json)")
        if not path: return
        try: values, warnings = self.config.import_profile(path)
        except (OSError, ValueError) as error:
            QMessageBox.critical(self, "Perfil inválido", str(error)); return
        summary = "Perfil válido. Se reemplazará la vista previa actual."
        if warnings: summary += "\n\nAdvertencias:\n" + "\n".join(warnings)
        if QMessageBox.question(self, "Vista previa de importación", summary) == QMessageBox.StandardButton.Yes:
            self.draft = values; self._load_widgets(); self._store_profile("Personalizado", values)
