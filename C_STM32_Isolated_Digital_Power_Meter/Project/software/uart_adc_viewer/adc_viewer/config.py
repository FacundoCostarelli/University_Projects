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

"""ESP: Configuración validada y persistente del monitor.
ENG: Validated and persistent configuration of the monitor.
"""

from copy import deepcopy
from dataclasses import dataclass
from datetime import datetime, timezone
import json
from pathlib import Path
from typing import Any

from PyQt6.QtCore import QSettings


ORGANIZATION_NAME = "UTN R4053 Grupo 5"
APPLICATION_NAME = "Power Meter UART ADC Viewer"
APPLICATION_VERSION = "2.0"
SCHEMA_VERSION = 5

ADC_MAX_CODE = 4095.0
ADC_MID_CODE = ADC_MAX_CODE / 2.0
ADC_VREF = 3.3
CURRENT_FULL_SCALE_A = 100.0

# ESP: Rangos simétricos de tensión respecto de 0 V (level shifter Vref/2 restado).
# Coinciden con las entradas del divisor resistivo J18 y el rango directo del ADC.
# ENG: Voltage ranges symmetrical about 0 V (level shifter Vref/2 subtracted). They match the inputs
# of the J18 resistive divider and the direct ADC range.
VOLTAGE_RANGES: dict[str, dict[str, float]] = {
    name: {
        "full_scale_v": full_scale_v,
        "gain": (2.0 * full_scale_v) / ADC_MAX_CODE,
        "offset": -full_scale_v,
        "y_min": -full_scale_v,
        "y_max": full_scale_v,
    }
    for name, full_scale_v in (
        ("ADC (±1,65 V)", ADC_VREF / 2.0),
        ("0,1 V", 0.1),
        ("1 V", 1.0),
        ("10 V", 10.0),
        ("100 V", 100.0),
        ("220 Vrms (±400 V)", 400.0),
    )
}
DEFAULT_VOLTAGE_RANGE = "10 V"
VOLTAGE_RANGE_BY_ID: dict[int, str] = {
    1: "0,1 V",
    2: "1 V",
    3: "10 V",
    4: "100 V",
    5: "220 Vrms (±400 V)",
}

DEFAULTS: dict[str, Any] = {
    "communication": {"last_port": "", "baud_rate": 921600,
        "read_timeout_s": 0.1, "stale_timeout_s": 2.0,
        "auto_reconnect": False, "max_retries": 3,
        "retry_initial_s": 1.0, "retry_backoff_max_s": 10.0,
        "auto_connect": False, "clear_parser_on_reconnect": True,
        "show_uart": False},
    "acquisition": {"history_s": 0.1, "plot_refresh_ms": 40,
        "max_visible_samples": 10000, "visual_pause_only": True,
        "preserve_capture": True, "display_mode": "Fija (trigger)"},
    "visualization": {"autoscale": False,
        "y_min": VOLTAGE_RANGES[DEFAULT_VOLTAGE_RANGE]["y_min"],
        "y_max": VOLTAGE_RANGES[DEFAULT_VOLTAGE_RANGE]["y_max"],
        "voltage_color": "#1677B8", "current_color": "#D88716",
        "show_voltage": True, "show_current": True, "curve_width": 2.0,
        "show_points": False},
    "scaling": {
        "voltage_range": DEFAULT_VOLTAGE_RANGE,
        "voltage_zero_code": ADC_MID_CODE,
        "current_zero_code": ADC_MID_CODE,
        "current_auto_zero": True,
        "voltage_gain": VOLTAGE_RANGES[DEFAULT_VOLTAGE_RANGE]["gain"],
        "voltage_offset": VOLTAGE_RANGES[DEFAULT_VOLTAGE_RANGE]["offset"],
        "current_gain": (2.0 * CURRENT_FULL_SCALE_A) / ADC_MAX_CODE,
        "current_offset": -CURRENT_FULL_SCALE_A,
    },
    "magnitudes": {"voltage_decimals": 3, "current_decimals": 3,
        "power_decimals": 2, "frequency_decimals": 2, "pf_decimals": 3,
        "decimal_separator": ",", "frequency_min_hz": 0.0,
        "frequency_max_hz": 100.0, "card_refresh_ms": 100,
        "voltage_unit": "V", "current_unit": "A"},
    "alarms": {"clip_low": 8, "clip_high": 4087,
        "clip_consecutive": 3, "lost_warning_threshold": 1,
        "crc_warning": True, "sequence_warning": True,
        "frequency_warning": True, "clipping_warning": True,
        "timeout_warning": True, "sound": False},
    "logging": {"minimum_level": "INFO", "max_visible_lines": 1000,
        "max_file_bytes": 5_000_000, "save_log": False,
        "export_folder": "", "export_format": "CSV",
        "include_raw": True, "include_processed": True,
        "include_metadata": True},
}

