# Protocolo Operativo: Caracterización y Calibración del Desfasaje Angular V-I

- **Documento:** `docs/calibration/protocolo-calibracion-desfase-angular.md`
- **Proyecto:** Medidor de Potencia y Calidad de Energía Monofásico — Grupo 5 (R4053)
- **Cátedra:** Medidas Electrónicas I — Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN FRBA)
- **Fecha:** 2026-10-21 (Actualizado tras auditoría crítica)
- **Hardware:** PCB AFE R01 + SCT013-100 + NUCLEO-F446RE
- **Estado:** **PROTOCOLO DE ENSAYO Y PLANILLA DE BANCO (LISTO PARA LABORATORIO)**

---

## 1. Objetivo y Fundamento Metrológico

La medición de potencia activa ($P$), reactiva fundamental ($Q_1$) y factor de potencia ($\text{FP}$) según la norma IEEE 1459 depende críticamente de la coherencia angular y temporal entre las muestras de tensión y corriente:

$$P = \frac{1}{N}\sum_{n=0}^{N-1} v_{\text{phys}}[n] \cdot i_{\text{phys}}[n] = V_{\text{RMS}} \cdot I_{\text{RMS}} \cdot \cos(\varphi)$$

Un desfasaje espurio no compensado entre canales ($\Delta\theta = \theta_I - \theta_V$) introduce un error relativo sistemático en la potencia activa de:

$$e_P \approx -\tan(\varphi) \cdot \Delta\theta$$

Para una carga inductiva con factor de potencia $\text{FP} = 0.5$ ($\varphi = 60^\circ$), $\tan(60^\circ) = \sqrt{3} \approx 1.732$. Un error angular no compensado de tan solo $0.5^\circ$ ($8.7\,\text{mrad}$, equivalente a $27.8\,\mu\text{s}$ a $50\,\text{Hz}$) introduce un error relativo de **$-1.51\%$** en la medición de potencia activa.

### Fuentes Físicas del Desfasaje en el Instrumento:
1. **Conversores ADC del STM32:** En modo Dual Regular Simultáneo (`ADC_DUALMODE_REGSIMULT`), el skew de apertura entre ADC1 y ADC2 es menor a **$30\,\text{ns}$** ($< 0.0005^\circ$ a $50\,\text{Hz}$), por lo que la contribución del microcontrolador es **despreciable** (comprobado en `docs/validation/adc-simultaneous-acquisition-report.md`).
2. **Canal de Tensión (Lazo Optoacoplado IL300 + OP77):** El lazo lineal IL300 con sus amplificadores OP77 de compensación ($C_1 = 20\,\text{pF}, C_2 = 220\,\text{pF}$) y el filtro Sallen-Key introducen un retardo de grupo acumulado (**atraso de fase**, $\Delta t_V > 0$).
3. **Canal de Corriente (Transformador SCT013-100):** La corriente de magnetización y reactancia de dispersión del núcleo de ferrita de la pinza introducen un **adelanto angular típico** de $+1.5^\circ \dots +2.5^\circ$ a $50\,\text{Hz}$ ($\Delta t_I < 0$, $\approx -80 \dots -140\,\mu\text{s}$).
4. **Efecto Neto Acumulado:** Al atrasarse la tensión y adelantarse la corriente, los retardos se **suman algebraicamente**, pudiendo alcanzar un desfasaje relativo total de $+2.0^\circ \dots +3.5^\circ$ ($110 \dots 195\,\mu\text{s}$). A $\text{FP} = 0.5$, esto provocaría un error no admisible superior al $-6\%$ si no se compensa.

---

## 2. Montaje y Procedimiento Experimental

```mermaid
flowchart TD
    GEN["Fuente CA / Variac Aislado (50 Hz)\n(Tensión e inyección simultáneas)"]
    CARGA["Banco de Carga Calibrado\n[1] Resistiva Pura (FP = 1.000)\n[2] Reactiva Inductiva (FP ≈ 0.5)"]
    FLUKE["Patrón Fluke 435-II\n(Medición trazable de V, I, P, Q1, FP, ángulo)"]
    AFE["Front-End AFE R01\n(J18 Tensión + J19 SCT013-100)"]
    MCU["NUCLEO-F446RE\n(PA0 = V, PA1 = I @ 10 kS/s)"]
    OSC["Osciloscopio Digital\n(CH1 en PA0, CH2 en PA1, Masas a GND2)"]

    GEN --> CARGA
    CARGA --> FLUKE
    CARGA --> AFE
    AFE --> MCU
    AFE --> OSC
```

