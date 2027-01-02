# UART LED Command Parser with STM32 and FreeRTOS

**English** | [Español](README_ESP.md)

**Brief Description:**
Program that receives text commands from a PC through the serial port, checks that they are correct and changes the blinking of an LED. The work is divided among three FreeRTOS tasks that use no processor time while they wait for a command. Individual exercise of Digital Techniques II, Electronic Engineering, UTN BA, 2026.

---

## Table of Contents
1. [What it does](#what-it-does)
2. [How it works](#how-it-works)
3. [Design decisions](#design-decisions)
4. [Test cases](#test-cases)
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
From a serial terminal, the user sends a command with two times in milliseconds:

```text
LEDE 0500 LEDA 1500
```

`LEDE` is the time the LED stays **on** (*encendido*) and `LEDA` the time it stays **off** (*apagado*). In the example, the LED is on for half a second and off for a second and a half.

- If the command is correct, the board applies it immediately and returns the same text as confirmation.
- If there is any mistake, the board answers `ERROR` and the LED keeps its previous blinking.

It is a small version of a very common problem in industry: receiving orders from another device, **never trusting that they are well formed**, and answering without stopping the rest of the program.

---

## How it works

```mermaid
flowchart LR
    PC[PC<br/>serial terminal] -- 9600 baud --> DMA[USART2 + DMA<br/>byte by byte]
    DMA -- interrupt --> Q1[(Byte queue)]
    Q1 --> R[Reception task<br/>builds the message]
    R -- message ready --> P[Processing task<br/>validates and answers]
    P -- buffer free --> R
    P -- echo or ERROR --> PC
    P --> Q2[(Times queue)]
    Q2 --> L[LED task<br/>blinking]
```

| Task | Priority | Function |
| :--- | :---: | :--- |
| `Task_Recepcion` | High | Takes the bytes from the queue and stores them until the end character (`\r`) arrives |
| `Task_Procesamiento` | Low | Compares the message with the expected format, answers and sends the new times |
| `Task_LED` | High | Turns the LED on and off with the last valid times |

The code is in [main.c](Program/Core/Src/main.c), with comments in English and Spanish.

---

## Design decisions

| Decision | Reason |
| :--- | :--- |
| **Reception by DMA and queue** | The interrupt only puts the byte in the queue. No byte is lost while another task is working |
| **Validation against a template** (`LEDE #### LEDA ####\r`) | A single function checks length, letters, spaces and digits. Changing the format means changing one line |
| **Two semaphores** | One announces a complete message and the other one returns the buffer, so a new message never overwrites the one being read |
| **The LED task waits on its queue with a time limit** | The limit is the on or off time. If a new command arrives, it is applied at once, without waiting for the end of the cycle |
| **Control of messages that are too long** | The extra bytes are discarded and the message is rejected, without writing outside the memory of the buffer |

---

## Test cases
Expected behaviour of the program, with the cases of the [assignment](Documents/ENG_Assignment_UART_FreeRTOS.pdf):

| Command sent | Answer | LED |
| :--- | :--- | :--- |
| `LEDE 1000 LEDA 1000` | Same text | 1 s on, 1 s off |
| `LEDE 0100 LEDA 0900` | Same text | Short flash every second |
| `LEDE 0001 LEDA 0001` | Same text | It looks permanently on, with less brightness |
| `LEDE 0000 LEDA 0000` | Same text | Off |
| `LEDE 100 LEDA 1000` | `ERROR` | No change, a digit is missing |
| `LEDE XXXX LEDA 1000` | `ERROR` | No change, there are letters instead of digits |

There are no photos or videos of this exercise: the result is a blinking LED and the text of the terminal.

---

## Skills
- Division of a problem into real-time tasks with FreeRTOS.
- Communication between tasks and interrupts with queues and binary semaphores.
- UART reception with circular DMA.
- Design of a text protocol, validation of inputs and protection against overflows.

---

## Folder contents

| Folder | Contents |
| :--- | :--- |
| [Program](Program) | Complete STM32CubeIDE project |
| [Documents](Documents) | Assignment of the course, in English and Spanish |

---

## Installation and Usage

**Prerequisites:** NUCLEO-F446RE board, [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) and a serial terminal such as [PuTTY](https://www.putty.org/).

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_FreeRTOS_UART_LED_Command_Parser"
```

2. In STM32CubeIDE, choose *File > Import > Existing Projects into Workspace*, select the `Program` folder, build and press *Run*.
3. Open the serial port of the board: **9600 baud, 8 data bits, no parity, 1 stop bit**.
4. Write `LEDE 0500 LEDA 1500` and press Enter. No extra wiring is needed: the board uses the USB cable and its own green LED (LD2).

---

## Common Issues
1. **There is no answer:** the terminal must send a carriage return (`\r`) when Enter is pressed.
2. **It returns ERROR from the second command on:** the terminal sends `\r\n`. Set it to send only `\r`.
3. **Strange characters:** check that the speed is 9600 baud.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file. Third-party material keeps its own terms: STM32 HAL (BSD-3-Clause), CMSIS (Apache-2.0), FreeRTOS (MIT) and the assignment of the course.

---

## Author
- Facundo Costarelli

---

## Acknowledgments
- Digital Techniques II course staff, UTN BA, authors of the assignment.

**Abbreviations:** DMA: Direct Memory Access. LED: Light-Emitting Diode. RTOS: Real-Time Operating System. UART: Universal Asynchronous Receiver-Transmitter. UTN BA: National Technological University, Buenos Aires.
