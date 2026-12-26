# University Projects

**English** | [Español](README_ESP.md)

Projects developed during the Electronic Engineering degree at the National Technological University, Buenos Aires (UTN BA): embedded systems, PCB design, FPGA, circuit simulation and analysis, signal processing and C programming. Every folder has its own documentation in English and Spanish.

---

## Projects

### Embedded systems and hardware

| Project | Description | Tools |
| :--- | :--- | :--- |
| [Pulse oximeter](Cplusplus_Pulse_Oximeter/README_ENG.md) | Heart rate and SpO₂ meter with LPC845, MAX30102, ESP8266, KiCad board and Qt interface | C++, Qt, KiCad |
| [LPC845 embedded systems](Cplusplus_LPC845_Embedded_Systems/README_ENG.md) | Timers, interrupts, displays, keypads, UART and state machines | C++, MCUXpresso |
| [PCB design in Altium](Altium_PCB_Design_Projects/README_ENG.md) | NE555 boards (through-hole and SMD) and Arduino Nano evaluation kit | Altium Designer |

### Circuit simulation and analysis

| Project | Description | Tools |
| :--- | :--- | :--- |
| [Semiconductor devices](LTspice_Semiconductor_Devices_Analysis/README_ENG.md) | Diodes, BJT, MOSFET and JFET: curves, amplifiers and laboratory measurement | LTspice |
| [Analog filters and operational amplifiers](LTspice_Analog_Filters_&_Operational_Amplifiers/README_ENG.md) | Active and passive filters, and a band-stop filter designed, built and measured | LTspice, KiCad, Python |
| [Passive circuits and two-port networks](LTspice_Passive_Circuits_&_Two_Port_Networks/README_ENG.md) | Real components, network synthesis, attenuator and constant-impedance filter | LTspice, Python, MATLAB |

### Digital design (FPGA)

| Project | Description | Tools |
| :--- | :--- | :--- |
| [16-bit processor](VHDL_ProcessorDesign_Project/README_ENG.md) | Processor with control unit, ALU, memories, UART and I/O ports | VHDL, Vivado |
| [VHDL mini projects](VHDL_Mini_Projects/README_ENG.md) | Solved exercises, from combinational logic to UART | VHDL, Vivado |
| [VHDL library](VHDL_Multiple_Purpose_Library/README_ENG.md) | Reusable modules with testbenches | VHDL |

### Signal processing

| Project | Description | Tools |
| :--- | :--- | :--- |
| [Biosignal analysis](Python_BioSignals_Analysis_&_Processing/README_ENG.md) | ECG analysis and Windkessel circulation models | Python, Jupyter |
| [Real-time equalizer](Python_RealTime_Equalizer/README_ENG.md) | Audio filters, gain and echo with live plot | Python, SciPy |
| [DTMF encoder and decoder](MATLAB_DTMF_Signal_Encoding_&_Decoding/README_ENG.md) | Generation and detection of telephone tones with FIR filters | MATLAB |
| [Signals and systems](MATLAB_Signal_Analysis_&_Processing/README_ENG.md) | Convolution, RL and RLC circuits, differential equations | MATLAB |

### C programming

| Project | Description | Tools |
| :--- | :--- | :--- |
| [BMP image filters](C_BMP_Image_Processing_Filters/README_ENG.md) | Reading and processing of BMP images | C |
| [Mathematical graphics menu](C_Mathematical_Graphics_Menu/README_ENG.md) | Generation of function plots for GNU Octave | C |
| [C function libraries](C_Multiple_Purpose_Functions_Libraries/README_ENG.md) | Libraries, book exercises and solved exams | C |

### Research

| Project | Description | Tools |
| :--- | :--- | :--- |
| [Multisite SpO₂ probe (SABI 2025)](Research_&_Magazine_Publishing/Preliminary_Assessment_of_a_Multisite_SpO%E2%82%82_Probe_for_Clinical_Application/README_ENG.md) | Paper on a pulse oximetry probe, DOI [10.1007/978-3-032-06401-1_33](https://doi.org/10.1007/978-3-032-06401-1_33) | Research |

---

## Videos
Demos published on the channel [Electronics With Facundo](https://www.youtube.com/@ElectronicsWithFacundo):

| [![Pulse oximeter](https://img.youtube.com/vi/URdDrjCLyfk/hqdefault.jpg)](https://www.youtube.com/watch?v=URdDrjCLyfk) | [![Real-time equalizer](https://img.youtube.com/vi/2fusliT_QJ0/hqdefault.jpg)](https://www.youtube.com/watch?v=2fusliT_QJ0) | [![DTMF encoder and decoder](https://img.youtube.com/vi/3kiu5b1uXbg/hqdefault.jpg)](https://www.youtube.com/watch?v=3kiu5b1uXbg) | [![Mathematical graphics menu](https://img.youtube.com/vi/Cr-MmHAJQ5A/hqdefault.jpg)](https://www.youtube.com/watch?v=Cr-MmHAJQ5A) |
| :---: | :---: | :---: | :---: |
| [Pulse oximeter](Cplusplus_Pulse_Oximeter/README_ENG.md) | [Real-time equalizer](Python_RealTime_Equalizer/README_ENG.md) | [DTMF encoder and decoder](MATLAB_DTMF_Signal_Encoding_&_Decoding/README_ENG.md) | [Mathematical graphics menu](C_Mathematical_Graphics_Menu/README_ENG.md) |

---

## Getting Started
```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
```
The repository is larger than 1 GB. To download only one folder:

```bash
git clone --filter=blob:none --sparse https://github.com/FacundoCostarelli/University_Projects.git
cd University_Projects
git sparse-checkout set "Cplusplus_Pulse_Oximeter"
```
On Windows, some paths are long. If the checkout fails, run `git config --global core.longpaths true` first.

---

## License
Licensed under the [GNU General Public License v3.0](LICENSE), except for third-party material (datasheets, course guides, manufacturer files), which keeps its own terms.

---

## Author
Facundo Costarelli, Electronic Engineering student at UTN BA. Some projects were developed in groups; their members are named in each report.