> [!CAUTION]
> **SEGURIDAD ELÉCTRICA EN PUNTAS DE OSCILOSCOPIO:**
> Las masas de ambos canales del osciloscopio están unidas internamente a la tierra de protección (PE). **Todas las masas de prueba del osciloscopio deben conectarse estrictamente a `GND2` (Morpho GND / dominio secundario de baja tensión)**. Queda prohibido conectar un cocodrilo de masa a `GND1` (Borne 1 de `J18`), ya que se destruiría el aislamiento del AFE y se causaría un cortocircuito a tierra.

### 2.1. Caracterización de Línea Base con Carga Resistiva Pura ($FP = 1.000$)
1. **Configuración de Carga y Espiras:**
   - Conectar un banco de calefactores o lámparas resistivas de $500\,\text{W} \dots 1000\,\text{W}$ a la salida aislada de $220\,\text{V}$.
   - Para maximizar la relación señal/ruido en la pinza `SCT013-100`, **arrollar 10 espiras** del conductor de fase a través de la ventana de la pinza, logrando una corriente equivalente de $25 \dots 45\,\text{A-vuelta}$ ($> 1500\text{ cuentas ADC}_{\text{pp}}$).
2. **Verificación en Fluke 435-II:**
   - Constatar que el patrón reporte $\text{FP} = 1.000 \pm 0.002$, $\theta_{\text{ref}} = 0.0^\circ \pm 0.1^\circ$ y $Q_1 \approx 0\,\text{var}$.
3. **Adquisición de Retardo Diferencial:**
   - Ejecutar la captura con el script de análisis senoidal:
     ```bash
     python software/acquire_signals.py --port COM6 --seconds 5 --waveform sine --tag calibracion_fase_base_fp1
     ```
   - Medir en el osciloscopio el intervalo de tiempo $\Delta t_{\text{scope}}$ entre el cruce por cero ascendente de tensión (`PA0`) y corriente (`PA1`).
   - Contrastar con el parámetro `skew_us` calculado por `acquire_signals.py`.
   - Realizar 5 capturas consecutivas y computar el retardo medio $\overline{\Delta t}$ y su desviación estándar $\sigma(\Delta t)$.
4. **Actualización del 24/10/2026: escala y signo** ([plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md), D1 y D4).
   - **La Etapa A se repite en las escalas de 220 V y de 100 V**, porque el retardo del canal de tensión depende de la toma del divisor: la de 220 V pasa por 30 MΩ. 220 V cubre la red del hospital y 100 V, los equipos de 110 V y los ensayos con variac a tensión reducida. En 0,1, 1 y 10 V la fase no se calibra y `PHASE_UNCALIBRATED` queda encendido.
   - **Signo del retardo a cargar:** $d = -\Delta t_{\text{script}}$. `acquire_signals.py` lo imprime ya calculado como `current_channel_delay_us`: con la corriente retrasada, `temporal_skew_us` sale negativo y `current_channel_delay_us` positivo. Es el valor que va al JSON; no hacer la cuenta del signo a mano.

### 2.2. Ensayo de Validación con Carga Reactiva Inductiva ($FP \approx 0.5$)
1. **Configuración de Carga Reactiva:**
   - Conectar en serie o paralelo con el reóstato un reactor inductivo (balasto electromagnético o bobina de núcleo de hierro) hasta que el patrón Fluke registre $\text{FP} \approx 0.50 \pm 0.05$ inductivo (Cuadrante I: $P > 0$, $Q_1 > 0$, $\varphi \approx 60^\circ$).
