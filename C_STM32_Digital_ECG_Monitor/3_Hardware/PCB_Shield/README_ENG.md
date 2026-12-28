# Interconnection shield v1

**English** | [Español](LEEME.md)

| File | Content |
|---|---|
| `ECG_Shield_v1.kicad_sch` | Schematic (KiCad 10), as it was designed. |
| `ECG_Shield_v1.kicad_pcb` | Single-sided PCB (B.Cu), 100 × 100 mm, with ground plane. |
| `ECG_Shield_v1_esquematico.png` | Schematic drawn for the documentation. |
| `ECG_Shield_v1_layout.png` | Tracks and connectors seen from above. |
| `ECG_Shield_v1_3D_cara_cobre.png`, `captura_kicad_*.jpg` | KiCad views. |

## Differences between the schematic and the PCB

The PCB is the one that was manufactured. The schematic lacks some connections that are in the PCB, and the drawing of the documentation (`ECG_Shield_v1_esquematico.png`) already includes them:

- J7 (USB connector) has no wires to its labels: in the PCB, VBUS → E5V, D+ → USB_DP, D− → USB_DM and GND/shield → GND.
- C1 and C2 are not connected: in the PCB they are between E5V and GND. On the assembled board C2 is a 10 µF electrolytic (the schematic says 4.7 µF).
- J6 (CN7) has 4 pins, but the footprint is 2×3: pin 6 is E5V and pin 5 (VDD) is left free.
- J8 (CN10-12 and CN10-14, D+ and D−) is in the PCB but not in the schematic.
- The note on track widths does not match the PCB: 1.5 mm for 3V3 and E5V, 0.8 mm for D+ and D−, 0.7 mm for the rest, and GND as a plane.

## Known errors of version 1

- The footprint of J7 has its pins swapped in pairs: VBUS ends up on D− and GND on D+. In the device it was replaced by a female USB connector wired only to D+, D− and GND.
- J8 is one pitch (2.54 mm) away from CN10-12/14.
- VBUS → E5V is useless without changing jumper JP5 of the Nucleo, and the ST-LINK must stay connected because it provides the clock. In version 2 it is better not to connect VBUS.
