# Electrical Installation Design of an Industrial Plant

**English** | [Español](README_ESP.md)

**Brief Description:**
Complete electrical design of an industrial plant called "Laboratorio", from the medium-voltage supply to the last lamp: transformer, conductors, protections, control boards, backup generation, lighting, solar energy and electric vehicle charging. It is a 250-page report with 23 chapters and its diagrams. Integrating group project of Electrical Machines and Installations, Electronic Engineering, UTN BA, 2026.

![Single-line diagram of the plant](Diagrams/16_Complete_Single_Line_Diagram/unifilar_general_1_ENG.png)

*Single-line diagram: the energy enters at 13.2 kV at the top, goes through the transformer and is distributed from the main board to each sector.*

**Report:** [English (PDF, 248 pages)](Report/ENG_Industrial_Electrical_Installation_Report.pdf) | [Spanish (PDF, 250 pages)](Report/ESP_Industrial_Electrical_Installation_Report.pdf)

---

## Table of Contents
1. [The project in one minute](#the-project-in-one-minute)
2. [How the energy flows](#how-the-energy-flows)
3. [Chapters and results](#chapters-and-results)
4. [Selected diagrams](#selected-diagrams)
5. [Skills](#skills)
6. [Folder contents](#folder-contents)
7. [Installation and Usage](#installation-and-usage)
8. [Common Issues](#common-issues)
9. [Contribution](#contribution)
10. [License](#license)
11. [Authors](#authors)
12. [Acknowledgments](#acknowledgments)

---

## The project in one minute
A plant has 46 loads: compressors, a cold room, servers, laboratories, an overhead crane, lighting. The project answers the questions of whoever has to build it: **where to place the main board, what transformer to buy, what cable goes to each load, what happens if there is a short circuit or a power cut, and how much energy is used per year**.

| | |
| :--- | :--- |
| **Installed loads** | 46 loads, 429 kW and 503.1 kVA |
| **Supply** | 13.2 kV, with a 630 kVA transformer |
| **Low voltage** | 3 × 400/220 V, TT earthing scheme |
| **Backup** | 60 kVA UPS and 180 kVA generator set |
| **Annual energy** | 1383 MWh, with a load factor of 0.30 |

It is an academic exercise: the plant was not built, and the equipment was selected from manufacturers' catalogues.

---

## How the energy flows

```mermaid
flowchart TD
    MT[13.2 kV supply] --> T[Transformer<br/>630 kVA]
    T --> TG[Main board<br/>400/220 V]
    TG --> C[Compressors, production,<br/>cold room and offices]
    TG --> PF[Capacitor bank<br/>278.9 kVAr]
    TG --> VE[EV charging]
    FV[Solar panels<br/>7.7 kWp] --> TG
    TG --> ATS{Automatic<br/>transfer}
    GE[Generator set<br/>180 kVA] --> ATS
    ATS --> ES[Emergency loads<br/>fire pumps]
    ATS --> U[UPS 60 kVA] --> S[Servers]
```

---

## Chapters and results

| No. | Topic | Main result | Diagrams |
| :---: | :--- | :--- | :--- |
| 1 | Load centre | Load centre of the 46 loads at (23.6, 42.9) m; main board at (8.0, 32.9) m, next to the transformer | In the report |
| 2 | Transformer | 630 kVA, 13.2/0.4 kV, Dyn11 | In the report |
| 3 | Load grouping | Distribution among section boards | In the report |
| 4 | Transformer substation | Room, cells and main board layout | [View](Diagrams/04_Transformer_Substation) |
| 5 | Conductors | Current, voltage drop and short-circuit checks | [View](Diagrams/05_Conductors) |
| 6 | Main board protections | Circuit breakers and automatic transfer | [View](Diagrams/06_Main_Board_Protections) |
| 7 | Short circuit | 23.3 kA at the main board | [View](Diagrams/07_Short_Circuit) |
| 8 | Compressors board | Star-delta starting: 225 A reduced to 75 A | [View](Diagrams/08_Compressors_Board) |
| 9 | UPS | 60 kVA, 41 min in the worst case (30 required) | [View](Diagrams/09_UPS) |
| 10 | Generator set | 180 kVA for emergency and essential loads | [View](Diagrams/10_Generator_Set) |
| 11 | Power factor correction | 278.9 kVAr: from 0.862 to 0.985 | [View](Diagrams/11_Power_Factor_Correction) |
| 12 | Extractor fan | Power and control, direct and soft starting | [View](Diagrams/12_Extractor_Fan) |
| 13 | Cold room | 20 TR, 45.3 kW, with its board | [View](Diagrams/13_Cold_Room) |
| 14 | Server room board | Coordination of protections | [View](Diagrams/14_Server_Room_Board) |
| 15 | Earthing and RCDs | TT scheme, protection of people | [View](Diagrams/15_Earth_Fault_&_RCD) |
| 16 | Complete single-line diagram | The whole installation on two sheets | [View](Diagrams/16_Complete_Single_Line_Diagram) |
| 17 | Warehouse lighting | 21 LED luminaires, 234 lx | [View](Diagrams/17_Warehouse_Lighting) |
| 18 | Meeting room lighting | 8 LED panels, 589 lx | [View](Diagrams/18_Meeting_Room_Lighting) |
| 19 | Annual energy | 1383 MWh per year | [View](Diagrams/19_Annual_Energy_Demand) |
| 20 | Solar installation | 14 panels, 7.7 kWp, 10,610 kWh per year | [View](Diagrams/20_Solar_Installation) |
| 21 | Electric vehicle charging | 4 chargers of 11 kW | [View](Diagrams/21_EV_Charging) |
| 22 | Fire-fighting network | 22 kW pumps and a 3 HP jockey pump | [View](Diagrams/22_Fire_Fighting_Network) |
| 23 | Overhead crane | 14.9 kW, 24 V control | [View](Diagrams/23_Overhead_Crane_Board) |

---

## Selected diagrams

| Substation layout | Compressors board |
| :---: | :---: |
| ![Substation layout](Diagrams/04_Transformer_Substation/fig1_CT_ENG.png) | ![Compressors board](Diagrams/08_Compressors_Board/fig5_ENG.png) |
| **Star-delta starting control** | **Control of the fire pumps** |
| ![Star-delta starting control](Diagrams/08_Compressors_Board/fig4_cs_ENG.png) | ![Control of the fire pumps](Diagrams/22_Fire_Fighting_Network/mando_TBI_ENG.png) |
| **Warehouse lighting** | **Solar panels on the roof** |
| ![Warehouse lighting](Diagrams/17_Warehouse_Lighting/plano_deposito_ENG.png) | ![Solar panels on the roof](Diagrams/20_Solar_Installation/plano_FV_ENG.png) |

![Average power throughout the day](Diagrams/19_Annual_Energy_Demand/curva_diaria_ENG.png)

*Average power by hour: working day in blue and weekend in orange.*

---

## Skills
- Sizing of transformers, conductors and protections, with verification by voltage drop and short circuit.
- Protection of people: earthing, residual current devices and AEA 90364 regulations.
- Design of motor control circuits: direct, star-delta and soft starting, automatic transfer and 24 V control.
- Energy: power factor correction, annual consumption, solar generation and backup.
- Lighting calculation.
- Technical drawing in CADe_SIMU and ProfiCAD, and report writing in LaTeX.

---

## Folder contents

| Folder | Contents |
| :--- | :--- |
| [Report](Report) | Complete report without annexes, in English (`ENG_`) and Spanish (`ESP_`) |
| [Diagrams](Diagrams) | Diagrams by chapter: CADe_SIMU (`.cad`), ProfiCAD (`.sxe`), PDF and PNG. The files ending in `_ENG` are in English; the others, in Spanish |

The manufacturers' catalogues and the book pages used as annexes are not included, because they belong to their authors. The report has no videos.

---

## Installation and Usage

**Prerequisites:** none to read the report or see the diagrams in PDF and PNG. To edit them, CADe_SIMU (`.cad`) and [ProfiCAD](https://www.proficad.com/) (`.sxe`), on Windows.

1. Clone the repository:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/CADe_SIMU_Industrial_Electrical_Installation_Design"
```

2. Open the [report](Report/ENG_Industrial_Electrical_Installation_Report.pdf). The index leads to each chapter.
3. To see a control circuit working, open `Diagrams/08_Compressors_Board/fig4_simulacion_ENG.cad` in CADe_SIMU and start the simulation.

---

## Common Issues
1. **GitHub does not show the whole report:** download the PDF, its size is about 12 MB.
2. **The `.cad` files do not open in AutoCAD:** they belong to CADe_SIMU, which uses the same extension with another format.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file. The data and images of manufacturers cited in the report belong to their owners.

---

## Authors
- Facundo Costarelli and the other members of Group 4, course R4052.

---

## Acknowledgments
- Jorge Matricali and Luis Martinez, course staff of Electrical Machines and Installations, UTN BA.

**Abbreviations:** EV: Electric Vehicle. LED: Light-Emitting Diode. RCD: Residual Current Device. TR: ton of refrigeration. TT: earthing scheme with separate earth connections. UPS: Uninterruptible Power Supply. UTN BA: National Technological University, Buenos Aires.
