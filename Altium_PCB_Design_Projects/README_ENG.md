# PCB Design Projects in Altium Designer

**Brief Description:** Three printed circuit boards designed in Altium Designer, from schematic capture and custom component libraries to layout, design rule check, bill of materials and 3D model. They were developed for the *Computer-Aided Design* course (Electronic Engineering, UTN BA, 2022) and grow in complexity: a through-hole board, its surface-mount version and a mixed-technology evaluation kit for Arduino Nano.

![Arduino Nano evaluation kit - 3D view](Images/Arduino_Kit_3D_Render.png)

---

## Table of Contents
1. [Projects](#projects)
2. [Project 1: NE555 astable, through-hole](#project-1-ne555-astable-through-hole)
3. [Project 2: NE555 astable, SMD](#project-2-ne555-astable-smd)
4. [Project 3: Arduino Nano evaluation kit](#project-3-arduino-nano-evaluation-kit)
5. [Installation and Usage](#installation-and-usage)
6. [Common Issues](#common-issues)
7. [References](#references)
8. [Contribution](#contribution)
9. [License](#license)
10. [Authors](#authors)
11. [Acknowledgments](#acknowledgments)

---

## Projects

| Folder | Board | Technology | Main contents |
| :--- | :--- | :--- | :--- |
| [1_NE555_Astable_Through_Hole](1_NE555_Astable_Through_Hole) | LED flasher with NE555 | Through-hole, single-sided and double-sided versions | Schematic, 2 PCBs, libraries, PDF outputs, DRC reports |
| [2_NE555_Astable_SMD](2_NE555_Astable_SMD) | Same circuit with SMD parts | 0805 and SOIC-8 | Schematic, PCB, libraries, DRC report |
| [3_Arduino_Nano_Evaluation_Kit](3_Arduino_Nano_Evaluation_Kit) | I/O board for Arduino Nano | Mixed SMD and through-hole | Hierarchical schematic, PCB, libraries, BOM, STEP model |

---

## Project 1: NE555 astable, through-hole

![NE555 through-hole schematic](Images/NE555_THT_Schematic.png)

Astable oscillator designed to blink a 5 mm red LED. The same schematic was routed twice: on a single copper layer and on two layers.

- Schematic values: R2 = 72 kΩ, R3 = 360 kΩ, C2 = 1 µF, so f ≈ 1.44 / ((R2 + 2·R3)·C2) ≈ **1.8 Hz**, with a duty cycle close to 55 %.
- Design rule check of 24 June 2022: **0 violations** in both versions.
- PDF outputs: [schematic](1_NE555_Astable_Through_Hole/PDF_Outputs/TP1_Astable_R00_SchDoc.pdf), [board](1_NE555_Astable_Through_Hole/PDF_Outputs/TP1_Astable_R00_Board.pdf) and [BOM](1_NE555_Astable_Through_Hole/PDF_Outputs/TP1_Astable_R00_BOM.pdf).

> The BOM PDF belongs to an earlier revision and lists R2 as 15 kΩ. The schematic value is 72 kΩ.

**Known error: LED D1 is reversed**, in the schematic and on both boards. Its anode goes to the NE555 output and its cathode goes to the supply through R1, so it does not light up. It can be fixed during assembly: solder D1 rotated 180° from the drawing. The output signal at J2 does not have this problem.

---

## Project 2: NE555 astable, SMD

![NE555 SMD schematic](Images/NE555_SMD_Schematic.png)

Redesign of the previous board with surface-mount parts: 0805 passives and LED, and the NE555 in a SOIC-8 package. It includes its own footprint library. Design rule check of 16 July 2022: **0 violations**.

**Known error:** LED D1 is reversed here too, as in Project 1, and the fix is the same.

---

## Project 3: Arduino Nano evaluation kit

Board that plugs an Arduino Nano into a set of ready-to-use peripherals. The schematic is hierarchical: a block sheet (`BLK`) connects the processor sheet (`CPU`) with the peripherals sheet (`PER`).

![Block sheet](Images/Arduino_Kit_BLK_Schematic.png)

![Peripherals sheet](Images/Arduino_Kit_PER_Schematic.png)

| Block | Parts |
| :--- | :--- |
| Processor | Arduino Nano |
| Display | WH1602B 16x2 LCD |
| User input | Two-axis analog joystick with push button (COM-09032) |
| Power outputs | 2 SRD-05 relays, each with a BC817-25 transistor driver and a 1N4148 flyback diode, on 3-way pluggable terminals |
| Indicators | 2 red 5 mm LEDs |
| Supply | PJ-002BH DC jack |

Files: [Excel BOM](3_Arduino_Nano_Evaluation_Kit/Kit_Arduino_R00_Corregido_Costarelli.xlsx) and [STEP 3D model](3_Arduino_Nano_Evaluation_Kit/Kit_Arduino_R00_Corregido_Costarelli.step). This is the corrected version, approved in February 2023. The PCB and its footprint library are the work of Briia.

**Known errors**, both in the display connections:

| Error | Effect | Fix |
| :--- | :--- | :--- |
| The backlight is reversed: pin 15 (anode) goes to GND and pin 16 (cathode) goes to +5 V through R5 | The backlight does not turn on | Swap the connections of pins 15 and 16 |
| R3 (1.1 kΩ) and R4 (3.3 kΩ) are swapped | The contrast is too low: the display gets 1.25 V between VDD and V0, and its datasheet recommends 3.7 V | Fit 3.3 kΩ in R3 and 1.1 kΩ in R4, which gives 3.75 V |

The errors in the three projects were found later, while reviewing the schematics. The design rule check does not cover this type of error.

---

## Installation and Usage

**Prerequisites:** [Altium Designer](https://www.altium.com/altium-designer) (the projects were created with version 22). The PDF, XLSX and STEP files open without Altium.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Altium_PCB_Design_Projects"
```

2. In Altium Designer choose *File > Open Project* and select the `.PrjPcb` file of the project.
3. Open the `.SchDoc` and `.PcbDoc` documents from the *Projects* panel. Press `3` in the PCB editor for the 3D view.

---

## Common Issues
1. **Altium asks for a missing template or logo:** the sheets use the UTN course template, which is not included. The warning does not affect the design.
2. **Broken links after renaming files:** the `.PrjPcb` refers to every document by name, so keep the original file names.

---

## References
- NE555 Precision Timer datasheet, Texas Instruments.
- [WH1602B datasheet](https://www.winstar.com.tw/uploads/editor/files/WH1602B-16x2-datasheet.pdf), Winstar.
- IPC-SM-782A, Surface Mount Design and Land Pattern Standard.
- Course notes, Computer-Aided Design, UTN BA.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.

---

## Authors
- Facundo Costarelli
- Briia: PCB and footprint library of Project 3 (Arduino Nano evaluation kit)

---

## Acknowledgments
- Computer-Aided Design course staff, Electronic Engineering Department, UTN BA.

**Abbreviations:** BOM: Bill of Materials. DRC: Design Rule Check. PCB: Printed Circuit Board. SMD: Surface-Mount Device. UTN BA: National Technological University, Buenos Aires.