2. **Adquisición en Cuadrante Inductivo:**
   - Ejecutar la captura de verificación:
     ```bash
     python software/acquire_signals.py --port COM6 --seconds 5 --waveform sine --tag calibracion_fase_inductiva_fp05
     ```
   - Anotar en la planilla: $V_{\text{RMS}}$, $I_{\text{RMS}}$, $P_{\text{Fluke}}$, $P_{\text{fw}}$, $\text{FP}_{\text{Fluke}}$, $\text{FP}_{\text{fw}}$, $Q_{1,\text{Fluke}}$ y $Q_{1,\text{fw}}$.

---

## 3. Planilla de Registro en Blanco para Laboratorio

- **Fecha:** `____/____/2026` | **Operador:** `___________________________`
- **Frecuencia nominal:** `50.00 Hz` | **Montaje de Corriente:** `10 espiras arrolladas`
- **Escala de tensión:** `[ ] 220 V (D7)  [ ] 100 V (D6)` — una planilla por escala (24/10/2026)
- **Retardo a cargar:** $d = -\overline{\Delta t}_{\text{script}} = \overline{\texttt{current\_channel\_delay\_us}} = \_\_\_\_\_\_\_\,\mu\text{s}$
- **Instrumentos:** Fluke 435 Series II + Osciloscopio Digital + NUCLEO-F446RE

### Etapa A: Línea Base Sin Compensar (Determinación de Retardo $\Delta t$)
| Ensayo | Carga Aplicada | $V_{\text{ref}}$ $[\text{V}]$ | $I_{\text{ref}}$ $[\text{A}]$ | $\text{FP}_{\text{Fluke}}$ | $\theta_{\text{Fluke}}$ $[^\circ]$ | $\Delta t_{\text{scope}}$ $[\mu\text{s}]$ | $\Delta t_{\text{script}}$ $[\mu\text{s}]$ | $\Delta\theta_{\text{calc}}$ $[^\circ]$ | $P_{\text{fw}}$ $[\text{W}]$ | $P_{\text{Fluke}}$ $[\text{W}]$ | Error $P$ $[\%]$ |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Rep 1** | Resistiva ($1.000$) | | | | | | | | | | |
| **Rep 2** | Resistiva ($1.000$) | | | | | | | | | | |
| **Rep 3** | Resistiva ($1.000$) | | | | | | | | | | |
| **Rep 4** | Resistiva ($1.000$) | | | | | | | | | | |
| **Rep 5** | Resistiva ($1.000$) | | | | | | | | | | |
| **Prom.** | **Resistiva (Media)** | | | | | | | | — | — | — |

*Retardo Medio Obtenido:* $\overline{\Delta t} = \_\_\_\_\_\_\_\,\mu\text{s} \quad \Big(\sigma = \_\_\_\_\_\_\,\mu\text{s}\Big)$

---

### Etapa B: Validación con Compensación Activa
| Ensayo | Carga de Validación | $\text{FP}_{\text{Fluke}}$ | $\theta_{\text{Fluke}}$ $[^\circ]$ | $\text{FP}_{\text{fw}}$ | $\theta_{\text{fw}}$ $[^\circ]$ | $Q_{1,\text{Fluke}}$ $[\text{var}]$ | $Q_{1,\text{fw}}$ $[\text{var}]$ | $P_{\text{Fluke}}$ $[\text{W}]$ | $P_{\text{fw}}$ $[\text{W}]$ | Error Rel. $P$ $[\%]$ | Observaciones |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **B.1** | Resistiva pura | | | | | | | | | | Verif. FP $\ge 0.998$ |
| **B.2** | Inductiva ($\approx 0.8$) | | | | | | | | | | |
| **B.3** | Inductiva ($\approx 0.5$) | | | | | | | | | | Criterio $\|e_P\| \le 1.0\%$ |

---

## 4. Integración en Firmware y Criterios de Aceptación

### 4.1. Criterios de Aceptación Cuantitativos
1. **Repetibilidad de la Medición de Retardo:** Desviación estándar $\sigma(\Delta t) \le 3.0\,\mu\text{s}$ ($0.054^\circ$ a $50\,\text{Hz}$).
2. **Carga Resistiva Pura ($\text{FP} = 1.000$):**
   - Error relativo de potencia activa: $|e_P| \le 0.50\%$.
   - Factor de potencia reportado: $\text{FP}_{\text{fw}} \ge 0.998$.
   - Reactiva fundamental residual: $|Q_{1,\text{fw}}| \le 0.02 \times S$.
