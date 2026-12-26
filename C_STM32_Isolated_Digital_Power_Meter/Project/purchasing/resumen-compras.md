# Resumen de compras y presupuestos de componentes

Registro consolidado de los comprobantes archivados localmente en `purchasing/invoices/` (excluidos de Git por `.gitignore` para preservar privacidad y evitar datos personales en el historial). Los montos están expresados en pesos argentinos (ARS) o en dólares estadounidenses (USD) según la moneda de cada comprobante.

## Resumen general

| Fecha | Proveedor | Comprobante | Estado | Total |
|---|---|---|---|---:|
| 2026-05-31 | Mouser Electronics | Factura `90628007` (envío `UPS WW Exp Saver`; sin PDF archivado) | Pagado | USD 31,53 + $ 13.500,00 ARS |
| 2026-06-02 | Duaitek SRL (Todomicro) | Factura B `B00003-00056734` | Pagado | $ 16.443,00 ARS |
| 2026-06-12 | G.M. Electrónica S.A. | Factura B `0003-00010927` (facturación institucional UTN F.R.B.A.) | Pagado | $ 95.507,36 ARS |
| 2026-07-02 | Electrónica Elemon S.A. | Factura B `B-0004-00016169` y Remito `0001-00407543` | Pagado | $ 30.080,39 ARS |
| 2026-07-02 | Compra internacional (Mercado Libre / Mercado Pago) | Comprobante de compra y envío internacional *(sin datos personales)* | Pagado | $ 54.767,06 ARS |
| 2026-09-19 | JLCPCB (`JiaLiChuang (HongKong) Co., Limited`) | Invoice `5099945A2026091509026649` (envío DHL Express Economy, CPT) | Pagado | USD 104,73 |
| 2026-09-28 | Microelectrónica Componentes SRL | Presupuesto `V 0001-00178864` *(antecedente; no suma al total)* | Supersedido por compra del 30/09 | $ 12.616,82 ARS |
| 2026-09-30 | Microelectrónica Componentes SRL | Comprobante `PRPER_2026_5678` (origen `V 0001-00178864`) | Pagado | $ 17.816,26 ARS |
| 2026-11-06 | SYC (`Semiconductores y Componentes SRL`) | Factura B `0010-00049469` | Pagado | $ 5.811,75 ARS |
| — (reg. 2026-12-11) | HobbyTronica | Sin comprobante archivado (declarado por el equipo) | Pagado | $ 18.990,00 ARS |
| — (reg. 2026-12-11) | Impresión 3D (sin especificar) | Sin comprobante archivado (declarado por el equipo) | Pagado | $ 15.000,00 ARS |

- **Total pagado documentado en ARS (8 compras en ARS + impuestos de importación de `NUCLEO-F446RE`, excluyendo el presupuesto previo y las copias/remito equivalentes):** **$ 267.915,82 ARS**.
- **Total pagado documentado en USD (2 compras efectivas: Mouser Electronics y PCBs JLCPCB):** **USD 136,26**.

> **Nota:** Esta lista refleja los comprobantes incorporados hasta el 11/12/2026, la compra en Mouser Electronics (Factura `90628007`, sin PDF archivado, por monto declarado de `NUCLEO-F446RE` y componentes pasivos/borneras del pedido compartido) y los montos declarados sin comprobante archivado de la pinza `SCT-013-100` y del gabinete impreso en 3D, cubriendo todos los componentes principales del prototipo.

---

## Detalle por comprobante

### 1. Mouser Electronics — 2026-05-31 (Factura `90628007`, envío `UPS WW Exp Saver`)

