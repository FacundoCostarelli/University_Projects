# Class AB Audio Amplifier with Negative Feedback

**English** | [Español](README_ESP.md)

**Brief Description:**
15 W audio amplifier for an 8 Ω loudspeaker, designed transistor by transistor: calculation, simulation in LTspice, board in KiCad, assembly and laboratory measurement. Integrating group project of Applied Electronics 2, Electronic Engineering, UTN BA, 2026.

| Assembled board | Test bench |
| :---: | :---: |
| ![Assembled board](Images/01_Assembled_Board.jpg) | ![Test bench](Images/02_Test_Bench.jpg) |

*The amplifier during the test, with power supplies, generator, power meter and oscilloscope.*

---

## Table of Contents
1. [The project in one minute](#the-project-in-one-minute)
2. [Demo video](#demo-video)
3. [How it works](#how-it-works)
4. [Results](#results)
5. [What failed and how it was solved](#what-failed-and-how-it-was-solved)
6. [Board](#board)
7. [Simulations](#simulations)
8. [Skills](#skills)
9. [Folder contents](#folder-contents)
10. [Installation and Usage](#installation-and-usage)
11. [Common Issues](#common-issues)
12. [Contribution](#contribution)
13. [License](#license)
14. [Authors](#authors)
15. [Acknowledgments](#acknowledgments)

---

## The project in one minute
The signal from a phone or a generator has enough voltage but not enough strength to move a loudspeaker. An amplifier makes it larger and gives it power, without changing its shape. This one multiplies the voltage by 32.5 and delivers 16.3 W with an input of only 0.35 V.

**Negative feedback** is the key to the design: the circuit compares the output with the input all the time and corrects its own error. In exchange for losing gain, it obtains more bandwidth, less distortion and a gain that depends on two resistors and not on the transistors.

---

## Demo video

[![Test of the amplifier](Images/Video_1_Amplifier_Test.jpg)](https://www.youtube.com/watch?v=WoYBAlysttY)

*Laboratory test: adjustment, frequency sweep and power supplies at full power (3:29). Click on the image to open the video on YouTube. The audio is in Spanish; the [English subtitles](Subtitles/ENG_Class_AB_Amplifier_Test.srt) are in this repository.*

---

## How it works
![Block diagram](Images/03_Block_Diagram.png)

| Stage | Components | Function |
| :--- | :--- | :--- |
| Differential input | CA3086 and BC546B in cascode | Compares the input with the feedback |
| Current source | Wilson source with the CA3086 | Keeps the input stage stable |
| Voltage amplifier | BC556B, with a 150 pF Miller capacitor | Provides most of the gain and the stability |
| Bias | V<sub>BE</sub> multiplier | Keeps the output transistors slightly on, to avoid crossover distortion |
| Class AB output | IRFP240 and IRFP9240 MOSFETs | Delivers the current to the loudspeaker |

**Class AB** means that one transistor handles the positive half of the wave and the other one the negative half, with a small overlap. Power supply: ±24 V, with 81 mA at rest.

![KiCad schematic](Images/04_KiCad_Schematic.png)

*Complete schematic in KiCad.*

---

## Results

| Parameter | Requirement | Calculated or simulated | Measured |
| :--- | :---: | :---: | :---: |
| Output power, 8 Ω | 15 W with 350 mV | | **16.3 W with 351 mV** |
| Voltage gain | | 32.1 calculated, 32.2 simulated | **32.5** |
| Upper cutoff frequency | ≥ 60 kHz | 249 kHz | **About 170 kHz** |
| Return difference (feedback) | ≥ 15 | 18.7 | |
| Input resistance | ≥ 80 kΩ | 231 kΩ | |
| Phase margin (stability) | | 86° | |
| Efficiency | | | **54 %** |
| THD at 1 kHz | | 0.16 % | Not conclusive, see below |

![Oscilloscope at full power](Images/07_Scope_15W.png)

*Input (blue) and output (yellow) at 1 kHz and 16.3 W, without visible clipping.*

**About the distortion measurement:** the oscilloscope's Fourier analysis gave 22.9 %, a value that does not match the clean wave on the screen. The report explains that it was taken in a mode that mixes frequencies (aliasing) and with a thermal imbalance, so it cannot be compared with the simulation. A distortion analyser would be needed to confirm it.

### MOSFET or bipolar?
![Distortion against supply voltage](Images/10_MOSFET_vs_Bipolar_THD.png)

*Simulation of the output with MOSFETs (red) and with bipolar transistors (blue) for the same 15 W. The bipolar stage makes better use of the supply: it needs about 3 V less on each rail.*

---

## What failed and how it was solved

| Problem | Cause | Solution |
| :--- | :--- | :--- |
| The first board could not be tested | With ±30 V, the CA3086 exceeded its limit of 20 V between collector and substrate | BC546B transistors in cascode, which take the voltage in its place, and a local −9 V supply |
| The version with discrete BC547C transistors was destroyed in its first test | Reversed transistor pinout and no voltage margin at power-on, with ±30 V | Return to the integrated circuit and supply lowered to ±24 V, still enough for 15 W |
| Output offset and overheating of the IRFP9240 | Capacitor mounted backwards because of a polarity error in the KiCad footprint | Capacitor turned around and footprint corrected |

---

## Board

| 3D view | Copper |
| :---: | :---: |
| ![3D view of the board](Images/05_PCB_3D_View.jpg) | ![Copper of the board](Images/06_PCB_Copper.png) |

*Single-sided board, designed by the group.*

---

## Simulations
All of them are in [2_LTspice_Simulations](2_LTspice_Simulations). They use standard names; the original names were in Spanish. Each schematic has a note in English and Spanish with what it shows, the command it uses, what to plot and the expected result.

| File | What it shows |
| :--- | :--- |
| `01_Complete_Amplifier` | Whole circuit with a sine wave, and its distortion |
| `02` and `03` | Voltage gain, with and without feedback |
| `04` and `05` | Frequency response, without and with feedback |
| `06_Phase_&_Gain_Margin` | Stability |
| `07_Step_Response` | Same circuit as `01`, starting point for the step test: the source must be changed to a pulse, as its note explains |
| `08_Low_Cutoff_Square_Wave_Tilt` | Lower cutoff frequency. It takes about 3 minutes |
| `09` to `12` | Input and output impedance, without and with feedback |
| `13_Slew_Rate` | Maximum speed of the output, 3.6 V/µs |
| `14` and `15` | Bipolar and MOSFET output stages against supply voltage |
| `16_Complete_Amplifier_Board_Values` | Circuit with the resistor values of the real board |

| Frequency response with feedback | Stability |
| :---: | :---: |
| ![Bode plot with feedback](Images/08_Bode_Closed_Loop.png) | ![Phase margin](Images/09_Phase_Margin.png) |

---

## Skills
- Design of multistage amplifiers with discrete transistors and MOSFETs.
- Analysis of negative feedback, stability and frequency compensation.
- Simulation in LTspice: operating point, frequency, transient, Fourier and parameter sweeps.
- PCB design in KiCad, with own footprints and 3D models.
- Power dissipation, heat sinks and safe operating area of the transistors.
- Laboratory measurement, fault finding and honest comparison with the simulation.

---

## Folder contents

| Folder | Contents |
| :--- | :--- |
| [1_KiCad_PCB](1_KiCad_PCB) | Schematic, board, Gerber files, own library and 3D models |
| [2_LTspice_Simulations](2_LTspice_Simulations) | 16 simulations with the CA3086 model |
| [Report](Report) | Complete report, in [English](Report/ENG_Class_AB_Audio_Amplifier_Report.pdf) (64 pages) and [Spanish](Report/ESP_Class_AB_Audio_Amplifier_Report.pdf) (65 pages) |
| [Subtitles](Subtitles) | Subtitles of the video, in English and Spanish |

---

## Installation and Usage

**Prerequisites:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) for the simulations and [KiCad](https://www.kicad.org/) 10 for the board.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/KiCad_LTspice_Class_AB_Audio_Amplifier"
```

2. Open `2_LTspice_Simulations/01_Complete_Amplifier.asc`, press *Run* and click on `Vout` to see the output.
3. Open `1_KiCad_PCB/ampli.kicad_pro` in KiCad.

---

## Common Issues
1. **LTspice cannot find the CA3086:** keep `CA3086.asy` and `CA3086.lib` in the same folder as the simulations.
2. **The values of the presets do not match the board:** the schematic has the design values. The real ones, adjusted during the test, are in the report.
3. **Before building it:** adjust the resting current with the preset before connecting the loudspeaker, and use heat sinks.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file. The manufacturers' models keep their own terms.

---

## Authors
Group 4, course R4053:
- Sergio Cabezas
- Luciano Carrettoni
- Facundo Costarelli
- [Maximiliano Ezequiel Montenegro](https://github.com/MaximilianoMontenegro)
- Magdalena Noé

---

## Acknowledgments
- Eduardo Marchionni, Kevin Wojtyszyn and Darío Donnino, course staff of Applied Electronics 2, UTN BA.

**Abbreviations:** MOSFET: Metal-Oxide-Semiconductor Field-Effect Transistor. PCB: Printed Circuit Board. THD: Total Harmonic Distortion. UTN BA: National Technological University, Buenos Aires.
