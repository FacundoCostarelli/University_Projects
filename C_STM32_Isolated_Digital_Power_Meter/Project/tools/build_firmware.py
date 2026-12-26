#!/usr/bin/env python3
"""ESP: build_firmware.py — Herramienta multiplataforma de compilación y verificación de firmware.

Diseñado para funcionar en múltiples PCs (Windows nativo y Linux / WSL).
Detecta automáticamente las instalaciones de STM32CubeIDE, CubeProgrammer,
CubeMX y compiladores GCC / ARM-GCC.

Uso:
    python tools/build_firmware.py --info          # Muestra herramientas detectadas
    python tools/build_firmware.py --build         # Compila el firmware oficial
    python tools/build_firmware.py --test          # Ejecuta pruebas C en el host
    python tools/build_firmware.py --all           # Build + pruebas de host y PC
    python tools/build_firmware.py --flash         # Flashea la placa explícitamente
ENG: build_firmware.py — Multiplatform tool to build and check the firmware (native Windows and
Linux / WSL).
It finds STM32CubeIDE, CubeProgrammer, CubeMX and the GCC / ARM-GCC compilers.
Usage: --info shows the tools found; --build builds the official firmware; --test runs the C tests
on the host; --all does build + host and PC tests; --flash programs the board.
"""

import argparse
import glob
import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
FIRMWARE_DIR = REPO_ROOT / "firmware" / "stm32-f446re-power-meter"

# ESP: Configuraciones que el build oficial compila; cada una tiene que cerrar en
# 0 errores y 0 warnings por su cuenta.
# ENG: Configurations built by the official build; each one must finish with 0 errors and 0
# warnings.
REQUIRED_CONFIGURATIONS = ("Debug", "Release")

# ESP: Encabezado de cada compilación de la CLI de STM32CubeIDE, su línea de
# resumen y los diagnósticos de gcc y ld que conviene mostrar si algo falla.
# ENG: Header of each build of the STM32CubeIDE CLI, its summary line and the gcc and ld messages
# worth showing if something fails.
CUBEIDE_SECTION_RE = re.compile(
    r"\*\*\*\* (Clean-only build|Build) of configuration (\S+) for project")
CUBEIDE_SUMMARY_RE = re.compile(
    r"Build (?:Finished|Failed)\. (\d+) errors?, (\d+) warnings?\.")
CUBEIDE_DIAGNOSTIC_RE = re.compile(r":\s*(?:fatal )?(?:warning|error):")


def checkout_temp_dir(name):
    """ESP: Devuelve una carpeta temporal propia de esta copia del repositorio.

    Con `git worktree` hay dos copias del mismo proyecto CubeIDE, y las dos se
    llaman `stm32-f446re-power-meter`. Un workspace compartido sólo admite una: la
    segunda importación falla con «already exists in the workspace» y el
    build no compila la copia pedida. Lo mismo vale para los binarios de las
    pruebas de host. El sufijo sale de la ruta del firmware.
    ENG: Returns a temporary folder for this copy of the repository.
    With `git worktree` there are two copies of the CubeIDE project with the same name, and a shared
    workspace only admits one. The suffix comes from the firmware path.
    """
    key = str(FIRMWARE_DIR.resolve()).lower().encode("utf-8")
    suffix = hashlib.sha1(key).hexdigest()[:8]
    return Path(tempfile.gettempdir()) / f"{name}_{suffix}"


