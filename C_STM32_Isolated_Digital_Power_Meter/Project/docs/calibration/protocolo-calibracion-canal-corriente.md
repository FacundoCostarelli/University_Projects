# Protocolo y Guía Operativa de Calibración: Canal de Corriente (SCT013-100 y AFE R01)

- **Documento:** `docs/calibration/protocolo-calibracion-canal-corriente.md`
- **Proyecto:** Medidor de Potencia y Calidad de Energía Monofásico — Grupo 5 (R4053)
- **Cátedra:** Medidas Electrónicas I — Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN FRBA)
- **Fecha:** 2026-10-21 (Actualizado tras auditoría crítica)
- **Sensor Bajo Ensayo:** Transformador de Corriente Split-Core `YHDC SCT013-100` ($100\,\text{A} / 1\,\text{V}_{\text{rms}}$)
- **Hardware Asociado:** PCB AFE R01 (`hardware/IL300_Isolated_AFE/R01/`, etapa U11) acoplada a NUCLEO-F446RE (PA1 / ADC2_IN1)
- **Estado:** **PROTOCOLO DE ENSAYO Y PLANILLA DE BANCO (LISTO PARA EJECUCIÓN EN LABORATORIO)**

---

## 1. Identificación y Verificación del Sensor de Corriente

### 1.1. Especificación del Fabricante (YHDC)
* **Fabricante:** YHDC (Beijing Yaohuadechang Electronic Co., Ltd., China).
* **Modelo exacto:** **`SCT013-100`** (Familia SCT013 con salida en tensión).
* **Hoja de Datos Oficial:** `docs/datasheets/YHDC_SCT013_2024-07-30.pdf`.
* **Rango Primario Nominal:** $100\,\text{A}_{\text{rms}}$ ($50\,\text{Hz} / 60\,\text{Hz}$).
* **Salida Secundaria Nominal:** $1.00\,\text{V}_{\text{rms}}$ a $100\,\text{A}_{\text{rms}}$ nominales.
* **Sensibilidad Nominal:** $K_{\text{nom}} = 0.010\,\text{V/A}$ ($10.0\,\text{mV} / \text{A}_{\text{rms}}$).
* **Resistencia de Carga (*Burden*):** **$20\,\Omega$ interna** montada dentro de la carcasa de la pinza ($R_b = 1\,\text{V} / 50\,\text{mA}$).
* **Protección Secundaria:** Diodo TVS de $7.5\,\text{V}$ integrado en paralelo con el secundario.
* **Conector:** Ficha plug macho de $3.5\,\text{mm}$ (Punta = señal activa, Cuerpo = retorno).

### 1.2. Resolución Documental de Discrepancia Histórica
* **Antecedente P0:** En la conciliación histórica figuraba la selección de `SCT-013-060` ($60\,\text{A} / 1\,\text{V}$, $16.67\,\text{mV/A}$).
* **Estado Actual:** El responsable del laboratorio acreditó la posesión física y disponibilidad efectiva de la pinza **`SCT013-100` ($100\,\text{A} / 1\,\text{V}$)**.
* **Resolución:** Se homologa a **`SCT013-100` como el sensor de corriente vigente** del medidor monofásico R01. La variante de 60 A se conserva como antecedente supersedido.

---

## 2. Acondicionamiento Analógico en PCB AFE R01

```mermaid
flowchart LR
    SCT["Pinza SCT013-100\n100 A RMS -> 1.0 V RMS\n(Burden 20Ω + TVS int.)"] --> JACK["Jack J19 / Bornera J14\n(AFE R01)"]
    JACK --> U11A["U11A (MCP6022)\nDesplazador Nivel +1.65V\n(R_REF2=26k, R_IN2=1k)"]
    U11A --> U11B["U11B (MCP6022)\nFiltro Sallen-Key 2º Orden\n(fc ≈ 4.95 kHz, Q ≈ 0.73)"]
    U11B --> PA1["Pin PA1 / ADC2_IN1\n(0 V .. 3.3 V unipolar)"]
    PA1 --> DSP["Firmware SignalProcessor\nI_RMS = current.gain * V_ADC_AC_RMS\n(signal_processor.c)"]
```

