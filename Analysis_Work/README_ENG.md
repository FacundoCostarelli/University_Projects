# Circuit Analysis, Simulation and Laboratory Reports

**Brief Description:** Technical reports from Electronic Engineering courses at UTN BA: semiconductor devices, amplifiers, filters, two-port networks and low-level C. Each work combines theory with LTspice simulations and, in the laboratory ones, with measurements on real circuits.

---

## Table of Contents
1. [Reports](#reports)
2. [Analog Circuits Units](#analog-circuits-units)
3. [Usage](#usage)
4. [Common Issues](#common-issues)
5. [Contribution](#contribution)
6. [License](#license)
7. [Authors](#authors)
8. [Acknowledgments](#acknowledgments)

---

## Reports
The [ENG](ENG) and [ESP](ESP) folders hold the same works in English and Spanish.

| Report | Topic | Files |
| :--- | :--- | :--- |
| [Bit fields in C](ENG/Bits_Fields_In_C) | Theory and examples of bit fields, memory layout and use in register access | PDF, DOCX |
| [Diodes: PN, Zener and Schottky](ENG/Comprehensive_Simulation_&_Analysis_Of_Diodes_%28PN_%20Zener_&_Schottky%29_In_LT-Spice) | Characteristic curves with temperature and saturation current sweeps | PDF, DOCX, LTspice |
| [BJT transistors](ENG/Comprehensive_Simulation_&_Analysis_Of_BJT_Transistors_In_LT-Spice) | Simulation and analysis of bipolar transistor behavior | PDF, DOCX, LTspice |
| [MOSFET transistors](ENG/Comprehensive_Simulation_&_Analysis_Of_MOSFET_Transistors_In_LT-Spice) | Simulation and analysis of field-effect transistor behavior | PDF, DOCX, LTspice |
| [Single-stage BJT and JFET amplifiers](ENG/Design_Simulation_Measurement_&_Analysis_Of_Single-Stage_TBJ_&_JFET_Amplifiers_LT-Spice) | Design, simulation and laboratory measurement | PDF, LTspice |
| [Analog circuits (8 units)](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits) | Operational amplifiers, filters and two-port networks | PDF, DOCX, simulations |
| [Two-port networks: laboratory](ENG/Design_Simulation_Measurement_&_Analysis_Of_Quadrupoles) | Constant-impedance network and attenuator, simulated and measured | PDF, LTspice |
| [Active analog filter: laboratory](ENG/Design_Simulation_Measurement_&_Analysis_Of_Active_Analog_Filter) | Filter design, simulation, PCB in KiCad and measurement | PDF, KiCad, Python, simulations |
| [Real components and series RLC circuit](ESP/Medici%C3%B3n_&_An%C3%A1lisis_De_Componentes_Reales_&_Circuito_RLC_Serie) (Spanish only) | Measurement of real capacitors and inductors, and transient response of an RLC circuit | PDF |

---

## Analog Circuits Units
Each unit includes the assignment, the complete report, handwritten or worked solutions and simulations.

1. [Operational amplifiers](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/1_Operational_Amplifiers)
2. [Modern filter theory](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/2_Modern_Filtering_Theory)
3. [Bilinear and biquadratic transfer functions](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/3_Parts_Of_Bilinear_&_Biquadratic_Transfer_Function)
4. [Active analog filter](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/4_Active_Analog_Filter)
5. [Two-port network parameters](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/5_Quadrupoles_Parameters)
6. [Synthesis of two-port networks](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/6_Synthesis_Of_Quadrupoles)
7. [Classic filter design](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/7_Classic_Theory_Filtering_Design)
8. [Special circuits with two-port networks](ENG/Design_Simulation_&_Analysis_Of_Analog_Circuits/8_Special_Circuits_With_Quadrupoles)

---

## Usage
- **Reports:** open the PDF files directly on GitHub.
- **Simulations (`.asc`):** open them with [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) and press *Run*. The `.raw` and `.log` files are results of previous runs.
- **PCB:** open the `.kicad_pro` file with [KiCad](https://www.kicad.org/).
- **Python scripts:** they need `numpy` and `matplotlib`.

---

## Common Issues
1. **Path too long when cloning on Windows:** some folder names are long. Run `git config --global core.longpaths true` or clone near the root of the disk.
2. **LTspice cannot find a model:** keep the `.asc` file in its original folder, next to the files it uses.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.

---

## Authors
- Facundo Costarelli

---

## Acknowledgments
- Circuit Theory I, Circuit Theory II, Applied Electronics and Informatics course staff, UTN BA.
- Classmates who took part in the group laboratory work, named in each report.

**Abbreviations:** BJT (TBJ in Spanish): Bipolar Junction Transistor. JFET: Junction Field-Effect Transistor. UTN BA: National Technological University, Buenos Aires.