def find_windows_cubeide_cli():
    """ESP: Busca stm32cubeidec.exe en rutas comunes o variables de entorno.
    ENG: Looks for stm32cubeidec.exe in common paths or environment variables.
    """
    if os.environ.get("STM32CUBEIDE_PATH"):
        p = Path(os.environ["STM32CUBEIDE_PATH"])
        if p.is_file():
            return str(p)
        candidate = p / "stm32cubeidec.exe"
        if candidate.is_file():
            return str(candidate)

    in_path = shutil.which("stm32cubeidec.exe") or shutil.which("stm32cubeidec")
    if in_path:
        return in_path

    patterns = [
        r"C:\ST\STM32CubeIDE_*\STM32CubeIDE\stm32cubeidec.exe",
        r"D:\ST\STM32CubeIDE_*\STM32CubeIDE\stm32cubeidec.exe",
        r"E:\ST\STM32CubeIDE_*\STM32CubeIDE\stm32cubeidec.exe",
        r"C:\Program Files\STMicroelectronics\STM32CubeIDE_*\STM32CubeIDE\stm32cubeidec.exe",
        r"D:\Program Files\STMicroelectronics\STM32CubeIDE_*\STM32CubeIDE\stm32cubeidec.exe",
    ]
    for pattern in patterns:
        matches = sorted(glob.glob(pattern), reverse=True)
        if matches:
            return matches[0]
    return None


def find_windows_programmer_cli():
    """ESP: Busca STM32_Programmer_CLI.exe.
    ENG: Looks for STM32_Programmer_CLI.exe.
    """
    if os.environ.get("STM32CUBEPROG_PATH"):
        p = Path(os.environ["STM32CUBEPROG_PATH"])
        if p.is_file():
            return str(p)

    in_path = shutil.which("STM32_Programmer_CLI.exe") or shutil.which("STM32_Programmer_CLI")
    if in_path:
        return in_path

    patterns = [
        r"C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe",
        r"D:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe",
        r"C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.*\tools\bin\STM32_Programmer_CLI.exe",
        r"D:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.*\tools\bin\STM32_Programmer_CLI.exe",
    ]
    for pattern in patterns:
        matches = sorted(glob.glob(pattern), reverse=True)
        if matches:
            return matches[0]
    return None


def find_windows_cubemx():
    """ESP: Busca STM32CubeMX.exe.
    ENG: Looks for STM32CubeMX.exe.
    """
    patterns = [
        r"C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX\STM32CubeMX.exe",
        r"D:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX\STM32CubeMX.exe",
    ]
    for pattern in patterns:
        matches = sorted(glob.glob(pattern), reverse=True)
        if matches:
            return matches[0]
    return None


def print_info():
    """ESP: Reporta el estado de herramientas en la máquina actual.
    ENG: Reports the state of the tools on this machine.
    """
    is_win = platform.system() == "Windows"
    print("=" * 60)
    print(f"Sistema Operativo: {platform.system()} ({platform.release()})")
    print("=" * 60)

    if is_win:
        cubeide = find_windows_cubeide_cli()
        prog = find_windows_programmer_cli()
        cubemx = find_windows_cubemx()
        print(f"STM32CubeIDE CLI (headless): {cubeide or 'NO ENCONTRADO'}")
        print(f"STM32CubeProgrammer CLI:     {prog or 'NO ENCONTRADO'}")
        print(f"STM32CubeMX:                 {cubemx or 'NO ENCONTRADO'}")
        print(f"arm-none-eabi-gcc (PATH):    {shutil.which('arm-none-eabi-gcc') or 'No en PATH'}")
        print(f"make (PATH):                 {shutil.which('make') or 'No en PATH'}")
        print(f"gcc host (PATH):             {shutil.which('gcc') or 'No en PATH'}")
    else:
        print(f"gcc (host):                  {shutil.which('gcc') or 'NO ENCONTRADO'}")
        print(f"arm-none-eabi-gcc:           {shutil.which('arm-none-eabi-gcc') or 'NO ENCONTRADO'}")
        print(f"make:                        {shutil.which('make') or 'NO ENCONTRADO'}")
        print(f"qemu-arm:                    {shutil.which('qemu-arm') or 'No instalado'}")


@dataclass
class ConfigurationBuild:
    """ESP: Lo que la salida de la CLI dice de una configuración.
    ENG: What the CLI output says about a configuration.
    """

    builds: int = 0
    unsummarized: int = 0
    errors: int = 0
    warnings: int = 0
    diagnostics: list = field(default_factory=list)


