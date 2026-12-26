# VHDL Mini Projects

**Brief Description:** Vivado projects with the solved exercises of the *Digital Techniques I* guide (Electronic Engineering, UTN BA), from combinational logic to a complete UART. Each chapter includes the VHDL sources, testbenches and, when used on the board, constraint files.

The reusable modules of these exercises are collected in the [VHDL Multiple Purpose Library](../VHDL_Multiple_Purpose_Library/README_ENG.md), and the course ends with the [16-bit processor](../VHDL_ProcessorDesign_Project/README_ENG.md).

---

## Table of Contents
1. [Chapters](#chapters)
2. [Project Structure](#project-structure)
3. [Installation and Usage](#installation-and-usage)
4. [Common Issues](#common-issues)
5. [References](#references)
6. [Contribution](#contribution)
7. [License](#license)
8. [Authors](#authors)
9. [Acknowledgments](#acknowledgments)

---

## Chapters

| Chapter | Topic | Designs |
| :---: | :--- | :--- |
| [6](Project_Exercise_Guide/Exercise_Guide_Chapter_6) | Combinational circuits | Coders, decoders, 7-segment decoder, multiplexer, full adder, overflow |
| [7](Project_Exercise_Guide/Exercise_Guide_Chapter_7) | Generics, for-generate and components | Binary/Gray converters, parity generators, cascaded gates |
| [8](Project_Exercise_Guide/Exercise_Guide_Chapter_8) | Arithmetic circuits | Adders, subtractors, comparators, dividers, saturator, mini ALU |
| [9](Project_Exercise_Guide/Exercise_Guide_Chapter_9) | Sequential circuits | D latches, D and T flip-flops with reset, set and enable |
| [10](Project_Exercise_Guide/Exercise_Guide_Chapter_10) | Shift registers | Shift registers, ring and Johnson counters, LFSR, sequence generator and detector, edge detector |
| [11](Project_Exercise_Guide/Exercise_Guide_Chapter_11) | Binary counters | Simple, bidirectional, modulus and parallel-load counters |
| [12](Project_Exercise_Guide/Exercise_Guide_Chapter_12) | State machines | Mealy and Moore examples, edge detectors, sequence generators |
| [13](Project_Exercise_Guide/Exercise_Guide_Chapter_13) | Block RAM and parametric designs | Block RAM IP core, N-bit T flip-flops, N-input AND |
| [15](Project_Exercise_Guide/Exercise_Guide_Chapter_15) | Integration exercises | ALU, program counter, A-law companding, Fibonacci counter, stopwatch, 1 s blinker |
| [16](Project_Exercise_Guide/Exercise_Guide_Chapter_16) | UART | Transmitter, receiver and testbench with waveforms |

![UART receiver simulation](Project_Exercise_Guide/Exercise_Guide_Chapter_16/guia_16/Screen1_WaveForm_uartRx.png)
*Simulation of the UART receiver (chapter 16).*

![Internal signals of the UART receiver](Project_Exercise_Guide/Exercise_Guide_Chapter_16/guia_16/Screen2_WaveForm_uartRx.png)
*Internal signals of the same receiver: states, counters and shift register.*

![Block diagram of the Fibonacci counter](Project_Exercise_Guide/Exercise_Guide_Chapter_15/Diagrama%20en%20bloques%20ej%204%20guia%2015.jpg)
*Hand-drawn block diagram of the Fibonacci counter (chapter 15): two registers and an adder.*

---

## Project Structure
```text
Exercise_Guide_Chapter_N/
├── guia_N/         # Vivado project
│   ├── guia_N.xpr  # Project file
│   └── guia_N.srcs # Design, simulation and constraint sources
└── guia_N_tb/      # Testbenches (in some chapters)
```

---

## Installation and Usage
**Prerequisites:** [AMD Vivado](https://www.amd.com/en/products/software/adaptive-socs-and-fpgas/vivado.html) 2024.2 or higher. The projects target the `xc7z010clg400-1` device (Zynq-7000, Zybo board).

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/VHDL_Mini_Projects"
```

2. Open the `guia_N.xpr` file of the chapter in Vivado.
3. In *Simulation Sources*, right-click the testbench, choose *Set as Top* and then *Run Behavioral Simulation*.

---

## Common Issues
1. **Path too long on Windows:** clone near the root of the disk (for example `C:\repo`). Vivado fails with paths over 260 characters.
2. **Project created with a newer version:** projects cannot be opened in versions earlier than 2024.2. Create a new project and add the `.vhd` files.
3. **The simulation runs another design:** check which testbench is set as top.

---

## References
- Digital Techniques I class guide, Jerónimo F. Atencio: [English translation](Project_Exercise_Guide/LessonsExercise_Guide_ENG.pdf) and [Spanish original](Project_Exercise_Guide/LessonsExercise_Guide_ESP.pdf).
- Chapter 10 block diagrams, own notes: [English](Project_Exercise_Guide/Exercise_Guide_Chapter_10/ENG_guide_10_BlockDiagram.pdf) and [Spanish](Project_Exercise_Guide/Exercise_Guide_Chapter_10/guia_10_BlockDiagram.pdf).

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
- Professor Jerónimo F. Atencio, Digital Techniques I, UTN BA, for the class guide.

**Abbreviations:** ALU: Arithmetic Logic Unit. LFSR: Linear-Feedback Shift Register. UART: Universal Asynchronous Receiver-Transmitter. UTN BA: National Technological University, Buenos Aires.
