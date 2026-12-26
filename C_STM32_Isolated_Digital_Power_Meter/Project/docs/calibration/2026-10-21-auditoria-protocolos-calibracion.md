# Informe de Auditoría y Corrección de Protocolos de Calibración de Banco

- **Documento:** `docs/calibration/2026-10-21-auditoria-protocolos-calibracion.md`
- **Proyecto:** Medidor de Potencia y Calidad de Energía Monofásico — Grupo 5 (R4053)
- **Cátedra:** Medidas Electrónicas I — Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN FRBA)
- **Fecha:** 2026-10-21
- **Auditoría:** Cuatro agentes especializados en paralelo (Auditor de Tensión, Auditor de Corriente, Auditor de Desfase Angular y Auditor de Git/Revert)
- **Estado:** **HALLAZGOS CONSOLIDADOS Y PROTOCOLOS CORREGIDOS**

---

## 1. Resumen Ejecutivo

Con el objeto de garantizar la absoluta rigurosidad científica y operativa antes de ingresar al laboratorio de la UTN con el analizador de redes **Fluke 435 Series II**, se desplegó una auditoría exhaustiva e independiente mediante cuatro agentes de investigación sobre los protocolos de ensayo en banco y el estado de consistencia del repositorio.

La auditoría validó que:
1. **El revert del commit con mediciones simuladas fue 100% limpio y exhaustivo:** No subsiste en el árbol de trabajo ninguna medición inventada o sintética presentada como ensayo real.
2. **Las estructuras del firmware permanecen en estado no validado (`CALIBRATION_VALIDATED = 0`, `PHASE_CALIBRATED = 0`, `CALIBRATION_RECORD_FLAG_VALIDATED = 0`),** preservando la honestidad técnica y la trazabilidad de la cátedra.
3. **Las planillas de laboratorio están 100% en blanco,** con campos estructurados para registrar mediciones trazables en vivo.

Simultáneamente, la auditoría identificó **tres hallazgos técnicos críticos de circuito y metodológicos** en los protocolos originales, los cuales fueron resueltos e incorporados a los documentos definitivos:
- **Canal de Tensión:** Corrección de la denominación errónea de `TP1` (que en la PCB pertenece al canal de corriente) por el nodo de salida real `Vout_ADC_0` (`PA0` / `J15`), y clarificación formal entre el offset de regresión RMS ($b$) y el offset de traslación unipolar-bipolar del firmware (`range_selector.c`).
- **Canal de Corriente:** Advertencia sobre la ganancia de alterna de la etapa `U11A` (MCP6022) frente al sensor de 100 A, corrección de la impedancia de entrada en `J19` ($27\,\text{k}\Omega$), instrucciones operativas sobre la lectura con la sonda patrón en el bobinado multiplicador de 10 espiras y ecuación formal de residuales ($r_i$).
- **Desfasaje Angular V-I:** Incorporación del retardo de grupo introducido por la etapa optoacoplada IL300 + OP77, advertencia de seguridad para masas de osciloscopio referenciadas exclusivamente a `GND2`, desglose paso a paso del ensayo inductivo ($\text{FP} \approx 0.5$), ampliación de la planilla a dos etapas (Línea Base vs Validación Compensada), y señalamiento de que la macro `CURRENT_CHANNEL_DELAY_US` requiere la implementación de un bloque de interpolación temporal sub-muestra en `signal_processor.c` antes de su activación en firmware.

---

## 2. Detalle de Hallazgos por Área Auditada

### 2.1. Auditoría de Git y Revert de Datos Simulados (Commit `e5c6d55`)
- **Dictamen:** **CONFORME (100% LIMPIO).**
- **Verificación:**
  - `git diff fb29dd6~1 e5c6d55` es estrictamente nulo (0 bytes).
  - Búsqueda en todo el árbol de trabajo de las secuencias de regresión del commit revertido: 0 coincidencias en datos de medición.
  - La totalidad de los documentos vigentes (`AGENTS.md`, `README.md`, `docs/status/`, `docs/audits/`, `docs/specs/`) consignan la calibración física como **PENDIENTE**.
  - `CALIBRATION_VALIDATED = 0`, `PHASE_CALIBRATED = 0` en `main.c`; `CALIBRATION_RECORD_FLAG_VALIDATED = 0` en el registro de calibración.

---

### 2.2. Protocolo del Canal de Tensión (`protocolo-calibracion-canal-tension.md`)

