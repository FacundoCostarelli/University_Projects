"""ESP: Genera el registro de calibración compilado dentro del firmware.

Uso:
    python tools/generate_calibration_data.py <coeficientes.json> --salida <archivo.c|archivo.h>

Con `.c` escribe `Core/Src/calibration_data.c` (el registro que carga
`calibration_table_init()` al arrancar); con `.h`, un fixture de prueba con
el arreglo de bytes. El formato es el registro v2 de `calibration_record.c`
(144 bytes, little-endian, CRC-32 IEEE) y los límites son los de
`calibration_table.c` (D2 del plan de calibración por rango): un JSON que el
firmware rechazaría se rechaza acá, antes de compilar.

JSON:
    {
      "origen": "...",                     (opcional)
      "informe": ["docs/calibration/...md"], (ruta o lista de rutas desde la raíz)
      "fecha": "AAAA-MM-DD",
      "current_range_id": 1,               (o "100A_1V")
      "reference_voltage": 3.3,
      "tension": {"0V1" | "1V" | "10V" | "100V" | "220V":
                  {"gain", "offset", "validado", "phase_delay_us", "fase_validada"}},
      "corriente": {"100A_1V" | "60A_1V" | "50A_1V" | "30A_1V":
                    {"gain", "offset", "validado"}}
    }

Los coeficientes se aplican por muestra sobre la tensión del pin:
x = gain · v_pin + offset (tensión en V/V y V; corriente en A/V y A). Los
slots ausentes van con la nominal y sin validar.
ENG: Generates the calibration record compiled into the firmware.
Usage: python tools/generate_calibration_data.py <coefficients.json> --salida <file.c|file.h>
With `.c` it writes `Core/Src/calibration_data.c`, loaded by `calibration_table_init()`; with `.h`,
a test fixture with the byte array. The format is the v2 record of `calibration_record.c` (144
bytes, little-endian, CRC-32 IEEE) and the limits are those of `calibration_table.c`: a JSON that
the firmware would reject is rejected here.
JSON keys: origen = origin (optional), informe = report path or list of paths, fecha = date, tension
= voltage ranges, corriente = current sensors, validado = validated, fase_validada = phase
validated.
The coefficients are applied per sample to the pin voltage: x = gain · v_pin + offset (voltage in
V/V and V; current in A/V and A). Missing slots use the nominal values, not validated.
"""

import argparse
import json
import math
import pathlib
import struct
import sys
import zlib

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]

RECORD_MAGIC = 0x4C434D50
RECORD_VERSION = 2
PAYLOAD_SIZE = 132
RECORD_SIZE = 144
PAYLOAD_FORMAT = "<12f10f6ff4I"

# ESP: Mismos valores que calibration_table.c; FirmwareConstantsTests lo verifica.
# ENG: Same values as calibration_table.c; FirmwareConstantsTests checks it.
VOLTAGE_GAIN_TOLERANCE = 0.40
CURRENT_GAIN_TOLERANCE = 0.10
REST_NOMINAL_V = 1.65
REST_TOLERANCE = 0.15
AFE_GAIN_X13_LOW = 13.0
AFE_GAIN_X13_HIGH = 13.5
AFE_GAIN_X1_LOW = 26.0 / 27.0
AFE_GAIN_X1_HIGH = 1.0
MAX_PHASE_DELAY_US = 500.0
REFERENCE_MIN_V = 3.0
REFERENCE_MAX_V = 3.6
# ESP: Margen relativo para que lo que se acepta acá no quede en el borde de
# float32 del firmware.
# ENG: Relative margin so that what is accepted here is not at the float32 limit of the firmware.
EDGE_MARGIN = 1.0e-6

VREF_HALF_V = 1.65
NOMINAL_REFERENCE_V = 3.3
CURRENT_IDENTITY = (1.0, -1.65)

VOLTAGE_SLOTS = {"0V1": 1, "1V": 2, "10V": 3, "100V": 4, "220V": 5}
VOLTAGE_FULL_SCALE_V = {0: 1.65, 1: 0.1, 2: 1.0, 3: 10.0, 4: 100.0, 5: 400.0}
PHASE_SLOTS = ("100V", "220V")
CURRENT_SLOTS = {"100A_1V": 1, "60A_1V": 2, "50A_1V": 3, "30A_1V": 4}
SENSOR_NOMINAL_A = {0: 0.0, 1: 100.0, 2: 60.0, 3: 50.0, 4: 30.0}
VOLTAGE_KEYS = {"gain", "offset", "validado", "phase_delay_us", "fase_validada"}
CURRENT_KEYS = {"gain", "offset", "validado"}
TOP_LEVEL_KEYS = {"origen", "informe", "fecha", "current_range_id",
                  "reference_voltage", "tension", "corriente"}