def parse_cubeide_build(output):
    """ESP: Agrupa por configuración las secciones de la salida de la CLI.

    Cada sección empieza en «**** Build of configuration X» (o «Clean-only
    build») y tiene que cerrar con su línea «Build Finished/Failed». Las de
    limpieza suman errores y warnings pero no cuentan como compilación.
    ENG: Groups the sections of the CLI output by configuration.
    Each section starts with «**** Build of configuration X» (or «Clean-only build») and must end
    with its «Build Finished/Failed» line. The cleaning ones add errors and warnings but do not
    count as a build.
    """
    configurations = {}
    current = None
    summarized = True
    for line in output.splitlines():
        section = CUBEIDE_SECTION_RE.search(line)
        if section:
            if current is not None and not summarized:
                current.unsummarized += 1
            current = configurations.setdefault(section.group(2),
                                                ConfigurationBuild())
            if section.group(1) == "Build":
                current.builds += 1
            summarized = False
            continue
        if current is None:
            continue
        summary = CUBEIDE_SUMMARY_RE.search(line)
        if summary:
            current.errors += int(summary.group(1))
            current.warnings += int(summary.group(2))
            summarized = True
        elif CUBEIDE_DIAGNOSTIC_RE.search(line):
            current.diagnostics.append(line.strip())
    if current is not None and not summarized:
        current.unsummarized += 1
    return configurations


def count_text(count, singular, plural):
    """ESP: Escribe una cantidad con el sustantivo en singular o en plural.
    ENG: Writes a quantity with its noun in singular or plural.
    """
    return f"{count} {singular if count == 1 else plural}"


def check_cubeide_build(output, configurations=REQUIRED_CONFIGURATIONS):
    """ESP: Verifica cada configuración por separado en la salida de la CLI.

    Una configuración pasa si se compiló al menos una vez y todas sus
    secciones cerraron con resumen, sin errores ni warnings. No alcanza con
    que la última línea de resumen esté limpia: cada configuración se mira
    por su cuenta. Devuelve (ok, líneas del resumen por configuración).
    ENG: Checks each configuration separately in the CLI output.
    It passes if it was built at least once and all its sections ended with a summary, without
    errors or warnings. Returns (ok, summary lines per configuration).
    """
    parsed = parse_cubeide_build(output)
    ok = True
    lines = []
    for name in configurations:
        build = parsed.get(name)
        if build is None or build.builds == 0:
            ok = False
            lines.append(f"{name}: no se compiló - FALLA")
            continue
        detail = ", ".join((
            count_text(build.builds, "compilación", "compilaciones"),
            count_text(build.errors, "error", "errores"),
            count_text(build.warnings, "warning", "warnings")))
        if build.unsummarized:
            detail += (", " + count_text(build.unsummarized, "sección",
                                         "secciones") + " sin resumen")
        passed = (build.unsummarized == 0 and build.errors == 0 and
                  build.warnings == 0)
        ok = ok and passed
        lines.append(f"{name}: {detail} - {'OK' if passed else 'FALLA'}")
        lines.extend(f"    {diagnostic}" for diagnostic in build.diagnostics)
    return ok, lines


