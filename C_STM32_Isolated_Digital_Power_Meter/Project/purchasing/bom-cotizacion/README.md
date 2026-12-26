# BOM Cotizable RoHS3 — AFE R01 (*as-built*) y Sistema Completo

Carpeta generada automáticamente por [`scripts/bom/generar_bom_cotizacion.py`](../../scripts/bom/generar_bom_cotizacion.py) a partir de los 70 designadores de [`hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.csv`](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.csv) y del relevamiento *as-built* del 28/11/2026.

## Archivos generados

- [`bom_mouser_digikey_import.csv`](bom_mouser_digikey_import.csv): **38 líneas** activas y **RoHS3** listas para importar directamente en **Mouser BOM Tool** y **DigiKey myLists / BOM Manager** (35 líneas montadas de la PCB AFE R01 + `NUCLEO-F446RE` + pulsador `PV6F240SS-341` + módulo TFT `Adafruit 2478`). Excluye filas `DNP` (`R15`, `TP1–TP4`) e ítems fuera de catálogo estándar (pinza `SCT013-100`, PCB JLCPCB, módulo buck externo y gabinete 3D).
- [`bom_sistema_completo_r01_as_built.xlsx`](bom_sistema_completo_r01_as_built.xlsx): planilla Excel con 3 hojas (`PCB_AFE_R01`, `Sistema_Externo` y `Supply_Chain_y_Notas`) y fórmulas preparadas para volcar precios unitarios cotizados en USD.

## Cómo importar en Mouser y DigiKey

1. **Mouser Electronics (BOM Tool):**
   - Subir [`bom_mouser_digikey_import.csv`](bom_mouser_digikey_import.csv).
   - Mapear columnas: `MPN` → *Manufacturer Part Number*, `Manufacturer` → *Manufacturer Name*, `Quantity` → *Quantity*, `Designator` → *Customer Part Number / Reference*.
2. **DigiKey (myLists / BOM Manager):**
   - Subir [`bom_mouser_digikey_import.csv`](bom_mouser_digikey_import.csv).
   - Mapear columnas: `MPN` → *Manufacturer Part Number*, `Quantity` → *Quantity*, `Designator` → *Customer Reference*.
3. Si alguna línea queda con stock ajustado al momento de cotizar, usar el código indicado en la columna **`Alternate_MPN`**.

## Criterios de supply chain seguro y cumplimiento RoHS3

- **Todo en distribuidores autorizados (`Active`, `RoHS3`):** evita brokers no autorizados o clones (como el incidente previo con `MCP6022` falsificados).
- **Sustitución de `OP77FP/GPZ` (obsoleto / EOL):** reemplazado por **TI `OP07CP`** (DIP-8, pin-a-pin, *Active*, RoHS3; alternativas `TI OPA277PA` y `ADI OP177GPZ`).
- **Sustitución de `URA2415YMD-10WR3` (Mornsun / PHiNK):** reemplazado por **RECOM `REC10K-2415DAW/H2`** (módulo DIP-6 pin-a-pin, 2 kVDC de aislación, *Active*, RoHS3, disponible en stock Mouser y DigiKey).
- **Resistencias SMD 0805 al ±1 %:** toda la cadena analógica lleva YAGEO `±1 %` (`RC0805FR-...`), serie de alta tensión AEC-Q200 (`RV0805FR-...`) en `R2` (`1 MΩ`) y `R3` (`10 MΩ`), y *Thin Film* ±50 ppm/°C (`RT0805FRE0724K9L`, valor E96 estándar) en `R_F1`/`R_F2`.
- **Capacitores SMD 0805:** dieléctrico **C0G/NP0 ±5 %** en compensación y filtros (`C1`, `C2`, `C_F`, `C_B`, `C_A`) y **X7R** en desacople.
- **Trimmers `R8` y `R10`:** ambos de `5 kΩ` (*as-built*) con sufijo **`-LF`** (`Bourns 3296W-1-502LF`) para cumplimiento RoHS3.
- **Ítems externos fuera de catálogo core:** la pinza `YHDC SCT013-100` (alternativa `SCT013-100-1` en DigiKey Marketplace), la placa PCB (`JLCPCB`, pedir acabado *HASL Lead-Free* o *ENIG*), el módulo buck `LM2596S` y el gabinete impreso en 3D se listan en la hoja `Sistema_Externo` del Excel.

## Cotizaciones de referencia (2026-12-11)

Respaldo de las dos cotizaciones cargadas por el equipo para **1 unidad completa** (38/38 ítems coincidentes de [`bom_mouser_digikey_import.csv`](bom_mouser_digikey_import.csv)):

| Distribuidor | Archivo archivado | PCB AFE R01 (35 líneas) | Sistema externo (3 líneas) | Total mercadería (USD) | Estado RoHS / Stock observado |
|---|---|---:|---:|---:|---|
| **DigiKey** | [`cotizacion_bom_digikey_11_12_2026.xlsx`](cotizacion_bom_digikey_11_12_2026.xlsx) | USD 70,40 | USD 63,49 | **USD 133,89** | 37 RoHS3 + 1 RoHS genérico (`REC10K-2415DAW/H2`, declarado RoHS 10/10 2015/863 y REACH en ficha oficial RECOM); 35/38 en stock inmediato, 3 con reposición 16–22/12/2026 (`RC0805FR-07100KL`, `RC0805FR-07100RL`, `2478`) |
| **Mouser Electronics** | [`cotizacion_bom_mouser_11_12_2026.xls`](cotizacion_bom_mouser_11_12_2026.xls) | USD 69,78 | USD 62,59 | **USD 132,37** | 20 RoHS directo + 18 RoHS por exención vigente (Anexo III: 7(c)-I, 7(a), 6(c)); `RV0805FR-0710ML` sin stock inmediato (envío USD 30,00 + envío eventual de pedido pendiente USD 30,00) |
