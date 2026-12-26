# Electrical Machines and Transformers Laboratory

**English** | [Español](README_ESP.md)

**Brief Description:**
Six practical works on the machines that move industry: three-phase systems, transformers, inductors, induction motors and servomotors. The first five go from the calculation to the laboratory, with real equipment and measuring instruments. Course: Electrical Machines and Installations, Electronic Engineering, UTN BA, 2026.

![Star-delta starter](Images/TP5_Star_Delta_Starter.jpg)

*Star-delta starter used in the fifth work, with contactors, thermal relay and timer.*

---

## Table of Contents
1. [Works](#works)
2. [Demo videos](#demo-videos)
3. [Three-phase systems](#1-three-phase-systems)
4. [Transformer tests](#2-transformer-tests)
5. [Inductors and hysteresis](#3-inductors-and-hysteresis)
6. [Three-phase transformer bank](#4-three-phase-transformer-bank)
7. [Induction motor starting](#5-induction-motor-starting)
8. [Low-inertia servomotors](#6-low-inertia-servomotors)
9. [Skills](#skills)
10. [Installation and Usage](#installation-and-usage)
11. [Common Issues](#common-issues)
12. [Contribution](#contribution)
13. [License](#license)
14. [Authors](#authors)
15. [Acknowledgments](#acknowledgments)

---

## Works

| Folder | Question it answers | Report | Other files |
| :--- | :--- | :---: | :--- |
| [1_Three_Phase_Systems](1_Three_Phase_Systems) | How are the current and power of a three-phase load calculated? | [English](1_Three_Phase_Systems/ENG_Three_Phase_Systems_Exercises.pdf) · [Spanish](1_Three_Phase_Systems/ESP_Three_Phase_Systems_Exercises.pdf) | |
| [2_Transformer_Open_&_Short_Circuit_Tests](2_Transformer_Open_&_Short_Circuit_Tests) | How is a transformer characterized without loading it? | [English](2_Transformer_Open_&_Short_Circuit_Tests/ENG_Transformer_Open_&_Short_Circuit_Tests.pdf) · [Spanish](2_Transformer_Open_&_Short_Circuit_Tests/ESP_Transformer_Open_&_Short_Circuit_Tests.pdf) | XLSX: [English](2_Transformer_Open_&_Short_Circuit_Tests/ENG_Measurements_&_Charts.xlsx) · [Spanish](2_Transformer_Open_&_Short_Circuit_Tests/Measurements_&_Charts.xlsx) |
| [3_Inductors_&_Hysteresis_Loop](3_Inductors_&_Hysteresis_Loop) | How does the core material change the behaviour of a coil? | [English](3_Inductors_&_Hysteresis_Loop/ENG_Inductors_&_Hysteresis_Loop.pdf) · [Spanish](3_Inductors_&_Hysteresis_Loop/ESP_Inductors_&_Hysteresis_Loop.pdf) | XLSX: [English](3_Inductors_&_Hysteresis_Loop/ENG_Measurements_&_Charts.xlsx) · [Spanish](3_Inductors_&_Hysteresis_Loop/Measurements_&_Charts.xlsx) |
| [4_Three_Phase_Transformer_Bank](4_Three_Phase_Transformer_Bank) | How are three transformers connected to work as one? | [English](4_Three_Phase_Transformer_Bank/ENG_Three_Phase_Transformer_Bank.pdf) · [Spanish](4_Three_Phase_Transformer_Bank/ESP_Three_Phase_Transformer_Bank.pdf) | |
| [5_Induction_Motor_Starting](5_Induction_Motor_Starting) | How is a motor started without affecting the mains? | [English](5_Induction_Motor_Starting/ENG_Induction_Motor_Starting.pdf) · [Spanish](5_Induction_Motor_Starting/ESP_Induction_Motor_Starting.pdf) | [Videos](5_Induction_Motor_Starting/Videos) |
| [6_Low_Inertia_Servomotors](6_Low_Inertia_Servomotors) | How is fast and precise movement achieved? | [English](6_Low_Inertia_Servomotors/ENG_Low_Inertia_Servomotors_Slides.pdf) · [Spanish](6_Low_Inertia_Servomotors/ESP_Low_Inertia_Servomotors_Slides.pdf) | |

---

## Demo videos
Short recordings of the motor tests. The captions are in Spanish and English. Click on an image to open the file in this repository.

| Motor starting with no load (18 s) | Winding voltage during soft start (13 s) |
| :---: | :---: |
| [![Motor starting with no load](Images/Video_01_Motor_No_Load_Start.jpg)](5_Induction_Motor_Starting/Videos/01_Motor_No_Load_Start.mp4) | [![Winding voltage during soft start](Images/Video_02_Winding_Voltage_During_Soft_Start.jpg)](5_Induction_Motor_Starting/Videos/02_Winding_Voltage_During_Soft_Start.mp4) |
| **Soft stop (6 s)** | **Input impedance of the meter (12 s)** |
| [![Soft stop](Images/Video_03_Motor_Soft_Stop.jpg)](5_Induction_Motor_Starting/Videos/03_Motor_Soft_Stop.mp4) | [![Input impedance of the meter](Images/Video_04_Voltmeter_Input_Impedance.jpg)](5_Induction_Motor_Starting/Videos/04_Voltmeter_Input_Impedance.mp4) |
| **Winding insulation (9 s)** | **Star-delta starting (5 s)** |
| [![Winding insulation](Images/Video_05_Winding_Insulation_Test.jpg)](5_Induction_Motor_Starting/Videos/05_Winding_Insulation_Test.mp4) | [![Star-delta starting](Images/Video_06_Star_Delta_Start.jpg)](5_Induction_Motor_Starting/Videos/06_Star_Delta_Start.mp4) |

---

## 1. Three-phase systems
Solved exercises on star and delta loads, balanced and unbalanced: phase and line currents, phasor diagrams, power triangles, neutral displacement and the choice of a motor connection. It is an individual work, handwritten in Spanish; the English version is typed and has the figures redrawn.

---

## 2. Transformer tests
Two tests describe a transformer without connecting a load. The **open-circuit test** shows what the iron core consumes, and the **short-circuit test** what the copper windings lose.

| Open-circuit test bench | Short-circuit impedance |
| :---: | :---: |
| ![Open-circuit test bench](Images/TP2_Open_Circuit_Test.jpg) | ![Short-circuit impedance](Images/ENG_TP2_Short_Circuit_Impedance.png) |

| Measurement on a 220/400 V transformer | Result |
| :--- | :---: |
| Losses in the iron at 220 V | 2.35 W |
| Magnetizing current at 220 V | 0.099 A |
| Transformation ratio | 1.71 |
| Equivalent resistance, second to last point | 1.65 to 2 Ω |
| Short-circuit reactance | About 1 Ω |

---

## 3. Inductors and hysteresis
The current of a 60 mH coil was measured with air, aluminium, iron and ferrite cores, in direct and alternating current. The core only matters in alternating current. Ferrite saturates before iron: above a certain voltage, it stops helping and the current grows.

Then the waveforms of a real transformer were observed on the oscilloscope. The magnetic flux cannot be measured directly, so it was obtained with a resistor and a capacitor that integrate the voltage.

| Test bench | Excitation current and voltage |
| :---: | :---: |
| ![Test bench](Images/TP3_Hysteresis_Setup.jpg) | ![Excitation current](Images/TP3_Excitation_Current.jpg) |

*The excitation current (yellow) is not a sine wave: its deformation is the sign of saturation and hysteresis.*

---

## 4. Three-phase transformer bank
Three 380/220 V, 1 kVA single-phase transformers are joined to form a three-phase one. The work determines the polarity of the windings and analyses the Yd11, Dy11, Dy5 and Yd5 groups, which define the phase shift between input and output.

![Yd11 connection and its phasor diagram](Images/ENG_TP4_Group_Yd11.png)

*Yd11 connection and its phasor diagram, drawn to scale.*

> **Estimated data.** The practice was a demonstration by the teacher. The report compares theoretical values with **estimated values, not with the group's own readings**, and indicates it in each table.

---

## 5. Induction motor starting
When a motor is connected directly to the mains, it takes several times its rated current for a moment. Three starting methods were tested.

| Soft starter | Delta connection | Star connection |
| :---: | :---: | :---: |
| ![Soft starter](Images/TP5_Soft_Starter.jpg) | ![Delta connection](Images/TP5_Delta_Connection.jpg) | ![Star connection](Images/TP5_Star_Connection.jpg) |

| Measured value | Result |
| :--- | :--- |
| No-load current, Siemens 0.55 kW motor | 1.26 A, 86 % of the rated current |
| Line current of the WEG motor, star | 1.55 A |
| Line current of the WEG motor, delta | 5.61 A |
| Star-to-delta ratio | 28 %, against 33 % in theory |
| Winding voltage during soft start | Rises from 175 V to 234 V |
| Winding insulation | More than 2 GΩ, the limit of the instrument |

**The star connection reduces the line current to about one third**, and that is the reason for the star-delta starting. In the report, the values marked with **(m)** were measured and the rest are estimates.

---

## 6. Low-inertia servomotors
Class given by the group to its classmates, with 69 slides. A **servomotor** is a motor that knows where it is: a sensor measures the position of the shaft and a controller corrects the error all the time. With a long and thin rotor, with little inertia, it accelerates and brakes faster.

The topics are AC and DC servomotors, position sensors, the comparison with stepper motors, the connection and configuration of a Yaskawa Sigma-7 system and brushless motors.

![Open loop and closed loop](Images/ENG_TP6_Open_vs_Closed_Loop.png)

*A stepper motor (top) does not notice if it loses a step. A servomotor (bottom) measures its position and corrects it.*

---

## Skills
- Connection and testing of transformers and three-phase motors.
- Use of wattmeter, clamp meter, insulation tester, variable autotransformer and oscilloscope.
- Reading of nameplates and choice of star or delta connection.
- Motor control with contactors, thermal relay, timer and soft starter.
- Explanation of technical topics to a class.
- Calculation of equivalent circuits from measurements, with correction of the instruments' own consumption.

---

## Installation and Usage

**Prerequisites:** a PDF reader. A spreadsheet program for the `.xlsx` files.

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Electrical_Machines_&_Transformers_Laboratory"
```

Open the report of each folder. The reports and photos open directly on GitHub.

> **Safety:** these tests use 220 and 380 V. They must only be repeated in a laboratory, with protections and supervision.

---

## Common Issues
1. **A video does not play on GitHub:** press *View raw* or *Download raw file*.
2. **The Spanish cover of the second work names another topic:** the title was not updated in the original. The content is the correct one.
3. **A value differs between the two languages:** the English versions correct small slips of the Spanish originals. For example, the clamp meter input resistance in work 5 is 0.97 MΩ, not 1.600 MΩ.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file. Third-party figures cited in the reports and slides belong to their authors.

---

## Authors
Work 1 is individual, by Facundo Costarelli. Works 2 to 6 were done by Group 4, course R4052:
- Enzo Belmonte
- Facundo Lautaro Costarelli
- Gabriel Escobares
- Diego Nicolás González
- Jonathan Moya
- Román Ordoñez
- Lara Zoe Rosenstein
- Franco Antonio Ruggiero

---

## Acknowledgments
- Electrical Machines and Installations course staff, UTN BA.

**Abbreviations:** Yd, Dy: star-delta and delta-star connection groups. The number multiplied by 30° gives the phase shift. UTN BA: National Technological University, Buenos Aires.