# ESP: Mayor float32 finito: un valor mayor no se puede serializar.
# ENG: Largest finite float32: a larger value cannot be serialized.
FLOAT32_MAX = 3.4028234663852886e38

BYTES_PER_LINE = 10


class CalibrationDataError(ValueError):
    """ESP: El JSON no cumple el formato o los límites del registro.
    ENG: The JSON does not meet the format or the limits of the record.
    """


def crc32(data: bytes) -> int:
    """ESP: CRC-32 IEEE 802.3 reflejado, el mismo de calibration_record.c.
    ENG: Reflected CRC-32 IEEE 802.3, the same as calibration_record.c.
    """
    return zlib.crc32(data) & 0xFFFFFFFF


def nominal_voltage_gain(name: str) -> float:
    """ESP: Ganancia nominal V_FS/1,65 de una escala de tensión.
    ENG: Nominal gain V_FS/1.65 of a voltage range.
    """
    return VOLTAGE_FULL_SCALE_V[VOLTAGE_SLOTS[name]] / VREF_HALF_V


def current_windows(slot: int) -> list:
    """ESP: Ventanas de ganancia de un sensor: hipótesis ×13,5 y ×1 de U11A.
    ENG: Gain windows of a sensor: ×13.5 and ×1 hypotheses of U11A.
    """
    per_volt = SENSOR_NOMINAL_A[slot]
    return [
        (per_volt / AFE_GAIN_X13_HIGH * (1 - CURRENT_GAIN_TOLERANCE),
         per_volt / AFE_GAIN_X13_LOW * (1 + CURRENT_GAIN_TOLERANCE)),
        (per_volt / AFE_GAIN_X1_HIGH * (1 - CURRENT_GAIN_TOLERANCE),
         per_volt / AFE_GAIN_X1_LOW * (1 + CURRENT_GAIN_TOLERANCE)),
    ]


def inside(value: float, low: float, high: float) -> bool:
    """ESP: Indica si value cae en [low, high] con margen de borde.
    ENG: Tells whether value is in [low, high] with an edge margin.
    """
    span = max(abs(low), abs(high)) * EDGE_MARGIN
    return (low + span) <= value <= (high - span)


def finite_number(value, where: str) -> float:
    """ESP: Convierte a float y exige que sea finito y representable en float32.
    ENG: Converts to float and requires it to be finite and representable in float32.
    """
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise CalibrationDataError(f"{where}: se esperaba un número")
    try:
        number = float(value)
    except OverflowError as error:
        raise CalibrationDataError(f"{where}: el valor no entra en float32") from error
    if not math.isfinite(number):
        raise CalibrationDataError(f"{where}: el valor no es finito")
    if abs(number) > FLOAT32_MAX:
        raise CalibrationDataError(f"{where}: el valor no entra en float32")
    return number


def flag(slot_data: dict, key: str, where: str) -> bool:
    """ESP: Lee validado o fase_validada; sólo se admiten true y false.
    ENG: Reads validado or fase_validada; only true and false are accepted.
    """
    value = slot_data.get(key, False)
    if not isinstance(value, bool):
        raise CalibrationDataError(f"{where}.{key}: se esperaba true o false")
    return value


def measured(slot_data: dict, key: str, where: str) -> float:
    """ESP: Lee un valor que el slot validado tiene que traer medido.
    ENG: Reads a value that the validated slot must bring measured.
    """
    if key not in slot_data:
        raise CalibrationDataError(f"{where}: validado exige '{key}' medido")
    return finite_number(slot_data[key], f"{where}.{key}")


def section(data: dict, key: str, allowed_keys: set) -> dict:
    """ESP: Devuelve tension o corriente como diccionario de slots verificados.
    ENG: Returns tension or corriente as a dictionary of checked slots.
    """
    slots = data.get(key, {})
    if not isinstance(slots, dict):
        raise CalibrationDataError(f"{key}: se esperaba un objeto")
    for name, slot_data in slots.items():
        if not isinstance(slot_data, dict):
            raise CalibrationDataError(f"{key}.{name}: se esperaba un objeto")
        unknown = set(slot_data) - allowed_keys
        if unknown:
            raise CalibrationDataError(f"{key}.{name}: campos desconocidos {sorted(unknown)}")
    return slots


