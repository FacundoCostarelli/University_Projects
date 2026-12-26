# Certificados y declaraciones de cumplimiento de fabricantes

> **Nota de publicación:** los documentos de terceros listados acá no se incluyen en esta copia, porque pertenecen a sus titulares.

**Fecha:** 11 de diciembre de 2026  
**Alcance:** Evidencia documental de fabricantes para la BOM de reposición RoHS 3 del AFE R01 y sistema completo ([`bom_mouser_digikey_import.csv`](../../../purchasing/bom-cotizacion/bom_mouser_digikey_import.csv)).

> [!NOTE]
> Los documentos archivados en esta carpeta respaldan **componentes y subconjuntos individuales** declarados por sus fabricantes. **No constituyen ni reemplazan** la certificación CE, UL ni IEC 61010-1 del instrumento terminado ni el legajo EN IEC 63000 completo del equipo.

---

## 1. Documentos archivados (17 PDF)

| Fabricante | Componente(s) BOM | Tipo / Norma | Fecha / Vigencia | Archivo | Observaciones clave |
|---|---|---|---|---|---|
| **RECOM Power** | `REC10K-2415DAW/H2` (`PS1`, `PS2`) | DoC RoHS 3 (`2011/65/UE` + `2015/863/UE`) | `2024-10-28` | `RECOM_DoC-RoHS3_V10_2024-10-28.pdf` | Declara cumplimiento RoHS 10/10 (exenciones `6(c)`, `7(a)`, `7(c)-I`, `7(c)-II`) y cierra la etiqueta genérica «RoHS» de DigiKey. |
| **RECOM Power** | `REC10K-2415DAW/H2` (`PS1`, `PS2`) | DoC REACH (`CE 1907/2006`) | `2026-02-09` *(lista SVHC `2026-02-04`)* | `RECOM_DoC-REACH_V31_2026-02-09.pdf` | Declara cumplimiento REACH y notificación Art. 33 para subcomponentes con Pb, PbO o decabromodifeniletano $>0{,}1\,\%$; empaque libre de SVHC. |
| **RECOM Power** | `REC10K-2415DAW/H2` (`PS1`, `PS2`) | Estado de exenciones RoHS | `2026-05-07` | `RECOM_RoHS-Exemptions-Status_V1_2026-05-07.pdf` | Confirma solicitudes de renovación presentadas en dic. 2025 para `6(c)`, `7(a)`, `7(c)-I` y `7(c)-II`; vigentes durante la evaluación de la CE. |
| **RECOM Power** | `REC10K-2415DAW/H2` (`PS1`, `PS2`) | DoC Minerales de conflicto (Dodd-Frank §1502) | `2016-02-29` | `RECOM_DoC-Conflict-Free_2016-02-29.pdf` | Declara manufactura libre de minerales de conflicto (RDC y países limítrofes). |
| **RECOM Power** | Planta / fabricante (`PS1`, `PS2`) | Certificado `DIN EN ISO 9001:2015` | Válido hasta `2029-03-15` *(Nr. 0253/26)* | `RECOM_ISO-9001-2015_Nr-0253-26.pdf` | Sistema de gestión de calidad para diseño, fabricación y comercialización de convertidores DC-DC/AC-DC. |
| **RECOM Power** | Planta / fabricante (`PS1`, `PS2`) | Certificado `DIN EN ISO 14001:2015` | Válido hasta `2029-03-15` *(Nr. 0254/26)* | `RECOM_ISO-14001-2015_Nr-0254-26.pdf` | Sistema de gestión ambiental del fabricante. |
| **Vishay Semiconductors** | `IL300-DEFG` (`U3`, `U5`) | UL Recognized EE. UU. (`FPQU2.E52744`, Doc `83600`) | Rev. `2026-08-31` | `Vishay_IL300_UL-FPQU2-E52744_83600_2026-08-31.pdf` | Acredita la barrera galvánica óptica `IL300` bajo reconocimiento UL (EE. UU.). |
| **Vishay Semiconductors** | `IL300-DEFG` (`U3`, `U5`) | cUL Recognized Canadá (`FPQU8.E52744`, Doc `84135`) | Rev. `2026-08-31` | `Vishay_IL300_cUL-FPQU8-E52744_84135_2026-08-31.pdf` | Acredita la barrera galvánica óptica `IL300` para Canadá. |
| **Vishay Semiconductors** | `IL300-DEFG` (`U3`, `U5`) | VDE `104817` (`DIN EN IEC 60747-5-5` / VDE 0884-5, Doc `83579`) | Rev. `2023-11-06` | `Vishay_IL300_VDE-104817_83579_2023-11-06.pdf` | Aprobación VDE europea de optoacopladores incluyendo la familia `IL300`. |
| **STMicroelectronics** | `NUCLEO-F446RE` (`MCU1`, `MB1136`) | Certificado de conformidad CE / FCC / IC | `2017-08-22` | `ST_NUCLEO-F446RE_CE-Compliance_2017-08-22.pdf` | Ensayos `EN 55022` / `EN 55024`, `EN 60950-1`, `FCC Part 15 Class B` e `ICES-003` para la placa Nucleo-64. |
| **STMicroelectronics** | `L7805CV` (`U9`, TO-220) | Declaración de materiales `IPC-1752` firmada | Activa `2025-09-26` | `ST_L7805CV_IPC1752-Material-Declaration_2025-09-26.pdf` | Detalla composición homogénea RoHS 3 (`2011/65/UE` + `2015/863`) y respalda la exención **`7(a)`** en soldadura interna de alta temperatura. |
| **JLCPCB** | PCB AFE R01 (`HASL Lead-Free`, `ENIG`, `OSP`) | DoC RoHS 3 (`2011/65/UE` + `2015/863` + `EN IEC 63000:2018`) | `2025-12-01` / `2026-07-23` | `JLCPCB_PCB_RoHS3-DoC_HASL-ENIG-OSP_2026-07-23.pdf` | 3 DoC de Soar Testing (`S251120003001-2`, `S251120003002-2`, `S260722059001-2`) ensayados según `EN 62321` para acabados `Lead-free-HASL`, `ENIG` y `OSP`. |
| **JLCPCB** | PCB AFE R01 | Informe REACH (`253` SVHC ECHA) | `2026-03-20` *(Beide `B-R02279E3167`)* | `JLCPCB_PCB_REACH-SVHC-253_B-R02279E3167_2026-03-20.pdf` | Verifica las 253 sustancias SVHC de la ECHA todas $< 0{,}1\,\%\text{ (w/w)}$ en muestra de PCB JLCPCB. |
| **JLCPCB** | PCB AFE R01 (laminados `JLC-2`) | Autorización de marcas UL / ULC (`File E479892, Vol. 1`) | `2021-08-27` | `JLCPCB_PCB_UL-File-E479892_2021-08-27.pdf` | Autorización `USR/CNR` para laminados y prepregs calificados en PCB `JLC-2`. |
| **JLCPCB** | Planta / fabricante PCB | Certificado `ISO 9001:2015` (CQC `00125Q36357R2M/4403`) | `2025-09-04` a `2028-09-25` | `JLCPCB_ISO-9001-2015_00125Q36357R2M_2025-09-04.pdf` | Sistema de gestión de calidad para venta de PCB, ensamblado SMT, impresión 3D y mecanizado CNC. |
| **JLCPCB** | Planta / fabricante PCB | Certificado `GB/T 24001-2016 / ISO 14001:2015` (CQM `00226E00323R201`) | `2026-02-24` a `2029-02-23` | `JLCPCB_ISO-14001-2015_00226E00323R201_2026-02-24.pdf` | Sistema de gestión ambiental para producción/ensamblado de PCB y PCBA. |
| **JLCPCB** | Planta / fabricante PCB | Certificado Aduanero AEO (`A5304593` / `AEOCN795432869`) | `2026-07-08` | `JLCPCB_AEO-Certificate_A5304593_2026-07-08.pdf` | Operador Económico Autorizado (Aduana de Shenzhen) para trazabilidad aduanera. |

