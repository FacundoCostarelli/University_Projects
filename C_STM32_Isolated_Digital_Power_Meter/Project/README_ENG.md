# Precision single-phase digital power meter with galvanic isolation

**English** | [Español](README.md)

> **Publication note (26/12/2026):** copy of the project published in University_Projects with the authorization of Group 5. The license does not change: anyone may read the project, and reusing it requires the group's permission. Third-party PDFs, the videos already on YouTube and the configuration files of the original repository are not included. Links to `github.com/ebelmonteutn/power-meter` (issues, pull requests and security advisories) lead to the group's private repository: only the team can open them.

Project of **Electronic Measurements I (R4053), Group 5**, Department of Electronic Engineering, **National Technological University, Buenos Aires Regional Faculty (UTN FRBA)**, linked to the wave-energy laboratory.

- **Delivery date:** November 30, 2026
- **Committed scope:** single-phase (one voltage channel and one current channel, synchronous). *(The three-phase extension is left as future work for 2027.)*
- **Reference instrument:** Fluke 435-II
- **User manual:** [docs/manuals/ENG_user_manual_power_meter.pdf](docs/manuals/ENG_user_manual_power_meter.pdf) *(operation, safety, scales and PC viewer)*
- **Delivery release (Windows/Linux viewer):** v1.0.0 *(self-contained executables, `LICENSE`, `THIRD_PARTY_NOTICES.md` and `SHA256SUMS`; it is in the group's private repository. In this copy the viewer runs with Python, see 4.4)*

## License and use

For now, this is a **private educational project**. Its own contents may be used only by team members, teachers and authorized collaborators, for educational and evaluation purposes. Redistribution, publication, commercial use or inclusion in other projects is not allowed without written permission. See [LICENSE](LICENSE) for the details and the exceptions for third-party components, and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the inventory of third-party licenses and notices.

The desktop application of the UART viewer (`software/uart_adc_viewer/`) is distributed separately under **GNU GPL-3.0** (see [software/uart_adc_viewer/LICENSE](software/uart_adc_viewer/LICENSE)) because it uses `PyQt6`. The STM32 firmware, the hardware designs and the documentation remain under [LICENSE](LICENSE).

To collaborate, report faults or read the version history, see [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [CHANGELOG.md](CHANGELOG.md) (in Spanish).

---

## 1. General description

The project is a **low-cost, high-precision single-phase power and power-quality analyzer**. It has reinforced galvanic isolation in the analog conditioning, synchronous acquisition with an ARM Cortex-M4F microcontroller, calculation of the parameters according to **IEEE Std 1459-2010**, a local TFT display and high-speed digital telemetry to a PC.

```
       +-----------------------------------------------------------------------------------------+
       |                                      INPUT SIGNALS                                      |
       |  Voltage: 4 active scales up to 100 Vp (R15 not fitted) | I: SCT013-100 (x13.5, <=8 Arms)|
       +------------------------------------+------------------------------------+---------------+
                                            |                                    |
                                            v                                    v
       +-----------------------------------------------------------------------------------------+
       |                        ISOLATED ANALOG FRONT END (AFE R01)                              |
       |  V channel: Divider (100k/1M/10M) + dual IL300-D + OP77FP + MCP6002 (active low-pass)   |
       |  I channel: SCT013-100 clamp + burden + MCP6002 (active filter)                         |
       |  Supplies: PHiNK URA2415YMD-10WR3 (isolated +/-15 V) + LM7805 + AMS1117-3.3             |
       +------------------------------------+------------------------------------+---------------+
                                            | (PA0 / A0)                         | (PA1 / A1)
                                            +------------------+                 |
                                                               v                 v
+------------------------------------------------------------------------------------------------+
|                         EMBEDDED SYSTEM: NUCLEO-F446RE (STM32F446RE @ 84 MHz)                  |
|                                                                                                |
|  * Time base: HSE Bypass (8 MHz ST-LINK MCO, SYSCLK = exactly 84 MHz, HSI backup)              |
|  * Synchronous acquisition: dual ADC (ADC1 + ADC2, ADC_DUALMODE_REGSIMULT) at 10 kS/s per      |
|    channel, triggered by TIM2_TRGO (measured skew Delta t = +29 ns), TIM5 time marks at 1 MHz  |
|  * Transfer: circular DMA2 Stream 0 (32 bits from ADC_CDR) + queue of 3 blocks                 |
|  * DSP (CMSIS-DSP + signal_tools + R01 v2 calibration + phase FIR on the 100V scale):          |
|    - Vrms, Irms (total and AC), Vdc, Idc, f (150 Hz LPF + 5% regularity + hysteresis, #41)     |
|    - IEEE Std 1459-2010 powers: P, S, Q1, N, D, PF, PF1 (cos phi1) over a coherent window      |
|    - Power quality: THD_V/I (up to h40), CF, h2--h15 (2048 Hann RFFT) and relative thresholds  |
|                                                                                                |
|       +------------------------------------+       +------------------------------------+      |
|       |      LOCAL INTERFACE (SPI1 + DMA)  |       |    SERIAL TELEMETRY (USART2 TX)    |      |
|       |  ILI9341 TFT display (240x320)     |       |  DMA1 Stream 6 at 921,600 baud 8N1 |      |
|       |  3 pages (V/I, power, THD/h2-h15)  |       |  COBS + CRC-16 v2 frames:          |      |
|       |  NO/NC push button on PB8/PB9      |       |  * MSG_SAMPLES / MSG_STATUS (1 Hz) |      |
|       |  Indicators: ADQ, CAL, SAT, CLP, PM|       |  * MSG_POWER_MEASUREMENTS (5 Hz)   |      |
|       +------------------------------------+       +-----------------+------------------+      |
+----------------------------------------------------------------------|-------------------------+
                                                                       |
                                                                       v (USB / VCP)
+------------------------------------------------------------------------------------------------+
|                               PC STATION (uart_adc_viewer)                                     |
|  * Graphical application in Python (PyQt6 / Qt) under GNU GPL-3.0                              |
|  * Real-time multichannel oscilloscope and harmonic spectrum analyzer (FFT)                    |
|  * IEEE 1459 cards (P, S, Q1, N, D, PF), V/mV A/mA autoscale, >=30 Vrms warning and alarms     |
|  * 136 automated tests of the viewer (+ 102 of tools/smoke in --pc-test)                       |
+------------------------------------------------------------------------------------------------+
```

---

## 2. Project status (December 13, 2026)

| Subsystem | Status | Evidence | Next steps |
|---|---|---|---|
| **Hardware, AFE R01** | **Assembled and surveyed (*as-built*).** PCB made by JLCPCB with `R1`–`R3` of `100 kΩ`/`1 MΩ`/`10 MΩ` (1/11, 1/111, 1/1111), **`R15` not fitted** (4 active scales up to 100 Vp), `R9 = 8.2 kΩ`, `R8`/`R10` Bourns 3296W (`5 kΩ`), `IL300-D`, `OP77FP`, `MCP6002`, `U11A ×13.5` and PHiNK `URA2415YMD-10WR3` supplies. | KiCad 10 project with 0 ERC errors ([R01 schematic](hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.pdf), [BOM](hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.xlsx)). Bench calibration on 30/11 with the *as-built* board ([R01 status](docs/status/2026-11-30-calibracion-r01.md)); HF noise diagnosis on [19/11](docs/status/2026-11-19-ensayos-laboratorio.md). | Optional, after delivery: RC filter (`1 kΩ`/`10 nF C0G`) on `A0`/`A1`, `R9` (~`12 kΩ`), `R10`/`R8` adjustment, possible rework of `U11A` (>8 A) and photo of the `SCT013-100` label. |
| **Dual ADC acquisition** | **Completed and validated with AFE R01.** Synchronous `ADC1`+`ADC2` capture (`ADC_DUALMODE_REGSIMULT`) at 10 kS/s with `TIM2_TRGO`, `DMA2_Stream0` at very high priority (PR 28) and time continuity with `TIM5`/`measurement_window`/`MSG_STATUS` (PR 29). | Stage 1 on the board ($\Delta t = +29\,\text{ns}$, $r = 0.999997$), `TIM2` cut (B8) and a **30-minute continuous run with AFE R01 + TFT + viewer** (0 invalid frames, jumps or overruns in `140,622` blocks, [report](docs/status/2026-12-01-validacion-adquisicion-sostenida-issue-14.md)). | Enable the ADC `OVR` interrupt (issue 30). |
| **DSP processing** | **Completed and calibrated in `main`.** IEEE 1459 ($P, S, Q_1, N, D, \text{PF}, \text{PF}_1$), RMS, frequency with 150 Hz LPF + 5 % regularity + relative thresholds (PR 59), THD up to h40, h2–h15, R01 v2 calibration record ([`2026-11-30-r01.json`](docs/calibration/datos/2026-11-30-r01.json)) and fractional-delay FIR (`−42.29 µs` on `100V`). | **16 host C suites** passed. In `1800 s` with the FIR active in Release: intermediate blocks `1.69–3.42 ms`; window closing `14.15–14.49 ms`, absorbed by the queue without overruns. | Optimize the fractional FIR to $O(1)$, below `12.8 ms` (issue 40). |
| **Time base** | **Completed.** **HSE Bypass** (8 MHz ST-LINK MCO, `SYSCLK` = exactly 84 MHz) with automatic HSI backup and `CLOCK_HSI_FALLBACK` flag. | Measured on the board for 30 min with AFE and TFT active: $9999.65 \pm 0.00\,\text{Hz}$ ($-35.3\,\text{ppm}$, within `±100 ppm`). | Keep the traceability for the uncertainty budget. |
| **TFT display (ILI9341)** | **Completed and validated with AFE R01.** 3 pages (page 3 with harmonics h2–h15/`PF1`/`CF`), range and over-range indicator, and external NO/NC push button on `PB8`/`PB9`. `SAT` shows dashes (there is no analog detector). | Host C tests (`test_tft_layout.c`, `test_medidas_fmt.c`, `test_medidas_adaptador.c`, `test_page_button.c`), tests B1–B13 ([19/11 and 28/11](docs/status/2026-11-19-ensayos-laboratorio.md)) and the 30-minute run. | — |
| **STM32 firmware build** | **Completed.** Official automated build on Windows with the STM32CubeIDE CLI (`Debug` and `Release`, 0 errors / 0 warnings) and ARM recipe on Linux/WSL. | [tools/build_firmware.py](tools/build_firmware.py) with strict check of `Debug` and `Release` in CI, plus unit tests in [test_build_firmware.py](tools/tests/test_build_firmware.py). | Keep a clean build in every commit (always program `Release`). |
| **PC software** | **Completed.** `uart_adc_viewer` (PyQt6, GNU GPL-3.0) with v2 support, consistent V/mV and A/mA autoscale, `≥30 Vrms` warning, `--self-test`, packaged releases and `THIRD_PARTY_NOTICES.md`. | **136 viewer tests** + **102 tests** of smoke, record and tools passed with `--pc-test`, and 30-minute live validation on `COM10`. | Export of measurements (issue 38) and `MSG_QUALITY` support (issue 42). |
| **Physical range selector** | **Completed.** `range_selector` on `D2, D4--D7` with 30 ms debounce, `RANGE_UNSTABLE` and automatic switching in the viewer. | Verified on the NUCLEO-F446RE ([report](docs/status/2026-10-19-verificacion-selector-rango.md)) and detailed in [measurement ranges](docs/specs/rangos-de-medicion.md). | Connect the final rotary switch to connector `J18` (4 active scales). |
| **Calibration and paper** | **Paper, final report and manuals closed (13/12/2026); V/I calibration and Stages A/B closed with the available loads.** Bench calibration on 30/11 for voltage (`0.1`–`100 V`), current (`100A_1V` up to `8 A`) and phase Stage A (`100V`); Stage B on 03/12 (`\|E_n(P)\| ≤ 0.06`, `\|E_n(PF)\| ≤ 0.39` on `100 V`); field tests on the wave-energy generator on 10/12. | [30/11 status](docs/status/2026-11-30-calibracion-r01.md), [spreadsheet](docs/calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx), [GUM review](docs/calibration/revision-incertidumbre-primera-entrega.md), [paper](docs/paper/ENG_power_meter_paper.pdf), [final report](docs/reports/ENG_Final_Report_ME1_G5_2026.pdf), [manuals](docs/manuals/README.md). | Pending: inductive test at `PF ≈ 0.5` with multiplied $N_F$, and frequency sweep of `U11A` (issues 10 and 15). |

---

## 3. Connections and pin map (NUCLEO-F446RE)

| Signal / Function | STM32 pin | Arduino / Morpho connector | Peripheral / Mode | Description |
|---|---|---|---|---|
| **Voltage (V)** | `PA0` | `A0` | `ADC1_IN0` | Analog input from the AFE (0 to 3.3 V, primary channel) |
| **Current (I)** | `PA1` | `A1` | `ADC2_IN1` | Analog input from the AFE (0 to 3.3 V, sampled together with ADC1) |
| **UART TX telemetry** | `PA2` | VCP ST-LINK | `USART2_TX` (DMA1_Stream6) | Binary COBS/CRC streaming at 921,600 baud |
| **TFT SCK** | `PA5` | `D13` | `SPI1_SCK` | Display SPI clock (42 MHz) *(LED LD2 can no longer be used)* |
| **TFT MISO** | `PA6` | `D12` | `SPI1_MISO` | Display SPI read |
| **TFT MOSI** | `PA7` | `D11` | `SPI1_MOSI` | Display SPI data |
| **TFT CS** | `PB6` | `D10` | `GPIO_Output` | Chip Select of the ILI9341 panel (active low) |
| **TFT DC** | `PC7` | `D9` | `GPIO_Output` | Data / command selection |
| **TFT RST** | `PA9` | `D8` | `GPIO_Output` | Hardware reset of the display |
| **Push button, NO contact** | `PB8` | `D15` | `GPIO_Input` (Pull-up) | Page change of the TFT, by polling. Button common to `GND` (CN5 pin 7) |
| **Push button, NC contact** | `PB9` | `D14` | `GPIO_Input` (Pull-up) | Detects bounces and faults in the button cable. `PC13` (`B1`) is not used |
| **Voltage range: 0.1 V** | `PA10` | `D2` | `GPIO_Input` (Pull-up) | Physical range selector (position 1) |
| **Voltage range: 1 V** | `PB5` | `D4` | `GPIO_Input` (Pull-up) | Physical range selector (position 2) |
| **Voltage range: 10 V** | `PB4` | `D5` | `GPIO_Input` (Pull-up) | Physical range selector (position 3, default) |
| **Voltage range: 100 V** | `PB10` | `D6` | `GPIO_Input` (Pull-up) | Physical range selector (position 4) |
| **Voltage range: 220 V** | `PA8` | `D7` | `GPIO_Input` (Pull-up) | Physical range selector (position 5) |

> [!NOTE]
> `D3` (`PB3`) is left free on purpose, to keep the `SWO` trace available for SWD debugging.
> For the full-scale values (**peak, peak-to-peak and RMS**), the over-range thresholds and the current range (`100A_1V`), see [measurement ranges](docs/specs/rangos-de-medicion.md).

---

## 4. Quick start

> For the physical start-up, safety rules, scale selection and use of the TFT and the viewer, see the [user manual (PDF)](docs/manuals/ENG_user_manual_power_meter.pdf).

### 4.1. Single build and test tool (`tools/build_firmware.py`)

This script works on Windows, native Linux and WSL, and detects the installed tools:

```bash
# Show the tools and environment detected
python tools/build_firmware.py --info

# Build the STM32 firmware (Debug and Release)
python tools/build_firmware.py --build

# Run all the C unit tests on the host
python tools/build_firmware.py --test

# Run all the Python tests (viewer, smoke test, flags and tools)
python tools/build_firmware.py --pc-test

# Check or build the LaTeX paper and manuals
python tools/build_paper.py --check
python tools/build_paper.py --figures

# Program the connected NUCLEO-F446RE board
python tools/build_firmware.py --flash
```

### 4.2. Building the STM32 firmware

#### Option A: STM32CubeIDE CLI on Windows (official environment)
```powershell
& "D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\stm32cubeidec.exe" `
  --launcher.suppressErrors -nosplash `
  -data "$env:TEMP\cube_ws" `
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild `
  -import "D:\Proyectos\power-meter\firmware\stm32-f446re-power-meter" `
  -build all
```
*It produces `Debug/stm32-f446re-power-meter.elf` and `Release/stm32-f446re-power-meter.elf` with 0 errors and 0 warnings. Change the paths to those of your PC.*

#### Option B: native Linux / WSL with GCC ARM
```bash
# Independent cross build
python3 docs/audits/evidence/2026-09-05/build_arm.py

# Or with Make
make -C firmware/stm32-f446re-power-meter/Debug all -j4
```

### 4.3. Unit tests of the algorithms on the host (C)

The mathematics, DSP, calibration, continuous window and screen formatting are built and checked on the PC with GCC, in **16 C suites**:

```bash
# On Linux / WSL, or Windows with a host GCC:
python tools/build_firmware.py --test
```
*Among them:*
1. `test_signal_tools.c`: RMS, active and apparent power, $Q_1$, $N$, $D$, power factor, zero crossings with hysteresis, harmonic THD and over-range threshold of the voltage selector.
2. `test_calibration_record.c` and `test_calibration_table.c`: serialization, CRC-32, plausibility limits and selection by range.
3. `test_measurement_window.c` and `test_adc_continuity.c`: continuous window, propagation of `gap_before` and clipping per sample.
4. `test_medidas_adaptador.c`, `test_medidas_fmt.c`, `test_tft_layout.c` and `test_page_button.c`: TFT adapter, fixed-point formatter, pixel budget of the ILI9341 and NO/NC push button.

### 4.4. PC software and Python tests

The **v1.0.0** release (Windows/Linux), which runs the viewer without installing Python, is in the group's private repository and is not included in this copy.

```bash
# 1. Install the dependencies
pip install -r software/uart_adc_viewer/requirements.txt

# 2. Run the full suite (136 viewer tests + 102 of tools/smoke)
python tools/build_firmware.py --pc-test

# Or only the viewer, with pytest:
# On Windows PowerShell:
$env:PYTHONPATH="software/uart_adc_viewer"; python -m pytest software/uart_adc_viewer -v

# On Linux / bash:
PYTHONPATH=software/uart_adc_viewer python3 -m pytest software/uart_adc_viewer -v

# 3. Start the application (or check a start without a window with --self-test)
python software/uart_adc_viewer/app.py
```

### 4.5. Physical check with the NUCLEO-F446RE (`smoke test`)

With the board connected by USB (ST-LINK):

```powershell
python firmware/stm32-f446re-power-meter/tests/board_smoke_test.py COM6 --seconds 5.0
```
The script checks the continuous reception of `MSG_SAMPLES` and `MSG_POWER_MEASUREMENTS` v2 binary frames at 921,600 baud: CRC integrity, sequences without losses, and no acquisition discontinuity flags (`MEAS_FLAG_ADC_DISCONTINUITY == 0`).

---

## 5. Standard and power definitions (IEEE Std 1459-2010)

The firmware and the PC software use the power definitions for non-sinusoidal conditions of **IEEE Std 1459-2010**. $D$ is added as a derived quantity, valid when the active harmonic power is negligible ($P_H \approx 0$):

- **RMS voltage and current:**
  $$V_{\text{RMS}} = \sqrt{V_{\text{DC}}^2 + V_{\text{AC}}^2}, \quad I_{\text{RMS}} = \sqrt{I_{\text{DC}}^2 + I_{\text{AC}}^2}$$
- **Active power ($P$):**
  $$P = \frac{1}{N_{\text{coh}}} \sum_{k=0}^{N_{\text{coh}}-1} v[k] \cdot i[k] \quad \text{[W]}$$
- **Apparent power ($S$):**
  $$S = V_{\text{RMS}} \cdot I_{\text{RMS}} \quad \text{[VA]}$$
- **Fundamental reactive power ($Q_1$):**
  $$Q_1 = V_1 \cdot I_1 \cdot \sin(\theta_1 - \delta_1) \quad \text{[var]}$$
- **Non-active ($N$) and distortion ($D$) power:**
  $$N = \sqrt{S^2 - P^2} \quad \text{[VA]}, \quad D = \sqrt{S^2 - P^2 - Q_1^2} \quad \text{[VA]}$$
- **Total power factor ($\text{PF}$, `FP` on the screen):** includes the fundamental phase shift and the harmonic distortion:
  $$\text{PF} = \frac{P}{S}$$
- **Displacement power factor ($\text{PF}_1$, `FP1` on page 3 of the TFT):** considers only the fundamental component ($50\,\text{Hz}$). The screen also shows `ind` ($Q_1 > 0$) or `cap` ($Q_1 < 0$) when the phase is calibrated:
  $$\text{PF}_1 = \frac{P_1}{S_1} = \cos(\theta_1 - \delta_1)$$
- **Total harmonic distortion ($\text{THD}$) and crest factor ($\text{CF}$, `FC` on the screen):** THD is evaluated up to harmonic 40 ($h f_1 < 5\,\text{kHz}$) with a 2048-point RFFT and Hann window (*zero-padding* from 2000 samples, $\pm 2$ bins added, no PLL). It is a diagnostic indicator, not certified under IEC 61000-4-7. The crest factor of each channel is $\text{CF} = X_{\text{peak,AC}} / X_{\text{RMS,AC}}$.

> [!NOTE]
> **Compliance:** the instrument follows a functional profile of monitoring and diagnosis. It does **not claim conformity or certification** under **IEC 61000-4-7** (fixed 2048-point RFFT without resampling or PLL, analog bandwidth limited by the Sallen-Key with $f_c \approx 4.95\,\text{kHz}$), **IEC 61000-4-30** Class A or S (no UTC/GPS synchronism, 3 s/10 min/2 h aggregations or *flagging*; GUM uncertainty of $1.12\,\%$ in voltage at $k=2$), or **IEC 61010-1** dielectric test on the `PHiNK` isolated modules.

More detail (in Spanish): [power definitions](docs/references/definiciones_potencias_IEEE1459.md), [standards framework](docs/references/2026-12-11-encuadre-normativo.md) and [quotable BOM](purchasing/bom-cotizacion/README.md). Regarding sustainability, the project is mainly aligned with **SDGs 7, 9, 12 and 4** of the 2030 Agenda: see [SDG analysis](docs/references/2026-12-11-ods-agenda-2030.md).

---

## 6. Repository structure

```text
power-meter/
├── docs/                               # Engineering documentation, audits and standards
│   ├── audits/                         # Technical audits and evidence scripts
│   ├── calibration/                    # Protocols, GUM review and Fluke 435-II spreadsheets
│   ├── datasheets/                     # List of datasheets of components and instruments
│   ├── hardware/                       # Wiring guides and physical interfaces
│   ├── manuals/                        # LaTeX/PDF manuals (user, commercial and internal)
│   ├── paper/                          # Figures, LaTeX sources and final PDF of the paper (IEEEtran)
│   ├── papers/                         # List of bibliography
│   ├── references/                     # Power definitions (IEEE 1459), standards and bibliography
│   ├── reports/                        # Academic reports (proposal, first delivery and final report)
│   ├── specs/                          # Technical specifications of calibration and THD
│   ├── status/                         # Dated progress reports
│   ├── superpowers/                    # ADR specifications and step-by-step plans
│   └── testing/                        # Test guides and photos/videos of the bench tests
├── firmware/
│   ├── stm32-f446re-power-meter/       # STM32CubeIDE project (STM32F446RE)
│   │   ├── Core/                       # C sources (acquisition, DSP, TFT, telemetry)
│   │   ├── Drivers/                    # STM32 HAL and frozen copy of CMSIS-DSP
│   │   └── tests/                      # 16 C unit test suites and board smoke tests
│   └── host/                           # Linux/WSL host harness linked against Core/ and CMSIS-DSP
├── hardware/
│   ├── analog-front-end/               # First prototype and LTspice simulations
│   ├── enclosure/                      # STL models of the 3D-printed PETG enclosure
│   └── IL300_Isolated_AFE/             # KiCad 10 projects of the isolated AFE
│       ├── R01/                        # Manufactured revision (schematic, PCB, BOM, ERC)
│       └── R02/                        # Equivalent revision with standardized names
├── purchasing/                         # Purchase record and RoHS 3 quotable BOM
├── scripts/                            # BOM and calibration spreadsheet generators
├── software/
│   └── uart_adc_viewer/                # Telemetry and power-quality viewer (Python / PyQt6)
└── tools/                              # Build, calibration, figures, BOM and paper scripts
```

The code comments are in Spanish and English. The progress log, audits and specifications of `docs/` are internal working notes and are only in Spanish.

---

## 7. Next steps

1. **Phase Stage B and pending comparison:** with Stage B of 03/12 closed for the available loads, do the inductive test at $\text{PF} \approx 0.5$ against the `Fluke 435-II` and the frequency sweep of the AFE/`U11A`.
2. **Firmware and viewer:** replace the integer branch of the fractional FIR filter with an $O(1)$ shift in a circular buffer, to close the window in less than `12.8 ms`; enable the ADC `OVR` interrupt; add export and `MSG_QUALITY` to the viewer.
3. **Optional analog improvements:** *anti-aliasing* RC filter (`1 kΩ` / `10 nF C0G`) on `PA0`/`PA1`, `R9` of $\approx 12\,\text{k}\Omega$ with readjustment of `R10`/`R8`, possible rework of `U11A` for $> 8\,\text{A}_{\text{rms}}$ and a readable photo of the `SCT013-100` clamp.
4. **Platform evolution:** **three-phase** version for the wave-energy laboratory; **Hall-effect or AC/DC clamp** instead of the `SCT013-100` (direct current and $> 8\,\text{A}_{\text{rms}}$); portable **rechargeable battery** (`9–36 Vdc`); and AFE R02 (`220 Vrms` CAT II/III with `RECOM REC10K`, `R15`, HRC fuse and UL 94 V-0 enclosure). See the [paper](docs/paper/ENG_power_meter_paper.pdf).

---

## 8. Team and course staff

### Students (Group 5):
- **Enzo Nicolás Belmonte**
- **Facundo Lautaro Costarelli**
- **Francisco Javier Germaniez**
- **Diego Nicolás González**

### Electronic Measurements I course staff (R4053), UTN FRBA:
- **Professor:** Eng. Federico Javier Pérez Gunella
- **Head of practical work:** Eng. Miguel Rodolfo Hammer

### Institutional links and acknowledgments:
- **Power Electronics and Wave Energy Laboratory (UTN FRBA):** Eng. Oscar Pugliese, teacher and researcher of the wave-energy team, for the technical exchange and for guiding the development toward the measurement needs of the experimental bench.
- **Electrical Machines and UTNLAT (High Voltage Research and Testing Laboratory, agreement between UTN FRA and Inducor Ingeniería S.A.):** Eng. Jorge Alberto Matricali, for lending the oscilloscope with isolated channels (`OWON HDS1022M-I`) used in the tests of the analog front end.
