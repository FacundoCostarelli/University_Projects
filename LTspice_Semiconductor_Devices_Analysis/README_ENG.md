# Semiconductor Devices: Simulation, Analysis and Measurement

**Brief Description:** Study of diodes, bipolar transistors, MOSFETs and JFETs in LTspice, from their characteristic curves to complete single-stage amplifiers. The last work compares calculation, simulation and laboratory measurement. Developed for the *Electronic Devices* and *Applied Electronics* courses (Electronic Engineering, UTN BA, 2024).

![Output curves of a BS170 MOSFET](Images/MOSFET_Output_Curves.png)

*Output curves of a BS170 MOSFET: drain current as a function of the drain-source voltage, for several gate voltages.*

---

## Table of Contents
1. [Works](#works)
2. [Skills](#skills)
3. [Diodes](#diodes)
4. [BJT transistors](#bjt-transistors)
5. [MOSFET transistors](#mosfet-transistors)
6. [Laboratory amplifiers](#laboratory-amplifiers)
7. [Installation and Usage](#installation-and-usage)
8. [Common Issues](#common-issues)
9. [Contribution](#contribution)
10. [License](#license)
11. [Authors](#authors)
12. [Acknowledgments](#acknowledgments)

---

## Works
Each folder contains `ENG` and `ESP`, with the same work in English and Spanish.

| Folder | Topic | Report | Other files |
| :--- | :--- | :--- | :--- |
| [1_Diodes_PN_Zener_&_Schottky](1_Diodes_PN_Zener_&_Schottky) | Characteristic curves, dynamic resistance and switching of the 1N4148, BZX84C5V6 and 1N5819 | [PDF](1_Diodes_PN_Zener_&_Schottky/ENG/ENG_Comprehensive_Simulation_&_Analysis_Of_Diodes_%28PN_Zener_&_Schottky%29_In_LT-Spice.pdf) | DOCX, LTspice |
| [2_BJT_Transistors](2_BJT_Transistors) | Output curves of the 2N2222 and common-emitter amplifiers with BC546B and 2N2222 | [PDF](2_BJT_Transistors/ENG/ENG_Comprehensive_Simulation_&_Analysis_Of_BJT_Transistors_In_LT-Spice.pdf) | DOCX, LTspice |
| [3_MOSFET_Transistors](3_MOSFET_Transistors) | Transfer and output curves of the BS170 and common-source amplifier | [PDF](3_MOSFET_Transistors/ENG/ENG_Comprehensive_Simulation_&_Analysis_Of_MOSFET_Transistors_In_LT-Spice.pdf) | DOCX, LTspice |
| [4_Single_Stage_BJT_&_JFET_Amplifiers](4_Single_Stage_BJT_&_JFET_Amplifiers) | Design, assembly and measurement of amplifiers with BC548B and JFET | [PDF](4_Single_Stage_BJT_&_JFET_Amplifiers/ENG/ENG_Design_Simulation_Measurement_&_Analysis_Of_Single-Stage_TBJ_&_JFET_Amplifiers_LT-Spice.pdf) | LTspice |

---

## Skills
- Circuit simulation in LTspice: DC sweeps, transient and AC analysis.
- Parameter sweeps of temperature, saturation current and internal capacitances by editing the SPICE models.
- Reading of device parameters from curves: threshold voltage, current gain, output resistance and transconductance.
- Amplifier design from specifications, with commercial component values and datasheets.
- Measurement with oscilloscope, signal generator and multimeter, and analysis of the differences with the simulation.

---

## Diodes
![Current of a 1N4148 diode with a pulse train](Images/Diode_Pulse_Response.png)

*Current of a 1N4148 with a 1 MHz pulse train. The negative peaks are the reverse recovery.*

- Current-voltage curves of PN, Zener and Schottky diodes at several temperatures and saturation currents.
- Effect of the junction and diffusion capacitances on rectification at high frequency.

---

## BJT transistors
![Output curves of a 2N2222 transistor](Images/BJT_Output_Curves.png)

*Output curves of a 2N2222: collector current for base currents from 1 µA to 100 µA.*

| Measurement in simulation | Result |
| :--- | :--- |
| 2N2222, 27 °C, near 6.5 V and 18 mA | Current gain ≈ 200, output resistance ≈ 5.75 kΩ |
| BC546B common emitter, 1 kHz | Voltage gain ≈ 140 |
| 2N2222 common emitter with emitter resistor | Voltage gain ≈ 6.5, passband from 2.3 Hz to about 13 MHz |
| Same amplifier with Cjc increased 1000 times | Upper cutoff falls to about 13 kHz |

---

## MOSFET transistors
- Threshold voltage of the BS170 read from the transfer curve: about 2 V.
- Common-source amplifier: voltage gain close to 3.5, with a passband from 2.33 Hz to 78.7 kHz.
- The internal capacitances Cgs and Cgd move the upper cutoff frequency and barely change the lower one.

---

## Laboratory amplifiers
![Input and output of the BJT amplifier on the oscilloscope](Images/BJT_Amplifier_Oscilloscope.png)

*Measured output (yellow, 2.56 Vpp) and input (violet, 20.2 mVpp) of the common-base amplifier.*

| Amplifier | Parameter | Calculated | Simulated | Measured |
| :--- | :--- | :---: | :---: | :---: |
| BC548B, common base | Voltage gain | 128 | 117.9 | 127.7 |
| BC548B, common base | Input resistance | 8.5 Ω | 9.29 Ω | 8.4 Ω |
| JFET, common source | Voltage gain | 7.31 | 7.34 | 7.1 |
| JFET, common source | Input resistance | 470 Ω | 470 Ω | 465 Ω |

The first JFET design, in common gate, did not exceed a gain of 5 V/V in the laboratory. The report analyzes the causes and the table shows the best alternative.

---

## Installation and Usage

**Prerequisites:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) to run the simulations. The PDF reports open directly on GitHub.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/LTspice_Semiconductor_Devices_Analysis"
```

2. Open an `.asc` file in LTspice and press *Run*.
3. The `.raw` and `.log` files are the results of previous runs.

---

## Common Issues
1. **Path too long when cloning on Windows:** run `git config --global core.longpaths true` or clone near the root of the disk.
2. **LTspice cannot find a model:** keep the `.asc` file in its original folder. Some models, such as commercial operational amplifiers, depend on the installed LTspice version.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.

---

## Authors
- Facundo Costarelli
- Antonella De Cia and Ariel Sharpe: work 4

Works 1 to 3 are individual submissions, with the collaboration of Francisco Javier Germaniez and Pablo Gabriel Avalos.

---

## Acknowledgments
- Electronic Devices and Applied Electronics course staff, UTN BA.
- Pablo Andrés González Galli, for the collaboration in work 4.

**Abbreviations:** BJT (TBJ in Spanish): Bipolar Junction Transistor. JFET: Junction Field-Effect Transistor. MOSFET: Metal-Oxide-Semiconductor Field-Effect Transistor. UTN BA: National Technological University, Buenos Aires.