| Código Mouser | MPN | Cant. pedida (R01) | Descripción | Precio unitario | Importe |
|---|---|---:|---|---:|---:|
| `511-NUCLEO-F446RE` | `NUCLEO-F446RE` | 2 (1 u. en prototipo) | Placa de desarrollo STMicroelectronics `NUCLEO-F446RE` (envío `UPS WW Exp Saver`, despachado 2026-06-01) | USD 27,00 | USD 27,00 |
| `80-C0805C104J5R3123` | `C0805C104J5RAC3123` | 10 (8 u.: `C3, C5–C8, C10–C12`) | Capacitor MLCC KEMET 50 V 0,1 µF X7R 5 % SMD 0805 *(cubre BOM R01; luego complementado en Microelectrónica)* | USD 0,082 | USD 0,82 |
| `603-AC0805DR-074K7L` | `AC0805DR-074K7L` | 10 (1 u.: `R7`) | Resistencia thick film YAGEO Automotive Grade 4,7 kΩ SMD 0805 *(cubre BOM R01; luego complementado en Microelectrónica)* | USD 0,021 | USD 0,21 |
| `538-39890-0302` | `39890-0302` | 5 (2 u.: `J13, J14`) | Bornera fija Molex 5,0 mm Economy 2 polos | USD 0,700 | USD 3,50 |
| — | — | 1 | Impuestos de importación (envío UPS) | — | $ 13.500,00 ARS |

- **Total computado al proyecto:** USD 31,53 + $ 13.500,00 ARS *(los ítems pasivos y borneras se computan por la línea completa efectivamente comprada, con el mismo criterio que Microelectrónica/G.M.; sin PDF archivado; el pedido incluyó además componentes de otra asignatura y 1 bornera Molex de 3 polos `538-39543-0603` por USD 1,34 no coincidente con `J18` de 6 polos)*.

### 2. Duaitek SRL (Todomicro) — 2026-06-02 (Factura B `B00003-00056734`)

| Código | Cant. | Descripción | Precio unitario | Importe |
|---|---:|---|---:|---:|
| `ILI9341-MSP2401` | 1 | Display LCD TFT de 240×320 píxeles, interfaz SPI 2,4" | $ 16.443,00 | $ 16.443,00 |

- **Total pagado:** $ 16.443,00 ARS (contado; IVA contenido: $ 1.562,46).

### 3. G.M. Electrónica S.A. — 2026-06-12 (Factura B `0003-00010927`)

| Cant. | Descripción | IVA | Precio unitario | Importe |
|---:|---|---:|---:|---:|
| 5 | Circuito integrado `OP77FP` | 10,5 % | $ 11.447,80 | $ 57.239,00 |
| 3 | Optoaislador lineal `IL300-DEFG` | 10,5 % | $ 12.756,12 | $ 38.268,36 |

- **Total pagado:** $ 95.507,36 ARS (IVA contenido: $ 9.075,36).
- **Respaldos archivados del mismo comprobante:** `Factura GM proyecto Medidas 1 ss.pdf` y `Factura2_Materiales_ME1_Watimetro.pdf` *(escaneo adicional de la misma Factura B `0003-00010927`; no duplica monto)*.

### 4. Electrónica Elemon S.A. — 2026-07-02 (Factura B `B-0004-00016169` y Remito `0001-00407543`)

| Código | Cant. | Descripción | Precio unitario | Importe |
|---|---:|---|---:|---:|
| `CI2707428` | 2 | `MCP6002-I/P` DIP8 Dual Low-Power Op-Amp | $ 1.618,77 | $ 3.237,54 |
| `PS1671022` | 1 | Módulo DC/DC Step-Down `LM2596S` (13–35 VCC + display) | $ 11.129,78 | $ 11.129,78 |
| `FL9994000` | 1 | Envío en CABA | $ 15.713,06 | $ 15.713,06 |

- **Total pagado:** $ 30.080,39 ARS (equivalente a USD 19,91 al tipo de cambio 1.510:1; IVA contenido: $ 4.966,32).
- **Respaldos archivados del mismo comprobante:** `FacturaElemon.pdf`, `Factura3_Materiales_ME1_Watimetro.pdf` *(escaneo adicional de la misma Factura B)* y `Factura1_Materiales_ME1_Watimetro.pdf` *(Remito `0001-00407543` asociado a la Factura `B-0004-00016169`; no duplica monto)*.

### 5. Compra internacional (Mercado Libre / Mercado Pago) — 2026-07-02

| Cant. | Descripción | Subtotal lista | Descuento | Neto productos |
|---:|---|---:|---:|---:|
| 2 | Módulo conversor DC-DC aislado `URA2415YMD-10WR3` (10 W, 24 V a ±15 V, Hi-Link) | $ 47.662,56 | −$ 2.405,58 | $ 45.256,98 |

