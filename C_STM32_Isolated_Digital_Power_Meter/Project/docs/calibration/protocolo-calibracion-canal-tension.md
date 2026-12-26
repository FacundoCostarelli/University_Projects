# Protocolo y Guía Operativa de Calibración: Canal de Tensión Multiescala (AFE R01)

- **Documento:** `docs/calibration/protocolo-calibracion-canal-tension.md`
- **Proyecto:** Medidor de Potencia y Calidad de Energía Monofásico — Grupo 5 (R4053)
- **Cátedra:** Medidas Electrónicas I — Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN FRBA)
- **Fecha:** 2026-10-21 (Actualizado: Cobertura completa de las 5 escalas físicas del instrumento)
- **Hardware Bajo Ensayo:** PCB AFE R01 (`hardware/IL300_Isolated_AFE/R01/`) acoplada a NUCLEO-F446RE (PA0 / ADC1_IN0)
- **Estado:** **PROTOCOLO DE ENSAYO Y PLANILLA DE BANCO (LISTO PARA EJECUCIÓN EN LABORATORIO)**

---

## 1. Objetivo y Alcance

Este documento establece el procedimiento técnico normalizado, las condiciones de seguridad eléctrica y las planillas de registro en blanco para llevar a cabo la calibración física completa del canal de tensión del medidor de potencia frente al instrumento patrón **Fluke 435 Series II** en el laboratorio de Medidas Electrónicas I.

Dado que el hardware AFE R01 implementa un divisor resistivo pasivo con tomas independientes en la bornera `J18` y un selector de escala conmutado por hardware (`D2, D4, D5, D6, D7`), **la calibración debe realizarse sobre las cinco (5) escalas físicas**:

1. **Escala 0.1 V ($100\,\text{mV}_{\text{peak}}$):** Entrada directa a la etapa activa sin atenuador pasivo (`Vin_0.1V` en `J18.6`, pin `D2`). Calibra la ganancia y linealidad intrínseca del lazo optoacoplado IL300 + OP77 + MCP6022.
2. **Escala 1 V ($1.0\,\text{V}_{\text{peak}}$):** Atenuador $10:1$ con $R_1 = 90\,\text{k}\Omega$ y $R_4 = 10\,\text{k}\Omega$ (`Vin_1V` en `J18.5`, pin `D4`).
3. **Escala 10 V ($10.0\,\text{V}_{\text{peak}}$):** Atenuador $100:1$ con $R_2 = 900\,\text{k}\Omega$ y $R_4 = 10\,\text{k}\Omega$ (`Vin_10V` en `J18.4`, pin `D5`).
4. **Escala 100 V ($100.0\,\text{V}_{\text{peak}}$):** Atenuador $1000:1$ con $R_3 = 9\,\text{M}\Omega$ y $R_4 = 10\,\text{k}\Omega$ (`Vin_100V` en `J18.3`, pin `D6`).
5. **Escala 220 Vrms ($400.0\,\text{V}_{\text{peak}}$ / $240\,\text{V}_{\text{rms}}$):** Atenuador $3001:1$ con resistor de potencia de alta tensión $R_{15} = 30\,\text{M}\Omega$ y $R_4 = 10\,\text{k}\Omega$ (`Vin_220Vrms` en `J18.2`, pin `D7`).

El ensayo tiene por fin:
- Coordinar y fijar los dos potenciómetros multivuelta de la placa (**`R10` - Gain Adjust** y **`R8` - Zero Offset Adjust**) antes de la toma de datos.
- Determinar experimentalmente para cada una de las 5 escalas el par de coeficientes empíricos (`gain` y `offset`) para su carga en `range_selector.c`.
- Evaluar la linealidad individual ($R^2 \ge 0.9995$), el error relativo por punto ($|e_{\text{rel}}| \le 0.50\%$) y la ausencia de recorte (*clipping*).
- Proveer la evidencia metrológica requerida para habilitar el flag `CALIBRATION_RECORD_FLAG_VALIDATED` en el firmware.

> [!NOTE]
> **Actualización del 24/10/2026 ([plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md)).** Los coeficientes ya no se cargan en `range_selector.c`, que conserva la nominal como respaldo, sino en el JSON del registro de calibración, escala por escala (§8.1). La validación también es por escala: `CALIBRATION_RECORD_FLAG_VALIDATED` desapareció y la reemplaza el campo `validado` de cada escala, que el firmware lleva a `voltage_validated_mask`. Las dos menciones de arriba quedan como antecedente.