---

## 2. Documentos pendientes (si se completa el legajo EN IEC 63000 completo)

### Prioridad 1 — Barrera de seguridad y exenciones RoHS del Anexo III

| Fabricante | Componente(s) BOM | Documentación faltante |
|---|---|---|
| **RECOM Power** | `REC10K-2415DAW/H2` (`PS1`, `PS2`) | Certificado de seguridad eléctrica **UL/cUL/IEC/EN 62368-1** (CB). |
| **Vishay Semiconductors** | `IL300-DEFG` (`U3`, `U5`) | Declaraciones **RoHS 3** y **REACH**. |
| **Littelfuse** | `TMOV14RP300E` (`RV1`) | Certificado **UL 1449** (`UR`) + declaraciones **RoHS 3** y **REACH**. |
| **YAGEO** | 15 líneas SMD (`RC0805`, `RV0805`, `RT0805`) | Declaración **RoHS 3** (exención **`7(c)-I`**) y **REACH**. |
| **Same Sky** *(ex CUI Devices)* | `TB007-508-06BE` (`J18`), `SJ1-3513N` (`J19`) | Certificado **UL** de la bornera `J18` + **RoHS 3** (exención **`6(c)`** en `J18`) y **REACH**. |
| **Bourns** | `3296W-1-502LF` (`R8`, `R10`) | Declaración **RoHS 3** (exención **`7(c)-I`**) y **REACH**. |

### Prioridad 2 y 3 — Resto de la BOM y elementos externos

- **Semiconductores y pasivos (RoHS 3 + REACH):** **KEMET** (`C0805C*`), **Texas Instruments** (`OP07CP`), **Microchip Technology** (`MCP6002-I/P`) y **Diodes Incorporated** (`AZ1117CH-3.3TRG1`).
- **Conectores, interfaz y externos:** **Molex** (`39890-0302`), **Würth Elektronik** (`61300311121`, `61300211121`), **Samtec** (`SSW-106-01-G-S`), **E-Switch** (`PV6F240SS-341`), **Adafruit Industries** (`2478`) y **YHDC** (`SCT013-100`).
- **Nota sobre PCB (`JLCPCB`):** los certificados corporativos y de proceso de `JLCPCB` (RoHS 3, REACH 253 SVHC, UL `File E479892`, ISO 9001/14001 y AEO) ya están archivados arriba; para futuras corridas comerciales o R02 solo corresponde especificar en la orden de fabricación el acabado *Lead-Free* (*HASL LF* o *ENIG*) y laminado libre de halógenos / UL 94 V-0.

---

## 3. Referencias cruzadas

- [Encuadre normativo y compromisos DSP/hardware (§6)](../2026-12-11-encuadre-normativo.md#6-cumplimiento-ambiental-de-sustancias-y-marco-regulatorio-de-comercialización)
- [BOM cotizable RoHS 3 — AFE R01 y sistema completo](../../../purchasing/bom-cotizacion/README.md)
- Manifiesto de renombrado y verificación SHA-256 (`renombrados-2026-12-11.json`)
