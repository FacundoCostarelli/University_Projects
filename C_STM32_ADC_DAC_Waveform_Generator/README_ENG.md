# ADC and DAC Waveform Generator with STM32

**English** | [Español](README_ESP.md)

**Brief Description:**
Signal generator made with a microcontroller. It produces triangular, sine, square and sawtooth waves, with amplitude and frequency adjusted by two potentiometers and the shape selected with a button. It also measures the chip temperature and turns on an LED when a voltage exceeds a limit. Individual exercise of Digital Techniques II, Electronic Engineering, UTN BA, 2026.

![The four waveforms of the generator](Images/01_Generated_Waveforms.png)

*Two periods of each waveform at maximum amplitude, **calculated** with the same formulas as the firmware. They are not oscilloscope captures.*

---

## Table of Contents
1. [What it does](#what-it-does)
2. [How it works](#how-it-works)
3. [Specifications](#specifications)
4. [Design decisions](#design-decisions)
5. [Skills](#skills)
6. [Folder contents](#folder-contents)
7. [Installation and Usage](#installation-and-usage)
8. [Common Issues](#common-issues)
9. [Contribution](#contribution)
10. [License](#license)
11. [Author](#author)
12. [Acknowledgments](#acknowledgments)

---

## What it does
A function generator is a basic instrument in any electronics laboratory: it produces known signals to test circuits. This project builds a small one with a development board, two potentiometers and very little code running in the processor.

| Control | Effect |
| :--- | :--- |
| Potentiometer 1 | Amplitude, from 0 to 3.3 V |
| Potentiometer 2 | Frequency, from 50 Hz to 1 kHz (100 Hz to 2 kHz for the sawtooth) |
| Blue button (B1) | Changes the shape: triangular → sine → square → sawtooth |
| Green LED (LD2) | Turns on when potentiometer 1 is high and turns off when it is low, with a margin between both levels to avoid flickering |

---

## How it works

```mermaid
flowchart LR
    P1[Potentiometer 1<br/>PA0] --> ADC[ADC1<br/>12 bits]
    P2[Potentiometer 2<br/>PA1] --> ADC
    T[Internal<br/>temperature sensor] --> ADC
    ADC -- DMA --> CPU[Main loop<br/>every 20 ms]
    ADC -- watchdog --> LED[LED LD2]
    B[Button B1] -- interrupt --> CPU
    CPU -- shape and amplitude --> TAB[(Table of<br/>100 samples)]
    CPU -- frequency --> TIM[Timer TIM2]
    TIM -- sets the pace --> DAC[DAC]
    TAB -- DMA --> DAC
    DAC --> OUT[Output<br/>PA4]
```

One period of the signal is stored in a table of 100 numbers. A timer sets the pace and the DMA takes each number to the DAC, which converts it into a voltage. **The processor does not take part in generating the wave**: it only recalculates the table or the timer when the user moves a control.

The frequency depends on a single register of the timer, `ARR`:

$$f = \frac{90\ \text{MHz}}{100 \cdot (ARR + 1)}$$

The code is in [main.c](Program/Core/Src/main.c), with comments in English and Spanish.

---

## Specifications
Design values, taken from the firmware:

| Parameter | Value |
| :--- | :--- |
| Microcontroller | STM32F446RE at 180 MHz |
| Resolution | 12 bits, in both ADC and DAC |
| Samples per period | 100, the same for the four shapes |
| Amplitude | 0 to 3.3 V, always positive |
| Update of the controls | Every 20 ms |
| LED thresholds | Turns on above 3000 counts (2.42 V) and off below 1000 counts (0.81 V) |

---

## Design decisions

| Decision | Reason |
| :--- | :--- |
| **Fixed number of samples** | The quality of the wave is the same at any frequency. Only the timer changes |
| **DMA for input and output** | The converters work on their own and the processor stays free |
| **Analog watchdog for the LED** | The hardware compares the voltage and warns only when it leaves the limits |
| **Dead zone of 32 counts** | ADC noise does not make the amplitude or the frequency tremble |
| **Main loop without `HAL_Delay`** | The program never stops to wait |
| **250 ms debounce on the button** | One press changes only one shape |

There are no photos or videos of this exercise.

---

## Skills
- Coordinated use of ADC, DAC, timer and DMA.
- Generation of signals from a table and calculation of timer registers.
- Threshold detection with hysteresis by hardware.
- Handling of interrupts and of a program without blocking waits.

---

## Folder contents

| Folder | Contents |
| :--- | :--- |
| [Program](Program) | Complete STM32CubeIDE project |
| [Documents](Documents) | Assignment of the course, in [English](Documents/ENG_Assignment_ADC_DAC.pdf) and [Spanish](Documents/ESP_Assignment_ADC_DAC.pdf) |
| [Images](Images) | Calculated waveforms |

---

## Installation and Usage

**Prerequisites:** NUCLEO-F446RE board, [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html), two 10 kΩ potentiometers and an oscilloscope to see the output.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_STM32_ADC_DAC_Waveform_Generator"
```

2. In STM32CubeIDE, choose *File > Import > Existing Projects into Workspace*, select the `Program` folder, build and press *Run*.
3. Connect the ends of each potentiometer to 3.3 V and GND, and the middle terminals to these pins:

| Signal | Pin of the microcontroller | Connector of the board |
| :--- | :---: | :---: |
| Amplitude | PA0 | A0 |
| Frequency | PA1 | A1 |
| Output | PA4 | A2 |

4. Connect the oscilloscope between A2 and GND. Press the blue button to change the shape.

---

## Common Issues
1. **The output is always 0 V:** potentiometer 1 is at its minimum.
2. **Do not connect more than 3.3 V to the inputs:** it can damage the microcontroller.
3. **The output cannot feed a loudspeaker or a motor:** the DAC delivers very little current and needs an amplifier.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file. Third-party material keeps its own terms: STM32 HAL (BSD-3-Clause), CMSIS (Apache-2.0) and the assignment of the course.

---

## Author
- Facundo Costarelli

---

## Acknowledgments
- Digital Techniques II course staff, UTN BA, authors of the assignment.

**Abbreviations:** ADC: Analog-to-Digital Converter. DAC: Digital-to-Analog Converter. DMA: Direct Memory Access. UTN BA: National Technological University, Buenos Aires.