---

## 2. Instrumental y Recursos Requeridos

| Equipo / Elemento | Modelo / Característica | Función en el Ensayo |
| :--- | :--- | :--- |
| **Instrumento Patrón** | **Fluke 435 Series II** (Incertidumbre nominal fabricante: $\pm 0.1\%$ de $V_{\text{nom}}$ a $50\,\text{Hz}$, IEC 61000-4-30 Clase A). | Medición trazable de referencia de tensión RMS ($V_{\text{ref}}$) y frecuencia ($f$). |
| **Generador de Baja Tensión Aislado** | Generador de funciones con salida flotante / calibrador AC (0.01 V a 10 V RMS). | Inyección precisa para las escalas de $0.1\,\text{V}$, $1\,\text{V}$ y $10\,\text{V}$. |
| **Fuente de Media y Alta Tensión Aislada** | Transformador separador de relación 1:1 ($220\,\text{V} / 220\,\text{V}$) con variac previo y fusible rápido de $200\,\text{mA}$. | Inyección senoidal pura para las escalas de $100\,\text{V}$ y $220\,\text{V}_{\text{rms}}$. |
| **Multímetro Digital de Banco** | Multímetro de 6½ dígitos (Keysight 34461A / Fluke 8846A o similar). | Verificación previa de tensiones de alimentación y aislación galvánica. |
| **Osciloscopio Digital** | Osciloscopio de 2 canales con puntas atenuadoras $10\times$ (Masa conectada exclusivamente a `GND2`). | Monitoreo visual de la forma de onda en la salida `Vout_ADC_0` (`PA0` / `J15.1`) para descarte visual de clipping. *(Nota: en la PCB R01, `TP1` pertenece al canal de corriente; no usar `TP1` para tensión).* |
| **Plataforma STM32** | Placa NUCLEO-F446RE conectada a PC por cable USB. | Adquisición a $10\,\text{kS/s}$ y telemetría por USART2 a 921600 baud. |
| **Software de Adquisición** | Script [`software/acquire_signals.py`](../../software/acquire_signals.py). | Registro continuo de muestras crudas y cálculo de métricas de dispersión. |

---

## 3. Normas de Seguridad Eléctrica y Criterios de Aborto

> [!CAUTION]
> **REGLAS CRÍTICAS DE SEGURIDAD EN EL BANCO DE ENSAYO:**
> 1. **Prohibición de Conexión Directa a Red:** Queda terminantemente prohibido conectar la bornera `J18` directamente a un tomacorriente de la red de $220\,\text{V}$ sin transformador separador de aislamiento galvánico de clase II y fusible de protección rápido de $200\,\text{mA}$.
> 2. **Aislamiento de Masas:** Antes de encender la fuente de señal, comprobar con multímetro en escala de resistencia ($> 100\,\text{M}\Omega$) que la masa primaria `GND1` (Borne 1 de `J18`) esté totalmente desvinculada de la masa secundaria `GND2`, de la masa de la NUCLEO y de la tierra de protección de la PC. Todas las masas de instrumentos de medición (osciloscopio, analizador lógico) deben ir al dominio secundario `GND2`.
> 3. **Conexión Coordinada de Entrada y Selector:** Antes de energizar cada escala, **verificar que el borne de inyección en `J18` coincida estrictamente con el pin del selector en la NUCLEO**. Nunca inyectar alta tensión (ej. 220 V) en los bornes de baja tensión (`Vin_0.1V` o `Vin_1V`).
> 4. **Criterios de Aborto Inmediato:** Desconectar la alimentación si ocurre cualquiera de las siguientes condiciones:
>    * Calentamiento perceptible al tacto en resistores divisores ($R_{15}, R_3, R_2, R_1$), operacionales OP77 o convertidor MORNSUN.
>    * Detección de tensión continua anormal ($|V_{\text{DC}} - 1.65\,\text{V}| > 0.95\,\text{V}$) en la salida del MCP6022 `Vout_ADC_0` (`PA0` / `J15.1`).
>    * Disparo del varistor de protección `RV1` o actuación del fusible primario.

---

## 4. Gestión y Calibración de los Presets Analógicos de la Placa R01