def check_slot(gain: float, offset: float, windows: list, where: str) -> None:
    """ESP: Verifica ganancia y reposo implícito −offset/gain de un slot validado.
    ENG: Checks the gain and implicit rest level −offset/gain of a validated slot.
    """
    if not any(inside(gain, low, high) for low, high in windows):
        allowed = " o ".join(f"[{low:.6g}, {high:.6g}]" for low, high in windows)
        raise CalibrationDataError(f"{where}: ganancia {gain:.6g} fuera de {allowed}")
    rest_v = -offset / gain
    low = REST_NOMINAL_V * (1 - REST_TOLERANCE)
    high = REST_NOMINAL_V * (1 + REST_TOLERANCE)
    if not inside(rest_v, low, high):
        raise CalibrationDataError(
            f"{where}: reposo implícito {rest_v:.4f} V fuera de [{low:.4f}, {high:.4f}] V"
        )


def parse_sensor(value) -> int:
    """ESP: Lee current_range_id como número o como nombre de sensor.
    ENG: Reads current_range_id as a number or as a sensor name.
    """
    if isinstance(value, str) and value in CURRENT_SLOTS:
        return CURRENT_SLOTS[value]
    if isinstance(value, int) and not isinstance(value, bool) and 1 <= value <= 4:
        return value
    raise CalibrationDataError("current_range_id: se espera 1..4 o un nombre de sensor")


def parse_voltage(data: dict, record: dict) -> None:
    """ESP: Carga las escalas de tensión, con su fase.
    ENG: Loads the voltage ranges, with their phase.
    """
    for name, slot_data in section(data, "tension", VOLTAGE_KEYS).items():
        if name not in VOLTAGE_SLOTS:
            raise CalibrationDataError(f"tension.{name}: escala desconocida")
        slot = VOLTAGE_SLOTS[name]
        where = f"tension.{name}"
        validated = flag(slot_data, "validado", where)
        if validated:
            gain = measured(slot_data, "gain", where)
            offset = measured(slot_data, "offset", where)
        else:
            gain = finite_number(slot_data.get("gain", nominal_voltage_gain(name)), where)
            offset = finite_number(slot_data.get("offset", -VOLTAGE_FULL_SCALE_V[slot]), where)
        record["voltage"][slot] = (gain, offset)
        record["phase"][slot] = finite_number(slot_data.get("phase_delay_us", 0.0), where)
        if validated:
            record["voltage_mask"] |= 1 << slot
            nominal = nominal_voltage_gain(name)
            check_slot(gain, offset, [(nominal * (1 - VOLTAGE_GAIN_TOLERANCE),
                                       nominal * (1 + VOLTAGE_GAIN_TOLERANCE))], where)
        if flag(slot_data, "fase_validada", where):
            parse_phase(name, slot, slot_data, record)


def parse_phase(name: str, slot: int, slot_data: dict, record: dict) -> None:
    """ESP: Verifica una fase validada: escala, tensión validada y retardo medido.
    ENG: Checks a validated phase: range, validated voltage and measured delay.
    """
    where = f"tension.{name}.fase_validada"
    if name not in PHASE_SLOTS:
        raise CalibrationDataError(f"{where}: la fase sólo se valida en 100V y 220V")
    if slot_data.get("validado", False) is not True:
        raise CalibrationDataError(f"{where}: exige validado en la misma escala")
    if "phase_delay_us" not in slot_data:
        raise CalibrationDataError(f"{where}: exige 'phase_delay_us' medido")
    if abs(record["phase"][slot]) > MAX_PHASE_DELAY_US:
        raise CalibrationDataError(
            f"{where}: retardo {record['phase'][slot]} µs fuera de ±{MAX_PHASE_DELAY_US} µs"
        )
    record["phase_mask"] |= 1 << slot