3. **Carga Reactiva Inductiva ($\text{FP} \approx 0.5$, Cuadrante I):**
   - Error relativo de potencia activa: $|e_P| \le 1.00\%$.
   - Error en factor de potencia: $|\text{FP}_{\text{fw}} - \text{FP}_{\text{Fluke}}| \le 0.010$.
   - Error en reactiva fundamental: $|e_{Q1}| \le 2.00\%$.

### 4.2. Implementación de la Compensación en Firmware

#### Vigente desde el 24/10/2026

El filtro de retardo fraccionario **ya está implementado** (tarea 4 del [plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md), D4):

- La tensión pasa por un retardo entero exacto de 31 muestras y la corriente por un FIR sinc enventanado de 63 coeficientes con retardo $31 - d \cdot f_s$. El error calculado es menor que 0,001 % en magnitud y 0,0001° en fase de 50 Hz a 2,5 kHz con $|d| \le 300\,\mu\text{s}$; se aceptan hasta 500 µs.
- Sólo se aplica a las ventanas de P, S, FP, Q1, N, D y THD; el RMS no cambia.
- **Limitación:** el desfasaje de la pinza no es un retardo puro, sino el adelanto de fase de un transformador. Calibrado a 50 Hz, el retardo corrige la fundamental, que es lo que valida la Etapa B. **En las armónicas la compensación no queda validada**, y así lo tiene que decir el informe. La separación entre el aporte de los filtros `U7B`/`U11B` (MCP6022) y el de la pinza es parte del informe, no del firmware: el firmware corrige el retardo total a 50 Hz.

Carga y validación:

1. **Etapa A, por escala:** cargar $d$ en `tension.220V.phase_delay_us` y en `tension.100V.phase_delay_us` del JSON de `docs/calibration/datos/`.
2. **Etapa B, en un firmware de prueba:** con `fase_validada = true` en esa escala (exige `validado = true` en la misma escala y en el sensor de corriente), generar, compilar y grabar como en el §8.1 del protocolo de tensión.
3. **Criterio:** los de §4.1, en particular $|e_P| < 1\,\%$ a FP 0,5 frente al Fluke 435-II (issue #10).
4. Si pasa, `fase_validada = true` queda en el JSON definitivo, con `docs/calibration/phase-compensation-report.md` agregado a la lista `informe` del mismo JSON. Si no pasa, el JSON definitivo lleva `fase_validada = false` y el retardo no se aplica.

`#define CURRENT_CHANNEL_DELAY_US` y `#define PHASE_CALIBRATED 1U` quedan **supersedidos**: ya no existen en el firmware. El retardo y la fase validada viven en el registro, por escala.

#### Procedimiento anterior (supersedido el 24/10/2026)

Se conserva como antecedente. **No seguirlo.**

> [!IMPORTANT]
> **REQUISITO PREVIO EN SIGNAL_PROCESSOR:**
> Actualmente, en `firmware/stm32-f446re-power-meter/Core/Src/main.c:355`, el parámetro `CURRENT_CHANNEL_DELAY_US` está descartado como `(void)CURRENT_CHANNEL_DELAY_US;` dado que el motor DSP de `signal_processor.c` acumula las muestras interleaved directamente sin interpolación temporal.
> Para que el retardo medido $\overline{\Delta t}$ tenga efecto correctivo sobre las potencias, se debe implementar en `signal_processor.c` un filtro de retardo fraccionario por interpolación sub-muestra (o rotación de fasores en fundamental).
> 
> Una vez validado dicho algoritmo con el valor empírico $\overline{\Delta t}$:
> 1. Asignar en `main.c`:
>    ```c
>    #define CURRENT_CHANNEL_DELAY_US  <valor_medio_medido>f  /* [us] */
>    ```
> 2. Cumplidos los criterios de aceptación en Etapa B, habilitar:
>    ```c
>    #define PHASE_CALIBRATED  1U
>    ```