| ID | Tipo de Hallazgo | Descripción Técnica | Resolución Aplicada |
| :--- | :--- | :--- | :--- |
| **HT-01** | **Crítico (Hardware)** | El protocolo indicaba verificar el reposo y monitorear la señal en `TP1`. En la PCB R01 (`IL300_Isolated_AFE_R01.kicad_pcb`), **`TP1` pertenece al canal de corriente** (`U11A-`). La señal analógica de tensión hacia el ADC es `Vout_ADC_0` (conector `J15` o pin `PA0` de la placa NUCLEO). | Se reemplazó la sonda `TP1` por `Vout_ADC_0` (`PA0` / `J15.1`) en todo el texto, diagramas y advertencias. Se detalló que `TP2` y `TP3` corresponden a nodos intermedios de tensión. |
| **HT-02** | **Conceptual / Firmware** | El modelo de ajuste lineal $y = m \cdot x + b$ calcula una ganancia $m$ y un intercepto $b$. En el firmware (`signal_processor.c`), el valor AC RMS se escala directamente por $|m|$, mientras que el offset de `range_selector.c` debe ser $\text{offset} = -m \cdot V_{\text{bias}}$ (traslación bipolar a cero). Si el operador cargaba $b$ como offset, rompía el procesamiento del DSP. | Se clarificó la Sección 6 y 7: $m$ es la ganancia de escala, $b$ es el error de piso residual RMS (métrica de calidad), y el offset para `range_selector.c` se calcula formalmente como $-m \cdot V_{\text{reposo}}$ ($V_{\text{reposo}} \approx 1.650\,\text{V}$). |
| **HT-03** | **Metrológico (UTN)** | Ausencia de la incertidumbre declarada del patrón en la tabla de equipamiento. | Se incorporó la incertidumbre de fabricante del Fluke 435-II: $\pm 0.1\%$ de $V_{\text{nom}}$ a $50\,\text{Hz}$ (IEC 61000-4-30 Clase A). |
| **HT-04** | **Operativo** | Las tensiones nominales de la escala 10 V son valores eficaces equivalentes a fondos de escala pico. | Se renombró la cabecera a: *Tensión Nominal Eficaz $[V_{\text{rms}}]$ (seno 50 Hz)* ($7.07\,\text{V}_{\text{rms}} \leftrightarrow 10.0\,\text{V}_{\text{peak}}$). |
| **HT-05** | **Incertidumbre Tipo A** | No se especificaba registrar la dispersión de las ventanas. | Se instruye anotar la desviación estándar muestral ($s$) reportada por `acquire_signals.py` (`ch0['std']`). |
| **HT-06** | **Crítico (Hardware / Presets)** | La placa R01 posee **dos presets multivuelta**: `R10` ($5\,\text{k}\Omega$, Gain Adjust) y `R8` ($3.3\,\text{k}\Omega / 5\,\text{k}\Omega$, Zero Offset Adjust). Al estar multiplicados en la condición de balance DC $(R_7+R_8)(R_9+R_{10})$, mover `R10` altera tanto la ganancia de alterna como el reposo. Además, el diagnóstico del 17/10 demostró que sin rework en $R_7/R_9$, `R8` llega al tope mínimo en $\approx 2.533\,\text{V}$ sin alcanzar $1.650\,\text{V}$. | Se incorporó la Sección 4 exclusiva en el protocolo: regla de oro de fijar primero `R10` a mitad de escala y no tocarlo más; centrar con `R8`; contemplar la contingencia de tope en $2.533\,\text{V}$ si no se hizo rework; y sellar ambos presets durante la toma de datos. |
| **HT-07** | **Metrológico / Multiescala** | La versión previa solo tabulaba las escalas de $10\,\text{V}$ y $220\,\text{V}_{\text{rms}}$, omitiendo las escalas de $0.1\,\text{V}$, $1\,\text{V}$ y $100\,\text{V}$. Al implementar el AFE R01 un divisor resistivo con 5 tomas físicas independientes en `J18` y un selector en NUCLEO (`D2, D4, D5, D6, D7`), cada escala posee componentes pasivos propios ($R_1, R_2, R_3, R_{15}$) con tolerancias individuales. | Se expandió el protocolo para abarcar las **cinco (5) escalas físicas**, agregando planillas en blanco individuales (§ 6.1 a § 6.5), mapeo de conexiones por borne y pin selector, y el procedimiento de carga individual en `range_selector_get_calibration()`. |

---

### 2.3. Protocolo del Canal de Corriente (`protocolo-calibracion-canal-corriente.md`)

