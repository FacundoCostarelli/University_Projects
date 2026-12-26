# Inventario de hojas de datos — 2026-09-05 (actualizado al 2026-12-11)

> **Nota de publicación:** los documentos de terceros listados acá no se incluyen en esta copia, porque pertenecen a sus titulares.

Revisión de los archivos locales frente a la netlist R01 y la documentación de montaje P0. Una referencia web en un informe no equivale a una copia archivada. Los modelos SPICE del IL300 están en `hardware/analog-front-end/simulations/`; no son hojas de datos.

Nombres: `Fabricante_Componente_Documento_Revision.pdf` cuando esos datos están identificados. Se conservaron los bytes originales y se registró cada cambio en los manifiestos de renombrados: 2026-09-05, 2026-10-19, 2026-11-28 y 2026-12-11.

## Disponibles

- IL300: Vishay Intertechnology, Inc. (Malvern, PA, EE. UU.), Vishay 83622, revisión 2.8, 17-Jul-2026, 8 páginas.
- OP77: Analog Devices, Inc. (Wilmington, MA, EE. UU.), revisión G, 16 páginas.
- MCP6021/1R/2/3/4: Microchip Technology Inc. (Chandler, AZ, EE. UU.), DS20001685E, 54 páginas; cubre MCP6022.
- ACS712: Allegro MicroSystems, LLC (Manchester, NH, EE. UU.), 16 páginas; PDF creado en febrero de 2024. Sensor no seleccionado para R01; su incorporación no modifica la BOM ni acredita uso en el equipo.
- SCT013: Beijing Yaohuadechang Electronic Co., Ltd. [YHDC] (Beijing, China), 2 páginas, fechado el 30-Jul-2024. La tabla y curva de la página 2 identifican la variante SCT013-100 (100 A/1 V), correspondiente a la pinza física declarada. Conservar la selección P0 SCT013-060 como antecedente; verificar la etiqueta de la unidad y calibrar su transferencia con el AFE R01.

- `Allegro_ACS37800_Datasheet.pdf`: Allegro MicroSystems, LLC (Manchester, NH, EE. UU.), sensor de evaluación, no seleccionado para R01.
- `../references/Allegro_ACS71020-ACS37800_AN296180_Rev1.pdf`: Allegro MicroSystems, LLC (Manchester, NH, EE. UU.), nota de aplicación ACS37800.
- `../references/Allegro_Hall-Current-Sensing_AN295045_Rev2.pdf`: Allegro MicroSystems, LLC (Manchester, NH, EE. UU.), nota de aplicación sobre tendencias de sensado de corriente por efecto Hall, revisión 2, mayo de 2022; antecedente técnico, no evidencia de selección para R01.
- `ST_Nucleo64_ProductBrief.pdf`: STMicroelectronics N.V. (Ginebra, Suiza), folleto de producto de la placa Nucleo-64.
- STM32F446xC/E: STMicroelectronics N.V. (Ginebra, Suiza), DS10693, revisión 11, mayo de 2026, 197 páginas. Datasheet de producción del microcontrolador ARM Cortex-M4F (STM32F446RE, LQFP64).
- STM32F446xx RM0390: STMicroelectronics N.V. (Ginebra, Suiza), RM0390, revisión 9, febrero de 2026, 1321 páginas. Manual de referencia técnico de periféricos y registros (ADC1/2, DMA, TIM2, RCC, USART2).
- STM32 Nucleo-64 UM1724: STMicroelectronics N.V. (Ginebra, Suiza), UM1724, revisión 17, septiembre de 2025, 91 páginas. Manual de usuario de placas MB1136 (incluye NUCLEO-F446RE, conectores Arduino/Morpho, jumpers JP5/JP6 y reloj MCO).

