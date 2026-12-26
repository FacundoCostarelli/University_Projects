#!/usr/bin/env python3
"""ESP: Genera la BOM cotizable (CSV para Mouser/DigiKey y planilla Excel) de AFE R01 as-built y sistema completo.
ENG: Generates the BOM for quotation (CSV for Mouser/DigiKey and Excel workbook) of the as-built AFE
R01 and the complete system.
"""

from __future__ import annotations

import csv
from dataclasses import dataclass
from pathlib import Path

import openpyxl
from openpyxl.styles import Alignment, Border, Font, PatternFill, Side
from openpyxl.utils import get_column_letter

REPO_ROOT = Path(__file__).resolve().parents[2]
R01_BOM_CSV = REPO_ROOT / "hardware" / "IL300_Isolated_AFE" / "R01" / "IL300_Isolated_AFE_R01_BOM.csv"
OUT_DIR = REPO_ROOT / "purchasing" / "bom-cotizacion"
OUT_CSV = OUT_DIR / "bom_mouser_digikey_import.csv"
OUT_XLSX = OUT_DIR / "bom_sistema_completo_r01_as_built.xlsx"

CSV_HEADERS = [
    "Line",
    "Designator",
    "Quantity",
    "Manufacturer",
    "MPN",
    "Alternate_MPN",
    "Category",
    "Value",
    "Package",
    "Tolerance_Rating",
    "RoHS",
    "Lifecycle",
    "Subsystem",
    "Notes",
]

HEADER_FILL = PatternFill(start_color="12344D", end_color="12344D", fill_type="solid")
SUBHEADER_FILL = PatternFill(start_color="EEF3F7", end_color="EEF3F7", fill_type="solid")
DNP_FILL = PatternFill(start_color="F5F5F5", end_color="F5F5F5", fill_type="solid")
TOTAL_FILL = PatternFill(start_color="E8F1F8", end_color="E8F1F8", fill_type="solid")
THIN_SIDE = Side(border_style="thin", color="D0D7DE")
CELL_BORDER = Border(left=THIN_SIDE, right=THIN_SIDE, top=THIN_SIDE, bottom=THIN_SIDE)


@dataclass(frozen=True)
class BomItem:
    """ESP: Representa una línea consolidada de la BOM cotizable.
    ENG: A consolidated line of the BOM.
    """

    designators: tuple[str, ...]
    manufacturer: str
    mpn: str
    alternate_mpn: str
    category: str
    value: str
    package: str
    tolerance_rating: str
    rohs: str
    lifecycle: str
    subsystem: str
    notes: str
    dnp: bool = False
    distributor_ready: bool = True

    @property
    def designator_str(self) -> str:
        """ESP: Devuelve los designadores unidos por coma.
        ENG: Returns the designators joined by commas.
        """
        return ", ".join(self.designators)

    @property
    def quantity(self) -> int:
        """ESP: Cantidad total de componentes en la línea.
        ENG: Total number of components in the line.
        """
        return len(self.designators)