RANGES = {
    "communication/baud_rate": (1200, 4_000_000),
    "communication/read_timeout_s": (0.01, 5.0),
    "communication/stale_timeout_s": (0.1, 60.0),
    "communication/max_retries": (0, 100),
    "acquisition/history_s": (0.0002, 60.0),
    "acquisition/plot_refresh_ms": (10, 2000),
    "acquisition/max_visible_samples": (10, 500000),
    "visualization/y_min": (-1_000_000.0, 1_000_000.0),
    "visualization/y_max": (-1_000_000.0, 1_000_000.0),
    "scaling/voltage_zero_code": (0.0, 65535.0),
    "scaling/current_zero_code": (0.0, 65535.0),
    "scaling/voltage_gain": (-1_000_000.0, 1_000_000.0),
    "scaling/voltage_offset": (-1_000_000.0, 1_000_000.0),
    "scaling/current_gain": (-1_000_000.0, 1_000_000.0),
    "scaling/current_offset": (-1_000_000.0, 1_000_000.0),
    "magnitudes/frequency_max_hz": (0.1, 100000.0),
    "alarms/clip_low": (0, 65535), "alarms/clip_high": (0, 65535),
    "alarms/clip_consecutive": (1, 4096),
    "logging/max_visible_lines": (100, 100000),
}

# ESP: Unidades de presentación admitidas. El protocolo transporta siempre V y A;
# el factor convierte desde esa unidad base a la unidad elegida.
# ENG: Accepted display units. The protocol always carries V and A; the factor converts from that
# base unit to the chosen one.
UNIT_FACTORS = {"V": 1.0, "mV": 1000.0, "A": 1.0, "mA": 1000.0}
CHOICES = {
    "scaling/voltage_range": tuple(VOLTAGE_RANGES.keys()),
    "magnitudes/voltage_unit": ("V", "mV"),
    "magnitudes/current_unit": ("A", "mA"),
}


@dataclass
class LoadResult:
    """ESP: Resultado de carga con advertencias no fatales.
    ENG: Result of loading, with non-fatal warnings.
    """

    values: dict[str, Any]
    warnings: list[str]