| ID | Tipo de Hallazgo | Descripción Técnica | Resolución Aplicada |
| :--- | :--- | :--- | :--- |
| **HC-01** | **Crítico (Hardware)** | El cálculo de margen dinámico asumía ganancia de alterna unitaria ($1.0\,\text{V/V}$). En el esquemático de R01, `U11A` posee $R_{F2} = 25\,\text{k}\Omega$ y $R_{G2} = 2\,\text{k}\Omega$, lo que introduce una ganancia no inversora de $13.5\,\text{V/V}$ (ganancia neta AC de $\approx 13.0\,\text{V/V}$). Si la PCB física no fue retrabajada en `U11A` para ganancia unitaria, la señal satura en rieles para cualquier corriente superior a $\approx 8.15\,\text{A}_{\text{rms}}$. | Se incorporó una llamada de advertencia técnica obligatoria en § 2 y § 4: verificar previamente la respuesta de la etapa `U11A` con baja señal antes de inyectar altas corrientes. Se detalló la partición `U11A` (level shifter) + `U11B` (filtro Sallen-Key). |
| **HC-02** | **Hardware** | La impedancia en `J19` se declaraba como $> 100\,\text{k}\Omega$. En realidad, la entrada ve $R_{\text{IN2}} + R_{\text{REF2}} = 1\,\text{k}\Omega + 26\,\text{k}\Omega = 27\,\text{k}\Omega$. | Se corrigió el valor a $27\,\text{k}\Omega$, confirmando que el error de carga sobre la burden interna de $20\,\Omega$ sigue siendo despreciable ($< 0.074\%$). |
| **HC-03** | **Operativo** | Ambigüedad en la medición con el Fluke 435-II al usar el bobinado multiplicador de 10 espiras. | Se detallaron las dos opciones operativas: Opción A (recomendada): abrazar el manojo de 10 espiras con la pinza Fluke para leer directamente $I_{\text{ref}} = 100\,\text{A-vuelta}$; Opción B: abrazar un solo conductor y registrar $I_{\text{ref}} = 10 \times I_{\text{Fluke}}$. |
| **HC-04** | **Metrológico** | Ausencia de formulación explícita de residuales en los criterios de aceptación. | Se incorporó la ecuación de residuales individuales: $r_i = I_{\text{ref}, i} - (m \cdot V_{\text{adc\_ac}, i} + b)$ y el criterio de tolerancia: $\max |r_i| \le 1.00\,\text{A}$ ($1.0\%$ del fondo de escala). |
| **HC-05** | **Firmware** | Instrucciones de activación de flags incompletas en § 7. | Se incorporó el procedimiento para activar `record.flags |= CALIBRATION_RECORD_FLAG_VALIDATED` y `#define CALIBRATION_VALIDATED 1U`. |

---

### 2.4. Protocolo de Desfasaje Angular V-I (`protocolo-calibracion-desfase-angular.md`)

| ID | Tipo de Hallazgo | Descripción Técnica | Resolución Aplicada |
| :--- | :--- | :--- | :--- |
| **HF-01** | **Crítico (Firmware)** | En `firmware/stm32-f446re-power-meter/Core/Src/main.c:355`, el parámetro `CURRENT_CHANNEL_DELAY_US` está descartado mediante `(void)CURRENT_CHANNEL_DELAY_US;`. No existe un bloque de interpolación temporal en `signal_processor.c`. Modificar el `#define` no produce efecto físico sobre el cálculo de potencia. | Se documentó explícitamente en el protocolo que la calibración en banco determinará el retardo físico $\Delta t_{\text{AFE}}$, pero antes de activar `PHASE_CALIBRATED = 1U` se deberá implementar el filtro de retardo fraccionario (interpolación lineal o sinc) en el DSP. |
| **HF-02** | **Físico / Metrológico** | La fundamentación física atribuía el desfasaje únicamente a los filtros MCP6022 y al TC, omitiendo el lazo optoacoplado IL300 + OP77 del canal de tensión. | Se describió la asimetría completa: el canal de tensión sufre un atraso de fase (retardo de grupo) por el IL300 y el filtro Sallen-Key, mientras que la pinza SCT013-100 introduce un adelanto de fase ($+1.5^\circ \dots +2.5^\circ$), sumándose algebraicamente los efectos. |
| **HF-03** | **Seguridad Eléctrica** | Riesgo de cortocircuito a tierra a través de las masas de osciloscopio. | Se incorporó advertencia crítica: todas las masas de osciloscopio deben conectarse estrictamente a `GND2` (Morpho GND / dominio secundario aislado), nunca a `GND1`. |
| **HF-04** | **Operativo (SNR)** | En cargas de banco de 500W-1000W a 220V, la corriente es de sólo $2.3 \dots 4.5\,\text{A}$, produciendo amplitudes de apenas $23 \dots 45\,\text{mV}_{\text{rms}}$ en la pinza de 100A, con alto jitter en el cruce por cero. | Se prescribió el arrollamiento de 10 espiras para el ensayo de fase en banco, elevando la señal a $23 \dots 45\,\text{A-vuelta}$ ($0.23 \dots 0.45\,\text{V}_{\text{rms}}$, $> 1500$ cuentas ADC pico a pico) para un ajuste senoidal óptimo. |
| **HF-05** | **Procedimiento y Planilla** | Ausencia del paso a paso para carga inductiva ($\text{FP} \approx 0.5$) y planilla sin columnas para $\text{FP}_{\text{fw}}$, $\phi_{\text{fw}}$, $Q_1$, $V_{\text{RMS}}$, $I_{\text{RMS}}$ ni separación en etapas. | Se redactó la Sección 2.2 con el procedimiento para carga inductiva, y se reestructuró la planilla en dos etapas: Etapa A (Línea Base Sin Compensación para caracterizar $\Delta t$) y Etapa B (Validación con Compensación activa para verificar $|e_P| \le 1\%$). |

---

## 3. Estado de los Documentos del Repositorio

Tras la aplicación de las correcciones, los tres protocolos quedan versionados en `docs/calibration/` en estado **LISTO PARA LABORATORIO**, constituyendo documentación técnica blindada y reproducible para el equipo docente de la cátedra Medidas Electrónicas I.