PCB_R01_ITEMS: tuple[BomItem, ...] = (
    # ESP: Resistencias SMD 0805 (±1 % en toda la cadena de medición)
    # ENG: 0805 SMD resistors (±1 % in the whole measurement chain)
    BomItem(
        ("R1",),
        "YAGEO",
        "RC0805FR-07100KL",
        "CRCW0805100KFKEA (Vishay)",
        "Resistor SMD",
        "100 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Divisor tensión (as-built 1/11)",
        "En KiCad figuraba 90 kΩ; placa montada usa 100 kΩ (escala 1 V).",
    ),
    BomItem(
        ("R2",),
        "YAGEO",
        "RV0805FR-071ML",
        "RC0805FR-071ML (YAGEO)",
        "Resistor SMD (HV)",
        "1 MΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, High Voltage AEC-Q200",
        "RoHS3",
        "Active",
        "Divisor tensión (as-built 1/111)",
        "En KiCad figuraba 900 kΩ; placa montada usa 1 MΩ (escala 10 V). Serie HV recomendada.",
    ),
    BomItem(
        ("R3",),
        "YAGEO",
        "RV0805FR-0710ML",
        "RC0805FR-0710ML (YAGEO)",
        "Resistor SMD (HV)",
        "10 MΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, High Voltage AEC-Q200",
        "RoHS3",
        "Active",
        "Divisor tensión (as-built 1/1111)",
        "En KiCad figuraba 9 MΩ; placa montada usa 10 MΩ (escala 100 V). Serie HV recomendada.",
    ),
    BomItem(
        ("R4", "R6", "R12", "R_A1", "R_A2", "R_B1", "R_B2"),
        "YAGEO",
        "RC0805FR-0710KL",
        "CRCW080510K0FKEA (Vishay)",
        "Resistor SMD",
        "10 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Divisor / Acondicionamiento / Sallen-Key",
        "Misma familia ±1% para divisor (R4), lazo IL300 (R6, R12) y filtros Sallen-Key V/I.",
    ),
    BomItem(
        ("R5",),
        "YAGEO",
        "RC0805FR-071K2L",
        "CRCW08051K20FKEA (Vishay)",
        "Resistor SMD",
        "1.2 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Lazo entrada IL300 (U3)",
        "Alimentación / limitación LED primario U3.",
    ),
    BomItem(
        ("R7",),
        "YAGEO",
        "RC0805FR-074K7L",
        "AC0805DR-074K7L (YAGEO)",
        "Resistor SMD",
        "4.7 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Polarización DC IL300 (U5)",
        "En serie con preset de cero R8.",
    ),
    BomItem(
        ("R9",),
        "YAGEO",
        "RC0805FR-078K2L",
        "CRCW08058K20FKEA (Vishay)",
        "Resistor SMD",
        "8.2 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Receptor óptico IL300 (U4)",
        "As-built: 8,2 kΩ (KiCad tenía 7,5 kΩ). Para calibración futura con margen usar 12 kΩ.",
    ),
    BomItem(
        ("R11",),
        "YAGEO",
        "RC0805FR-07680RL",
        "CRCW0805680RFKEA (Vishay)",
        "Resistor SMD",
        "680 Ω",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Lazo entrada IL300 (U5)",
        "Limitación LED primario U5.",
    ),
    BomItem(
        ("R13",),
        "YAGEO",
        "RC0805FR-0773K2L",
        "CRCW080573K2FKEA (Vishay)",
        "Resistor SMD",
        "73.2 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C (E96)",
        "RoHS3",
        "Active",
        "Referencia offset secundario V",
        "Valor E96 estándar al ±1%.",
    ),
    BomItem(
        ("R14",),
        "YAGEO",
        "RC0805FR-073K9L",
        "CRCW08053K90FKEA (Vishay)",
        "Resistor SMD",
        "3.9 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Referencia offset secundario V",
        "Divisor de Vref2 en etapa de salida de tensión.",
    ),
    BomItem(
        ("R_F1", "R_F2"),
        "YAGEO",
        "RT0805FRE0724K9L",
        "RC0805FR-0724K9L / ERA-6AEB253V",
        "Resistor SMD (Thin Film)",
        "24.9 kΩ (nom. 25 kΩ)",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±50 ppm/°C",
        "RoHS3",
        "Active",
        "Level-shifter V/I (U7A, U11A)",
        "Valor E96 estándar (−0,4% vs. 25 kΩ, absorbido por calibración) con stock DigiKey/Mouser; Thin-film ±50 ppm/°C.",
    ),
    BomItem(
        ("R_G1", "R_G2"),
        "YAGEO",
        "RC0805FR-072KL",
        "CRCW08052K00FKEA (Vishay)",
        "Resistor SMD",
        "2.0 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Level-shifter V/I (U7A, U11A)",
        "Fija ganancia nominal de realimentación junto con R_F.",
    ),
    BomItem(
        ("R_IN1", "R_IN2"),
        "YAGEO",
        "RC0805FR-071KL",
        "CRCW08051K00FKEA (Vishay)",
        "Resistor SMD",
        "1.0 kΩ",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Entrada level-shifter V/I",
        "Entrada de etapas sumadoras/desplazadoras.",
    ),
    BomItem(
        ("R_REF1", "R_REF2"),
        "YAGEO",
        "RC0805FR-0726K1L",
        "RT0805FRE0726K1L (YAGEO Thin Film)",
        "Resistor SMD",
        "26.1 kΩ (nom. 26 kΩ)",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C (E96)",
        "RoHS3",
        "Active",
        "Referencia 1,65 V en U7A/U11A",
        "Valor E96 más próximo a 26 kΩ; usar RT0805FRE0726K1L para Thin Film ±50 ppm/°C.",
    ),
    BomItem(
        ("R_S1", "R_S2"),
        "YAGEO",
        "RC0805FR-07100RL",
        "CRCW0805100RFKEA (Vishay)",
        "Resistor SMD",
        "100 Ω",
        "0805 (2012 Metric)",
        "±1%, 0.125 W, ±100 ppm/°C",
        "RoHS3",
        "Active",
        "Salida hacia ADC (PA0/PA1)",
        "Aislamiento capacitivo de salida de U7B y U11B.",
    ),
    BomItem(
        ("R15",),
        "N/A (DNP)",
        "DNP",
        "—",
        "Resistor SMD",
        "30 MΩ (DNP)",
        "0805 (2012 Metric)",
        "No montado as-built",
        "N/A",
        "DNP",
        "Escala 220 V (no habilitada)",
        "Sin montar en R01 as-built por límite de tensión SMD 0805 (borne 2 de J18 abierto).",
        dnp=True,
        distributor_ready=False,
    ),
    # ESP: Trimmers y protección
    # ENG: Trimmers and protection
    BomItem(
        ("R8", "R10"),
        "Bourns",
        "3296W-1-502LF",
        "3296W-1-502RLF (Tape & Reel)",
        "Trimmer Potentiometer",
        "5 kΩ",
        "THT 3-pin Vertical (3296W)",
        "±10%, 0.5 W, 25-turn Cermet",
        "RoHS3",
        "Active",
        "Ajuste cero (R8) y ganancia (R10)",
        "As-built: ambos de 5 kΩ (KiCad tenía R8=3,3 kΩ). Sufijo LF obligatorio para RoHS3.",
    ),
    BomItem(
        ("RV1",),
        "Littelfuse",
        "TMOV14RP300E",
        "TMOV14RP300EL2T7",
        "Varistor (Thermally Protected)",
        "300 VAC / 385 VDC",
        "Radial Disc 14 mm, P=7.5 mm",
        "4600 A surge, UL1449",
        "RoHS3",
        "Active",
        "Protección entrada de red (J18)",
        "Varistor con fusible térmico integrado en entrada de tensión.",
    ),
    # ESP: Capacitores SMD 0805 (KEMET C0G/NP0 en compensación y filtros; X7R en desacople)
    # ENG: 0805 SMD capacitors (KEMET C0G/NP0 in compensation and filters; X7R in decoupling)
    BomItem(
        ("C1",),
        "KEMET",
        "C0805C200J5GACTU",
        "C0805C220J5GACTU (22 pF)",
        "Capacitor MLCC",
        "20 pF",
        "0805 (2012 Metric)",
        "±5%, 50 V, C0G/NP0",
        "RoHS3",
        "Active",
        "Compensación lazo IL300",
        "Dieléctrico C0G/NP0 estable frente a temperatura y tensión DC.",
    ),
    BomItem(
        ("C2",),
        "KEMET",
        "C0805C221J5GACTU",
        "GRM2165C1H221JA01D (Murata)",
        "Capacitor MLCC",
        "220 pF",
        "0805 (2012 Metric)",
        "±5%, 50 V, C0G/NP0",
        "RoHS3",
        "Active",
        "Compensación lazo IL300",
        "Dieléctrico C0G/NP0.",
    ),
    BomItem(
        ("C3", "C5", "C6", "C7", "C8", "C10", "C11", "C12"),
        "KEMET",
        "C0805C104K5RACTU",
        "C0805C104J5RAC3123 (KEMET)",
        "Capacitor MLCC",
        "100 nF (0.1 µF)",
        "0805 (2012 Metric)",
        "±10%, 50 V, X7R",
        "RoHS3",
        "Active",
        "Desacople alimentación V/I",
        "Desacople local en integrados y reguladores.",
    ),
    BomItem(
        ("C_F1", "C_F2"),
        "KEMET",
        "C0805C102J5GACTU",
        "GRM2165C1H102JA01D (Murata)",
        "Capacitor MLCC",
        "1.0 nF",
        "0805 (2012 Metric)",
        "±5%, 50 V, C0G/NP0",
        "RoHS3",
        "Active",
        "Filtrado etapas V/I",
        "C0G/NP0 requerido para mantener estabilidad del polo de filtrado.",
    ),
    BomItem(
        ("C_B1", "C_B2"),
        "KEMET",
        "C0805C222J5GACTU",
        "GRM2195C1H222JA01D (Murata)",
        "Capacitor MLCC",
        "2.2 nF",
        "0805 (2012 Metric)",
        "±5%, 50 V, C0G/NP0",
        "RoHS3",
        "Active",
        "Filtro Sallen-Key (U7B, U11B)",
        "C0G/NP0 ±5% para frecuencia de corte fc ≈ 4,95 kHz.",
    ),
    BomItem(
        ("C_A1", "C_A2"),
        "KEMET",
        "C0805C472J5GACTU",
        "GRM2195C1H472JA01D (Murata)",
        "Capacitor MLCC",
        "4.7 nF",
        "0805 (2012 Metric)",
        "±5%, 50 V, C0G/NP0",
        "RoHS3",
        "Active",
        "Filtro Sallen-Key (U7B, U11B)",
        "C0G/NP0 ±5% para factor Q ≈ 0,73.",
    ),
    # ESP: Semiconductores y fuentes aisladas (supply chain seguro)
    # ENG: Semiconductors and isolated supplies (safe supply chain)
    BomItem(
        ("U1", "U2", "U4", "U6"),
        "Texas Instruments",
        "OP07CP",
        "OPA277PA (TI) / OP177GPZ (ADI)",
        "Precision Op-Amp",
        "OP07CP (reemplaza OP77FP EOL)",
        "DIP-8 (PDIP-8)",
        "Vos ≤ 150 µV, ±15 V, 0.6 MHz",
        "RoHS3",
        "Active",
        "Puente óptico IL300 (primario/secundario)",
        "OP77FP/GPZ está obsoleto (EOL) en ADI. OP07CP es reemplazo pin-a-pin activo RoHS3.",
    ),
    BomItem(
        ("U3", "U5"),
        "Vishay Semiconductors",
        "IL300-DEFG",
        "IL300-F (Vishay)",
        "Linear Optocoupler",
        "IL300-DEFG (incl. bin D)",
        "DIP-8",
        "4420 Vrms aislación, K3 bin D–G",
        "RoHS3",
        "Active",
        "Barrera galvánica analógica canal V",
        "Placa montada lleva bin D; IL300-DEFG es el código oficial activo en Mouser/DigiKey.",
    ),
    BomItem(
        ("U7", "U11"),
        "Microchip Technology",
        "MCP6002-I/P",
        "MCP6022-I/P (Microchip, upgrade 10 MHz)",
        "Dual Rail-to-Rail Op-Amp",
        "MCP6002-I/P (as-built)",
        "DIP-8 (PDIP-8)",
        "1 MHz GBWP, 0.6 V/µs, 1.8–6.0 V",
        "RoHS3",
        "Active",
        "Level-shifter y Sallen-Key V/I",
        "As-built: MCP6002 genuino (por falsificados en MCP6022). Para 10 MHz usar MCP6022-I/P.",
    ),
    BomItem(
        ("U9",),
        "STMicroelectronics",
        "L7805CV",
        "LM7805CT/NOPB (TI)",
        "Linear Regulator +5V",
        "L7805CV (+5 V)",
        "TO-220-3 Vertical",
        "5 V ±2%, 1.5 A",
        "RoHS3",
        "Active",
        "Regulación +5 V dominio secundario",
        "Verificar pinout estándar TO-220 (IN-GND-OUT) de la PCB R01.",
    ),
    BomItem(
        ("U10",),
        "Diodes Incorporated",
        "AZ1117CH-3.3TRG1",
        "LM1117MP-3.3/NOPB (TI)",
        "LDO Regulator +3.3V",
        "3.3 V LDO (AMS1117 equiv.)",
        "SOT-223-3",
        "3.3 V ±1%, 1 A",
        "RoHS3",
        "Active",
        "Referencia +3.3 V / Vcc3",
        "Reemplazo trazable autorizado de AMS1117-3.3 (pin-a-pin, GND-OUT-IN + tab OUT).",
    ),
    BomItem(
        ("PS1", "PS2"),
        "RECOM Power",
        "REC10K-2415DAW/H2",
        "URA2415YMD-10WR3 (Mornsun, otros dist.)",
        "Isolated DC-DC Converter",
        "24 V in (9–36 V) → ±15 V / 10 W",
        "DIP-6 Module (1\"×1\", pin-to-pin)",
        "2 kVDC aislación, ±333 mA",
        "RoHS3",
        "Active",
        "Fuentes aisladas GND1 (PS1) y GND2 (PS2)",
        "Reemplazo pin-a-pin en Mouser/DigiKey de Mornsun/PHiNK URA2415YMD-10WR3 (mayor aislación).",
    ),
    # ESP: Conectores y puntos de prueba
    # ENG: Connectors and test points
    BomItem(
        ("J7", "J8"),
        "Würth Elektronik",
        "61300311121",
        "TSW-103-07-G-S (Samtec)",
        "Pin Header 1x3",
        "Header 1×3 2.54 mm",
        "THT Vertical, P=2.54 mm",
        "3 A, contactos dorados",
        "RoHS3",
        "Active",
        "Puentes / selección interna",
        "Paso estándar 2,54 mm.",
    ),
    BomItem(
        ("J12",),
        "Würth Elektronik",
        "61300211121",
        "TSW-102-07-G-S (Samtec)",
        "Pin Header 1x2",
        "Header 1×2 2.54 mm",
        "THT Vertical, P=2.54 mm",
        "3 A, contactos dorados",
        "RoHS3",
        "Active",
        "Alimentación / puente +Vcc_3",
        "Paso estándar 2,54 mm.",
    ),
    BomItem(
        ("J13", "J14"),
        "Molex",
        "39890-0302",
        "1729128 (Phoenix Contact)",
        "Screw Terminal Block 1x2",
        "Bornera 2P 5.00 mm",
        "THT Horizontal, P=5.00 mm",
        "13.5–15 A, 300 V",
        "RoHS3",
        "Active",
        "Entrada alimentación (J13) y pinza (J14)",
        "Coincide exactamente con código ya comprado en Mouser (#20) y huella Metz Connect RT01502.",
    ),
    BomItem(
        ("J15",),
        "Samtec",
        "SSW-106-01-G-S",
        "61300611821 (Würth Elektronik)",
        "Pin Socket 1x6",
        "Socket hembra 1×6 2.54 mm",
        "THT Vertical, P=2.54 mm",
        "3 A, contactos dorados",
        "RoHS3",
        "Active",
        "Bus analógico/digital hacia NUCLEO",
        "Zócalo hembra 6 vías hacia cableado NUCLEO-F446RE.",
    ),
    BomItem(
        ("J18",),
        "Same Sky (CUI Devices)",
        "TB007-508-06BE",
        "1714971 (Phoenix Contact)",
        "Screw Terminal Block 1x6",
        "Bornera 6P 5.08 mm",
        "THT Horizontal, P=5.08 mm",
        "16 A, 300 V",
        "RoHS3",
        "Active",
        "Bornera escalas de tensión de red",
        "MPN exacto correspondiente a la huella KiCad TerminalBlock_CUI_TB007-508-06.",
    ),
    BomItem(
        ("J19",),
        "Same Sky (CUI Devices)",
        "SJ1-3513N",
        "SJ1-3513NG (alt)",
        "Audio Jack 3.5 mm",
        "Jack estéreo 3.5 mm",
        "THT Horizontal",
        "3 conductores TRS, sin corte",
        "RoHS3",
        "Active",
        "Entrada auxiliar pinza SCT013",
        "MPN exacto correspondiente a la huella KiCad Connector_Audio:Jack_3.5mm_CUI_SJ1-3513N.",
    ),
    BomItem(
        ("TP1", "TP2", "TP3", "TP4"),
        "N/A (DNP)",
        "DNP",
        "—",
        "Test Point (PCB Pad)",
        "Pad 2.0 mm (DNP)",
        "PCB Copper Pad D=2.0 mm",
        "No requiere componente",
        "N/A",
        "DNP",
        "Puntos de prueba AFE",
        "Pads de cobre integrados en la PCB; opcionalmente soldar loop Keystone 534-4954.",
        dnp=True,
        distributor_ready=False,
    ),
)

