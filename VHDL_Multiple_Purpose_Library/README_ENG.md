# VHDL Multiple Purpose Library

**Brief Description:** Collection of reusable VHDL modules, from logic gates to a UART and an ALU, most of them with a testbench. They come from the [VHDL Mini Projects](../VHDL_Mini_Projects/README_ENG.md) and several are used in the [16-bit processor](../VHDL_ProcessorDesign_Project/README_ENG.md).

---

## Table of Contents
1. [Modules](#modules)
2. [Folder Structure](#folder-structure)
3. [Installation and Usage](#installation-and-usage)
4. [Common Issues](#common-issues)
5. [References](#references)
6. [Contribution](#contribution)
7. [License](#license)
8. [Authors](#authors)
9. [Acknowledgments](#acknowledgments)

---

## Modules

### Combinational logic

| Module | Contents |
| :--- | :--- |
| [Logic_Gates](Logic_Gates) | AND gates of 4 and N inputs, cascaded gates, full adder |
| [Coders](Coders) | 8-to-3 priority coders, with and without enable |
| [Decoders](Decoders) | 3-to-8 decoders and 7-segment decoder |
| [Multiplexers](Multiplexers) | 4-input multiplexer |
| [Converters](Converters) | Binary to Gray and Gray to binary |
| [Parity](Parity) | Parity generators |
| [Comparators](Comparators) | Signed, unsigned and character comparators |

### Arithmetic

| Module | Contents |
| :--- | :--- |
| [Adders](Adders) | N-bit signed and unsigned adders with carry |
| [Subtractors](Subtractors) | N-bit subtractors with borrow |
| [Adders_Substractors](Adders_Substractors) | Combined adder/subtractor with overflow |
| [Dividers](Dividers) | 8-bit dividers |
| [Overflow](Overflow) | Overflow calculation |
| [Saturators](Saturators) | 16-to-8-bit saturator |
| [Compading](Compading) | A-law compression |
| [Decompanding](Decompanding) | A-law expansion |
| [Rotator](Rotator) | Combinational rotator |
| [MiniAlu](MiniAlu) | Reduced ALU |
| [Alu](Alu) | 16-bit ALU with accumulator, flags and saturation |

### Sequential logic

| Module | Contents |
| :--- | :--- |
| [Latch](Latch) | D latches |
| [Flip_Flops](Flip_Flops) | D and T flip-flops with reset, set and enable variants |
| [ShiftRegisters](ShiftRegisters) | Shift registers with enable, direction and parallel load |
| [Counters](Counters) | Binary, bidirectional, modulus, ring, Johnson, Fibonacci and edge counters |
| [Lfsr](Lfsr) | Fibonacci and Galois LFSR |
| [Detectors](Detectors) | Edge detector |
| [SckEdgeDetector](SckEdgeDetector) | Rising/falling edge and level detectors for serial clocks |
| [Sequencers](Sequencers) | Sequence generators and detectors |
| [Fsm](Fsm) | Mealy and Moore examples |
| [Blinking_1Sec](Blinking_1Sec) | 1 s blinker |
| [StopWatch](StopWatch) | Stopwatch |

### Memory, communication and top level

| Module | Contents |
| :--- | :--- |
| [BlockRamTest0](BlockRamTest0) | Block RAM IP core test |
| [ProgramCounter](ProgramCounter) | Program counter with instruction memory |
| [Uart](Uart) | UART transmitter, receiver and top level |
| [Top](Top) | Board wrapper for a 1024-bit LFSR |

---

## Folder Structure
```text
Module/
├── src/  # Synthesizable sources (.vhd) and constraints (.xdc)
└── sim/  # Testbenches (_tb.vhd)
```
`BlockRamTest0`, `Lfsr` and `Uart` have small variations of this structure.

---

## Installation and Usage
**Prerequisites:** AMD Vivado 2024.2 or higher. The plain VHDL modules can also be used with other tools; those with `.xci` files need Vivado.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/VHDL_Multiple_Purpose_Library"
```

2. In your Vivado project choose *Add Sources* and add the files in the `src` folder of the module.
3. To simulate it, add the files in `sim` as simulation sources and set the testbench as top.
4. Instantiate the entity and set its generics, for example:

```vhdl
LFSR_inst : entity work.lfsr_F
    generic map (N => 8)
    port map (clk => clk, rst => rst, inits => seed, taps => taps, salida => q);
```

---

## Common Issues
1. **Entity not found:** some modules use others. Add those sources too (for example, the UART needs counters and shift registers).
2. **The pins do not match your board:** the `.xdc` files are for the Digilent Zybo.
3. **Locked IP core:** use *Report IP Status* and *Upgrade IP* to update the `.xci` files.

---

## References
- [Block Memory Generator (PG058)](BlockRamTest0/pg058-blk-mem-gen.pdf), AMD.
- Digital Techniques I class guide, Jerónimo F. Atencio, UTN BA.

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
- Professor Jerónimo F. Atencio, Digital Techniques I, UTN BA.

**Abbreviations:** ALU: Arithmetic Logic Unit. FSM: Finite State Machine. LFSR: Linear-Feedback Shift Register. UTN BA: National Technological University, Buenos Aires.
