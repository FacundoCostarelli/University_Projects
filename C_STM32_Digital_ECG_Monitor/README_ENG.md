# Digital ECG Monitor with STM32 and FreeRTOS

**English** | [Español](README_ESP.md)

**Brief Description:**
Portable monitor that picks up the electrical activity of the heart with three electrodes, filters it in real time and shows the trace, the heart rate and the main measurements of each beat. It also records on a microSD card and sends the data by USB to a PC application. Integrating project of Digital Techniques II, Electronic Engineering, UTN BA, 2026.

![ECG monitor mounted on its shield](Images/01_Monitor_On_Shield.jpg)

*Final equipment: AD8232 sensor (left) and TFT screen on the board designed in KiCad. The NUCLEO-F446RE is mounted underneath.*

> **Educational prototype.** It is not a medical device and it must not be used for diagnosis. It has no galvanic isolation, so it must be used with a battery-powered notebook when it is connected to a person.

---

## Table of Contents
1. [The project in one minute](#the-project-in-one-minute)
2. [Demo videos](#demo-videos)
3. [How it works](#how-it-works)
4. [Screens and PC application](#screens-and-pc-application)
5. [Results](#results)
6. [Problems solved](#problems-solved)
7. [Skills](#skills)
8. [Folder contents](#folder-contents)
9. [Installation and Usage](#installation-and-usage)
10. [Common Issues](#common-issues)
11. [Contribution](#contribution)
12. [License](#license)
13. [Authors](#authors)
14. [Acknowledgments](#acknowledgments)

---

## The project in one minute
The heart produces a signal of about one thousandth of a volt, mixed with mains interference, muscle noise and movement. The equipment has to amplify it, clean it, recognize every beat and, above all, **avoid showing a false heart rate when the signal is bad**.

| | |
| :--- | :--- |
| **What it measures** | Heart rate, R-R interval, QRS duration, R-wave amplitude and rhythm variability |
| **Hardware** | STM32F446RE at 84 MHz, AD8232 front end, 2.4" ILI9341 TFT, 4-key keypad, microSD and USB |
| **Software** | C firmware with FreeRTOS and CMSIS-DSP, and a PC application in Python |
| **Mechanics** | Single-sided 100 × 100 mm shield made in KiCad. Enclosure designed in FreeCAD, not printed yet |
| **Cost** | About USD 93 |

---

## Demo videos
Click on an image to open the video on YouTube.

**In English** ([playlist](https://www.youtube.com/playlist?list=PLTE4PkWQHF54)):

| 01 Electrode placement (2:09) | 02 Keypad, menus and PC interface (12:02) |
| :---: | :---: |
| [![01 Electrode placement](Images/Video_4_Electrode_Placement.jpg)](https://www.youtube.com/watch?v=5Jjcu_wGMfg) | [![02 Keypad, menus and PC interface](https://img.youtube.com/vi/F6AOVSfcDJI/maxresdefault.jpg)](https://www.youtube.com/watch?v=F6AOVSfcDJI) |
| **03 USB as HID, no COM port (2:34)** |  |
| [![03 USB as HID, no COM port](https://img.youtube.com/vi/6DbPvxfxPOg/maxresdefault.jpg)](https://www.youtube.com/watch?v=6DbPvxfxPOg) |  |

**In Spanish** ([playlist](https://www.youtube.com/playlist?list=PLdCtHrkuLYBw)):

| 01 Electrode placement (1:19) | 02 Keypad, menus and PC interface (11:59) |
| :---: | :---: |
| [![01 Electrode placement](Images/Video_4_Electrode_Placement.jpg)](https://www.youtube.com/watch?v=OPeWd9hZrCo) | [![02 Keypad, menus and PC interface](https://img.youtube.com/vi/v5r72WA0Xzk/maxresdefault.jpg)](https://www.youtube.com/watch?v=v5r72WA0Xzk) |
| **03 Supplies and preparation (2:07)** | **04 Equipment, microSD and PC interface (4:04)** |
| [![03 Supplies and preparation](https://img.youtube.com/vi/NZqdFWHR8pU/maxresdefault.jpg)](https://www.youtube.com/watch?v=NZqdFWHR8pU) | [![04 Equipment, microSD and PC interface](https://img.youtube.com/vi/bzNfFt1gf0E/maxresdefault.jpg)](https://www.youtube.com/watch?v=bzNfFt1gf0E) |
| **05 Equipment on the shield (0:39)** | **06 USB as HID, no COM port (2:31)** |
| [![05 Equipment on the shield](Images/Video_5_Equipment_On_Shield.jpg)](https://www.youtube.com/watch?v=vDCJLUjAvZQ) | [![06 USB as HID, no COM port](https://img.youtube.com/vi/qqE6gA-ZsUk/maxresdefault.jpg)](https://www.youtube.com/watch?v=qqE6gA-ZsUk) |
| **07 microSD, part 1: recording (2:12)** | **08 microSD, part 2: reading (2:18)** |
| [![07 microSD, part 1: recording](https://img.youtube.com/vi/vyzX6hb3i48/maxresdefault.jpg)](https://www.youtube.com/watch?v=vyzX6hb3i48) | [![08 microSD, part 2: reading](https://img.youtube.com/vi/9oG5k7-r5pc/maxresdefault.jpg)](https://www.youtube.com/watch?v=9oG5k7-r5pc) |

**English subtitles for Spanish videos 01 to 05:** [electrode placement](Subtitles/ENG_Video_4_Electrode_Placement.srt) · [keypad and menus](Subtitles/ENG_Video_2_Keypad_Menus_PC.srt) · [supplies](Subtitles/ENG_Video_3_Supplies.srt) · [equipment and PC](Subtitles/ENG_Video_1_Equipment_microSD_PC.srt) · [equipment on the shield](Subtitles/ENG_Video_5_Equipment_On_Shield.srt)

---

## How it works

```mermaid
flowchart LR
    P[3 electrodes] --> A[AD8232<br/>gain ≈ 1100<br/>0.5 to 40 Hz]
    A --> B[ADC 2 kHz + DMA<br/>average of 8<br/>250 Hz]
    B --> C[Digital filters<br/>0.5 Hz high-pass<br/>43 Hz FIR]
    C --> D[Beat detector<br/>Pan-Tompkins /<br/>Hamilton-Tompkins]
    D --> Q{Is the signal<br/>reliable?}
    Q -- yes --> E[Show heart rate]
    Q -- no --> F["Show ---"]
    C --> G[TFT screen]
    C --> H[microSD, CSV file]
    C --> I[USB to PC]
```

**1. Acquisition.** The ADC takes 2000 samples per second without using the processor (DMA). Averaging every 8 samples reduces the noise and leaves 250 samples per second.

**2. Filtering.** A high-pass filter removes the slow movement of the baseline. Then the user chooses between an 83-coefficient linear-phase FIR filter, which attenuates the 50 Hz of the mains by 59 dB without distorting the wave, and a notch + IIR filter.

![Frequency response of the filters](Images/08_Filter_Responses.png)

*Response of each stage: averaging, high-pass, low-pass (FIR against IIR) and the band used only to detect beats.*

**3. Beat detection.** The signal is processed in four stages until every beat becomes a clear pulse, which is compared with an adaptive threshold.

![Stages of the beat detector](Images/09_QRS_Detection_Stages.png)

*From the filtered ECG to the detected beats (red lines), with a real recording.*

**4. Quality check.** Each beat is compared with the average shape of the previous ones. If they do not look alike, the equipment shows `---` instead of a number.

### Real-time tasks

| FreeRTOS task | Priority | Function |
| :--- | :---: | :--- |
| DSP | 40 | Filters and beat detection |
| Keypad | 32 | Reading of the 4 keys |
| Display | 24 | Trace, parameters and menus |
| USB | 20 | Data to the PC |
| microSD | 16 | CSV recording, about 25 MB per hour |

The signal has the highest priority: a slow card or a menu never interrupts the measurement. In the worst case, processing uses 1.6 ms of every 100 ms (1.6 % of the CPU). The program takes 113 KB of Flash (22 %) and 54 KB of RAM (42 %).

---

## Screens and PC application

![Screens of the equipment](Images/03_Device_Screens.jpg)

*Measurement, menus for gain, filter, recording and alarms, and the diagnostic screen.*

| Clean signal | Noisy signal |
| :---: | :---: |
| ![PC interface with clean signal](Images/04_PC_Interface.png) | ![PC interface with noise](Images/05_PC_Interface_Noise.png) |

*The Python application shows the live signal by USB HID, without drivers or a COM port, or opens the microSD recordings. With noise, it does not invent values.*

---

## Results

| Test | Result |
| :--- | :--- |
| 253 s recording, heart rate | 68 to 87 bpm, median 76 |
| Comparison with a Huawei Band 6 | 81 bpm on the band, 76 to 82 bpm on the monitor |
| Firmware against recalculation on the PC | They differ by 2 bpm or less 98.8 % of the time |
| QRS duration | 49 to 72 ms |
| R-wave amplitude | 1.34 to 1.77 mV |
| USB HID link, 2 minutes | 1200 blocks in 3184 reports, none lost |

**Validation of the quality check.** A recording with clean sections, loose contacts and movement was classified and compared with the first version of the detector:

![Validation of the quality index](Images/10_Signal_Quality_Validation.png)

*Top: signal, with clean ECG in green, no ECG in grey and artefacts in red. Middle: the first detector always shows a value, even with noise. Bottom: the current one only shows a value with a clean signal.*

| Section | Wrong heart rate, first detector | Wrong heart rate, current detector | Time with a value, current detector |
| :--- | :---: | :---: | :---: |
| Clean ECG | 3.2 % | 0 % | 82 % |
| No ECG | 78.6 % | Nothing is shown | 0 % |
| Artefacts | 54.9 % | 0 % | 18 % |

**Limitations:** the comparison was made with a wristband and not with a certified electrocardiograph, on few recordings.

---

## Problems solved

| Problem | Cause | Solution |
| :--- | :--- | :--- |
| Half of the samples were lost | Only one half of the DMA buffer was processed when two notifications arrived together | Process both halves in order and count the events |
| The program froze when showing numbers | `sprintf` with `%f` overflowed the stack of a task | Larger stack, FreeRTOS overflow control and text without `printf` |
| The PC did not recognize the USB | USB needs a 48 MHz clock within ±0.25 % | 8 MHz clock from the ST-LINK, with automatic backup |
| False heart rate | Simple threshold that did not evaluate the signal | Hamilton-Tompkins detector and signal quality index |
| USB connector of the shield | Swapped pins in the footprint | Wired connector, documented for version 2 |

---

## Skills
- Real-time firmware in C: FreeRTOS tasks, queues, priorities and stack measurement.
- Peripherals: ADC with timer and DMA, SPI, parallel bus, USB (HID and CDC) and FatFs file system.
- Digital signal processing: FIR and IIR filters, decimation and beat detection with CMSIS-DSP.
- Validation of an algorithm with real and synthetic data in Python.
- Schematic and PCB design in KiCad, assembly and fault finding.
- Technical documentation: report, engineering, repair and user manuals.

---

## Folder contents

| Folder | Contents |
| :--- | :--- |
| [1_Firmware](1_Firmware) | STM32CubeIDE project and compiled `.elf` file |
| [2_PC_Software/USB_Interface](2_PC_Software/USB_Interface) | PC application, with example recordings |
| [2_PC_Software/Python_Analysis](2_PC_Software/Python_Analysis) | Filters, detector and validation in Python, with the data used |
| [3_Hardware](3_Hardware) | KiCad shield, FreeCAD enclosure and wiring diagrams |
| [Documents](Documents) | Report and manuals, in English and Spanish |
| [Subtitles](Subtitles) | Subtitles of the videos, in English and Spanish |

> **USB change:** at the request of the teaching staff, the USB changed from a COM port (CDC) to HID (Human Interface Device). The new version was tested on the board on 31 December 2026, and the documents and screenshots are up to date. English videos 01 and 02 and Spanish videos 01 to 05 were recorded before, with the [version with a COM port](https://github.com/FacundoCostarelli/University_Projects/tree/2b4afdf/C_FreeRTOS_Digital_ECG_Monitor).

**Documents:** [final report](Documents/ENG_01_Final_Report_ECG.pdf) · [code annex](Documents/ENG_02_Code_Annex_ECG.pdf) · [engineering manual](Documents/ENG_03_Engineering_Manual_ECG.pdf) · [repair manual](Documents/ENG_04_Repair_Manual_ECG.pdf) · [user manual](Documents/ENG_05_User_Manual_ECG.pdf) · [summary](Documents/ENG_06_Summary_ECG.pdf)

**In Spanish:** [final report](Documents/01_Informe_final_ECG_TD2_Grupo2.pdf) · [code annex](Documents/02_Anexo_codigo_ECG_TD2_Grupo2.pdf) · [engineering manual](Documents/03_Manual_de_ingenieria_ECG_TD2_Grupo2.pdf) · [repair manual](Documents/04_Manual_de_reparaciones_ECG_TD2_Grupo2.pdf) · [user manual](Documents/05_Manual_de_usuario_ECG_TD2_Grupo2.pdf) · [summary](Documents/06_Resumen_informe_y_manuales_ECG_TD2_Grupo2.pdf)

The texts on the screen of the device and in the PC application are in Spanish. The [user manual](Documents/ENG_05_User_Manual_ECG.pdf) has a table with their meaning.

| Prototype with modules | Shield with the NUCLEO board | Enclosure in FreeCAD |
| :---: | :---: | :---: |
| ![Prototype measuring](Images/02_Prototype_Measuring.jpg) | ![Shield with the NUCLEO board](Images/06_Shield_Bottom_With_Nucleo.jpg) | ![Enclosure](Images/11_Enclosure_CAD.png) |

---

## Installation and Usage

**Prerequisites:** [Python](https://www.python.org/) 3.10 or later for the PC application. [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) and a NUCLEO-F446RE board for the firmware.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_STM32_Digital_ECG_Monitor"
```

2. Try the PC application **without any hardware**. It plays a real recording:

```bash
cd 2_PC_Software/USB_Interface
pip install -r requirements.txt
python ecg_monitor_usb.py --demo
```

More detail in the notes of the [PC application](2_PC_Software/USB_Interface/README_ENG.md) and of the [Python analysis](2_PC_Software/Python_Analysis/README_ENG.md).

3. To load the firmware, open STM32CubeIDE, choose *File > Import > Existing Projects into Workspace*, select `1_Firmware/C_FreeRTOS_Digital_ECG_Monitor_DSP`, build and press *Run*.
4. Connect the modules as in the [wiring diagram](3_Hardware/Wiring/esquema_conexionado.png) and place the electrodes:

![Electrode placement](Images/07_Electrode_Placement.png)

*Red below the right collarbone, yellow below the left one and green on the lower left abdomen.*

---

## Common Issues
1. **The screen shows LEAD OFF:** an electrode is loose. Clean the skin with alcohol and replace the electrode.
2. **The screen shows RUIDO (noise):** stay still, move away from chargers and unplug the notebook from the mains.
3. **Path too long when cloning on Windows:** run `git config --global core.longpaths true`.
4. **The shield does not work with USB:** version 1 has a footprint error. See its [notes](3_Hardware/PCB_Shield/README_ENG.md) before manufacturing it.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file. Third-party code keeps its own terms: STM32 HAL (BSD-3-Clause), CMSIS (Apache-2.0), FreeRTOS (MIT), FatFs, and the ST USB library (SLA0044).

---

## Authors
Group 2, course R4001:
- Facundo Costarelli
- Christian Butkus
- Maximiliano Montenegro, also author of the ILI9341 screen driver

Original repository of the group: [MaximilianoMontenegro/TD2](https://github.com/MaximilianoMontenegro/TD2).

---

## Acknowledgments
- Digital Techniques II course staff, UTN BA.

**Abbreviations:** ADC: Analog-to-Digital Converter. DMA: Direct Memory Access. ECG: Electrocardiogram. FIR / IIR: Finite / Infinite Impulse Response. QRS: main wave of the heartbeat. RTOS: Real-Time Operating System. TFT: Thin-Film Transistor. UTN BA: National Technological University, Buenos Aires.
