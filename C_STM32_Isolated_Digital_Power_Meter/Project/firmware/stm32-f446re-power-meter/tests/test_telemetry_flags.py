"""ESP: Registro de bits de `flags`: que ninguno quede sin registrar en algún lado.

`display_tft.c` exige en compilación que MEAS_FLAG_DEFINED_MASK, de
`telemetry.h`, sea igual a la lista de bits que registra el adaptador de la
pantalla. Lo que la compilación no puede ver es un MEAS_FLAG_* definido en
`telemetry.h` y olvidado en esa misma máscara, porque C no permite recorrer
los #define de un archivo. Estas pruebas leen el encabezado como texto y
cierran ese hueco, y además verifican que el visor de la PC y el smoke test
de placa conozcan cada bit con el mismo valor.
ENG: Register of the bits of `flags`: none can be left out.
`display_tft.c` checks at compile time that MEAS_FLAG_DEFINED_MASK equals the list of the display
adapter, but it cannot see a MEAS_FLAG_* missing from that mask. These tests read the header as text
to cover that, and check that the PC viewer and the board smoke test know each bit with the same
value.
"""

import ast
import importlib.util
import re
from pathlib import Path

FIRMWARE_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = FIRMWARE_DIR.parents[1]
TELEMETRY_H = FIRMWARE_DIR / "Core" / "Inc" / "telemetry.h"
ADAPTER_H = FIRMWARE_DIR / "Core" / "Inc" / "medidas_adaptador.h"
SMOKE_TEST = FIRMWARE_DIR / "tests" / "board_smoke_test.py"
VIEWER_PROTOCOL = REPO_ROOT / "software" / "uart_adc_viewer" / "adc_viewer" / "protocol.py"

SINGLE_BIT = re.compile(r"^#define\s+(\w+)\s+\(1UL\s*<<\s*(\d+)\)", re.MULTILINE)
RANGE_MASK = "MEAS_FLAG_VOLTAGE_RANGE_MASK"
RANGE_BITS = 0x7 << 8


def macro_body(text, name):
    """ESP: Devuelve el cuerpo de un #define, uniendo las líneas continuadas.
    ENG: Returns the body of a #define, joining the continued lines.
    """
    match = re.search(rf"^#define\s+{name}\b((?:.*\\\n)*.*)$", text, re.MULTILINE)
    assert match, f"{name} no está definido"
    return match.group(1).replace("\\\n", " ")


def single_bits(path, prefix):
    """ESP: Bits de un solo valor definidos con `(1UL << n)` y el prefijo dado.
    ENG: Single-value bits defined with `(1UL << n)` and the given prefix.
    """
    text = path.read_text(encoding="utf-8")
    return {name: 1 << int(bit) for name, bit in SINGLE_BIT.findall(text)
            if name.startswith(prefix)}


def telemetry_flags():
    return single_bits(TELEMETRY_H, "MEAS_FLAG_")


def test_every_flag_is_in_the_defined_mask():
    text = TELEMETRY_H.read_text(encoding="utf-8")
    listed = set(re.findall(r"MEAS_FLAG_\w+", macro_body(text, "MEAS_FLAG_DEFINED_MASK")))
    defined = set(telemetry_flags()) | {RANGE_MASK}
    assert defined - listed == set(), "definidos y fuera de MEAS_FLAG_DEFINED_MASK"
    assert listed - defined == set(), "en la máscara pero no definidos"


def test_flags_do_not_overlap():
    flags = telemetry_flags()
    values = list(flags.values())
    assert len(values) == len(set(values)), "dos banderas comparten bit"
    assert all(value & RANGE_BITS == 0 for value in values), "pisan los bits 8..10"


def test_adapter_copies_have_the_same_values():
    adapter = single_bits(ADAPTER_H, "MEDIDAS_FLAG_")
    for name, value in telemetry_flags().items():
        copy = "MEDIDAS_FLAG_" + name[len("MEAS_FLAG_"):]
        assert adapter.get(copy) == value, copy


def test_viewer_knows_every_flag():
    spec = importlib.util.spec_from_file_location("viewer_protocol", VIEWER_PROTOCOL)
    protocol = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(protocol)
    for name, value in telemetry_flags().items():
        constant = "POWER_FLAG_" + name[len("MEAS_FLAG_"):]
        assert getattr(protocol, constant, None) == value, constant
    assert protocol.POWER_FLAG_VOLTAGE_RANGE_MASK == RANGE_BITS


def test_smoke_test_counts_every_flag():
    tree = ast.parse(SMOKE_TEST.read_text(encoding="utf-8"))
    table = next(node.value for node in tree.body
                 if isinstance(node, ast.Assign)
                 and any(getattr(target, "id", None) == "MEAS_FLAGS" for target in node.targets))
    # ESP: La tabla escribe los bits como 1 << n, que literal_eval no acepta: se
    # evalúa sólo ese nodo, sin builtins.
    # ENG: The table writes the bits as 1 << n, which literal_eval does not accept: only that node
    # is evaluated, without builtins.
    counted = dict(eval(compile(ast.Expression(table), str(SMOKE_TEST), "eval"),
                        {"__builtins__": {}}))
    for name, value in telemetry_flags().items():
        assert counted.get(name[len("MEAS_FLAG_"):]) == value, name