1. **Sin Burden Externa en PCB e Impedancia de Entrada:** Como la pinza ya entrega tensión ($1.0\,\text{V}_{\text{rms}}$ a $100\,\text{A}$), no debe montarse ninguna resistencia burden adicional en la PCB. La impedancia de entrada vista desde `J19` hacia `U11A` es $R_{\text{IN2}} + R_{\text{REF2}} = 1\,\text{k}\Omega + 26\,\text{k}\Omega = 27\,\text{k}\Omega$. Al ser $27\,\text{k}\Omega \gg 20\,\Omega$, el efecto de carga sobre el secundario es totalmente despreciable (error $< 0.074\%$).
2. **Topología de la Etapa U11 (MCP6022):**
   * **`U11A`:** Sumador desplazador de nivel hacia $+1.650\,\text{V}$ (bias unipolar de ADC).
   * **`U11B`:** Filtro activo pasabajos Sallen-Key Butterworth de 2º orden con los mismos valores que tensión: $R_{A2} = 10\,\text{k}\Omega, R_{B2} = 10\,\text{k}\Omega, C_{A2} = 4.7\,\text{nF}, C_{B2} = 2.2\,\text{nF}$ ($f_c \approx 4.95\,\text{kHz}$).
3. **⚠️ Advertencia Técnica Crítica sobre la Ganancia de U11A:**
   * En el esquemático original de R01, `U11A` posee $R_{F2} = 25\,\text{k}\Omega$ y $R_{G2} = 2\,\text{k}\Omega$ (ganancia no inversora teórica de $1 + 25/2 = 13.5\,\text{V/V}$, ganancia neta de alterna $\approx 13.0\,\text{V/V}$).
   * Con una ganancia de $\times 13$, una señal de $1.0\,\text{V}_{\text{rms}}$ ($2.828\,\text{V}_{\text{pp}}$) superaría los rieles de alimentación, provocando saturación a partir de apenas $\approx 8.15\,\text{A}_{\text{rms}}$.
   * **Verificación de Banco Obligatoria:** Antes de inyectar corrientes superiores a $5\,\text{A}_{\text{rms}}$, verificar si la PCB R01 física bajo ensayo fue modificada para ganancia de alterna unitaria ($1.0\,\text{V/V}$ en `U11A`). Con ganancia unitaria, a $100\,\text{A}_{\text{rms}}$ la excursión en `PA1` oscila holgadamente entre $+0.236\,\text{V}$ y $+3.064\,\text{V}$ sin recorte. Si no fue modificada, limitar el ensayo inicial a $5\,\text{A}_{\text{rms}}$ para caracterizar la ganancia real sin dañar ni recortar la señal.
4. **Actualización del 24/10/2026: medición M1 y decisión de rango** ([plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md), D3 y tarea 8).
   * En el repositorio no hay constancia del rework de `U11A`. La ganancia se determina con **M1**: la pinza desconectada y el generador en `J19` con 50 mV RMS a 50 Hz. Con ×13,0 se leen unos 0,65 V RMS en `PA1`, y con ×0,963, unos 48 mV. La verificación con carga real es opcional y se hace con un adaptador separador de línea, **nunca abriendo un cable**.
   * **Si M1 da ×13,5, hay una decisión de Enzo, no un impedimento:** el canal llega a unos 8 A RMS con 6,2 mA por cuenta, trece veces más resolución que con ×1 (84 mA por cuenta), lo que alcanza para equipos médicos de menos de 8 A. Se puede mantener así y limitar los puntos del ensayo a 8 A (por ejemplo 0,5, 1, 2, 4, 6 y 8 A), o retrabajar `U11A` a ×1 para llegar a 100 A. En ese caso hay que cambiar también la red de reposo (`R_IN2`/`R_REF2`), porque con ganancia unitaria y la misma red el reposo cae a unos 0,12 V.

---

## 3. Normas de Seguridad Eléctrica y Criterios de Aborto

> [!WARNING]
> **PRECAUCIONES TÉRMICAS Y ELÉCTRICAS EN ENSAYOS DE ALTA CORRIENTE:**
> 1. **Uso de Espiras Multiplicadoras (Recomendado):** Si la fuente de CA del laboratorio entrega un máximo de $10\,\text{A}_{\text{rms}}$, realizar un arrollamiento de **$10\text{ espiras}$** de cable con aislamiento adecuado pasando por la ventana de la pinza. De esta forma, $10\,\text{A}$ de fuente producen exactamente **$100\,\text{A-vuelta}$ efectivos**, permitiendo calibrar el rango completo sin exigir térmicamente la fuente ni los bornes.
> 2. **Cierre Mecánico del Núcleo:** Asegurarse de que el clamp cierre con un "click" audible. La presencia de partículas de polvo, suciedad o entrehierro en las caras polares de ferrita degrada severamente la permeabilidad y falsea la calibración.
> 3. **Monitoreo Térmico Continuo:** Medir la temperatura del conductor y de la pinza con termómetro infrarrojo.
> 4. **Criterio de Aborto Inmediato:** Apagar la fuente si la temperatura supera los **$50\,^\circ\text{C}$**, si se percibe olor a barniz/aislante recalentado o si se detecta zumbido mecánico excesivo en el núcleo.