EXTERNAL_SYSTEM_ITEMS: tuple[BomItem, ...] = (
    BomItem(
        ("MCU1",),
        "STMicroelectronics",
        "NUCLEO-F446RE",
        "—",
        "Development Board",
        "STM32F446RE Nucleo-64",
        "Placa evaluación (LQFP64)",
        "Cortex-M4F 180 MHz, 512 KB Flash",
        "RoHS3",
        "Active",
        "Adquisición y DSP",
        "Cotizable directo en Mouser y DigiKey (511-NUCLEO-F446RE).",
        distributor_ready=True,
    ),
    BomItem(
        ("SW1",),
        "E-Switch",
        "PV6F240SS-341",
        "PV6S640BB (E-Switch)",
        "Pushbutton Switch (Anti-Vandal)",
        "Pulsador metálico NA 16 mm",
        "Panel Mount Ø 16 mm",
        "SPST-NO momentáneo, 2 A @ 48 VDC, IP65",
        "RoHS3",
        "Active",
        "Interfaz usuario (cambio página TFT)",
        "Equivalente industrial trazable RoHS3 al pulsador local PUL-MET-BLUZ-16.",
        distributor_ready=True,
    ),
    BomItem(
        ("DISP1",),
        "Adafruit Industries",
        "2478",
        "ILI9341-MSP2401 (genérico local)",
        "Display Module TFT",
        "TFT LCD 2.4\" 240×320 SPI ILI9341",
        "Módulo breakout SPI",
        "240×320 px, controlador ILI9341, 3.3/5 V",
        "RoHS",
        "Active",
        "Interfaz usuario local (TFT)",
        "Módulo ILI9341 trazable y RoHS (verificar pinout frente a ILI9341-MSP2401 al cablear).",
        distributor_ready=True,
    ),
    BomItem(
        ("CT1",),
        "YHDC",
        "SCT013-100",
        "SCT013-100-1 (PowerUC / DigiKey Mkt)",
        "Current Transformer (Split-Core)",
        "100 A / 1 Vrms (núcleo partido)",
        "Clamp externo + cable jack 3.5 mm",
        "Clase 1, no linealidad ≤ 3%, salida tensión",
        "RoHS",
        "Active",
        "Sensor de corriente canal I",
        "No suele estar en stock core Mouser/DigiKey; cotizar vía DigiKey Marketplace o dist. local.",
        distributor_ready=False,
    ),
    BomItem(
        ("REG_EXT",),
        "Módulo genérico (TI LM2596S)",
        "LM2596S-ADJ-MODULE",
        "Pololu D24V10F9 / Recom R-78E9.0",
        "DC-DC Step-Down Module",
        "Buck regulable 13–35 V → 9–12 V",
        "Módulo externo c/ display",
        "Hasta 2–3 A",
        "Consultar proveedor",
        "Comercial",
        "Pre-regulación alimentación DC",
        "Módulo externo usado en banco (ej. Elemon PS1671022); fuera de catálogo estándar Mouser/DK.",
        distributor_ready=False,
    ),
    BomItem(
        ("PCB1",),
        "JLCPCB (u otro fab. PCB)",
        "IL300_Isolated_AFE_R01",
        "—",
        "Bare PCB 2-Layer",
        "FR-4 2 capas 1.6 mm ENIG/HASL Pb-Free",
        "PCB custom (Gerbers R01)",
        "Acabado Lead-Free RoHS",
        "RoHS",
        "Custom",
        "Placa base AFE R01",
        "Pedir acabado HASL Lead-Free o ENIG para mantener cumplimiento RoHS completo.",
        distributor_ready=False,
    ),
    BomItem(
        ("ENC1",),
        "Impresión 3D (STL propios)",
        "gabinete_cuerpo_final + tapa",
        "—",
        "Mechanical Enclosure",
        "Gabinete PLA/PETG/ABS",
        "Pieza impresa 3D",
        "Archivos en hardware/enclosure/",
        "RoHS",
        "Custom",
        "Gabinete mecánico",
        "Impresión local sobre los dos STL versionados en el repositorio.",
        distributor_ready=False,
    ),
)