- **Envío:** Gratis | **Impuestos (importación / aduana):** $ 9.510,08 ARS | **Total pagado:** $ 54.767,06 ARS.
- **Comprobantes archivados:** `Factura4_Materiales_ME1_Watimetro_pt1.jpeg` y `Factura4_Materiales_ME1_Watimetro_pt2.jpeg`.

### 6. JLCPCB (`JiaLiChuang (HongKong) Co., Limited`) — 2026-09-19 (Invoice `5099945A2026091509026649`)

| Orden | Archivo | Cant. | Descripción | Precio unitario | Importe |
|---|---|---:|---|---:|---:|
| `Y3` | `panelized_Y3` | 5 | Placa de circuito impreso rígida de 2 capas (`2-layer Bare Rigid Printed circuit board`) | USD 11,59 | USD 57,97 |

- **Subtotal mercadería:** USD 57,97 | **Envío (DHL Express Economy, CPT):** USD 47,86 | **Descuento:** −USD 1,10 | **Total pagado:** USD 104,73.
- **Comprobante archivado:** `invoice.pdf`.

### 7. Microelectrónica Componentes SRL — 2026-09-30 (`PRPER_2026_5678`, origen `V 0001-00178864`)

Compra definitiva correspondiente al presupuesto `V 0001-00178864` del 28/09/2026 (en el pedido final se ampliaron a 2 tiras los capacitores SMD de 22 pF a 4,7 nF y se agregaron 4 tiras de 100 nF).

