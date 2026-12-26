# PCB R02 — copia inicial

Creada el 16-Sep-2026 a partir de `../R01/IL300_Isolated_AFE_R01.kicad_pcb` (R01). La única diferencia inicial es la identificación de revisión y fecha en el bloque de título y la serigrafía: **R02**, 16/09/2026.

El proyecto R02 está aislado en este directorio. Sus hojas jerárquicas, PCB,
símbolos y huellas locales no deben resolverse desde R01 ni desde rutas
absolutas del equipo de desarrollo.

## Alcance y estado

- No incorpora cambios eléctricos, de ruteo, de huellas, de reglas ni de BOM respecto de R01.
- `IL300_Isolated_AFE_R02.kicad_sch` y sus tres subhojas R02 son copias independientes de la jerarquía R01. Mantienen la misma conectividad inicial; todavía no se modificaron redes, componentes ni reglas.
- El PCB conserva, por ser una copia inicial, los metadatos `sheetfile` de las huellas apuntando a los nombres R01. La paridad KiCad contra el esquema R02 no informó problemas el 16-Sep-2026; aun así, abrir el proyecto R02 y ejecutar **Actualizar PCB desde el esquemático** antes de liberarlo para regenerarlos desde la jerarquía R02.
- R01 sigue siendo el diseño vigente y la referencia para el paquete enviado a fabricación. R02 no está fabricada, montada, validada ni autorizada para producción.

## Nombres de redes aplicados

| R01 | R02 | Propósito |
|---|---|---|
| `GND1` | `GND_HV` | Retorno del dominio de alta tensión |
| `GND2` | `GND_ISO` | Retorno del dominio aislado |
| `Vcc_1` / `-Vcc_1` | `VDD_HV` / `VSS_HV` | Alimentaciones del dominio de alta tensión |
| `Vcc_2` / `-Vcc_2` | `VDD_ISO` / `VSS_ISO` | Alimentaciones del dominio aislado |
| `Vcc_3` | `VDD_LOGIC` | Alimentación de lógica |

El cambio sólo renombra redes; no fija tensiones nominales ni modifica la topología. Antes de cambiar la conectividad en R02, revisar el esquemático correspondiente, actualizar desde él el PCB y ejecutar ERC/DRC/paridad. Registrar además la motivación, la comparación con la configuración fabricada y el resultado de las validaciones.

## Validación de la copia renombrada — 16-Sep-2026

- ERC R02: 0 violaciones.
- DRC y paridad R02: 0 violaciones, 0 objetos no conectados y 0 problemas de paridad.
- [ERC exportado con KiCad CLI](IL300_Isolated_AFE_R02_ERC.json): 0 violaciones.
