# Isolated Digital Power Meter with STM32

**English** | [Español](README_ESP.md)

**Brief Description:**
Instrument that measures how much electrical energy a load uses and how well it uses it: voltage, current, active, reactive and apparent power, power factor and harmonic distortion. It was tested with real loads, including a wave-energy generator, and compared with a commercial analyzer. Group project of Electronic Measurements I, Electronic Engineering, UTN BA, 2026.

[![The power meter measuring an angle grinder](Images/Video_4_Angle_Grinder.jpg)](https://www.youtube.com/watch?v=CGc5pDABTiY)

*The equipment measuring an angle grinder. Click on the image to open the video.*

**Where to start:** the [final report](Project/docs/reports/ENG_Final_Report_ME1_G5_2026.pdf) covers the whole development, and the [paper](Project/docs/paper/ENG_power_meter_paper.pdf) summarizes it in 15 pages.

---

## Table of Contents
1. [The project in one minute](#the-project-in-one-minute)
2. [Demo videos](#demo-videos)
3. [How it works](#how-it-works)
4. [Hardware](#hardware)
5. [PC viewer](#pc-viewer)
6. [Results](#results)
7. [Skills](#skills)
8. [Folder contents](#folder-contents)
9. [Installation and Usage](#installation-and-usage)
10. [Common Issues](#common-issues)
11. [License](#license)
12. [Authors](#authors)
13. [Acknowledgments](#acknowledgments)

---

## The project in one minute
Multiplying volts by amperes is only correct for simple loads. Motors, switching power supplies and speed controls shift and deform the current, and part of what circulates through the cables does no useful work. This instrument samples both signals and separates each component, according to the IEEE 1459 standard.

| | |
| :--- | :--- |
| **What it measures** | RMS voltage and current, frequency, active (P), apparent (S), reactive (Q1), non-active (N) and distortion (D) power, power factor and THD up to harmonic 40 |
| **Voltage** | 4 active ranges, up to 100 V peak |
| **Current** | SCT013-100 clamp, up to 8 A RMS, without cutting the cable |
| **Safety** | The measuring side and the microcontroller are electrically isolated |
| **Display** | TFT screen with 3 pages, and an application for the PC |

---

## Demo videos
Click on an image to open the first part of each test. The [full playlist](https://www.youtube.com/playlist?list=PLHO36ve2_fdM) has the 25 videos. The audio is in Spanish; English subtitles are on YouTube and in this repository, in the table below. Text in brackets describes the image.

| Voltage channel, 9 V | Voltage channel, ±15 V |
| :---: | :---: |
| [![Voltage channel, 9 V](Images/Video_1_Voltage_Channel_9V.jpg)](https://www.youtube.com/watch?v=kMa2PcxsMpk) | [![Voltage channel, 15 V](Images/Video_2_Voltage_Channel_15V.jpg)](https://www.youtube.com/watch?v=nJlI8Z9zBPI) |
| **Autotransformer** | **Angle grinder** |
| [![Autotransformer](Images/Video_3_Autotransformer.jpg)](https://www.youtube.com/watch?v=tvnULchhOMw) | [![Angle grinder](Images/Video_4_Angle_Grinder.jpg)](https://www.youtube.com/watch?v=CGc5pDABTiY) |
| **Vacuum pump** | **Wave-energy generator, no load** |
| [![Vacuum pump](Images/Video_5_Vacuum_Pump.jpg)](https://www.youtube.com/watch?v=sKpFBPDF8dY) | [![Generator with no load](Images/Video_6_Generator_No_Load.jpg)](https://www.youtube.com/watch?v=YyKnEdaqTOw) |
| **Wave-energy generator, with load** | **Generator, loads in parallel** |
| [![Generator with load](Images/Video_7_Generator_Loaded.jpg)](https://www.youtube.com/watch?v=LYSmOY5JejM) | [![Generator with loads in parallel](Images/Video_8_Generator_Parallel_Load.jpg)](https://www.youtube.com/watch?v=JFyl4CzpoXg) |

**All the videos of the report:**

| Test | Video parts | English subtitles |
| :--- | :--- | :--- |
| Voltage channel, 9 V | [1](https://www.youtube.com/watch?v=kMa2PcxsMpk) · [2](https://www.youtube.com/watch?v=0vgHDCKhj8A) | [1](Subtitles/ENG_Voltage_Channel_9V_1.srt) · [2](Subtitles/ENG_Voltage_Channel_9V_2.srt) |
| Voltage channel, ±15 V | [1](https://www.youtube.com/watch?v=nJlI8Z9zBPI) · [2](https://www.youtube.com/watch?v=2lBBs8xOWNQ) | [1](Subtitles/ENG_Voltage_Channel_15V_1.srt) · [2](Subtitles/ENG_Voltage_Channel_15V_2.srt) |
| Autotransformer | [1](https://www.youtube.com/watch?v=tvnULchhOMw) · [2](https://www.youtube.com/watch?v=eostca4KF6w) · [3](https://www.youtube.com/watch?v=NlyEYO-VAcw) | [1](Subtitles/ENG_Autotransformer_1.srt) · [2](Subtitles/ENG_Autotransformer_2.srt) · [3](Subtitles/ENG_Autotransformer_3_Current_Channel.srt) |
| Angle grinder | [1](https://www.youtube.com/watch?v=CGc5pDABTiY) · [2](https://www.youtube.com/watch?v=LfaIruNX5XU) | [1](Subtitles/ENG_Angle_Grinder_1.srt) · [2](Subtitles/ENG_Angle_Grinder_2.srt) |
| Vacuum pump | [1](https://www.youtube.com/watch?v=sKpFBPDF8dY) | [1](Subtitles/ENG_Vacuum_Pump.srt) |
| Generator, no load | [1](https://www.youtube.com/watch?v=YyKnEdaqTOw) · [2](https://www.youtube.com/watch?v=b0W6f3tVLWg) | [1](Subtitles/ENG_Generator_No_Load_1.srt) · [2](Subtitles/ENG_Generator_No_Load_2.srt) |
| Generator, no-load parameters | [1](https://www.youtube.com/watch?v=ELGxzYQPoog) · [2](https://www.youtube.com/watch?v=pT-vnkBlEys) · [3](https://www.youtube.com/watch?v=3DPyYT0ZaY4) · [4](https://www.youtube.com/watch?v=kUCh1VGW1hM) | [1](Subtitles/ENG_Generator_No_Load_Parameters_1.srt) · [2](Subtitles/ENG_Generator_No_Load_Parameters_2.srt) · [3](Subtitles/ENG_Generator_No_Load_Parameters_3.srt) · [4](Subtitles/ENG_Generator_No_Load_Parameters_4.srt) |
| Generator, with load | [1](https://www.youtube.com/watch?v=LYSmOY5JejM) · [2](https://www.youtube.com/watch?v=ots9gCKZuLY) · [3](https://www.youtube.com/watch?v=2j1GDwEMALw) · [4](https://www.youtube.com/watch?v=fS5sVhQFJSE) · [5](https://www.youtube.com/watch?v=gxxaWHIiYY0) · [6](https://www.youtube.com/watch?v=c4NDRS_irtc) | [1](Subtitles/ENG_Generator_With_Load_1.srt) · [2](Subtitles/ENG_Generator_With_Load_2.srt) · [3](Subtitles/ENG_Generator_With_Load_3.srt) · [4](Subtitles/ENG_Generator_With_Load_4.srt) · [5](Subtitles/ENG_Generator_With_Load_5.srt) · [6](Subtitles/ENG_Generator_With_Load_6.srt) |
| Generator, loads in parallel | [1](https://www.youtube.com/watch?v=JFyl4CzpoXg) · [2](https://www.youtube.com/watch?v=vaxLpj8ECEM) · [3](https://www.youtube.com/watch?v=f2PAxEcOWUQ) | [1](Subtitles/ENG_Generator_Parallel_Loads_1.srt) · [2](Subtitles/ENG_Generator_Parallel_Loads_2.srt) · [3](Subtitles/ENG_Generator_Parallel_Loads_3.srt) |

---

## How it works

```mermaid
flowchart LR
    V[Voltage] --> R[Range<br/>selector]
    R --> ISO[Optical isolation<br/>IL300]
    C[Current] --> CT[SCT013-100<br/>clamp]
    CT --> F[Amplifier<br/>and filter]
    ISO --> ADC[Two simultaneous ADCs<br/>10,000 samples/s]
    F --> ADC
    ADC --> M[STM32F446RE<br/>power and harmonics]
    M --> TFT[TFT screen<br/>3 pages]
    M -- UART --> PC[PC viewer]
```

1. **Isolation.** The voltage crosses to the microcontroller side as light, through a linear optocoupler. If something fails on the measuring side, the user and the PC stay protected by that barrier.
2. **Simultaneous sampling.** Voltage and current are taken at the same instant by two converters. A delay between them would be read as a false power factor. The measured difference is 29 ns.
3. **Calculation.** The microcontroller obtains the RMS values, the powers and the harmonics.
4. **Communication.** The data travels to the PC in packets with error detection (COBS + CRC-16), at 921,600 baud.

---

## Hardware

| Analog board | Enclosure and screen |
| :---: | :---: |
| ![Analog board](Images/02_AFE_Board.jpg) | ![Enclosure and screen](Images/05_Enclosure_And_Screen.jpg) |

![Schematic of the voltage channel](Images/06_Schematic.png)

*Voltage channel in KiCad. The vertical dashed line is the isolation barrier: the measurement side is on the left.*

---

## PC viewer
![PC viewer](Images/01_PC_Viewer.png)

*Viewer screen from an early version, with only the voltage channel connected. The current version adds current, powers and harmonics.*

Application in Python and PyQt6 that shows the waveforms and the measurements in real time. It warns about lost packets, disconnection and out-of-range frequency, and it never shows an old value as if it were new.

---

## Results

| Test | Result |
| :--- | :--- |
| Reference instrument | Fluke 435-II analyzer |
| 30-minute continuous test | 140,622 blocks received, none lost |
| Voltage error, 100 V range | Below 0.24 % at the 12 points measured, after calibration |
| Expanded uncertainty (k = 2) | Voltage: 2.0 % at full scale. Current: about 4.2 % at 8 A, limited by the reference clamp |
| Grinder, vacuum pump and capacitor | Voltage, current and power compatible with the reference (\|En\| < 1) |
| Difference between the two sampling instants | 29 ns |

| Comparison with the Fluke 435-II | Test on the wave energy generator |
| :---: | :---: |
| ![Comparison with the Fluke](Images/03_Bench_Fluke_Comparison.jpg) | ![Wave energy generator](Images/04_Wave_Energy_Generator.jpg) |

![Voltage calibration](Images/ENG_07_Voltage_Calibration.png)

*Calibration of the voltage channel. Top: measured value against the reference. Bottom: remaining error on each scale.*

**Limitations:** it is an educational prototype without electrical safety certification, and the calibration of the reference instruments had expired. The voltage range ends at 100 V peak, so it **must not be connected directly to the 220 V mains**. The current clamp does not measure direct current.

---

## Skills
- Analog design with galvanic isolation, and conditioning of low-level signals.
- Simultaneous sampling with DMA and calculation of power and harmonics in a microcontroller.
- Metrology: calibration, uncertainty budget and comparison with a reference instrument.
- Design of a communication protocol with error detection.
- Desktop application with Python and PyQt6, with automated tests.

---

## Folder contents

| Folder | Contents |
| :--- | :--- |
| [firmware/stm32-f446re-power-meter](Project/firmware/stm32-f446re-power-meter) | STM32 firmware: acquisition, calculations, display and communication, with its tests |
| [software/uart_adc_viewer](Project/software/uart_adc_viewer) | PC viewer in Python, simulator and tests |
| [hardware/IL300_Isolated_AFE](Project/hardware/IL300_Isolated_AFE) | Analog board in KiCad: R01 (manufactured) and R02 (next revision), with bill of materials |
| [hardware/analog-front-end](Project/hardware/analog-front-end) | First prototype and LTspice simulations, with [notes on the commands used](Project/hardware/analog-front-end/simulations/reference/README.md) |
| [hardware/enclosure](Project/hardware/enclosure) | Enclosure for 3D printing |
| [docs/calibration](Project/docs/calibration) | Calibration protocols, data and reports |
| [docs/testing](Project/docs/testing) | Test guides and photos of the trials |
| [docs/status](Project/docs/status) | Progress log and test reports |
| [purchasing](Project/purchasing) | Purchases and cost of the components |
| [Subtitles](Subtitles) | Subtitles of the videos, in English and Spanish |
| [Images](Images) | Images of this document |

**Main documents:**

| Document | English | Spanish |
| :--- | :--- | :--- |
| Final report | [142 pages](Project/docs/reports/ENG_Final_Report_ME1_G5_2026.pdf) | [144 pages](Project/docs/reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) |
| Paper in IEEE format | [15 pages](Project/docs/paper/ENG_power_meter_paper.pdf) | [16 pages](Project/docs/paper/power_meter_paper.pdf) |
| User manual | [12 pages](Project/docs/manuals/ENG_user_manual_power_meter.pdf) | [12 pages](Project/docs/manuals/manual_usuario_vatimetro.pdf) |
| Technical manual: design, calibration and maintenance | [17 pages](Project/docs/manuals/ENG_internal_technical_manual_power_meter.pdf) | [17 pages](Project/docs/manuals/manual_reservado_interno_vatimetro.pdf) |
| Commercial manual, with economic analysis | [11 pages](Project/docs/manuals/ENG_commercial_manual_power_meter.pdf) | [11 pages](Project/docs/manuals/manual_comercial_vatimetro.pdf) |
| Development guide of the project | [README](Project/README_ENG.md) | [README](Project/README.md) |
| Firmware guide | [README](Project/firmware/stm32-f446re-power-meter/README_ENG.md) | [README](Project/firmware/stm32-f446re-power-meter/README.md) |
| PC viewer guide | [README](Project/software/uart_adc_viewer/README_ENG.md) | [README](Project/software/uart_adc_viewer/README.md) |
| Project proposal | [5 pages](Project/docs/reports/UTN_Academic_Project_Preliminary_Report_ME1_2026.pdf) | [5 pages](Project/docs/reports/AnteProyecto%20-%20ME1%20-%202026.pdf) |
| First delivery, version 1 | [48 pages](Project/docs/reports/ENG_1st_Delivery_ME1_G5_2026.pdf) | [48 pages](Project/docs/reports/1era_Entrega_Proyecto_ME1_G5_2026.pdf) |
| First delivery, version 2 | [55 pages](Project/docs/reports/ENG_1st_Delivery_ME1_G5_2026_v2.pdf) | [59 pages](Project/docs/reports/1era_Entrega_Proyecto_ME1_G5_2026_v2.pdf) |
| Preliminary documentation of the R01 board | [Word](Project/docs/reports/ENG_Preliminary_Documentation_PCB_R01.docx) | [Word](Project/docs/reports/Documentacion_Preliminar_PCB_R01.docx) |
| **Final presentation, December 2026** | [31 slides](Project/docs/reports/presentaciones/ENG_Final_Presentation_Power_Meter_2026.pdf) and [PowerPoint](Project/docs/reports/presentaciones/ENG_Final_Presentation_Power_Meter_2026.pptx) | [31 slides](Project/docs/reports/presentaciones/Presentacion_Final_Vatimetro_2026.pdf) and [PowerPoint](Project/docs/reports/presentaciones/Presentacion_Final_Vatimetro_2026.pptx) |
| Project presentation, September 2026 | [55 slides](Project/docs/reports/presentaciones/ENG_V2_Power_Meter_Presentation_Undimotriz.pdf) | [55 slides](Project/docs/reports/presentaciones/V2_Final_Vatimetro_Undimotriz.pptx.pdf) |
| Extended presentation, earlier version | [43 slides](Project/docs/reports/presentaciones/ENG_Precision_Power_Meter_Extended.pptx) | [43 slides](Project/docs/reports/presentaciones/Gemini_Vat%C3%ADmetro%20de%20Precisi%C3%B3n%20%28Extendido%29.pptx) |
| Schematic of the R01 board | [4 pages](Project/hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.pdf) | Same file |

The code comments are in Spanish and English. The progress log and the internal working notes are only in Spanish.

Third-party datasheets, standards and theses are not copied: they are listed in [datasheets](Project/docs/datasheets/README.md) and [papers](Project/docs/papers/README.md).

---

## Installation and Usage

**Prerequisites:** [Python](https://www.python.org/) 3.12 or later.

1. Clone the repository and open the viewer:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_STM32_Isolated_Digital_Power_Meter/Project/software/uart_adc_viewer"
pip install -r requirements.txt
python app.py
```

2. Without the instrument, on Linux or macOS, the simulator creates a virtual port with three sine waves:

```bash
python -m tools.simulator
```

3. Choose the port shown by the simulator, 921,600 baud, and press **Conectar** (*Connect*).

4. For the firmware, import `Project/firmware/stm32-f446re-power-meter` into [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html), build it in *Release* mode and program the NUCLEO-F446RE board.
5. For the board, open `Project/hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.kicad_pro` in [KiCad](https://www.kicad.org/) 10.

---

## Common Issues
1. **The simulator does not start on Windows:** Windows has no virtual ports. Install a pair with a tool such as com0com and run `python -m tools.simulator --port COM10`.
2. **The port does not appear:** press *Actualizar puertos* (*Refresh ports*) and check the driver of the board.

---

## License
- **PC viewer:** GNU General Public License v3.0. See its [LICENSE](Project/software/uart_adc_viewer/LICENSE).
- **Firmware, hardware and documentation:** all rights reserved by Group 5. They are published with the group's authorization for consultation. Reusing them requires its permission: see [LICENSE](Project/LICENSE).
- **Third-party components:** they keep their own licenses. See the [notices](Project/THIRD_PARTY_NOTICES.md).

---

## Authors
Group 5, course R4053:
- [Enzo Nicolás Belmonte](https://github.com/ebelmonteutn)
- Facundo Lautaro Costarelli
- Francisco Javier Germaniez
- Diego Nicolás González

---

## Acknowledgments
- Electronic Measurements I course staff, UTN BA.

**Abbreviations:** ADC: Analog-to-Digital Converter. COBS: Consistent Overhead Byte Stuffing. CRC: Cyclic Redundancy Check. RMS: Root Mean Square. THD: Total Harmonic Distortion. UTN BA: National Technological University, Buenos Aires.