| Código | Descripción | Cantidad | IVA | Precio unitario (por tira/u.) | Importe |
|---|---|---|---:|---:|---:|
| `C0805-22` | Capacitor SMD 0805 22 pF 50 V | 2 tiras (10 u.) | 10,5 % | $ 522,82 | $ 1.045,64 |
| `C0805-220` | Capacitor SMD 0805 220 pF 50 V | 2 tiras (10 u.) | 10,5 % | $ 522,82 | $ 1.045,64 |
| `C0805-0.001` | Capacitor SMD 0805 1 nF 50 V | 2 tiras (10 u.) | 10,5 % | $ 522,82 | $ 1.045,64 |
| `C0805-0.0022` | Capacitor SMD 0805 2,2 nF 50 V | 2 tiras (10 u.) | 10,5 % | $ 522,82 | $ 1.045,64 |
| `C0805-0.0047` | Capacitor SMD 0805 4,7 nF 50 V | 2 tiras (10 u.) | 10,5 % | $ 522,82 | $ 1.045,64 |
| `C0805-0.1` | Capacitor SMD 0805 100 nF 50 V | 4 tiras (20 u.) | 10,5 % | $ 522,82 | $ 2.091,28 |
| `R0805-680` | Resistencia SMD 0805 680 Ω 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-1K2` | Resistencia SMD 0805 1,2 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-2K2` | Resistencia SMD 0805 2,2 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-3K9` | Resistencia SMD 0805 3,9 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-4K7` | Resistencia SMD 0805 4,7 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-8K2` | Resistencia SMD 0805 8,2 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-27K` | Resistencia SMD 0805 27 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-82K` | Resistencia SMD 0805 82 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-100K` | Resistencia SMD 0805 100 kΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-1M` | Resistencia SMD 0805 1 MΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `R0805-10M` | Resistencia SMD 0805 10 MΩ 1/4 W | 1 tira (5 u.) | 10,5 % | $ 194,50 | $ 194,50 |
| `3296W502` | Preset multivuelta 5 kΩ 25 vueltas vertical | 2 u. | 21 % | $ 2.567,42 | $ 5.134,83 |
| `JK-320PL-CI` | Jack 3,5 mm estéreo para impreso sin corte | 1 u. | 21 % | $ 951,19 | $ 951,19 |

- **Subtotal neto:** $ 15.545,01 | **IVA 21 %:** $ 1.278,06 | **IVA 10,5 %:** $ 993,19 | **Total pagado:** $ 17.816,26 ARS.

### 8. SYC (`Semiconductores y Componentes SRL`) — 2026-11-06 (Factura B `0010-00049469`)

| Código | Cant. | Descripción | IVA | Precio unitario | Importe |
|---|---:|---|---:|---:|---:|
| `PUL-MET-BLUZ-16` | 1 | Pulsador metálico NA, rosca Ø 16 mm, 8 A, 12/24 V (con luz) | 10,5 % | $ 5.811,75 | $ 5.811,75 |

- **Total pagado:** $ 5.811,75 ARS (tipo de cambio de referencia en comprobante: `USD 1 = $ 1.570`, equivalente a USD 3,70).

### 9. HobbyTronica — Registro sin comprobante (2026-12-11)

| Cant. | Descripción | Precio unitario | Importe |
|---:|---|---:|---:|
| 1 | Transformador de corriente núcleo partido YHDC SCT-013-100 (100 A / 1 V) | $ 18.990,00 | $ 18.990,00 |

- **Total pagado:** $ 18.990,00 ARS *(declarado por el equipo el 11/12/2026; sin factura/comprobante archivado)*.

### 10. Gabinete impreso en 3D — Registro sin comprobante (2026-12-11)

| Cant. | Descripción | Precio unitario | Importe |
|---:|---|---:|---:|
| 1 | Impresión 3D de gabinete del instrumento (cuerpo y tapa) | $ 15.000,00 | $ 15.000,00 |

- **Total pagado:** $ 15.000,00 ARS *(declarado por el equipo el 11/12/2026; sin comprobante archivado)*.

---

## Componentes tomados de stock previo (no sumados al total directo)

Además de las 10 compras directas listadas arriba, se aprovecharon pasivos SMD 0805 y borneras de un stock previo del equipo correspondiente a **Electrónica Elemon S.A. — Factura B `B-0004-00015657` (2025-12-04)** (comprobante general por $ 62.994,45 ARS / USD 42,57 al TC 1.480:1, compuesto mayoritariamente por material de otros trabajos, por lo que no se suma al total directo del proyecto):

| Código | Descripción | Uso en R01 (3 placas armadas) | P. unitario | Prorrateo (lote completo) |
|---|---|---|---:|---:|
| `RS3896185` | Resistencia SMD 0805 `1 kΩ` 5 % 1/8 W | `R_IN1, R_IN2` (6 u. de 100 u.) | $ 8,38 | $ 50,29 ($ 838,14) |
| `RS3896125` | Resistencia SMD 0805 `100 Ω` 5 % 1/8 W | `R_S1, R_S2` (6 u. de 100 u.) | $ 8,38 | $ 50,29 ($ 838,14) |
| `RS3896305` | Resistencia SMD 0805 `100 kΩ` 5 % 1/8 W | `R1` (3 u. de 100 u.; complementado en Microelectrónica) | $ 8,38 | $ 25,14 ($ 838,14) |
| `BO5811820` | Bornera 2P paso 5 mm 10 A / 250 V `XY128V-A2P` | `J13 / J14` (2 u. de 2 u.) | $ 508,67 | $ 1.017,35 ($ 1.017,35) |
| `BO5811815` | Bornera 2P paso 5 mm 13,5 A / 300 V `282836-2` | `J13 / J14` o módulo `J18` (2 u. de 2 u.) | $ 956,94 | $ 1.913,89 ($ 1.913,89) |

- **Subtotal prorrateado aprovechado en las 3 placas:** **$ 3.056,96 ARS** (suma de los 5 lotes completos en factura: $ 5.445,66 ARS).

---

## Alcance del lote armado (5 PCBs fabricadas / 3 pobladas / 1 unidad funcional completa)

Para interpretar correctamente el costo por prototipo frente al gasto total documentado (**$ 267.915,82 ARS + USD 136,26**):

- **5 PCBs R01** fabricadas en JLCPCB.
- **3 placas** pobladas con componentes pasivos SMD y borneras (mediante las compras de Microelectrónica, Mouser y el stock previo de Elemon).
- **1 única unidad funcional completa** equipada con los **2 módulos CC/CC aislados (`URA2415YMD-10WR3`)**, los **circuitos integrados** (`4× OP77FP`, `2× IL300`, `2× MCP6002`), regulador `LM2596S`, `NUCLEO-F446RE`, display TFT `ILI9341-MSP2401`, pulsador metálico `PUL-MET-BLUZ-16`, pinza `SCT-013-100` y gabinete impreso en 3D.
- Las cantidades adquiridas de `OP77FP` (5 comprados / 4 montados), `IL300` (3 comprados / 2 montados), `NUCLEO-F446RE` (2 pedidas / 1 montada), borneras y tiras de pasivos incluyen repuestos y excedentes del lote.

---

## Cotizaciones de referencia de reposición (BOM RoHS3, 2026-12-11 — no suman al total)

Estas cotizaciones se registran únicamente como **referencia de costo de reposición** para **1 unidad completa** (38 líneas *Active* y RoHS3 de [`bom-cotizacion/bom_mouser_digikey_import.csv`](bom-cotizacion/bom_mouser_digikey_import.csv), generadas sobre el relevamiento R01 *as-built* sustituyendo `OP77FP` por `TI OP07CP` y `URA2415YMD-10WR3` por `RECOM REC10K-2415DAW/H2`). **No son compras ejecutadas y no se suman al gasto total del proyecto.**

| Distribuidor | Archivo de cotización | PCB AFE R01 (35 líneas) | Sistema externo (`NUCLEO-F446RE`, `PV6F240SS-341`, `Adafruit 2478`) | Total mercadería | Estado y observaciones |
|---|---|---:|---:|---:|---|
| **DigiKey** | [`cotizacion_bom_digikey_11_12_2026.xlsx`](bom-cotizacion/cotizacion_bom_digikey_11_12_2026.xlsx) | USD 70,40 | USD 63,49 | **USD 133,89** | 38/38 coincidencias; 37 RoHS3 + 1 RoHS genérico (`REC10K-2415DAW/H2`, declarado RoHS 10/10 2015/863 en ficha RECOM); 35/38 en stock inmediato (reposición 16–22/12/2026 para `RC0805FR-07100KL`, `RC0805FR-07100RL` y `2478`) |
| **Mouser Electronics** | [`cotizacion_bom_mouser_11_12_2026.xls`](bom-cotizacion/cotizacion_bom_mouser_11_12_2026.xls) | USD 69,78 | USD 62,59 | **USD 132,37** | 38/38 coincidencias; 20 RoHS directo + 18 RoHS por exención vigente (Anexo III 7(c)-I, 7(a), 6(c)); `RV0805FR-0710ML` sin stock (envío USD 30,00 + envío pendiente USD 30,00) |

- **Ítems excluidos de estas cotizaciones (cotizados aparte):** placa PCB bare (JLCPCB), pinza de corriente `SCT-013-100`, módulo buck `LM2596S`, gabinete impreso en 3D, flete internacional e impuestos aduaneros; la resistencia `R15` (escala 220 V) se mantiene como `DNP` según R01 *as-built*. Ver detalle completo en [`bom-cotizacion/README.md`](bom-cotizacion/README.md) y [`bom-cotizacion/bom_sistema_completo_r01_as_built.xlsx`](bom-cotizacion/bom_sistema_completo_r01_as_built.xlsx).

---

## Trazabilidad y privacidad

- Los 10 archivos originales archivados localmente en `purchasing/invoices/` (ignorado por `.gitignore`) son:
  - `Cotización - Pedido ME1.pdf`, `Factura GM proyecto Medidas 1 ss.pdf`, `FacturaElemon.pdf` y `PRPER_2026_5678.pdf`;
  - `Factura1_Materiales_ME1_Watimetro.pdf` (remito de Elemon), `Factura2_Materiales_ME1_Watimetro.pdf` (escaneo adicional de G.M. Electrónica), `Factura3_Materiales_ME1_Watimetro.pdf` (escaneo adicional de Elemon), `Factura4_Materiales_ME1_Watimetro_pt1.jpeg` / `Factura4_Materiales_ME1_Watimetro_pt2.jpeg` (compra internacional de conversores `URA2415YMD-10WR3`) e `invoice.pdf` (JLCPCB, PCBs R01).
- Las facturas B `B00003-00056734` (Duaitek SRL, 02/06/2026) y `0010-00049469` (SYC, 06/11/2026) se registraron el 11/12/2026 de forma anonimizada y sus archivos originales fueron eliminados del árbol de trabajo tras su carga.
- Este resumen omite intencionalmente nombres de particulares, DNI, CUIL, números fiscales personales, domicilios particulares, teléfonos, correos personales e identificadores personales de operación o cliente.
