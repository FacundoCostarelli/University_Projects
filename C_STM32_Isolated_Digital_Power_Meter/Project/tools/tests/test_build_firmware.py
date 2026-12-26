"""ESP: Pruebas de build_firmware.py: selector de artefactos y control del build.

Las salidas de ejemplo copian el formato de la CLI de STM32CubeIDE: una
sección «**** Build of configuration X for project Y ****» por compilación,
cerrada por «Build Finished. N errors, M warnings.». Con `-build all` cada
configuración aparece dos veces (la segunda, incremental), y con
`-cleanBuild` se suma antes una sección «Clean-only build».
ENG: Tests of build_firmware.py: artifact selection and build control.
The sample outputs copy the format of the STM32CubeIDE CLI: one «**** Build of configuration X for
project Y ****» section per build, closed by «Build Finished. N errors, M warnings.». With `-build
all` each configuration appears twice, and `-cleanBuild` adds a «Clean-only build» section first.
"""

import pathlib
import subprocess
import tempfile
import unittest
from unittest import mock

from tools import build_firmware
from tools.build_firmware import check_cubeide_build, firmware_elf_path

BOTH_CLEAN = """\
Opening 'stm32-f446re-power-meter'.
Building All Projects...
19:48:27 **** Build of configuration Debug for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-gcc "../Core/Src/main.c" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -O0 -Wall -c -o "Core/Src/main.o"
Finished building target: stm32-f446re-power-meter.elf

19:48:39 Build Finished. 0 errors, 0 warnings. (took 11s.633ms)

19:48:40 **** Build of configuration Debug for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-size  stm32-f446re-power-meter.elf

19:48:41 Build Finished. 0 errors, 0 warnings. (took 800ms)

19:48:43 **** Build of configuration Release for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-gcc "../Core/Src/main.c" -mcpu=cortex-m4 -std=gnu11 -Os -Wall -c -o "Core/Src/main.o"
Finished building target: stm32-f446re-power-meter.elf

19:48:54 Build Finished. 0 errors, 0 warnings. (took 11s.240ms)

19:48:55 **** Build of configuration Release for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-size  stm32-f446re-power-meter.elf

19:48:56 Build Finished. 0 errors, 0 warnings. (took 689ms)
"""

# ESP: El warning está en Debug, que compila primero: la última línea de resumen
# es la de Release, limpia. El control anterior sólo buscaba una línea
# «0 errors, 0 warnings» en cualquier parte y daba este build por bueno.
# ENG: The warning is in Debug, which is built first: the last summary line is that of Release,
# clean. Looking only for a «0 errors, 0 warnings» line would accept this build.
DEBUG_WITH_WARNING = """\
Building All Projects...
19:48:27 **** Build of configuration Debug for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-gcc "../Core/Src/main.c" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -O0 -Wall -c -o "Core/Src/main.o"
../Core/Src/main.c:265:12: warning: unused variable 'scratch' [-Wunused-variable]
Finished building target: stm32-f446re-power-meter.elf

19:48:39 Build Finished. 0 errors, 1 warnings. (took 11s.633ms)

19:48:43 **** Build of configuration Release for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-gcc "../Core/Src/main.c" -mcpu=cortex-m4 -std=gnu11 -Os -Wall -c -o "Core/Src/main.o"
Finished building target: stm32-f446re-power-meter.elf

19:48:54 Build Finished. 0 errors, 0 warnings. (took 11s.240ms)
"""

# ESP: Release arrancó y la salida termina sin su línea de resumen.
# ENG: Release started and the output ends without its summary line.
RELEASE_WITHOUT_SUMMARY = """\
Building All Projects...
19:48:27 **** Build of configuration Debug for project stm32-f446re-power-meter ****
make -j4 all
Finished building target: stm32-f446re-power-meter.elf

19:48:39 Build Finished. 0 errors, 0 warnings. (took 11s.633ms)

19:48:43 **** Build of configuration Release for project stm32-f446re-power-meter ****
make -j4 all
arm-none-eabi-gcc "../Core/Src/main.c" -mcpu=cortex-m4 -std=gnu11 -Os -Wall -c -o "Core/Src/main.o"
"""


def report_line(lines, configuration):
    """ESP: Devuelve la línea del resumen que corresponde a una configuración.
    ENG: Returns the summary line of a configuration.
    """
    matches = [line for line in lines if line.startswith(f"{configuration}:")]
    if len(matches) != 1:
        raise AssertionError(f"se esperaba una línea de {configuration}: {lines}")
    return matches[0]