def verify_r01_bom_coverage() -> None:
    """ESP: Verifica que los 70 designadores de IL300_Isolated_AFE_R01_BOM.csv estén cubiertos 1:1.
    ENG: Checks that the 70 designators of IL300_Isolated_AFE_R01_BOM.csv are covered 1:1.
    """
    with R01_BOM_CSV.open("r", encoding="utf-8", newline="") as fh:
        rows = list(csv.DictReader(fh))
    expected_refs = [row["Reference"].strip() for row in rows]
    covered_refs = [ref for item in PCB_R01_ITEMS for ref in item.designators]

    assert len(expected_refs) == len(set(expected_refs)), "Designadores duplicados en el CSV de KiCad"
    assert len(covered_refs) == len(set(covered_refs)), "Designadores duplicados en PCB_R01_ITEMS"

    missing = sorted(set(expected_refs) - set(covered_refs))
    extra = sorted(set(covered_refs) - set(expected_refs))
    assert not missing and not extra, f"Desajuste contra KiCad R01 BOM: missing={missing}, extra={extra}"


def export_mouser_digikey_csv(items: list[BomItem]) -> int:
    """ESP: Exporta las líneas ordenables en Mouser/DigiKey al archivo CSV de importación.
    ENG: Exports the lines that can be ordered from Mouser/DigiKey to the import CSV.
    """
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    exportable = [item for item in items if not item.dnp and item.distributor_ready]
    with OUT_CSV.open("w", encoding="utf-8", newline="") as fh:
        writer = csv.writer(fh)
        writer.writerow(CSV_HEADERS)
        for line_no, item in enumerate(exportable, start=1):
            writer.writerow(
                [
                    line_no,
                    item.designator_str,
                    item.quantity,
                    item.manufacturer,
                    item.mpn,
                    item.alternate_mpn,
                    item.category,
                    item.value,
                    item.package,
                    item.tolerance_rating,
                    item.rohs,
                    item.lifecycle,
                    item.subsystem,
                    item.notes,
                ]
            )
    return len(exportable)


