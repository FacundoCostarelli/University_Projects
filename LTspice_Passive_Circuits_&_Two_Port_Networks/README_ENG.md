# Passive Circuits and Two-Port Networks: Analysis, Synthesis and Laboratory

**Brief Description:** Measurement of real passive components and study of two-port networks, from their parameters and synthesis to an attenuator and a constant-impedance filter built and measured in the laboratory. Developed for the *Circuit Theory I* (2024) and *Circuit Theory II* (2025) courses (Electronic Engineering, UTN BA).

![Simulated and measured response of the filter with attenuator](Images/Filter_Simulation_Vs_Measurement.png)

*Response of the attenuator and band-pass filter in cascade: simulation (blue) and laboratory measurement (orange).*

---

## Table of Contents
1. [Works](#works)
2. [Skills](#skills)
3. [Real components and RLC circuit](#real-components-and-rlc-circuit)
4. [Two-port networks laboratory](#two-port-networks-laboratory)
5. [Installation and Usage](#installation-and-usage)
6. [Common Issues](#common-issues)
7. [Contribution](#contribution)
8. [License](#license)
9. [Authors](#authors)
10. [Acknowledgments](#acknowledgments)

---

## Works
Each folder contains `ENG` and `ESP`, with the same work in English and Spanish. `ENG/Solutions` has the exercises solved by hand, typeset in English, with the corrections marked in each document. `ESP/Resoluciones` has the original handwritten sheets. The complete reports in English include these typeset solutions.

| Folder | Topic | Report | Other files |
| :--- | :--- | :--- | :--- |
| [1_Real_Components_&_Series_RLC_Circuit](1_Real_Components_&_Series_RLC_Circuit) | Real capacitors and inductors, and step response of a series RLC circuit | [PDF](1_Real_Components_&_Series_RLC_Circuit/ENG/ENG_Complete_Report.pdf) | - |
| [2_Two_Port_Network_Parameters](2_Two_Port_Network_Parameters) | Z, Y and T matrices, lattice equivalents and Y parameters of a BS170 MOSFET | [PDF](2_Two_Port_Network_Parameters/ENG/ENG_Complete_Report_Quadrupoles_Parameters.pdf) | DOCX, LTspice, solutions |
| [3_Synthesis_Of_Two_Port_Networks](3_Synthesis_Of_Two_Port_Networks) | RC, LC and lattice networks obtained from a transfer function | [PDF](3_Synthesis_Of_Two_Port_Networks/ENG/ENG_Complete_Report_Synthesis_Of_Quadrupoles_translated_eng.pdf) | DOCX, LTspice, solutions |
| [4_Two_Port_Networks_Laboratory](4_Two_Port_Networks_Laboratory) | 50 Ω attenuator and constant-impedance band-pass filter | [PDF](4_Two_Port_Networks_Laboratory/ENG/ENG_Complete_Report.pdf) | LTspice |

---

## Skills
- Analysis with Z, Y, T, image and S parameters.
- Synthesis of passive networks from their transfer function.
- Measurement with oscilloscope, signal generator and LCR meter.
- Hand winding of inductors and adjustment of their value with the LCR meter.
- Comparison of simulation and measurement in Python and MATLAB, with analysis of the error sources.

---

## Real components and RLC circuit
![Measured charge of a capacitor](Images/Capacitor_Charge_Measurement.png)

*Charge of a capacitor captured with the oscilloscope and plotted in MATLAB.*

The step response of the RLC circuit was measured with several resistor and inductor values, to obtain the underdamped, critically damped and overdamped responses.

---

## Two-port networks laboratory
![Schematic of the constant-impedance filter](Images/Constant_Impedance_Filter_Schematic.png)

*Bridged-T band-pass filter in LTspice, with the measured value of the hand-wound inductors.*

| Circuit | Target | Result |
| :--- | :--- | :--- |
| Attenuator, 50 Ω | -24 dB | About -23.3 dB measured, with commercial resistors |
| Band-pass filter, 50 Ω | Center frequency of 1100 kHz | Response close to the simulation around the center frequency |

The filter was also measured with mismatched loads of 5 Ω and 510 Ω. The largest differences with the simulation appear at very low signal levels, where the noise of the instruments limits the measurement.

---

## Installation and Usage

**Prerequisites:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) to run the simulations. The PDF reports open directly on GitHub.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/LTspice_Passive_Circuits_&_Two_Port_Networks"
```

2. Open an `.asc` file in LTspice and press *Run*.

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
- Facundo Costarelli and Francisco Javier Germaniez: all the works
- Pablo Gabriel Avalos, Camila María De Uriarte, Andrea Susana Mallón and Matías Leonel Soto: real components and series RLC circuit
- Antonella De Cia, Juan Fernández and Tamara Ríos: two-port network works

---

## Acknowledgments
- Circuit Theory I and Circuit Theory II course staff, UTN BA.

**Abbreviations:** LCR meter: inductance, capacitance and resistance meter. UTN BA: National Technological University, Buenos Aires.