La placa R01 dispone de **dos potenciómetros multivuelta Bourns 3296W** (25 vueltas) en el canal de tensión:
1. **`R10` (Gain Adjust, $5\,\text{k}\Omega$):** En serie con $R_9 = 7.5\,\text{k}\Omega$ en el receptor óptico $U_4$. Fija la ganancia analógica del lazo óptico ($V_{\text{TP3}} / I_{PD2(U3)}$).
2. **`R8` (Zero Offset Adjust, $3.3\,\text{k}\Omega$ / $5\,\text{k}\Omega$):** En serie con $R_7 = 4.7\,\text{k}\Omega$ en el lazo de polarización de $U_2$. Fija la corriente DC primaria.

La condición de balance en reposo ($V_{\text{TP3}} = 0\,\text{V} \implies V_{\text{PA0}} = 1.650\,\text{V}$) está gobernada por:
$$(R_7 + R_8)(R_9 + R_{10}) = \frac{K_3(U_5)}{K_3(U_3)} \cdot R_6 \cdot R_{12}$$

> [!WARNING]
> **REGLA DE ORO DE AJUSTE:** Dado que **ambos presets multiplican sus valores**, mover `R10` altera tanto la ganancia de alterna como el punto de reposo continuo. Por lo tanto, **`R10` debe ajustarse primero y luego dejarse bloqueado**, realizándose el centrado fino exclusivamente con `R8`. Una vez calibrados, ambos presets quedan inmutables para las cinco escalas.

