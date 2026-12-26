# Simulaciones LTspice de referencia / Reference LTspice simulations

**Español** | [English](#english)

Estas simulaciones son antecedentes de diseño y no demuestran validación eléctrica de R01 ni R02. Se conservan solo los circuitos del acondicionamiento de la placa analógica, sin salidas temporales (`.raw`, `.log`).

**Cómo usarlas:** abrir el archivo en [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) desde su carpeta, porque ahí están las bibliotecas. Dejar activa una sola directiva de análisis y pulsar *Run*. Cada esquema tiene una nota en español e inglés con los comandos y qué graficar. Los valores de `.meas` y `.four` se leen en *View > SPICE Output Log*.

| Archivo | Qué simula | Comando inicial | Qué graficar |
| :--- | :--- | :--- | :--- |
| [Vatimetro_ideal.cir](full-stage/Vatimetro_ideal.cir) | Cadena de tensión completa con operacionales ideales | `.op`, y `.tran 0 100m 0 10u` | `V(Vsig)` y `V(Vout_ADC)` |
| [full_stage_il300_tracking_reference.asc](full-stage/full_stage_il300_tracking_reference.asc) | La misma cadena con los modelos reales | `.tran 0 100m 0 10u uic` | `V(Vsig)` y `V(Vout_ADC)` |
| [mcp6022_level_shifter.asc](mcp6022/mcp6022_level_shifter.asc) | Desplazador de nivel, de ±100 mV a 0–3.3 V | `.tran 0 60m 0 2u` | `V(V_sig)` y `V(Vout)` |
| [mcp6022_anti_alias_filter.asc](mcp6022/mcp6022_anti_alias_filter.asc) | Filtro antialiasing | `.op`, y `.ac dec 200 1 1Meg` | `V(Vout)` en dB |
| [op77_il300_tracking_reference.asc](op77-il300/op77_il300_tracking_reference.asc) | Etapa de aislación con OP77 e IL300 | `.tran 0 500m 0 10u` | `V(Vin)` y `V(Vout)` |
| [input_rectification.asc](rectification/input_rectification.asc) | Puentes rectificadores monofásico y trifásico | `.tran 500ms` | Tensión sobre `C1 + C2` y sobre `R2` |

**Convergencia:** en LTspice 26.0.1 los dos esquemas con los modelos reales del OP77 no convergieron en 9 minutos. Para obtener resultados conviene `Vatimetro_ideal.cir`, que corre en menos de un segundo.

## English

These simulations are design background and do not prove the electrical validation of R01 or R02. Only the circuits of the analog board conditioning are kept, without temporary outputs (`.raw`, `.log`).

**How to use them:** open the file in [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) from its own folder, because the libraries are there. Leave a single analysis directive active and press *Run*. Each schematic has a note in Spanish and English with the commands and what to plot. Read the `.meas` and `.four` values in *View > SPICE Output Log*.

| File | What it simulates | Initial command | What to plot |
| :--- | :--- | :--- | :--- |
| [Vatimetro_ideal.cir](full-stage/Vatimetro_ideal.cir) | Complete voltage chain with ideal op-amps | `.op`, and `.tran 0 100m 0 10u` | `V(Vsig)` and `V(Vout_ADC)` |
| [full_stage_il300_tracking_reference.asc](full-stage/full_stage_il300_tracking_reference.asc) | The same chain with the real models | `.tran 0 100m 0 10u uic` | `V(Vsig)` and `V(Vout_ADC)` |
| [mcp6022_level_shifter.asc](mcp6022/mcp6022_level_shifter.asc) | Level shifter, from ±100 mV to 0–3.3 V | `.tran 0 60m 0 2u` | `V(V_sig)` and `V(Vout)` |
| [mcp6022_anti_alias_filter.asc](mcp6022/mcp6022_anti_alias_filter.asc) | Anti-aliasing filter | `.op`, and `.ac dec 200 1 1Meg` | `V(Vout)` in dB |
| [op77_il300_tracking_reference.asc](op77-il300/op77_il300_tracking_reference.asc) | Isolation stage with OP77 and IL300 | `.tran 0 500m 0 10u` | `V(Vin)` and `V(Vout)` |
| [input_rectification.asc](rectification/input_rectification.asc) | Single-phase and three-phase rectifier bridges | `.tran 500ms` | Voltage across `C1 + C2` and across `R2` |

**Convergence:** in LTspice 26.0.1 the two schematics with the real OP77 models did not converge in 9 minutes. To get results use `Vatimetro_ideal.cir`, which runs in less than a second.