def build_firmware_windows(cubeide_cli, config="all"):
    """ESP: Compila el firmware usando STM32CubeIDE en modo headless.

    Siempre limpia antes de compilar (`-cleanBuild`): un build incremental
    no recompila los .c sin cambios y no vuelve a mostrar sus warnings, así
    que el resumen podría dar 0/0 con un warning en el código.
    ENG: Builds the firmware with STM32CubeIDE in headless mode.
    It always cleans first (`-cleanBuild`): an incremental build does not show again the warnings of
    the unchanged .c files.
    """
    workspace = checkout_temp_dir("cube_headless_ws")
    workspace.mkdir(parents=True, exist_ok=True)
    cmd = [
        cubeide_cli,
        "--launcher.suppressErrors",
        "-nosplash",
        "-data", str(workspace),
        "-application", "org.eclipse.cdt.managedbuilder.core.headlessbuild",
        "-import", str(FIRMWARE_DIR),
        "-cleanBuild", config,
    ]
    print(f"Ejecutando build CubeIDE en: {FIRMWARE_DIR}")
    print(f"Configuración: {config}")
    res = subprocess.run(cmd, capture_output=True, text=True)
    out = res.stdout + res.stderr
    print(out[-3000:] if len(out) > 3000 else out)
    configurations_ok, summary = check_cubeide_build(out)
    print("Resumen por configuración:")
    for line in summary:
        print(f"  {line}")
    if res.returncode == 0 and configurations_ok:
        print("\n>>> BUILD EXITOSO (Debug y Release: 0 errores, 0 warnings)")
        return True
    print(f"\n>>> FALLÓ EL BUILD (código {res.returncode})")
    return False


def build_firmware_linux():
    """ESP: Compila el firmware en Linux/WSL usando la receta ARM independiente.
    ENG: Builds the firmware on Linux/WSL with the independent ARM recipe.
    """
    build_script = REPO_ROOT / "docs" / "audits" / "evidence" / "2026-09-05" / "build_arm.py"
    if not build_script.is_file():
        print(f"Error: no se encontró {build_script}")
        return False
    print("Ejecutando receta de compilación cruzada independiente...")
    res = subprocess.run([sys.executable, str(build_script)], capture_output=True, text=True)
    out = res.stdout + res.stderr
    print(out[-3000:] if len(out) > 3000 else out)
    return res.returncode == 0