> [!IMPORTANT]
> **Actualización del 24/10/2026: `R7` pasó de 4,7 kΩ a 5,6 kΩ** (rework de Enzo, P2 del [plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md#d2-reglas-de-validez-calibration_record_check_limits)).
> - Con la fórmula de arriba, subir `R7` **baja** `PA0`. Tomando la medición del 17/10 (2,533 V en el tope), el reposo mínimo predicho queda entre 1,52 y 1,71 V según el valor real de `R8` (3k3 en la BOM, 5k en el diagnóstico). Es una predicción: la mide M2 (tarea 8 del plan).
> - **La regla de oro de `R10` a mitad de recorrido no cierra con este rework:** con `R10` a mitad, `(R9 + R10)` baja a 0,8 veces el valor del tope y `PA0` volvería a saturar. El cero sólo se alcanza con `R10` cerca del tope que baja `PA0`. Como `R10` también fija la ganancia, M2 mide además la ganancia con el generador antes del banco.
> - **Meta de centrado:** |V_reposo − 1,65 V| ≤ 82,5 mV (±5 %), para no perder excursión. **Límite de aceptación** del registro: 1,65 V ± 0,2475 V (±15 %); fuera de él, el generador del registro rechaza los coeficientes.

---

## 5. Procedimiento Operativo Paso a Paso

```mermaid
flowchart TD
    PASO1["Paso 1: Verificación de Aislamiento y Alimentación\n(GND1 vs GND2 > 100 MΩ; MORNSUN ±15V; AMS1117 3.3V)"] --> PASO2
    PASO2["Paso 2: Ajuste de Presets R10 y R8 en Reposo\n(Entrada J18 a GND1 -> Fijar R10 -> Ajustar R8 -> Bloquear Presets)"] --> PASO3
    PASO3["Paso 3: Calibración Secuencial de las 5 Escalas\n[0.1V -> 1V -> 10V -> 100V -> 220Vrms]"] --> PASO4
    PASO4["Paso 4: Inyección por Puntos a 50 Hz\n(0%, 25%, 50%, 75%, 100% de cada rango)"] --> PASO5
    PASO5["Paso 5: Captura con acquire_signals.py y Registro en Planillas\n(Registrar V_ref, V_adc, V_fw, códigos mín/máx, s)"] --> PASO6
    PASO6["Paso 6: Ajuste de Regresión y carga en el JSON del registro\n(Calcular ganancia m_i y offset_i = -m_i * V_reposo para cada escala)"]
```

> El Paso 6 decía «Carga en `range_selector.c`»; desde el 24/10/2026 la carga es en el JSON del registro de calibración (§8.1).

### Paso 1: Verificación de Aislamiento y Tensiones de Alimentación
1. Con la fuente de $24\,\text{V}_{\text{dc}}$ del AFE encendida, medir con multímetro:
   - Salida del MORNSUN referida a `GND1`: $+15.0\,\text{V} \pm 0.5\,\text{V}$ y $-15.0\,\text{V} \pm 0.5\,\text{V}$.
   - Regulador `U10` (AMS1117) referido a `GND2`: $+3.30\,\text{V} \pm 0.05\,\text{V}$.

### Paso 2: Procedimiento de Ajuste de los Presets R10 y R8 (Obligatorio)
1. Colocar un puente de cortocircuito entre el Borne de entrada utilizado y el Borne 1 (`GND1`) de `J18`.
2. **Ajuste de Ganancia Analógica (`R10`):**
   - Dejar `R10` fijado en su posición predeterminada de laboratorio (típicamente a mitad de recorrido, $\approx 2.5\,\text{k}\Omega$).
   - **Una vez fijado `R10`, NO volver a moverlo durante toda la calibración de las 5 escalas.**
3. **Ajuste de Cero Analógico (`R8`):**
   - Medir con multímetro o script en el nodo `Vout_ADC_0` (pin `PA0` de NUCLEO o `J15.1`):
     ```bash
     python software/acquire_signals.py --port COM6 --seconds 3 --waveform dc --tag reposo_v_cero
     ```
   - Girar con destornillador perillero el trimpot **`R8`** buscando que la lectura mida:
     $$V_{\text{PA0}} = +1.650\,\text{V} \pm 0.010\,\text{V} \quad (2048 \pm 12\text{ cuentas LSB})$$
4. **Contingencia por el Límite de Hardware de R01:**
   - Si la placa R01 bajo ensayo **no tiene la resistencia en paralelo soldada sobre $R_7$ o $R_9$** ([`docs/audits/2026-10-17-diagnostico-offset-level-shifter-r01.md`](../audits/2026-10-17-diagnostico-offset-level-shifter-r01.md)), el cursor de `R8` llegará al tope mínimo en $\approx \mathbf{2.533\,\text{V}}$ ($3143\text{ LSB}$).
   - En tal caso, dejarlo en su tope mínimo, anotar en todas las planillas $V_{\text{reposo}} \approx 2.533\,\text{V}$, y verificar que en los puntos de $100\%$ la señal no recorte contra $3.30\,\text{V}$.
   - **Supersedido el 24/10/2026:** con `R7` = 5,6 kΩ esta contingencia ya no aplica (§4). Un reposo de 2,533 V quedaría además fuera del límite de aceptación del registro (1,65 V ± 0,2475 V). Si M2 midiera un reposo fuera de ese límite, no se cargan coeficientes de tensión y se revisa el plan.
   - El punto de medición `J15.1` está en duda: en la netlist del 05/09, `J15.1` es `Vcc_3`. Hasta confirmarlo, medir en el pin `A0` de la NUCLEO. El pin de `J15` se determina con el multímetro en continuidad hasta la salida del canal de tensión, con el AFE sin alimentación (24/10/2026).
5. **Bloqueo:** Retirar el cortocircuito de `J18`. Ambos presets quedan inmutables.

### Paso 3: Mapeo de Conexiones por Escala
| Escala | Borne Vivo en `J18` | Retorno `J18` | Pin Selector NUCLEO | Resistor Serie AFE | Tensión Pico Máx. | Tensión Eficaz Nominal Máx. |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **0.1 V** | Borne 6 (`Vin_0.1V`) | Borne 1 (`GND1`) | **`D2`** (`PA10`) a `GND` | Directo ($0\,\Omega$) | $100\,\text{mV}_{\text{peak}}$ | $70.7\,\text{mV}_{\text{rms}}$ |
| **1 V** | Borne 5 (`Vin_1V`) | Borne 1 (`GND1`) | **`D4`** (`PB5`) a `GND` | $R_1 = 90\,\text{k}\Omega$ | $1.00\,\text{V}_{\text{peak}}$ | $0.707\,\text{V}_{\text{rms}}$ |
| **10 V** | Borne 4 (`Vin_10V`) | Borne 1 (`GND1`) | **`D5`** (`PB4`) a `GND` | $R_2 = 900\,\text{k}\Omega$ | $10.0\,\text{V}_{\text{peak}}$ | $7.071\,\text{V}_{\text{rms}}$ |
| **100 V** | Borne 3 (`Vin_100V`) | Borne 1 (`GND1`) | **`D6`** (`PB10`) a `GND` | $R_3 = 9\,\text{M}\Omega$ | $100.0\,\text{V}_{\text{peak}}$ | $70.71\,\text{V}_{\text{rms}}$ |
| **220 Vrms** | Borne 2 (`Vin_220Vrms`) | Borne 1 (`GND1`) | **`D7`** (`PA8`) a `GND` | $R_{15} = 30\,\text{M}\Omega$ | $400.0\,\text{V}_{\text{peak}}$ | $240.0\,\text{V}_{\text{rms}}$ |

---

## 6. Planillas de Calibración en Blanco para las 5 Escalas

- **Instrumento Patrón:** Fluke 435 Series II | **Frecuencia:** `50.00 Hz`
- **Posición R10:** `[ ] Fijo a mitad de recorrido (~2.5k)  [ ] Otra: ________`
- **Tensión de reposo ($V_{\text{reposo}}$):** `________ V` | **Temperatura:** `____ °C`
- **Operador / Responsable:** `___________________________` | **Fecha:** `____/____/2026`

---

### 6.1. Planilla — Escala 0.1 V (Entrada Directa, Pin D2 a GND, Borne J18.6)
| Punto | Tensión Nominal Eficaz | $V_{\text{ref}}$ Fluke $[\text{mV}_{\text{rms}}]$ | Cuentas Mín (LSB) | Cuentas Máx (LSB) | $V_{\text{adc\_ac}}$ $[\text{mV}_{\text{rms}}]$ | $V_{\text{firmware}}$ $[\text{mV}_{\text{rms}}]$ | Desv. $s$ $[\text{mV}]$ | Error Abs. $[\text{mV}]$ | Error Rel. $[\%]$ | Clipping / Obs. |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **P0 (0%)** | $0.0\,\text{mV}_{\text{rms}}$ | | | | | | | | — | Piso de ruido |
| **P1 (25%)** | $17.7\,\text{mV}_{\text{rms}}$ | | | | | | | | | |
| **P2 (50%)** | $35.4\,\text{mV}_{\text{rms}}$ | | | | | | | | | |
| **P3 (75%)** | $53.0\,\text{mV}_{\text{rms}}$ | | | | | | | | | |
| **P4 (100%)**| $70.7\,\text{mV}_{\text{rms}}$ | | | | | | | | | |

---

### 6.2. Planilla — Escala 1 V (Divisor 10:1 con R1, Pin D4 a GND, Borne J18.5)
| Punto | Tensión Nominal Eficaz | $V_{\text{ref}}$ Fluke $[\text{V}_{\text{rms}}]$ | Cuentas Mín (LSB) | Cuentas Máx (LSB) | $V_{\text{adc\_ac}}$ $[\text{V}_{\text{rms}}]$ | $V_{\text{firmware}}$ $[\text{V}_{\text{rms}}]$ | Desv. $s$ $[\text{mV}]$ | Error Abs. $[\text{mV}]$ | Error Rel. $[\%]$ | Clipping / Obs. |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **P0 (0%)** | $0.00\,\text{V}_{\text{rms}}$ | | | | | | | | — | Piso de ruido |
| **P1 (25%)** | $0.177\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P2 (50%)** | $0.354\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P3 (75%)** | $0.530\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P4 (100%)**| $0.707\,\text{V}_{\text{rms}}$ | | | | | | | | | |

---

### 6.3. Planilla — Escala 10 V (Divisor 100:1 con R2, Pin D5 a GND, Borne J18.4)
| Punto | Tensión Nominal Eficaz | $V_{\text{ref}}$ Fluke $[\text{V}_{\text{rms}}]$ | Cuentas Mín (LSB) | Cuentas Máx (LSB) | $V_{\text{adc\_ac}}$ $[\text{V}_{\text{rms}}]$ | $V_{\text{firmware}}$ $[\text{V}_{\text{rms}}]$ | Desv. $s$ $[\text{mV}]$ | Error Abs. $[\text{V}]$ | Error Rel. $[\%]$ | Clipping / Obs. |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **P0 (0%)** | $0.00\,\text{V}_{\text{rms}}$ | | | | | | | | — | Piso de ruido |
| **P1 (25%)** | $1.75\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P2 (50%)** | $3.50\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P3 (75%)** | $5.25\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P4 (100%)**| $7.07\,\text{V}_{\text{rms}}$ | | | | | | | | | |

---

### 6.4. Planilla — Escala 100 V (Divisor 1000:1 con R3, Pin D6 a GND, Borne J18.3)
| Punto | Tensión Nominal Eficaz | $V_{\text{ref}}$ Fluke $[\text{V}_{\text{rms}}]$ | Cuentas Mín (LSB) | Cuentas Máx (LSB) | $V_{\text{adc\_ac}}$ $[\text{V}_{\text{rms}}]$ | $V_{\text{firmware}}$ $[\text{V}_{\text{rms}}]$ | Desv. $s$ $[\text{V}]$ | Error Abs. $[\text{V}]$ | Error Rel. $[\%]$ | Clipping / Obs. |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **P0 (0%)** | $0.0\,\text{V}_{\text{rms}}$ | | | | | | | | — | Piso de ruido |
| **P1 (25%)** | $17.5\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P2 (50%)** | $35.0\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P3 (75%)** | $52.5\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P4 (100%)**| $70.7\,\text{V}_{\text{rms}}$ | | | | | | | | | |

---

### 6.5. Planilla — Escala 220 Vrms (Divisor 3001:1 con R15, Pin D7 a GND, Borne J18.2)
| Punto | Tensión Nominal Eficaz | $V_{\text{ref}}$ Fluke $[\text{V}_{\text{rms}}]$ | Cuentas Mín (LSB) | Cuentas Máx (LSB) | $V_{\text{adc\_ac}}$ $[\text{V}_{\text{rms}}]$ | $V_{\text{firmware}}$ $[\text{V}_{\text{rms}}]$ | Desv. $s$ $[\text{V}]$ | Error Abs. $[\text{V}]$ | Error Rel. $[\%]$ | Clipping / Obs. |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **P0 (0%)** | $0.0\,\text{V}_{\text{rms}}$ | | | | | | | | — | Piso de ruido |
| **P1 (25%)** | $60.0\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P2 (50%)** | $120.0\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P3 (75%)** | $180.0\,\text{V}_{\text{rms}}$ | | | | | | | | | |
| **P4 (100%)**| $240.0\,\text{V}_{\text{rms}}$ | | | | | | | | | |

---

## 7. Ecuaciones de Ajuste y Criterios de Aceptación por Escala

Para cada una de las 5 escalas ($k \in \{0\text{V}1, 1\text{V}, 10\text{V}, 100\text{V}, 220\text{V}_{\text{rms}}\}$):

1. **Ajuste de Regresión Lineal:**
   Con los pares $(x_i, y_i) = (V_{\text{adc\_ac}, i},\; V_{\text{ref}, i})$ de los puntos con señal $P1 \dots P4$:
   $$m_k = \frac{\sum_{i=1}^n (x_i - \bar{x})(y_i - \bar{y})}{\sum_{i=1}^n (x_i - \bar{x})^2} \quad \left[\frac{\text{V}_{\text{in}}}{\text{V}_{\text{ADC}}}\right]$$
   $$b_k = \bar{y} - m_k \cdot \bar{x} \quad [\text{V}]$$
   $$R_k^2 = \frac{\left[\sum (x_i - \bar{x})(y_i - \bar{y})\right]^2}{\sum (x_i - \bar{x})^2 \cdot \sum (y_i - \bar{y})^2}$$

2. **Offset de Traslación para Firmware:**
   $$\text{offset}_k = -m_k \cdot V_{\text{reposo}} \quad [\text{V}]$$

3. **Criterios de Aceptación Cuantitativos:**
   - **Linealidad:** $R_k^2 \ge 0.9995$ en todas las escalas.
   - **Error Relativo Máximo:** $|e_{\text{rel}}| \le 0.50\%$ en los puntos $P1 \dots P4$.
   - **Margen de No Saturación:** En $P4$ ($100\%$), cuentas mínimas $> 100\text{ LSB}$ y máximas $< 4000\text{ LSB}$.
   - **Conformidad con Clase 0.5:** $|e| + U_{95\%} \le 0.50\%$.

---

## 8. Procedimiento de Incorporación al Firmware

### 8.1. Vigente desde el 24/10/2026: registro de calibración por rango

El procedimiento de banco de las secciones 4 a 7 no cambia. Lo que cambia es cómo llegan los coeficientes al firmware ([plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md), D5 y D7):

1. **Contrato de los coeficientes.** Se aplican a cada muestra, antes del RMS, sobre la tensión del pin: $V = m_k \cdot v_{\text{pin}} + \text{offset}_k$, con $v_{\text{pin}} = \text{código} \cdot 3{,}3 / 4095$. `gain` va en V/V y `offset` en V; nunca en cuentas. **El firmware usa siempre 3,3 V** para pasar de cuentas a volts, aunque la referencia real del ADC sea otra: $m_k$ y $V_{\text{reposo}}$ se calculan con 3,3 V, y el error de la referencia queda absorbido en la ganancia. `reference_voltage` del JSON es un dato de trazabilidad (la referencia medida al calibrar): no entra en la cuenta.
2. **Qué se carga.** Para cada escala que pasó los criterios de §7: `gain = m_k`, `offset = −m_k · V_reposo` y `validado = true`. $b_k$ no se carga: es una métrica de calidad del ajuste (HT-02). Cada escala se valida por separado; la de 0,1 V puede quedar validada aunque la de 1 V no, y viceversa.
3. **Dónde.** En la sección `tension.<escala>` (`0V1`, `1V`, `10V`, `100V`, `220V`) de un JSON en `docs/calibration/datos/`, con `docs/calibration/voltage-channel-calibration-report.md` en la lista `informe`. El mismo JSON lleva también la corriente y la fase, así que `informe` es una lista con todos los informes que respaldan los slots validados. El formato está en [`datos/README.md`](datos/README.md).
4. **Generar, compilar y grabar:**
   ```bash
   python tools/generate_calibration_data.py docs/calibration/datos/<archivo>.json --salida firmware/stm32-f446re-power-meter/Core/Src/calibration_data.c
   python tools/build_firmware.py --build
   python tools/build_firmware.py --flash
   ```
   El generador rechaza el JSON si una ganancia validada se aleja más de ±10 % de la nominal (`V_FS/1,65`), si el reposo implícito $-\text{offset}/\text{gain}$ cae fuera de 1,65 V ± 0,2475 V o si el informe no existe.
5. **Verificación en la pantalla.** `CAL:OK` tiene que aparecer **sólo** en las escalas validadas, y únicamente si el sensor de corriente también lo está: el bit 3 exige las dos cosas. En las demás escalas, `CAL:PEND`.

El paso de `#define CALIBRATION_VALIDATED 1U` de §8.2 queda **supersedido**: la validación es por escala y la decide el registro. Con el `#define` en 1, el bit se apagaría también en escalas que nunca pasaron por el banco.

### 8.2. Procedimiento anterior (supersedido el 24/10/2026)

Se conserva como antecedente. **No seguirlo:** choca con la calibración nominal de `range_selector.c`, que es el respaldo de la tabla por rango, y con la decisión de decidir `CALIBRATION_IDENTITY` por rango.

Una vez completadas las planillas con los datos reales medidos en el laboratorio para las 5 escalas, actualizar la función `range_selector_get_calibration()` en [`range_selector.c`](../../firmware/stm32-f446re-power-meter/Core/Src/range_selector.c) con los pares $(m_k, \text{offset}_k)$ medidos:

```c
void range_selector_get_calibration(VoltageRangeId range_id,
                                    Calibration *calibration)
{
  if (calibration == NULL)
  {
    return;
  }

  switch (range_id)
  {
    case VOLTAGE_RANGE_0V1:
      calibration->gain = <m_0V1>f;
      calibration->offset = <offset_0V1>f;
      break;
    case VOLTAGE_RANGE_1V:
      calibration->gain = <m_1V>f;
      calibration->offset = <offset_1V>f;
      break;
    case VOLTAGE_RANGE_10V:
      calibration->gain = <m_10V>f;
      calibration->offset = <offset_10V>f;
      break;
    case VOLTAGE_RANGE_100V:
      calibration->gain = <m_100V>f;
      calibration->offset = <offset_100V>f;
      break;
    case VOLTAGE_RANGE_220VRMS:
      calibration->gain = <m_220V>f;
      calibration->offset = <offset_220V>f;
      break;
    default:
      calibration->gain = <m_10V>f;
      calibration->offset = <offset_10V>f;
      break;
  }
}
```

Tras la verificación global del conjunto con corriente y desfase angular, activar en `main.c` (supersedido, ver §8.1):
```c
#define CALIBRATION_VALIDATED  1U
```