class FirmwareArtifactTests(unittest.TestCase):
    """ESP: Verifica que cada configuración seleccione su ELF correspondiente.
    ENG: Checks that each configuration selects its own ELF.
    """

    def test_release_configuration_selects_release_elf(self) -> None:
        path = firmware_elf_path("Release")

        self.assertEqual(path.name, "stm32-f446re-power-meter.elf")
        self.assertEqual(path.parent.name, "Release")


class CubeIdeBuildCheckTests(unittest.TestCase):
    """ESP: El build vale sólo si Debug y Release terminan, cada una, en 0/0.
    ENG: The build is valid only if Debug and Release both end in 0/0.
    """

    def test_both_configurations_clean(self) -> None:
        ok, lines = check_cubeide_build(BOTH_CLEAN)

        self.assertTrue(ok)
        for configuration in ("Debug", "Release"):
            line = report_line(lines, configuration)
            self.assertIn("2 compilaciones", line)
            self.assertIn("0 errores, 0 warnings", line)
            self.assertTrue(line.endswith("OK"))

    def test_warning_in_debug_fails_although_last_summary_is_clean(self) -> None:
        ok, lines = check_cubeide_build(DEBUG_WITH_WARNING)

        self.assertFalse(ok)
        debug = report_line(lines, "Debug")
        self.assertIn("0 errores, 1 warning", debug)
        self.assertTrue(debug.endswith("FALLA"))
        self.assertTrue(report_line(lines, "Release").endswith("OK"))
        self.assertTrue(any("warning: unused variable 'scratch'" in line
                            for line in lines))

    def test_release_without_summary_fails(self) -> None:
        ok, lines = check_cubeide_build(RELEASE_WITHOUT_SUMMARY)

        self.assertFalse(ok)
        release = report_line(lines, "Release")
        self.assertIn("sin resumen", release)
        self.assertTrue(release.endswith("FALLA"))
        self.assertTrue(report_line(lines, "Debug").endswith("OK"))

    def test_configuration_never_built_fails(self) -> None:
        debug_only = BOTH_CLEAN.split("19:48:43 **** Build of configuration Release")[0]

        ok, lines = check_cubeide_build(debug_only)

        self.assertFalse(ok)
        release = report_line(lines, "Release")
        self.assertIn("no se compiló", release)
        self.assertTrue(release.endswith("FALLA"))

    def test_failed_build_with_errors_fails(self) -> None:
        failed = DEBUG_WITH_WARNING.replace(
            "Build Finished. 0 errors, 1 warnings.",
            "Build Failed. 2 errors, 0 warnings.")

        ok, lines = check_cubeide_build(failed)

        self.assertFalse(ok)
        self.assertIn("2 errores, 0 warnings", report_line(lines, "Debug"))


class BuildFirmwareWindowsTests(unittest.TestCase):
    """ESP: build_firmware_windows() falla con un warning aunque la CLI salga en 0.
    ENG: build_firmware_windows() fails with a warning even if the CLI returns 0.
    """

    def run_build(self, output: str) -> bool:
        completed = subprocess.CompletedProcess(args=[], returncode=0,
                                                stdout=output, stderr="")
        with tempfile.TemporaryDirectory() as workspace, \
                mock.patch.object(build_firmware, "checkout_temp_dir",
                                  return_value=pathlib.Path(workspace)), \
                mock.patch.object(build_firmware.subprocess, "run",
                                  return_value=completed), \
                mock.patch("builtins.print"):
            return build_firmware.build_firmware_windows("stm32cubeidec.exe")

    def test_clean_output_passes(self) -> None:
        self.assertTrue(self.run_build(BOTH_CLEAN))

    def test_warning_in_debug_fails(self) -> None:
        self.assertFalse(self.run_build(DEBUG_WITH_WARNING))

    def test_build_is_always_clean(self) -> None:
        """ESP: Un build incremental no recompila los .c sin cambios y no muestra
        sus warnings: el resumen daría 0/0 aunque el código tenga alguno.
        ENG: An incremental build does not recompile the unchanged .c files or show their warnings.
        """
        completed = subprocess.CompletedProcess(args=[], returncode=0,
                                                stdout=BOTH_CLEAN, stderr="")
        with tempfile.TemporaryDirectory() as workspace, \
                mock.patch.object(build_firmware, "checkout_temp_dir",
                                  return_value=pathlib.Path(workspace)), \
                mock.patch.object(build_firmware.subprocess, "run",
                                  return_value=completed) as run, \
                mock.patch("builtins.print"):
            build_firmware.build_firmware_windows("stm32cubeidec.exe")

        command = run.call_args.args[0]
        self.assertIn("-cleanBuild", command)
        self.assertNotIn("-build", command)
        self.assertEqual(command[command.index("-cleanBuild") + 1], "all")


if __name__ == "__main__":
    unittest.main()