def _style_bom_sheet(
    ws: openpyxl.worksheet.worksheet.Worksheet,
    title: str,
    subtitle: str,
    items: tuple[BomItem, ...],
) -> tuple[int, int]:
    """ESP: Llena y da formato a una hoja de BOM con fórmulas de precio y total.
    ENG: Fills and formats a BOM sheet with price and total formulas.
    """
    headers = CSV_HEADERS + ["Precio Unit. (USD)", "Subtotal (USD)"]
    ws["A1"] = title
    ws["A1"].font = Font(name="Calibri", size=14, bold=True, color="12344D")
    ws["A2"] = subtitle
    ws["A2"].font = Font(name="Calibri", size=10, italic=True, color="4B5563")

    header_row = 4
    for col_idx, text in enumerate(headers, start=1):
        cell = ws.cell(row=header_row, column=col_idx, value=text)
        cell.font = Font(name="Calibri", size=10, bold=True, color="FFFFFF")
        cell.fill = HEADER_FILL
        cell.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
        cell.border = CELL_BORDER
    ws.row_dimensions[header_row].height = 28

    first_data_row = header_row + 1
    for offset, item in enumerate(items):
        row = first_data_row + offset
        values = [
            offset + 1,
            item.designator_str,
            item.quantity,
            item.manufacturer,
            item.mpn,
            item.alternate_mpn,
            item.category,
            item.value,
            item.package,
            item.tolerance_rating,
            item.rohs,
            item.lifecycle,
            item.subsystem,
            item.notes,
            0.0 if item.dnp else None,
            f"=C{row}*O{row}",
        ]
        for col_idx, val in enumerate(values, start=1):
            cell = ws.cell(row=row, column=col_idx, value=val)
            cell.font = Font(name="Calibri", size=10, color="6B7280" if item.dnp else "111827")
            if item.dnp:
                cell.fill = DNP_FILL
            cell.border = CELL_BORDER
            if col_idx in (1, 3, 11, 12):
                cell.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
            elif col_idx in (15, 16):
                cell.alignment = Alignment(horizontal="right", vertical="center")
                cell.number_format = "$#,##0.000" if col_idx == 15 else "$#,##0.00"
            else:
                cell.alignment = Alignment(horizontal="left", vertical="center", wrap_text=True)
        ws.row_dimensions[row].height = 28

    last_data_row = first_data_row + len(items) - 1
    total_row = last_data_row + 1
    ws.cell(row=total_row, column=14, value="SUBTOTAL HOJA (USD)").font = Font(name="Calibri", size=10, bold=True)
    ws.cell(row=total_row, column=14).alignment = Alignment(horizontal="right", vertical="center")
    tot_cell = ws.cell(row=total_row, column=16, value=f"=SUM(P{first_data_row}:P{last_data_row})")
    tot_cell.font = Font(name="Calibri", size=11, bold=True, color="12344D")
    tot_cell.number_format = "$#,##0.00"
    for col_idx in range(1, 17):
        c = ws.cell(row=total_row, column=col_idx)
        c.fill = TOTAL_FILL
        c.border = CELL_BORDER

    widths = [6, 22, 9, 20, 22, 26, 20, 22, 22, 26, 9, 11, 24, 46, 16, 16]
    for col_idx, w in enumerate(widths, start=1):
        ws.column_dimensions[get_column_letter(col_idx)].width = w
    ws.freeze_panes = "A5"
    return first_data_row, total_row