- MORNSUN URA/URB YMD-10WR3: Mornsun Guangzhou Science & Technology Co., Ltd. (Guangzhou, China), familia de PS1/PS2 previstos.
- Hi-Link URBxxxxYMD-10WR3: Shenzhen Hi-Link Electronic Co., Ltd. (Shenzhen, China), 8 páginas, creado en mayo de 2023. Se conserva como referencia de una fuente alternativa; no sustituye la hoja MORNSUN ni acredita un cambio de componente para R01.
- RECOM REC10K-AW: RECOM Power GmbH (Gmunden, Austria), familia representada por el diseño local.
- BAV199DW: Diodes Incorporated (Plano, TX, EE. UU.), diodo de protección D1.
- TMOV/iTMOV: Littelfuse, Inc. (Chicago, IL, EE. UU.), familia del varistor; falta fijar variante.
- UMW AMS1117: Youtai Semiconductor Co., Ltd. [UMW] (Shenzhen, China), marzo de 2025. No confirma el fabricante de la pieza que se montará ni sustituye automáticamente a la hoja AMS citada en la auditoría.
- TI LM341/LM78M05: Texas Instruments Inc. (Dallas, TX, EE. UU.), contenido real del archivo recibido como `lm7805.pdf`; no es una hoja genérica intercambiable con L7805/LM7805.
- MCP6001/1R/1U/2/4: Microchip Technology Inc. (Chandler, AZ, EE. UU.), incluye MCP6002, antecedente del prototipo.
- Vishay AN50 sobre IL300: Vishay Intertechnology, Inc. (Malvern, PA, EE. UU.), nota de aplicación, revisión 1.8.
- OWON HDS1022M-I: OWON (Fujian Lilliput Optoelectronics Technology Co., Ltd.), osciloscopio portátil de canales aislados utilizado en ensayos de banco del AFE R01.
- Fluke 430 Series II: Fluke Corporation (Everett, WA, EE. UU.), hoja de la serie 434-II, 435-II y 437-II, 12 páginas, con la pinza i430-Flexi-TF (p. 10). Referencia de calibración. Subida el 28/11/2026; URL de procedencia en el manifiesto.
- UNI-T UT61A/B/C/D/E, manual y folleto: Uni-Trend Technology (Dongguan, China). El multímetro de banco del grupo es un UT-61E; su exactitud en alterna está en la p. 48 del manual. Subidos el 28/11/2026.
- YHDC SCT013-100, salida en corriente: YHDC, versión de 50 mA (1:2000), con exactitud ±1 % y linealidad ≤ 0,2 %. Es otra variante de la pinza; se usa para la linealidad del núcleo.
- YHDC SCT013, familia con salida en tensión: YHDC, distribuida por poweruc.pl, 2 páginas; SCT013-100 de 100 A/1 V, clase 0,5/1, valores típicos. Subidas el 28/11/2026.
- Bourns 3296: Bourns, Inc. (Riverside, CA, EE. UU.), potenciómetro multivuelta de los presets `R8` y `R10`. Descargada de bourns.com el 28/11/2026.

### Instrumentos de referencia comercial / benchmarking (Yokogawa)

Los siguientes cinco documentos corresponden al medidor de potencia comercial **Yokogawa WT310E** (familia WT300E y sensores de corriente CT1000) citado como competidor de referencia en la Tabla 1 del [manual comercial](../manuals/manual_comercial_vatimetro.pdf). **No** forman parte de la BOM del prototipo ni constituyen el patrón de calibración utilizado en laboratorio (`Fluke 435-II` / `UNI-T UT-61E`).

- Yokogawa CT1000 Current Sensors & Probes (`BUCT1000-00E`): Yokogawa Test & Measurement Corporation, boletín `BUCT1000-00E` (contenido a enero de 2022), 8 páginas.
- Yokogawa WT300E Series Digital Power Meter (`BUWT300E-01EN`): Yokogawa Test & Measurement Corporation, boletín `BUWT300E-01EN` (contenido a enero de 2024), 16 páginas.
- Yokogawa WT310E/WT310EH/WT332E/WT333E User's Manual (`IMWT310E-01EN`): Yokogawa Test & Measurement Corporation, `IM WT310E-01EN`, 2.ª edición (octubre de 2017), 143 páginas.
- Yokogawa WT310E/WT310EH/WT332E/WT333E Getting Started Guide (`IMWT310E-02EN`): Yokogawa Test & Measurement Corporation, `IM WT310E-02EN`, 4.ª edición (septiembre de 2019), 143 páginas.
- Yokogawa WT310E/WT310EH/WT332E/WT333E Communication Interface Manual (`IMWT310E-17EN`): Yokogawa Test & Measurement Corporation, `IM WT310E-17EN`, 2.ª edición (octubre de 2017), 104 páginas.

## Faltantes o selección pendiente para R01

| Documento | Relación con el proyecto |
|---|---|
| SCT013-100, 100 A/1 V | Variante identificada en la hoja local y declarada para la pinza física; verificar etiqueta/as-built y transferencia con el AFE R01 |
| AMS1117-3.3 del fabricante real | Hay hoja UMW; confirmar coincidencia con la pieza prevista y obtener otra si corresponde |
| Regulador de 5 V del fabricante real | P0 indica L7805; netlist LM7805_TO220 con enlace onsemi. Conciliar la pieza antes de elegir la hoja aplicable |
| Resistencias del divisor, especialmente R15 de 30 MΩ | Faltan MPN y hojas de tensión de trabajo, tolerancia y coeficiente térmico |
| Capacitores de rework y conectores seleccionados | Archivar hojas tras fijar MPN; verificar ESR, dimensiones y ratings aplicables |

## Documentación adicional pendiente

- ILI9341 y ficha del módulo TFT realmente utilizado.
- Manual del Fluke 435-II para el procedimiento de comparación (la hoja de datos ya está).

Para incorporar cada archivo, registrar fabricante, MPN cubiertos, revisión/fecha y URL de procedencia. Este inventario registra ausencias; no selecciona fabricantes ni cambia la BOM.

Los documentos incorporados el 16-Sep-2026 no conservaron URL de procedencia en el árbol local. Antes de utilizarlos como evidencia de diseño, recuperar y registrar la URL oficial o la fuente de descarga verificable.