---

## 4. Procedimiento Operativo Paso a Paso

### Paso 1: Verificación de Reposo y Offset DC ($I = 0\,\text{A}$)
1. Encender la NUCLEO y el AFE R01 sin inyectar corriente (pinza conectada a `J19` y cerrada en vacío).
2. Verificar con el script en modo DC la tensión en `PA1`:
   ```bash
   python software/acquire_signals.py --port COM6 --seconds 3 --waveform dc --tag reposo_i_cero
   ```
3. Comprobar que el canal CH1 mida $+1.55\,\text{V} \dots +1.68\,\text{V}$ ($1925 \dots 2085\text{ LSB}$) y que el piso de ruido en vacío sea inferior a $0.25\,\text{A}_{\text{rms}}$.

### Paso 2: Montaje del Circuito de Corriente
1. Conectar la pinza `SCT013-100` al jack hembra `J19` del AFE R01.
2. Abrazar con la pinza el conductor de inyección (o el manojo arrollado de 10 espiras).
3. Conectar la pinza patrón / sonda de corriente del **Fluke 435-II**:
   - **Opción A (Recomendada si la sonda patrón tiene apertura suficiente):** Abrazar el manojo completo de las 10 espiras con la sonda del Fluke para leer directamente $I_{\text{ref}} = 100\,\text{A-vuelta}$.
   - **Opción B:** Si la sonda del Fluke abraza un único conductor de inyección, consignar en la planilla que la corriente de referencia real es $I_{\text{ref}} = 10 \times I_{\text{Fluke}}$.

### Paso 3: Inyección Punto por Punto a 50 Hz
Para cada punto de la planilla:
1. Ajustar la corriente de la fuente a $50.00\,\text{Hz}$ hasta alcanzar el valor nominal del punto.
2. Anotar la corriente RMS exacta leída en el patrón **Fluke 435-II** ($I_{\text{ref}}$).
3. Registrar la temperatura en la carcasa de la pinza.
4. Adquirir 5 segundos con el script:
   ```bash
   python software/acquire_signals.py --port COM6 --seconds 5 --waveform sine --tag calib_i_puntoX
   ```
5. Registrar en la planilla las cuentas mínimas/máximas, la tensión eficaz $V_{\text{adc\_ac}}$, la corriente procesada por el firmware y la dispersión muestral $s$.

---

## 5. Planilla de Calibración en Blanco para Laboratorio

- **Sensor:** `YHDC SCT013-100` ($100\,\text{A} / 1\,\text{V}_{\text{rms}}$) | **Entrada:** Jack `J19` AFE R01
- **Frecuencia nominal:** `50.00 Hz` | **Montaje:** `[ ] Directo (1 espira)  [ ] 10 espiras`
- **Sonda Patrón Fluke:** `[ ] Abraza 10 espiras (I_ref directa)  [ ] Abraza 1 espira (I_ref = 10 * I_Fluke)`
- **Temperatura inicial:** `____ °C`
- **Operador / Responsable:** `___________________________` | **Fecha:** `____/____/2026`

| Punto | Corriente Nominal | $I_{\text{ref}}$ Efectiva $[\text{A}_{\text{rms}}]$ | Cuentas Mín (LSB) | Cuentas Máx (LSB) | $V_{\text{adc\_ac}}$ $[\text{V}_{\text{rms}}]$ | $I_{\text{firmware}}$ $[\text{A}_{\text{rms}}]$ | Residual $r_i$ $[\text{A}]$ | Error Rel. $e_{\text{rel}}$ $[\%]$ | Temp. $[\,^\circ\text{C}]$ | Observaciones |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **P0 (0%)** | $0.0\,\text{A}$ | | | | | | — | — | | Piso de ruido en vacío |
| **P1 (10%)** | $10.0\,\text{A}$ | | | | | | | | | |
| **P2 (25%)** | $25.0\,\text{A}$ | | | | | | | | | |
| **P3 (50%)** | $50.0\,\text{A}$ | | | | | | | | | |
| **P4 (75%)** | $75.0\,\text{A}$ | | | | | | | | | |
| **P5 (100%)**| $100.0\,\text{A}$ | | | | | | | | | |

---

## 6. Ecuaciones de Ajuste y Criterios de Aceptación