def export_excel_workbook() -> None:
    """ESP: Genera el libro Excel con 3 hojas (PCB, Sistema externo y Supply chain).
    ENG: Generates the Excel workbook with 3 sheets (PCB, external system and supply chain).
    """
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    wb = openpyxl.Workbook()

    ws_pcb = wb.active
    ws_pcb.title = "PCB_AFE_R01"
    _, pcb_total_row = _style_bom_sheet(
        ws_pcb,
        "BOM Cotizable — PCB AFE R01 (as-built exacta, 100% RoHS3 / Active)",
        "Cubre los 70 designadores de IL300_Isolated_AFE_R01_BOM.csv con resistencias al ±1%, sustituciones autorizadas para OP77 EOL y fuentes aisladas.",
        PCB_R01_ITEMS,
    )

    ws_ext = wb.create_sheet("Sistema_Externo")
    _, ext_total_row = _style_bom_sheet(
        ws_ext,
        "BOM Sistema Externo — MCU, Sensor, Interfaz y Gabinete",
        "NUCLEO-F446RE, pulsador PV6F240SS-341 y TFT Adafruit 2478 están incluidos en el CSV para Mouser/DigiKey; el resto se cotiza en proveedores especializados.",
        EXTERNAL_SYSTEM_ITEMS,
    )

    # ESP: Resumen total del instrumento en Sistema_Externo
    # ENG: Total summary of the instrument in Sistema_Externo
    summary_start = ext_total_row + 2
    summary_rows = [
        ("Subtotal PCB AFE R01 (USD)", f"=PCB_AFE_R01!P{pcb_total_row}"),
        ("Subtotal Sistema Externo (USD)", f"=P{ext_total_row}"),
        ("TOTAL SISTEMA COMPLETO (USD)", f"=P{summary_start}+P{summary_start+1}"),
    ]
    for idx, (label, formula) in enumerate(summary_rows):
        r = summary_start + idx
        lbl_cell = ws_ext.cell(row=r, column=14, value=label)
        val_cell = ws_ext.cell(row=r, column=16, value=formula)
        is_grand = idx == 2
        lbl_cell.font = Font(name="Calibri", size=11 if is_grand else 10, bold=True)
        lbl_cell.alignment = Alignment(horizontal="right", vertical="center")
        val_cell.font = Font(name="Calibri", size=11 if is_grand else 10, bold=True, color="12344D")
        val_cell.number_format = "$#,##0.00"
        for c_idx in (14, 15, 16):
            cell = ws_ext.cell(row=r, column=c_idx)
            cell.fill = TOTAL_FILL if is_grand else SUBHEADER_FILL
            cell.border = CELL_BORDER

    ws_notes = wb.create_sheet("Supply_Chain_y_Notas")
    ws_notes["A1"] = "Decisiones de Supply Chain Seguro y Cumplimiento RoHS3"
    ws_notes["A1"].font = Font(name="Calibri", size=14, bold=True, color="12344D")
    notes_rows = [
        ("Tema", "Decisión aplicada en esta BOM", "Justificación técnica y comercial"),
        (
            "U1, U2, U4, U6 (OP77FP EOL)",
            "TI OP07CP (alt: TI OPA277PA / ADI OP177GPZ)",
            "OP77FP/GPZ está obsoleto en Analog Devices. OP07CP es pin-a-pin en DIP-8, Active, RoHS3 y con stock amplio en Mouser y DigiKey (sin riesgo de brokers/falsificados).",
        ),
        (
            "PS1, PS2 (URA2415YMD-10WR3)",
            "RECOM REC10K-2415DAW/H2",
            "Los módulos Mornsun/PHiNK no se comercializan en catálogo core de Mouser/DigiKey. RECOM REC10K-2415DAW/H2 es pin-a-pin, Active, RoHS3 y ofrece 2 kVDC de aislación.",
        ),
        (
            "U7, U11 (MCP6002 vs MCP6022)",
            "Microchip MCP6002-I/P (alt: MCP6022-I/P)",
            "Se mantiene MCP6002-I/P para reflejar la placa as-built calibrada; en compras en Mouser/DigiKey también está disponible MCP6022-I/P genuino para ampliar margen de fase.",
        ),
        (
            "Resistencias SMD 0805",
            "Todas YAGEO ±1% (RV HV en R2/R3; Thin Film en R_F1/R_F2)",
            "Sustituye tolerancias genéricas por ±1% ±100 ppm/°C (Thin Film ±50 ppm/°C en ganancia de corriente y serie HV AEC-Q200 en 1 MΩ y 10 MΩ del atenuador).",
        ),
        (
            "Capacitores SMD 0805",
            "KEMET C0G/NP0 ±5% en filtros y X7R en desacople",
            "C0G/NP0 obligatorio en C1, C2, C_F, C_B y C_A para evitar deriva capacitiva con tensión DC y temperatura en el lazo IL300 y Sallen-Key.",
        ),
        (
            "Trimmers R8 y R10",
            "Bourns 3296W-1-502LF (ambos 5 kΩ as-built)",
            "Exige sufijo -LF para cumplimiento RoHS3 (el código base sin -LF no es lead-free).",
        ),
        (
            "R15 (30 MΩ)",
            "Marcado DNP (sin montar)",
            "Coincide con la placa R01 as-built (4 escalas hasta 100 Vp; borne 2 de J18 abierto).",
        ),
        (
            "Pinza SCT-013-100",
            "Fuera del CSV principal (YHDC SCT013-100)",
            "Las pinzas YHDC no figuran en stock core estándar; cotizar vía DigiKey Marketplace (SCT013-100-1) o distribuidor local para no romper la importación automática.",
        ),
    ]
    for r_idx, row_vals in enumerate(notes_rows, start=3):
        for c_idx, val in enumerate(row_vals, start=1):
            cell = ws_notes.cell(row=r_idx, column=c_idx, value=val)
            cell.border = CELL_BORDER
            if r_idx == 3:
                cell.font = Font(name="Calibri", size=10, bold=True, color="FFFFFF")
                cell.fill = HEADER_FILL
                cell.alignment = Alignment(horizontal="center", vertical="center")
            else:
                cell.font = Font(name="Calibri", size=10, bold=(c_idx == 1))
                cell.alignment = Alignment(horizontal="left", vertical="top", wrap_text=True)
        ws_notes.row_dimensions[r_idx].height = 24 if r_idx == 3 else 42
    ws_notes.column_dimensions["A"].width = 28
    ws_notes.column_dimensions["B"].width = 36
    ws_notes.column_dimensions["C"].width = 76

    wb.save(OUT_XLSX)


def main() -> int:
    """ESP: Ejecuta validación de cobertura y exporta los archivos de BOM cotizable.
    ENG: Checks the coverage and exports the BOM files.
    """
    verify_r01_bom_coverage()
    all_items = list(PCB_R01_ITEMS) + list(EXTERNAL_SYSTEM_ITEMS)
    csv_count = export_mouser_digikey_csv(all_items)
    export_excel_workbook()
    print(f"OK cobertura R01 (70 designadores). CSV exportado ({csv_count} líneas): {OUT_CSV}")
    print(f"OK Excel exportado: {OUT_XLSX}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