def run_host_tests():
    """ESP: Compila y ejecuta las pruebas de host en C.
    ENG: Builds and runs the C host tests.
    """
    gcc = shutil.which("gcc")
    if not gcc:
        print("Aviso: 'gcc' no disponible en este entorno para pruebas de host C.")
        if platform.system() == "Windows":
            print("Sugerencia: ejecutar las pruebas C en WSL o instalar MinGW-w64.")
        return False

    out_dir = checkout_temp_dir("pm_tests")
    out_dir.mkdir(parents=True, exist_ok=True)

    success = True
    print("\n--- Ejecutando test_calibration_record ---")
    cal_bin = out_dir / ("test_calibration_record" + (".exe" if platform.system() == "Windows" else ""))
    cal_cmd = [
        gcc, "-std=c11", "-Wall", "-Wextra",
        f"-I{FIRMWARE_DIR / 'Core' / 'Inc'}",
        str(FIRMWARE_DIR / "tests" / "test_calibration_record.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "calibration_record.c"),
        "-lm", "-o", str(cal_bin)
    ]
    r_compile = subprocess.run(cal_cmd, capture_output=True, text=True)
    if r_compile.returncode != 0:
        print("Error compilando test_calibration_record:", r_compile.stderr)
        success = False
    else:
        r_run = subprocess.run([str(cal_bin)], capture_output=True, text=True)
        if r_run.returncode == 0:
            print("test_calibration_record: APROBADO")
        else:
            print("test_calibration_record: FALLÓ", r_run.stderr)
            success = False

    print("\n--- Ejecutando test_signal_tools ---")
    sig_bin = out_dir / ("test_signal_tools" + (".exe" if platform.system() == "Windows" else ""))
    dsp_sources = [
        str(FIRMWARE_DIR / "Core" / "Src" / "signal_tools.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "signal_processor.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "range_selector.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "fractional_delay.c"),
        str(FIRMWARE_DIR / "Drivers" / "CMSIS" / "DSP" / "Source" / "StatisticsFunctions" / "arm_rms_f32.c"),
        str(FIRMWARE_DIR / "Drivers" / "CMSIS" / "DSP" / "Source" / "StatisticsFunctions" / "arm_mean_f32.c"),
        str(FIRMWARE_DIR / "Drivers" / "CMSIS" / "DSP" / "Source" / "BasicMathFunctions" / "arm_dot_prod_f32.c"),
        str(FIRMWARE_DIR / "Drivers" / "CMSIS" / "DSP" / "Source" / "BasicMathFunctions" / "arm_offset_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_mult_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_rfft_fast_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_rfft_fast_init_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_cfft_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_cfft_init_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_cfft_radix8_f32.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_bitreversal2.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_common_tables.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "cmsis_rfft" / "arm_const_structs.c"),
    ]
    dsp_flags = [
        "-DARM_MATH_CM4", "-DARM_MATH_LOOPUNROLL",
        f"-I{FIRMWARE_DIR / 'Core' / 'Inc'}",
        f"-I{FIRMWARE_DIR / 'Drivers' / 'CMSIS' / 'Include'}",
        f"-I{FIRMWARE_DIR / 'Drivers' / 'CMSIS' / 'DSP' / 'Include'}",
        f"-I{FIRMWARE_DIR / 'Drivers' / 'CMSIS' / 'DSP' / 'PrivateInclude'}",
    ]
    sig_cmd = [
        gcc, "-std=c11", "-Wall", "-Wextra",
        *dsp_flags,
        str(FIRMWARE_DIR / "tests" / "test_signal_tools.c"),
        *dsp_sources,
        "-lm", "-o", str(sig_bin)
    ]
    r_compile_sig = subprocess.run(sig_cmd, capture_output=True, text=True)
    if r_compile_sig.returncode != 0:
        print("Error compilando test_signal_tools:", r_compile_sig.stderr)
        success = False
    else:
        r_run_sig = subprocess.run([str(sig_bin)], capture_output=True, text=True)
        if r_run_sig.returncode == 0:
            print("test_signal_tools: APROBADO (Q1, N, D, THD, RMS, P, S, FP)")
        else:
            print("test_signal_tools: FALLÓ", r_run_sig.stderr)
            success = False

    # ESP: La continuidad de las ventanas se prueba contra el procesador real,
    # con las mismas fuentes DSP que test_signal_tools.
    # ENG: The continuity of the windows is tested against the real processor, with the same DSP
    # sources as test_signal_tools.
    print("\n--- Ejecutando test_measurement_window ---")
    window_bin = out_dir / ("test_measurement_window" + (".exe" if platform.system() == "Windows" else ""))
    window_cmd = [
        gcc, "-std=c11", "-Wall", "-Wextra",
        *dsp_flags,
        str(FIRMWARE_DIR / "tests" / "test_measurement_window.c"),
        str(FIRMWARE_DIR / "Core" / "Src" / "measurement_window.c"),
        *dsp_sources,
        "-lm", "-o", str(window_bin)
    ]
    r_compile_window = subprocess.run(window_cmd, capture_output=True, text=True)
    if r_compile_window.returncode != 0:
        print("Error compilando test_measurement_window:", r_compile_window.stderr)
        success = False
    else:
        r_run_window = subprocess.run([str(window_bin)], capture_output=True, text=True)
        if r_run_window.returncode == 0:
            print("test_measurement_window: APROBADO (huecos, timestamp de ventana y recortes por muestra)")
        else:
            print("test_measurement_window: FALLÓ", r_run_window.stdout, r_run_window.stderr)
            success = False

    # ESP: El error de cada armónico se mide con el código del firmware: la prueba
    # incluye signal_processor.c para llamar a su función estática de
    # armónicos, así que se compila sin ese archivo (issue #31).
    # ENG: The harmonic error is measured with the firmware code: the test includes
    # signal_processor.c to call its static function, so it is built without that file.
    print("\n--- Ejecutando test_harmonic_accuracy ---")
    harmonic_bin = out_dir / ("test_harmonic_accuracy" + (".exe" if platform.system() == "Windows" else ""))
    harmonic_cmd = [
        gcc, "-std=c11", "-Wall", "-Wextra",
        *dsp_flags,
        str(FIRMWARE_DIR / "tests" / "test_harmonic_accuracy.c"),
        *[source for source in dsp_sources
          if not source.endswith("signal_processor.c")],
        "-lm", "-o", str(harmonic_bin)
    ]
    r_compile_harmonic = subprocess.run(harmonic_cmd, capture_output=True, text=True)
    if r_compile_harmonic.returncode != 0:
        print("Error compilando test_harmonic_accuracy:", r_compile_harmonic.stderr)
        success = False
    else:
        r_run_harmonic = subprocess.run([str(harmonic_bin)], capture_output=True, text=True)
        if r_run_harmonic.returncode == 0:
            print("test_harmonic_accuracy: APROBADO (armónicos 2 a 15 entre 49,5 y 50,5 Hz)")
        else:
            print("test_harmonic_accuracy: FALLÓ", r_run_harmonic.stdout, r_run_harmonic.stderr)
            success = False

    # ESP: Suites que se compilan contra los sustitutos de tests/host_stubs. El
    # adaptador de medidas y el formateador de punto fijo no dependen del HAL
    # y se compilan tal cual; la capa de paginas y la telemetria necesitan el
    # sustituto del HAL, que en el caso del display reemplaza tambien al
    # driver del panel para poder verificar la geometria.
    # ENG: Suites built against the stubs of tests/host_stubs. The measurement adapter and the
    # formatter do not depend on the HAL; the page layer and the telemetry need the HAL stub, which
    # also replaces the panel driver.
    stubs_dir = FIRMWARE_DIR / "tests" / "host_stubs"
    display_suites = (
        ("test_medidas_fmt", ["medidas_fmt.c"], [], [],
         "signo, autoescala y redondeo"),
        ("test_medidas_adaptador", ["medidas_adaptador.c"], [], [],
         "unidades, validez, retencion de alarmas y antiguedad"),
        ("test_tft_barras", ["tft_barras.c"], [], [],
         "escala de los armonicos con histeresis, alturas y armonico mayor"),
        ("test_tft_layout",
         ["tft_pantallas.c", "tft_ui.c", "medidas_fmt.c",
          "medidas_adaptador.c", "tft_barras.c"],
         [str(stubs_dir / "ili9341_stub.c")],
         ["-DSTM32F446xx", f"-I{stubs_dir}"],
         "geometria, guiones, redibujado parcial y presupuesto de etapa"),
        ("test_calibration_table",
         ["calibration_table.c", "calibration_record.c", "range_selector.c",
          "calibration_data.c"],
         [], [f"-I{stubs_dir}"],
         "nominal de respaldo, slots por rango, banderas y limites"),
        ("test_fractional_delay", ["fractional_delay.c"],
         [str(FIRMWARE_DIR / "Drivers" / "CMSIS" / "DSP" / "Source" /
              "BasicMathFunctions" / "arm_dot_prod_f32.c")],
         ["-DARM_MATH_CM4", "-DARM_MATH_LOOPUNROLL",
          f"-I{FIRMWARE_DIR / 'Drivers' / 'CMSIS' / 'Include'}",
          f"-I{FIRMWARE_DIR / 'Drivers' / 'CMSIS' / 'DSP' / 'Include'}",
          f"-I{FIRMWARE_DIR / 'Drivers' / 'CMSIS' / 'DSP' / 'PrivateInclude'}"],
         "magnitud y fase hasta 2,5 kHz, retardo entero exacto y cebado"),
        ("test_telemetry_buffer_drop", ["telemetry.c"], [],
         [f"-I{stubs_dir}"],
         "descarte por buffer UART ocupado y consumo de secuencia"),
        ("test_telemetry_status", ["telemetry.c"], [],
         [f"-I{stubs_dir}"],
         "MSG_STATUS: formato, CRC y emision solo con la UART libre"),
        ("test_display_adapter", ["display_adapter.c"], [],
         [f"-I{stubs_dir}"],
         "calidad de la pagina 3: tal cual, o no finita sin datos"),
        ("test_block_timing", ["block_timing.c"], [], [],
         "timestamp por bloque, huecos por tiempo, descartes y desborde"),
        ("test_process_timing", ["process_timing.c"], [], [],
         "ultimo, minimo y maximo, con los bloques que cierran ventana aparte"),
        ("test_page_button", ["page_button.c"], [], [],
         "pulsador NA/NC: rebotes, transicion, intervalo, cable cortado y corto"),
    )
    for suite, modules, extra_sources, extra_flags, detail in display_suites:
        print()
        print(f"--- Ejecutando {suite} ---")
        suite_bin = out_dir / (suite + (".exe" if platform.system() == "Windows" else ""))
        suite_cmd = [
            gcc, "-std=c11", "-Wall", "-Wextra",
            *extra_flags,
            f"-I{FIRMWARE_DIR / 'Core' / 'Inc'}",
            str(FIRMWARE_DIR / "tests" / f"{suite}.c"),
            *[str(FIRMWARE_DIR / "Core" / "Src" / module) for module in modules],
            *extra_sources,
            "-lm", "-o", str(suite_bin)
        ]
        r_compile_suite = subprocess.run(suite_cmd, capture_output=True, text=True)
        if r_compile_suite.returncode != 0:
            print(f"Error compilando {suite}:", r_compile_suite.stderr)
            success = False
            continue
        r_run_suite = subprocess.run([str(suite_bin)], capture_output=True, text=True)
        if r_run_suite.returncode == 0:
            print(f"{suite}: APROBADO ({detail})")
        else:
            print(f"{suite}: FALLO", r_run_suite.stdout, r_run_suite.stderr)
            success = False

    return success


def run_pc_tests():
    """ESP: Ejecuta las suites pytest del lado de la PC.

    Son seis: la del visor UART; las dos del smoke test de placa, la del
    estimador de frecuencia de muestreo y la del transporte —clasificación
    de saltos y buffer del puerto—, que viven junto al script en las pruebas
    del firmware porque es el que las usa; la del registro de bits de
    `flags`, que lee `telemetry.h` y lo compara con el visor y el smoke
    test, y las de las herramientas: el generador del registro de
    calibración y este script, con el control del build por configuración.
    ENG: Runs the pytest suites of the PC side: the UART viewer, the board smoke test, the register
    of the `flags` bits and the tools.
    """
    viewer_dir = REPO_ROOT / "software" / "uart_adc_viewer"
    if not viewer_dir.is_dir():
        print(f"Error: no se encontró {viewer_dir}")
        return False

    env = os.environ.copy()
    env["PYTHONPATH"] = str(viewer_dir)
    command = [sys.executable, "-m", "pytest", "-q"]
    print("\n--- Ejecutando pruebas del visor UART ---")
    result = subprocess.run(
        command,
        cwd=viewer_dir,
        env=env,
        capture_output=True,
        text=True,
    )
    output = result.stdout + result.stderr
    print(output[-3000:] if len(output) > 3000 else output)
    success = result.returncode == 0

    print("\n--- Ejecutando pruebas del smoke test, del registro de bits y de las herramientas ---")
    firmware_tests = [
        str(FIRMWARE_DIR / "tests" / "test_board_smoke_rate.py"),
        str(FIRMWARE_DIR / "tests" / "test_board_smoke_transport.py"),
        str(FIRMWARE_DIR / "tests" / "test_board_smoke_diagnostics.py"),
        str(FIRMWARE_DIR / "tests" / "test_telemetry_flags.py"),
        str(REPO_ROOT / "tools" / "tests" / "test_generate_calibration_data.py"),
        str(REPO_ROOT / "tools" / "tests" / "test_build_firmware.py"),
        str(REPO_ROOT / "tools" / "tests" / "test_build_paper.py"),
    ]
    result_smoke = subprocess.run(
        [sys.executable, "-m", "pytest", "-q", *firmware_tests],
        cwd=REPO_ROOT,
        capture_output=True,
        text=True,
    )
    output_smoke = result_smoke.stdout + result_smoke.stderr
    print(output_smoke[-3000:] if len(output_smoke) > 3000 else output_smoke)

    return success and result_smoke.returncode == 0


def firmware_elf_path(configuration="Debug"):
    """ESP: Devuelve el ELF generado para una configuración de CubeIDE.
    ENG: Returns the ELF generated for a CubeIDE configuration.
    """
    configurations = {"Debug", "Release"}
    if configuration not in configurations:
        raise ValueError(f"Configuración no soportada: {configuration}")
    return FIRMWARE_DIR / configuration / "stm32-f446re-power-meter.elf"


def flash_firmware(elf_path=None, configuration="Debug"):
    """ESP: Graba el firmware en la NUCLEO conectada vía STM32CubeProgrammer.
    ENG: Programs the firmware into the connected NUCLEO with STM32CubeProgrammer.
    """
    if platform.system() != "Windows":
        print("Error: --flash requiere STM32CubeProgrammer CLI en Windows.")
        return False

    prog_cli = find_windows_programmer_cli()
    if not prog_cli:
        print("Error: No se encontró STM32_Programmer_CLI para flashear.")
        return False
    if not elf_path:
        elf_path = firmware_elf_path(configuration)
    if not Path(elf_path).is_file():
        print(f"Error: No existe el binario {elf_path}. Ejecute --build primero.")
        return False
    cmd = [prog_cli, "-c", "port=SWD", "-w", str(elf_path), "-v", "-rst"]
    print(f"Flasheando {elf_path}...")
    res = subprocess.run(cmd, capture_output=True, text=True)
    out = res.stdout + res.stderr
    print(out[-2000:] if len(out) > 2000 else out)
    if "Download verified successfully" in out or "File download complete" in out:
        print("\n>>> FLASHEO Y VERIFICACIÓN EXITOSOS")
        return True
    return False


def main():
    parser = argparse.ArgumentParser(description="Compilación y pruebas de firmware STM32 (Power Meter)")
    parser.add_argument("--info", action="store_true", help="Reporta herramientas disponibles")
    parser.add_argument("--build", action="store_true", help="Compila el firmware")
    parser.add_argument("--test", action="store_true", help="Ejecuta pruebas unitarias de host en C")
    parser.add_argument("--flash", action="store_true", help="Flashea el microcontrolador vía ST-LINK")
    parser.add_argument(
        "--flash-release",
        action="store_true",
        help="Flashea explícitamente el ELF Release vía ST-LINK",
    )
    parser.add_argument(
        "--pc-test",
        action="store_true",
        help="Ejecuta la suite pytest del visor UART",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="Compila y ejecuta las pruebas C y Python; no flashea",
    )
    args = parser.parse_args()

    if len(sys.argv) == 1 or args.info:
        print_info()
        return 0

    success = True
    if args.build or args.all:
        if platform.system() == "Windows":
            cubeide = find_windows_cubeide_cli()
            if cubeide:
                ok = build_firmware_windows(cubeide)
                success = success and ok
            else:
                print("No se encontró stm32cubeidec.exe en rutas estándar.")
                print("Configure la variable de entorno STM32CUBEIDE_PATH con la ruta de instalación.")
                success = False
        else:
            ok = build_firmware_linux()
            success = success and ok

    if args.test or args.all:
        ok = run_host_tests()
        success = success and ok

    if args.pc_test or args.all:
        ok = run_pc_tests()
        success = success and ok

    if args.flash or args.flash_release:
        configuration = "Release" if args.flash_release else "Debug"
        ok = flash_firmware(configuration=configuration)
        success = success and ok

    return 0 if success else 1


if __name__ == "__main__":
    sys.exit(main())