1. **Ajuste Lineal (Mínimos Cuadrados):**
   Con los pares $(x_i, y_i) = (V_{\text{adc\_ac}, i},\; I_{\text{ref}, i})$ de los puntos con señal $P1 \dots P5$:
   $$\text{current.gain } (m) = \frac{\sum_{i=1}^n (x_i - \bar{x})(y_i - \bar{y})}{\sum_{i=1}^n (x_i - \bar{x})^2} \quad \left[\frac{\text{A}_{\text{in}}}{\text{V}_{\text{ADC}}}\right]$$
   $$\text{current.offset } (b) = \bar{y} - m \cdot \bar{x} \quad [\text{A}]$$
   $$\text{Coeficiente } R^2 = \frac{\left[\sum (x_i - \bar{x})(y_i - \bar{y})\right]^2}{\sum (x_i - \bar{x})^2 \cdot \sum (y_i - \bar{y})^2}$$

2. **Vector de Residuales:**
   $$r_i = I_{\text{ref}, i} - (m \cdot V_{\text{adc\_ac}, i} + b) \quad [\text{A}]$$

3. **Criterios de Aceptación Cuantitativos:**
   - **Linealidad:** $R^2 \ge 0.9990$.
   - **Error Relativo Máximo en Puntos $P1 \dots P5$:**
     $$|e_{\text{rel}}| = \left|\frac{I_{\text{firmware}} - I_{\text{ref}}}{I_{\text{ref}}}\right| \times 100\% \le 1.00\%$$
   - **Residual Máximo:** $\max_{i=1 \dots 5} |r_i| \le 1.00\,\text{A}$ ($1.0\%$ del fondo de escala).
   - **Piso de Ruido en Vacío ($P0$):** $I_{\text{firmware}} < 0.25\,\text{A}_{\text{rms}}$.
   - **Margen de No Saturación:** En $P5$ ($100\,\text{A}$), cuentas mínimas $> 100\text{ LSB}$ y máximas $< 4000\text{ LSB}$.

---

## 7. Procedimiento de Incorporación al Firmware

### 7.1. Vigente desde el 24/10/2026: registro de calibración por rango

El procedimiento de banco no cambia. Los coeficientes llegan al firmware por el registro de calibración ([plan de calibración por rango](../superpowers/plans/2026-10-21-calibracion-por-rango.md), D5 y D7):

1. **Contrato.** $I = \text{gain} \cdot v_{\text{pin}} + \text{offset}$, por muestra y antes del RMS, con `gain` en A/V y `offset` en A. La sensibilidad nominal de la pinza (0,01 V/A) **no** es la ganancia: la ganancia es la de la cadena completa, pinza más AFE.
2. **Qué se carga.** En la sección `corriente.100A_1V` del JSON de `docs/calibration/datos/`: `gain`, `offset = −gain · V_reposo` y `validado = true`, con `current_range_id = 1` y `docs/calibration/current-channel-calibration-report.md` agregado a la lista `informe` del mismo JSON que lleva la tensión. Como en tensión, $v_{\text{pin}}$ se calcula con 3,3 V.
3. **Límites que aplica el generador.** Mientras no se conozca `G_U11`, la ganancia validada tiene que caer en 6,67–8,46 A/V (×13,5) o en 90,0–114,2 A/V (×1); la identidad (1 A/V) y cualquier valor intermedio se rechazan. El reposo implícito tiene que quedar en 1,65 V ± 0,2475 V. Después de M1 queda una sola ventana.
4. **Generar, compilar y grabar** como en el §8.1 del protocolo de tensión. `CAL:OK` aparece en las escalas de tensión validadas sólo si el sensor también lo está.

Las macros `CURRENT_CAL_GAIN` y `CURRENT_CAL_OFFSET`, el `record.flags |= CALIBRATION_RECORD_FLAG_VALIDATED` y el `#define CALIBRATION_VALIDATED 1U` de §7.2 quedan **supersedidos**: ya no existen en el firmware.

### 7.2. Procedimiento anterior (supersedido el 24/10/2026)

Se conserva como antecedente. **No seguirlo.**

Una vez obtenidos y validados los coeficientes empíricos en el laboratorio:
1. En `main.c`, actualizar las macros de calibración de corriente:
   ```c
   #define CURRENT_CAL_GAIN    <ganancia_obtenida>f  /* Ej: 100.14f [A/V] */
   #define CURRENT_CAL_OFFSET  <offset_obtenido>f    /* [A] */
   ```
2. Asignar en el registro de calibración (`calibration_record.h`):
   ```c
   record.current_range_id = CURRENT_RANGE_100A_1V; // ID = 1
   record.flags |= CALIBRATION_RECORD_FLAG_VALIDATED;
   ```
3. Tras la validación conjunta de tensión, corriente y desfasaje angular, activar:
   ```c
   #define CALIBRATION_VALIDATED  1U
   ```
4. Completar el informe técnico definitivo `docs/calibration/current-channel-calibration-report.md` con los datos crudos y gráficos de dispersión.
