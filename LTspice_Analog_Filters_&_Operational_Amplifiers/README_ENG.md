# Analog Filters and Operational Amplifiers: Design, Simulation and Laboratory

**Brief Description:** Design of active and passive analog filters, from operational amplifier circuits to a band-stop filter built on a printed circuit board and measured in the laboratory. Developed for the *Circuit Theory II* course (Electronic Engineering, UTN BA, 2025).

![Board of the band-stop filter](Images/Band_Stop_Filter_Board.jpg)

*Second version of the band-stop filter board, designed in KiCad and assembled by the group.*

---

## Table of Contents
1. [Works](#works)
2. [Skills](#skills)
3. [Filter design and simulation](#filter-design-and-simulation)
4. [Band-stop filter laboratory](#band-stop-filter-laboratory)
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
| [1_Operational_Amplifiers](1_Operational_Amplifiers) | Inverting amplifiers, all-pass circuits, state-variable filter and active impedances | [PDF](1_Operational_Amplifiers/ENG/ENG_Complete_Report_Operational_Amplifiers.pdf) | DOCX, LTspice, solutions |
| [2_Bilinear_&_Biquadratic_Transfer_Functions](2_Bilinear_&_Biquadratic_Transfer_Functions) | Group delay, impedance synthesis, emphasis network, phase shifters and 50 Hz notch filter | [PDF](2_Bilinear_&_Biquadratic_Transfer_Functions/ENG/ENG_Complete_Report_Parts_Of_Bilinear_&_Biquadratic_Transfer_Function.pdf) | DOCX, LTspice, solutions |
| [3_Modern_Filter_Theory](3_Modern_Filter_Theory) | Butterworth and Chebyshev filters with Sallen-Key and MFB structures | [PDF](3_Modern_Filter_Theory/ENG/ENG_Complete_Report_Modern_Filtering_Theory.pdf) | DOCX, LTspice, solutions |
| [4_Classic_Filter_Design](4_Classic_Filter_Design) | Constant-k and m-derived filters, attenuators, matching and S parameters | [PDF](4_Classic_Filter_Design/ENG/ENG_Complete_Report_Classic_Theory_Filtering_Design.pdf) | DOCX, LTspice, solutions |
| [5_Active_Filter_Laboratory](5_Active_Filter_Laboratory) | Band-stop filter: calculation, simulation, PCB and measurement | [PDF](5_Active_Filter_Laboratory/ENG/ENG_Complete_Report.pdf) | KiCad, Python, LTspice |

---

## Skills
- Filter design from a specification: order, poles, zeros and quality factor.
- Choice between approximations (Butterworth, Chebyshev) and structures (Sallen-Key, MFB, Ackerberg-Mossberg).
- Frequency response simulation in LTspice, with theoretical and commercial component values.
- Schematic and PCB design in KiCad, SMD soldering and fault finding on the board.
- Frequency sweep measurement and plotting of the results in Python.

---

## Filter design and simulation
![Simulation of a Chebyshev low-pass filter](Images/Chebyshev_Filter_Simulation.png)

*Chebyshev low-pass filter in LTspice: about 0.4 dB at 3.2 kHz and 60 dB at 9.6 kHz, for a requirement of 0.4 dB and 48 dB.*

The third work compares both approximations: Chebyshev reaches the same attenuation with a lower order, in exchange for ripple in the passband and higher quality factors.

---

## Band-stop filter laboratory
Fourth-order band-stop filter with maximum flatness, made of two Ackerberg-Mossberg stages.

| 2D layout | 3D view |
| :---: | :---: |
| ![2D layout](5_Active_Filter_Laboratory/ENG/KicadDesign/PCB2D.jpg) | ![3D view](5_Active_Filter_Laboratory/ENG/KicadDesign/PCB3D.jpg) |

![Measured gain of the band-stop filter](Images/Band_Stop_Filter_Measured_Gain.png)

*Gain measured on the second board. The green lines mark the passband limits (3.6 and 9.1 kHz) and the blue ones the stopband (5.45 to 5.9 kHz).*

| | Specification | Measured |
| :--- | :---: | :---: |
| Attenuation in the stopband | 38 dB | About 29 to 33 dB |
| Frequency of maximum attenuation | 5.45 to 5.9 kHz | About 6 kHz |

The board works as a band-stop filter, but it does not reach the attenuation of the specification. The report attributes the difference to component tolerances, parasitic effects of the board and wiring corrections.

---

## Installation and Usage

**Prerequisites:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) to run the simulations. The PDF reports open directly on GitHub.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/LTspice_Analog_Filters_&_Operational_Amplifiers"
```

2. Open an `.asc` file in LTspice and press *Run*.
3. Open the `.kicad_pro` file of the fifth work with [KiCad](https://www.kicad.org/) to see the schematic and the board.
4. The Python scripts need `matplotlib`.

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
- Antonella De Cia
- Francisco Javier Germaniez
- Tamara Ríos
- Juan Fernández: design by classical filtering

All the works were done in a group.

---

## Acknowledgments
- Carlos Navarro, Juan Francisco Balbi, Marcelo Howlin and Leandro Rodríguez Starcman, Circuit Theory II course, UTN BA.

**Abbreviations:** MFB: Multiple Feedback. PCB: Printed Circuit Board. SMD: Surface-Mount Device. UTN BA: National Technological University, Buenos Aires.