def parse_current(data: dict, record: dict) -> None:
    """ESP: Carga los sensores de corriente.
    ENG: Loads the current sensors.
    """
    for name, slot_data in section(data, "corriente", CURRENT_KEYS).items():
        if name not in CURRENT_SLOTS:
            raise CalibrationDataError(f"corriente.{name}: sensor desconocido")
        slot = CURRENT_SLOTS[name]
        where = f"corriente.{name}"
        validated = flag(slot_data, "validado", where)
        if validated:
            gain = measured(slot_data, "gain", where)
            offset = measured(slot_data, "offset", where)
        else:
            gain = finite_number(slot_data.get("gain", CURRENT_IDENTITY[0]), where)
            offset = finite_number(slot_data.get("offset", CURRENT_IDENTITY[1]), where)
        record["current"][slot] = (gain, offset)
        if validated:
            record["current_mask"] |= 1 << slot
            check_slot(gain, offset, current_windows(slot), where)


def report_paths(data: dict, repo_root: pathlib.Path) -> list:
    """ESP: Lee informe como una ruta o como lista de rutas, una por informe.
    ENG: Reads informe as a path or as a list of paths, one per report.
    """
    reports = data.get("informe")
    if isinstance(reports, str):
        reports = [reports]
    if (not isinstance(reports, list) or not reports or
            not all(isinstance(path, str) and path for path in reports)):
        raise CalibrationDataError("informe: falta la ruta del informe (texto o lista)")
    return [repo_root / path for path in reports]


def parse_header(data: dict, repo_root: pathlib.Path) -> dict:
    """ESP: Lee informe, sensor y referencia, y arma el registro nominal.
    ENG: Reads report, sensor and reference, and builds the nominal record.
    """
    if not isinstance(data, dict):
        raise CalibrationDataError("el JSON tiene que ser un objeto")
    unknown = set(data) - TOP_LEVEL_KEYS
    if unknown:
        raise CalibrationDataError(f"campos desconocidos {sorted(unknown)}")
    reports = report_paths(data, repo_root)
    reference = finite_number(data.get("reference_voltage", NOMINAL_REFERENCE_V),
                              "reference_voltage")
    if not REFERENCE_MIN_V <= reference <= REFERENCE_MAX_V:
        raise CalibrationDataError("reference_voltage: fuera de 3,0..3,6 V")
    return {
        "reports": reports,
        "voltage": {slot: (fs / VREF_HALF_V, -fs) for slot, fs in VOLTAGE_FULL_SCALE_V.items()},
        "current": {slot: CURRENT_IDENTITY for slot in SENSOR_NOMINAL_A},
        "phase": {slot: 0.0 for slot in VOLTAGE_FULL_SCALE_V},
        "reference": reference,
        "sensor": parse_sensor(data.get("current_range_id")),
        "voltage_mask": 0,
        "current_mask": 0,
        "phase_mask": 0,
    }


def build_record(data: dict, repo_root: pathlib.Path = REPO_ROOT) -> bytes:
    """ESP: Valida el JSON y devuelve los 144 bytes del registro.
    ENG: Validates the JSON and returns the 144 bytes of the record.
    """
    record = parse_header(data, repo_root)
    parse_voltage(data, record)
    parse_current(data, record)
    if record["phase_mask"] and not record["current_mask"] & (1 << record["sensor"]):
        raise CalibrationDataError(
            "fase_validada: exige validado el sensor current_range_id"
        )
    if record["voltage_mask"] or record["current_mask"]:
        for report in record["reports"]:
            if not report.is_file():
                raise CalibrationDataError(f"informe: {report} no existe")
    payload = struct.pack(
        PAYLOAD_FORMAT,
        *[value for slot in sorted(record["voltage"]) for value in record["voltage"][slot]],
        *[value for slot in sorted(record["current"]) for value in record["current"][slot]],
        *[record["phase"][slot] for slot in sorted(record["phase"])],
        record["reference"],
        record["sensor"],
        record["voltage_mask"],
        record["current_mask"],
        record["phase_mask"],
    )
    body = struct.pack("<IHH", RECORD_MAGIC, RECORD_VERSION, PAYLOAD_SIZE) + payload
    return body + struct.pack("<I", crc32(body))


def byte_lines(record: bytes) -> str:
    """ESP: Formatea los bytes como inicializador C.
    ENG: Formats the bytes as a C initializer.
    """
    lines = []
    for start in range(0, len(record), BYTES_PER_LINE):
        chunk = record[start:start + BYTES_PER_LINE]
        lines.append("    " + ", ".join(f"0x{byte:02X}U" for byte in chunk) + ",")
    lines[-1] = lines[-1].rstrip(",")
    return "\n".join(lines)