class AppConfig:
    """ESP: Acceso central a preferencias y perfiles mediante QSettings.
    ENG: Central access to preferences and profiles with QSettings.
    """

    def __init__(self, settings: QSettings | None = None) -> None:
        self.settings = settings or QSettings(ORGANIZATION_NAME, APPLICATION_NAME)
        result = self.load()
        self.values = result.values
        self.warnings = result.warnings

    def load(self) -> LoadResult:
        """ESP: Carga, migra y valida sin impedir el arranque.
        ENG: Loads, migrates and validates without preventing the start.
        """
        warnings = []
        raw = self.settings.value("preferences_json", "")
        try:
            document = json.loads(raw) if raw else {}
        except (TypeError, json.JSONDecodeError):
            document = {}
            warnings.append("Configuración dañada; se usaron valores predeterminados.")
        version = document.get("schema_version", SCHEMA_VERSION if not raw else 1) if isinstance(document, dict) else 1
        source = document.get("values", document) if isinstance(document, dict) else {}
        if version < SCHEMA_VERSION:
            source = self._migrate(source, version)
            warnings.append(f"Configuración migrada del esquema {version} al {SCHEMA_VERSION}.")
        values = self.validate(source, warnings)
        return LoadResult(values, warnings)

    @staticmethod
    def _migrate(source: Any, version: int) -> Any:
        """ESP: Migra escalas heredadas en cuentas crudas (0..4095) al esquema centrado en cero.
        ENG: Migrates old scales in raw counts (0..4095) to the zero-centred scheme.
        """
        if not isinstance(source, dict):
            return source
        migrated = deepcopy(source)
        if version < 5:
            scaling = migrated.get("scaling")
            if isinstance(scaling, dict):
                if scaling.get("voltage_gain") == 1.0 and scaling.get("voltage_offset") == 0.0:
                    scaling["voltage_range"] = DEFAULT_VOLTAGE_RANGE
                    scaling["voltage_gain"] = DEFAULTS["scaling"]["voltage_gain"]
                    scaling["voltage_offset"] = DEFAULTS["scaling"]["voltage_offset"]
                if scaling.get("current_gain") == 1.0 and scaling.get("current_offset") == 0.0:
                    scaling["current_gain"] = DEFAULTS["scaling"]["current_gain"]
                    scaling["current_offset"] = DEFAULTS["scaling"]["current_offset"]
            visual = migrated.get("visualization")
            if isinstance(visual, dict) and visual.get("y_min") == 0 and visual.get("y_max") == 4095:
                visual["y_min"] = DEFAULTS["visualization"]["y_min"]
                visual["y_max"] = DEFAULTS["visualization"]["y_max"]
        return migrated

    @staticmethod
    def validate(source: Any, warnings: list[str] | None = None) -> dict[str, Any]:
        """ESP: Conserva campos válidos y reemplaza únicamente los inválidos.
        ENG: Keeps the valid fields and replaces only the invalid ones.
        """
        messages = warnings if warnings is not None else []
        result = deepcopy(DEFAULTS)
        if not isinstance(source, dict):
            messages.append("La configuración no es un objeto.")
            return result
        for section in source:
            if section not in DEFAULTS:
                messages.append(f"Sección desconocida ignorada: {section}.")
        for section, defaults in DEFAULTS.items():
            supplied = source.get(section, {})
            if not isinstance(supplied, dict):
                messages.append(f"Sección inválida: {section}.")
                continue
            for key in supplied:
                if key not in defaults:
                    messages.append(f"Campo desconocido ignorado: {section}/{key}.")
            for key, default in defaults.items():
                value = supplied.get(key, default)
                if isinstance(default, float) and isinstance(value, int) and not isinstance(value, bool):
                    value = float(value)
                elif type(value) is not type(default):
                    messages.append(f"Tipo inválido: {section}/{key}.")
                    continue
                bounds = RANGES.get(f"{section}/{key}")
                if bounds and not bounds[0] <= value <= bounds[1]:
                    messages.append(f"Fuera de rango: {section}/{key}.")
                    continue
                choices = CHOICES.get(f"{section}/{key}")
                if choices and value not in choices:
                    messages.append(f"Valor no admitido: {section}/{key}.")
                    continue
                result[section][key] = value
        if result["visualization"]["y_min"] >= result["visualization"]["y_max"]:
            result["visualization"]["y_min"] = DEFAULTS["visualization"]["y_min"]
            result["visualization"]["y_max"] = DEFAULTS["visualization"]["y_max"]
            messages.append("Límites verticales inválidos.")
        if result["alarms"]["clip_low"] >= result["alarms"]["clip_high"]:
            result["alarms"]["clip_low"] = DEFAULTS["alarms"]["clip_low"]
            result["alarms"]["clip_high"] = DEFAULTS["alarms"]["clip_high"]
            messages.append("Umbrales de clipping inválidos.")
        return result

    def save(self) -> None:
        """ESP: Persiste atómicamente según la implementación nativa de QSettings.
        ENG: Saves atomically according to the native QSettings implementation.
        """
        document = {"schema_version": SCHEMA_VERSION, "values": self.values}
        self.settings.setValue("preferences_json", json.dumps(document))
        self.settings.sync()

    def reset_preferences(self) -> None:
        """ESP: Restaura preferencias sin tocar el grupo independiente calibration.
        ENG: Restores preferences without touching the separate calibration group.
        """
        self.values = deepcopy(DEFAULTS)

    def export_profile(self, path: str, name: str) -> None:
        """ESP: Exporta preferencias generales legibles; nunca calibración.
        ENG: Exports readable general preferences; never the calibration.
        """
        document = {"schema_version": SCHEMA_VERSION,
            "exported_at": datetime.now(timezone.utc).isoformat(),
            "application_version": APPLICATION_VERSION, "profile": name,
            "values": self.values}
        Path(path).write_text(json.dumps(document, indent=2, ensure_ascii=False), encoding="utf-8")

    def import_profile(self, path: str) -> tuple[dict[str, Any], list[str]]:
        """ESP: Lee y valida un perfil JSON sin aplicarlo automáticamente.
        ENG: Reads and validates a JSON profile without applying it.
        """
        document = json.loads(Path(path).read_text(encoding="utf-8"))
        if not isinstance(document, dict) or "values" not in document:
            raise ValueError("archivo de perfil inválido")
        warnings: list[str] = []
        values = self.validate(document["values"], warnings)
        return values, warnings

    def profiles(self) -> dict[str, dict[str, Any]]:
        """ESP: Devuelve perfiles integrados y personalizados validados.
        ENG: Returns the validated built-in and custom profiles.
        """
        profiles = {"Laboratorio": deepcopy(DEFAULTS), "Simulación": deepcopy(DEFAULTS)}
        profiles["Simulación"]["communication"]["baud_rate"] = 921600
        raw = self.settings.value("profiles_json", "{}")
        try:
            custom = json.loads(raw)
            if isinstance(custom, dict):
                for name, values in custom.items():
                    if isinstance(name, str) and name not in profiles:
                        profiles[name] = self.validate(values)
        except (TypeError, json.JSONDecodeError):
            pass
        return profiles

    def save_profiles(self, profiles: dict[str, dict[str, Any]]) -> None:
        """ESP: Persiste solo perfiles personalizados.
        ENG: Saves only custom profiles.
        """
        custom = {name: self.validate(value) for name, value in profiles.items()
                  if name not in ("Laboratorio", "Simulación")}
        self.settings.setValue("profiles_json", json.dumps(custom))
        self.settings.sync()
