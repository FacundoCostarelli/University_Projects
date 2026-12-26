# Embedded Systems in C++ with the NXP LPC845

**Brief Description:** Seven bare-metal C++ projects for the NXP LPC845 microcontroller (ARM Cortex-M0+), developed for the *Informática II* course (Electronic Engineering, UTN BA, 2024). They cover timers, external interrupts, software PWM, key debouncing, multiplexed 7-segment displays, matrix keypads, UART communication and finite state machines, using object-oriented drivers and no operating system.

---

## Table of Contents
1. [Projects](#projects)
2. [Architecture](#architecture)
3. [Installation](#installation)
4. [Usage](#usage)
5. [Project Details](#project-details)
6. [Common Issues](#common-issues)
7. [References](#references)
8. [Contribution](#contribution)
9. [License](#license)
10. [Authors](#authors)
11. [Acknowledgments](#acknowledgments)

---

## Projects

| Project | Topics |
| :--- | :--- |
| [1_Timers_External_Interrupts_&_PWM](1_Timers_External_Interrupts_&_PWM) | Software timers, pin interrupts, variable duty cycle, stopwatch |
| [2_AT_Commands_State_Machine](2_AT_Commands_State_Machine) | AT handshake over UART, state machine with timeout |
| [3_Debounce_7Segment_Display_&_Keypad](3_Debounce_7Segment_Display_&_Keypad) | Debouncing, display multiplexing, matrix keypad |
| [4_UART_Framed_Protocol](4_UART_Framed_Protocol) | Polling and interrupt transmission, `#x$` frame parser |
| [5_Display_Keypad_&_UART_Exercise_Guide](5_Display_Keypad_&_UART_Exercise_Guide) | Nine exercises that combine keypad, display and serial port |
| [6_Serial_Frame_To_7Segment_Display_Practice_Exam](6_Serial_Frame_To_7Segment_Display_Practice_Exam) | Framed serial reception shown on a 3-digit display |
| [7_Alarm_State_Machine_Exam](7_Alarm_State_Machine_Exam) | Alarm with buzzer patterns, from UML state diagram to code |

---

## Architecture

- `Drivers/`: register-level classes for GPIO, pin interrupts, SysTick, timers, UART with circular buffers, keypads and displays.
- `Aplicacion/` or `src/`: the application of each exercise and its state machines.

`PerifericoTemporizado` is the base class of every time-driven object. The SysTick interrupt fires every 1 ms and calls the `callback()` method of each registered object, so timers, debouncing and display refresh share a single time base. Application callbacks only set flags; the main loop and the state machines do the work.

```mermaid
flowchart LR
    ST["SysTick (1 ms)"] --> PT["PerifericoTemporizado<br/>callback()"]
    PT --> TI[Timer]
    PT --> DI["Digital_Input<br/>debounce"]
    PT --> TE[Teclado / TecladoLineal]
    PT --> D7[Display7Segs]
    TI --> FL[Flags]
    DI --> FSM
    TE --> FSM
    FL --> FSM["Main loop and<br/>state machines"]
    UA["UART with circular buffers"] <--> FSM
    FSM --> D7
    FSM --> OUT["LEDs and buzzer"]
```
*Data flow between the drivers and the application.*

---

## Installation

**Prerequisites:**
- [MCUXpresso IDE](https://www.nxp.com/design/software/development-software/mcuxpresso-integrated-development-environment-ide:MCUXpresso-IDE), v11.10.0 or higher.
- LPC845 Breakout Board (LPC845-BRK).
- Depending on the exercise: push buttons, 7-segment displays, matrix keypad, buzzer and USB-serial adapter.

**Steps:**
1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Cplusplus_LPC845_Embedded_Systems"
```

2. In MCUXpresso IDE choose *Import project(s) from file system* and select the folder of one project (or the `.zip` you make from it).
3. Build and flash with *Debug*.

---

## Usage
Every project has one active `main`. The rest of the exercises are commented out in their own files, so that each one can be kept in the same project. To run another exercise, comment out the active file and uncomment the one you want.

---

## Project Details

### 1. Timers, external interrupts and PWM
- `main1` and `main2`: LED blinking that halves its period from 4 s to 500 ms, every 10 s or with a button.
- `main3` and `main3bis`: change of LED color with a short press and system on/off with a 5 s press.
- `main4` and `main4bis`: 1 s square wave whose duty cycle rises 10 % with each press.
- `main5` (active): adds a stopwatch that measures the time the signal stays high.

### 2. AT commands state machine
A button sends `AT` through the UART. If `OK` arrives within 5 s the green LED turns on; otherwise the red one does.

```mermaid
stateDiagram-v2
    [*] --> ENVIAR
    ENVIAR --> RECIBIR: button / send AT, start 5 s timer
    RECIBIR --> ENVIAR: OK received / green LED
    RECIBIR --> ENVIAR: timeout / red LED
```

### 3. Debounce, 7-segment display and keypad
- `TPL4_1` to `TPL4_4`: counter with a debounced key, 3-digit multiplexed display, refresh rate adjustment and display off after 10 s without activity.
- `TPL4_5` (active): the counter is controlled from the matrix keypad.

![Display multiplexing](Images/Display_Multiplexing_Timing.png)
*Multiplexing of the number 247, changing digit every 4 ms. RST returns to the first digit and each CLK pulse moves to the next one.*

![Key debounce](Images/Debounce_Timing.png)
*Debounce: the output changes only when the input stays stable for 5 readings in a row, one per ms.*

> The signals in this section and in section 7 were obtained by running the project code on a PC with simulated pins. They are not measurements on the board.

### 4. UART framed protocol
- `main1` and `main2`: a button sends `1`, `2` or `3`, and the received character selects the LED color.
- `main3` (active): the same data travels inside a `#x$` frame, sent by interrupt and validated by a state machine.

### 5. Display, keypad and UART exercise guide
- `main1` to `main3`: periodic transmission, reply to Enter, and digit echo with lowercase to uppercase conversion.
- `main4` and `main5`: report of pressed and released keys (external interrupt and linear keypad).
- `main6`: initial setup of the 4x3 keypad, without application logic.
- `main7`: code typed on the keypad, shown on the display and sent by serial port.
- `main8_y_9` (active): typed code on one display row and received code on the other, with `#ddd$` frames.

### 6. Serial frame to 7-segment display (practice exam)
Receives three digits between `0xEE` and `0xAA`, converts them to a number and, when the button is pressed, shows it on a 3-digit display with automatic turn-off after 5 s.

### 7. Alarm state machine (exam)
A button starts and stops the alarm. While active, it alternates 10 s of intermittent buzzer (500 ms on, 1 s off) with 5 s of continuous sound.

![Alarm state diagram](7_Alarm_State_Machine_Exam/Alarm_State_Machine_Diagram.jpeg)
*State diagram of the exam, in Spanish.*

![Buzzer signal](Images/Alarm_Buzzer_Timing.png)
*Buzzer signal during two rounds, simulated on a PC. The second press stops the alarm.*

> The exam was solved without the complete drivers. To make it compile, this version adds the missing driver files, the call to `InicializarHW()` and the callback prototypes, fixes two misspelled constants, and replaces `SetPin()`, `ClrPin()` and `PinInt::falling_edge` with their equivalents in these drivers. The state machine logic was kept, except for one fix: the 5 s timer is now stopped when the continuous sound ends. Before, that sound was only heard in the first round.

---

## Common Issues
1. **Build status:** all source files were compiled with Arm GNU Toolchain 16.2 for Cortex-M0+, with a single `main` per project. This version was not rebuilt in MCUXpresso nor tested again on the board.
2. **Digit order in Project 6:** the first digit received is the units digit, so the frame `1 2 3` is shown as 321. In Project 5 the first one is the hundreds digit.
3. **Button at exactly 10 s in Project 7:** if the press is detected in the same pass of the main loop in which the 10 s expire, neither condition of the state machine is met and the alarm stays on until a reset. It is very unlikely.
4. **Two definitions of `main`:** more than one exercise is uncommented.

---

## References
- NXP, *LPC84x User Manual* (UM11029).
- NXP, *LPC845 Breakout Board User Manual*.
- [Pulse Oximeter](../Cplusplus_Pulse_Oximeter/README_ENG.md), the final project of the same course.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.

The base drivers (files marked `Author: chor`) belong to the Informática II course staff. The startup files and `LPC845.h` belong to NXP Semiconductors and keep their own license terms.

---

## Authors
- Facundo Costarelli

---

## Acknowledgments
- Informática II course staff, UTN BA, for the base drivers and the exercise guides.

**Abbreviations:** FSM: Finite State Machine. GPIO: General Purpose Input/Output. PWM: Pulse Width Modulation. UART: Universal Asynchronous Receiver-Transmitter. UTN BA: National Technological University, Buenos Aires.