def provenance(source_name: str, data: dict) -> str:
    """ESP: Comentario de trazabilidad: fuente, informe, fecha y origen.
    ENG: Traceability comment: source, report, date and origin.
    """
    reports = data["informe"] if isinstance(data["informe"], list) else [data["informe"]]
    lines = [
        f" *  Fuente / Source: {source_name}",
        *[f" *  Informe / Report: {report}" for report in reports],
        f" *  Fecha / Date: {data.get('fecha', 'sin fecha')}",
    ]
    if "origen" in data:
        lines.append(f" *  Origen / Origin: {data['origen']}")
    # ESP: Un */ en el texto cerraría el comentario C generado.
    # ENG: A */ in the text would close the generated C comment.
    return "\n".join(line.replace("*/", "* /") for line in lines)


def render_c(record: bytes, source_name: str, data: dict) -> str:
    """ESP: Genera calibration_data.c con el registro.
    ENG: Generates calibration_data.c with the record.
    """
    return (
        "/*! @file calibration_data.c\n"
        " *  @brief ESP: Registro de calibración compilado.\n"
        " *         ENG: Compiled calibration record.\n"
        " *\n"
        " *  ESP: Generado por tools/generate_calibration_data.py; no se edita a mano.\n"
        " *  ENG: Generated by tools/generate_calibration_data.py; do not edit by hand.\n"
        f"{provenance(source_name, data)}\n"
        " */\n"
        '#include "calibration_data.h"\n'
        "\n"
        "#include <stddef.h>\n"
        "\n"
        f"#define CALIBRATION_DATA_SIZE {len(record)}U\n"
        "\n"
        "static const uint8_t calibration_data_bytes[CALIBRATION_DATA_SIZE] = {\n"
        f"{byte_lines(record)}}};\n"
        "\n"
        "void calibration_data_get(const uint8_t **data, uint32_t *size)\n"
        "{\n"
        "  if ((data == NULL) || (size == NULL))\n"
        "  {\n"
        "    return;\n"
        "  }\n"
        "  *data = calibration_data_bytes;\n"
        "  *size = CALIBRATION_DATA_SIZE;\n"
        "}\n"
    )


def render_header(record: bytes, source_name: str, data: dict) -> str:
    """ESP: Genera un fixture de prueba con el arreglo de bytes.
    ENG: Generates a test fixture with the byte array.
    """
    return (
        "/*! @file calibration_record_ejemplo.h\n"
        " *  @brief ESP: Registro de calibración de ejemplo para pruebas de host.\n"
        " *         ENG: Example calibration record for host tests.\n"
        " *\n"
        " *  ESP: Generado por tools/generate_calibration_data.py; no se edita a mano.\n"
        " *  ENG: Generated by tools/generate_calibration_data.py; do not edit by hand.\n"
        f"{provenance(source_name, data)}\n"
        " */\n"
        "#ifndef POWERMETER_TESTS_FIXTURES_CALIBRATION_RECORD_EJEMPLO_H_\n"
        "#define POWERMETER_TESTS_FIXTURES_CALIBRATION_RECORD_EJEMPLO_H_\n"
        "\n"
        "#include <stdint.h>\n"
        "\n"
        f"#define CALIBRATION_RECORD_EJEMPLO_SIZE {len(record)}U\n"
        "\n"
        "static const uint8_t\n"
        "    calibration_record_ejemplo[CALIBRATION_RECORD_EJEMPLO_SIZE] = {\n"
        f"{byte_lines(record)}}};\n"
        "\n"
        "#endif /* POWERMETER_TESTS_FIXTURES_CALIBRATION_RECORD_EJEMPLO_H_ */\n"
    )


def main(argv=None) -> int:
    """ESP: Punto de entrada de la línea de comandos.
    ENG: Command line entry point.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("coeficientes", type=pathlib.Path)
    parser.add_argument("--salida", type=pathlib.Path, required=True)
    args = parser.parse_args(argv)
    try:
        data = json.loads(args.coeficientes.read_text(encoding="utf-8"))
        record = build_record(data)
    except (OSError, json.JSONDecodeError, CalibrationDataError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1
    renderer = render_header if args.salida.suffix == ".h" else render_c
    args.salida.write_text(renderer(record, args.coeficientes.name, data),
                           encoding="utf-8", newline="\n")
    print(f"{args.salida}: {len(record)} bytes, CRC 0x{crc32(record[:-4]):08X}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
