# Guía Operativa de Adquisición y Caracterización de Señales Simultáneas (Dual ADC)

- **Fecha:** 2026-10-19
- **Herramienta:** [`software/acquire_signals.py`](../../software/acquire_signals.py)
- **Placa:** STMicroelectronics NUCLEO-F446RE (STM32F446RE @ 84 MHz)
- **Puerto:** el del ST-LINK, que cambia de PC: `COM5` en la de Francisco y `COM6`
  en la de Enzo (921600 baud, 8N1). Los comandos lo toman de `$puerto`; definirlo
  una vez por terminal con `$puerto = "COM5"` (o `"COM6"`). Sin `--port`,
  `acquire_signals.py` busca el ST-LINK solo. *Actualizado el 05/11/2026; antes
  decía `COM6` fijo.*
- **Directorio de salida:** `software/captures/`

---

## 1. ¿Con AFE o Sin AFE? (Etapas del Ensayo)

Es fundamental distinguir las dos etapas de validación:

```text
ETAPA 1: SIN AFE (Aceptación Dual ADC y Firmware)
==================================================
[Generador / DC] ────┬───> Pin PA0 (ADC1 - Tensión)   ├──> NUCLEO-F446RE
                     └───> Pin PA1 (ADC2 - Corriente) ├──> (Dual ADC @ 10 kS/s)
[Masa Generador] ────────> Pin GND                    └──> USB (PC)

ETAPA 2: CON AFE R01 (Cadena Analógica Completa)
================================================
[Generador AC]   ────────> Bornera J18 AFE (Entrada V) ──> [ AFE R01 ] ──> PA0 (V) ──> NUCLEO
[Sensor / Shunt] ────────> Entrada I AFE              ──> [ AFE R01 ] ──> PA1 (I) ──> NUCLEO
```

### Etapa 1: SIN AFE — Directo a los pines de la NUCLEO-F446RE
- **Objetivo:** Demostrar que el conversor Dual ADC del microcontrolador muestrea simultáneamente `ADC1` y `ADC2` sin desfase temporal ($\Delta t \approx 0\,\mu\text{s}$), que los canales no están invertidos y que no hay *overruns* de DMA.
- **Conexión:** La señal va **directamente a los pines `PA0` y `PA1`**.
- **Requisito de tensión:** La señal **DEBE tener un Offset DC de $+1.65\,\text{V}$**, ya que el microcontrolador sólo admite tensiones positivas entre $0\,\text{V}$ y $+3.3\,\text{V}$. Jamás inyectar tensiones negativas directamente a los pines del micro.
- **Escala del Power Meter:** Selector en **`10 V`** (jumper en `D5` a `GND` o sin jumper) para un margen holgado sin saturación.

### Etapa 2: CON AFE R01 — A través de la placa acondicionadora aislada
- **Objetivo:** Validar la cadena analógica completa: atenuadores divisores de entrada, optoacoplador lineal IL300 en lazo de realimentación (OP77), filtro activo pasabajos de 2º orden y sumador de offset con MCP6022, y fuentes aisladas MORNSUN $\pm 15\,\text{V}$.
- **Conexión entre AFE R01 y NUCLEO-F446RE:**
  - `Vout_ADC_0` del conector de salida `J15` del AFE $\rightarrow$ Pin **`PA0`** de la NUCLEO (`ADC1_IN0`).
  - `Vout_ADC_1` del conector de salida `J15` del AFE $\rightarrow$ Pin **`PA1`** de la NUCLEO (`ADC2_IN1`).
  - Masa secundaria analógica aislada (`GND2` en `J15`) $\rightarrow$ Pin **`GND`** de la NUCLEO.
  - Alimentación del lado secundario: $+3.3\,\text{V}$ y $+5\,\text{V}$ desde la NUCLEO o fuente regulada externa compartiendo masa `GND2`.
- **Alimentación del lado primario aislado del AFE:**
  - Fuente MORNSUN URA2415YMD-10WR3 alimentada con $24\,\text{V}_{\text{dc}}$ ($18\dots 36\,\text{V}$) entre sus bornes de entrada para generar los rieles $\pm 15\,\text{V}$ aislados del lado primario.
  - **Aislamiento crítico:** La masa primaria **`GND1`** pertenece al dominio de entrada; **NUNCA debe puentearse con `GND2` ni con la masa `GND` de la Nucleo/PC**.
  - **Masa del generador:** Antes de conectarlo a `GND1`, comprobar si su borne de masa está unido a tierra de protección. Si lo está y la NUCLEO está conectada al PC por USB, usar un generador aislado o una configuración de alimentación aislada para evitar unir `GND1` con `GND2` a través de tierra. No conectar el generador hasta confirmar esta condición.
- **Inyección de señal desde el generador de funciones:**
  - La señal se conecta a la **bornera a tornillo `J18`** de 6 pines (Canal de tensión):
    - Borne 1 (`GND1`): Retorno / masa del generador.
    - Borne 4 (`Vin_10V`): Entrada para escala de $10\,\text{V}$.
    - Borne 5 (`Vin_1V`): Entrada para escala de $1\,\text{V}$.
    - Borne 6 (`Vin_0.1V`): Entrada para escala de $0.1\,\text{V}$.
    - Bornes 2 y 3 (`Vin_220Vrms` y `Vin_100V`): Reservados para media/alta tensión; ensayar con generador de baja tensión o transformador separador.
  - Para corriente: entrada por el jack de 3.5 mm `J19` o bornera `J14` con pinza SCT-013 o generador.
- **Forma de la señal del generador (CON AFE):**
  - **Offset DC:** **0.0 V** (alterna bipolar pura simétrica $\pm V$). A diferencia de la Etapa 1, aquí el circuito analógico del AFE se encarga automáticamente de desplazar la señal y centrarla en $+1.65\,\text{V}$ hacia el ADC.
- **Sincronización del Selector de Rango:**
  - Conectar el jumper en el pin de rango coincidente con la bornera usada (ej. pin `D5` a `GND` para $10\,\text{V}$, `D4` para $1\,\text{V}$).

---

## 2. Parámetros del Generador en Laboratorio (Etapa 1: Sin AFE)

Para realizar la caracterización en la facultad con el generador de funciones:

| Parámetro | Valor requerido | Justificación técnica |
| :--- | :---: | :--- |
| **Amplitud** | **$2.0\,\text{V}_{\text{pp}}$** ($\pm 1.0\,\text{V}_{\text{pico}}$) | Ocupa el 60% del rango de 3.3V, evitando clipping. |
| **Offset DC** | **$+1.65\,\text{V}$** | Centra la señal; oscila entre $+0.65\,\text{V}$ y $+2.65\,\text{V}$. |
| **Frecuencia** | **$50.0\,\text{Hz}$** | Frecuencia nominal de red para cálculo metrológico y THD. |
| **Conexión** | Bifurcada a `PA0` y `PA1` | Misma señal a ambos canales para medir identidad y skew. |

### Ensayos recomendados por forma de onda:

1. **Senoidal (Obligatoria):**
   - Evalúa el desfase angular ($\Delta\varphi$) y el *skew* temporal ($\Delta t$) con resolución sub-microsegundo mediante ajuste de mínimos cuadrados.
   - Comando:
     ```bash
     python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag banco_50hz
     ```
2. **Cuadrada (Respuesta al escalón):**
   - Permite verificar la sincronización de la muestra de flanco y que la histéresis adaptativa del medidor de frecuencia no sufra falsos disparos por *ringing*.
   - Comando:
     ```bash
     python software/acquire_signals.py --port $puerto --seconds 3 --waveform square --tag banco_cuadrada
     ```
3. **Triangular (Linealidad ADC):**
   - Permite verificar la simetría de la rampa y calcular el error código por código ($V_{\text{CH0}} - V_{\text{CH1}}$).
   - Comando:
     ```bash
     python software/acquire_signals.py --port $puerto --seconds 5 --waveform triangle --tag banco_triangular
     ```

---

## 3. Protocolo de Ensayos con el Front-End Analógico AFE R01 Conectado

Una vez verificada la adquisición del microcontrolador (Etapa 1), se integra el AFE R01 para validar el acondicionamiento analógico completo.

### 3.1. Checklist Previo al Encendido y Verificación de Reposo
1. **Verificación de Aislamiento:**
   - Con multímetro en escala de alta resistencia ($\text{M}\Omega$), confirmar aislamiento galvánico abierto ($> 100\,\text{M}\Omega$) entre la masa primaria `GND1` (J18.1) y la masa secundaria `GND2` (J15.2 / GND de la Nucleo).
2. **Tensiones de Alimentación:**
   - Dominio primario: encender la fuente de $24\,\text{V}_{\text{dc}}$ y verificar que la salida del convertidor MORNSUN entregue $+15\,\text{V} \pm 0.5\,\text{V}$ y $-15\,\text{V} \pm 0.5\,\text{V}$ referidos a `GND1`.
   - Dominio secundario: verificar que el regulador AMS1117-3.3 entregue $+3.3\,\text{V} \pm 0.05\,\text{V}$ referidos a `GND2`.
3. **Punto de Operación en Reposo (Tensión de Offset DC):**
   - Con la bornera `J18` en cortocircuito (`Vin` puenteado a `GND1`), medir la salida `Vout_ADC_0` con multímetro o mediante el script:
     ```bash
     python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag afe_reposo_cero
     ```
   - **Criterio:** La tensión debe medir $+1.65\,\text{V} \pm 30\,\text{mV}$ ($\approx 2010\dots 2085$ cuentas LSB del ADC).

---

### 3.2. Ensayos con Señal del Generador a través de la Bornera `J18`

> [!IMPORTANT]
> A diferencia de la Etapa 1, cuando se inyecta señal a través de la bornera `J18` del AFE, el generador **DEBE configurarse con Offset DC = 0.0 V** (señal alterna bipolar pura simétrica $\pm V$). El circuito con optoacoplador lineal IL300 y MCP6022 suma internamente el bias de $+1.65\,\text{V}$.

#### Ensayo A: Escala de 10 V (Borne 4 `Vin_10V` vs Borne 1 `GND1`)
- **Selector de rango:** Pin **`D5`** a `GND` (Escala `10 V`).
- **Generador:** Senoidal $50.0\,\text{Hz}$, amplitud **$5.0\,\text{V}_{\text{pp}}$** ($1.77\,\text{V}_{\text{rms}}$) y luego **$14.0\,\text{V}_{\text{pp}}$** ($4.95\,\text{V}_{\text{rms}}$), **Offset = 0.0 V**.
- **Comando de captura:**
  ```bash
  python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag afe_10v_seno50hz
  ```
- **Qué evaluar:**
  - $V_{\text{rms}}$ reportado en la telemetría coincide con la tensión inyectada.
  - La onda capturada en el CSV es simétrica respecto a las $2048$ cuentas sin saturación de picos.
  - $\text{THD}_V < 0.8\%$ (linealidad del lazo IL300 + OP77).

#### Ensayo B: Escala de 1 V (Borne 5 `Vin_1V` vs Borne 1 `GND1`)
- **Selector de rango:** Pin **`D4`** a `GND` (Escala `1 V`).
- **Generador:** Senoidal $50.0\,\text{Hz}$, amplitud **$1.4\,\text{V}_{\text{pp}}$** ($0.50\,\text{V}_{\text{rms}}$), **Offset = 0.0 V**.
- **Comando de captura:**
  ```bash
  python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag afe_1v_seno50hz
  ```

#### Ensayo C: Caracterización de Desfase Analógico ($\Delta\varphi$ y Retardo del Filtro)
- El filtro pasabajos activo de 2º orden implementado con el MCP6022 posee una frecuencia de corte de diseño de $\approx 2\,\text{kHz}$. A $50\,\text{Hz}$ introduce un pequeño desfase angular fijo que debe cuantificarse para la compensación por software.
- Inyectar $50\,\text{Hz}$ simultáneamente en el AFE (Tensión) y registrar la fase relativa frente a la entrada de corriente para obtener la tabla de desfase $V/I$.

---

## 4. Ensayos Caseros Rápidos (Sin Instrumental)

Si no se dispone de generador de funciones, es posible validar el conversor y la identidad de canales con referencias DC directas de la placa:

### 4.1. Prueba de Cero y Ruido de Fondo (GND)
- Conectar un jumper desde `GND` de la Nucleo a `PA0` y `PA1` simultáneamente.
- Comando:
  ```bash
  python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag cero_gnd
  ```
- **Criterio:** Lectura cercana a $0$ cuentas (o cuentas de offset de ADC), desviación estándar $< 5$ cuentas LSB.

### 4.2. Prueba de Fondo de Escala (3.3 V)
- Conectar un jumper desde el pin `3V3` de la Nucleo a `PA0` y `PA1`.
- Comando:
  ```bash
  python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag nivel_3v3
  ```
- **Criterio:** Lectura cercana a $4095$ cuentas en ambos canales sin desbordes.

### 4.3. Prueba de Media Escala (Pila 1.5 V AA / AAA)
- Conectar el polo negativo de la pila a `GND` de la Nucleo, y el polo positivo simultáneamente a `PA0` y `PA1`.
- Comando:
  ```bash
  python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag pila_1v5
  ```
- **Criterio:** Lectura de $\approx 1.5\,\text{V}$ ($\approx 1860$ cuentas LSB), con diferencia entre canales $< 10$ cuentas.

---

## 5. Archivos Generados e Inspección Posterior

Cada captura crea en `software/captures/` tres archivos identificados con fecha y hora:

1. `capture_<onda>_<timestamp>_samples.csv`: Muestras temporales (`sample_idx, time_s, ch0_raw, ch1_raw, ch0_v_adc, ch1_v_adc, diff_raw`).
2. `capture_<onda>_<timestamp>_power.csv`: Tramas de potencia decodificadas ($V_{\text{rms}}, I_{\text{rms}}, f, P, S, \text{FP}, \text{THD}, Q_1, N, D$, flags).
3. `capture_<onda>_<timestamp>_summary.json`: Reporte con correlación de Pearson ($r$), skew ($\Delta t$), amplitudes y frecuencia estimada.

### Re-analizar una captura existente sin conectar la placa:
```bash
python software/acquire_signals.py --analyze software/captures/capture_sine_banco_50hz_20261019_150022_samples.csv
```

---

## 6. Cuadro Resumen de Comandos de Python (Cheat Sheet)

### 🔹 Escenario A: Ensayos Caseros (Sin instrumental — Directo a NUCLEO)
```bash
# 1. Cero y ruido de fondo (PA0 y PA1 puenteados a GND de la Nucleo)
python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag casero_cero_gnd

# 2. Fondo de escala positivo (PA0 y PA1 puenteados a 3V3 de la Nucleo)
python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag casero_nivel_3v3

# 3. Media escala (Pila 1.5V entre GND y PA0/PA1)
python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag casero_pila_1v5
```

### 🔹 Escenario B: Ensayos de Banco SIN AFE (Generador directo a PA0/PA1 — Offset DC obligatorio: +1.65 V)
```bash
# 1. Senoidal 50 Hz (2 Vpp, Offset +1.65 V) -> Medición de Skew temporal (Delta-t) y desfase
python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag sin_afe_seno50hz

# 2. Cuadrada 50 Hz (2 Vpp, Offset +1.65 V) -> Respuesta a flancos y verificación de histéresis
python software/acquire_signals.py --port $puerto --seconds 3 --waveform square --tag sin_afe_cuadrada50hz

# 3. Triangular 50 Hz (2 Vpp, Offset +1.65 V) -> Linealidad estática código por código
python software/acquire_signals.py --port $puerto --seconds 5 --waveform triangle --tag sin_afe_triangular50hz

# 4. Senoidal 500 Hz (2 Vpp, Offset +1.65 V) -> Alta sensibilidad de fase
python software/acquire_signals.py --port $puerto --seconds 3 --waveform sine --tag sin_afe_seno500hz
```

### 🔹 Escenario C: Ensayos de Banco CON AFE R01 (Generador a bornera J18 — Offset DC obligatorio: 0.0 V)
```bash
# 1. Punto de reposo del AFE (Entrada J18 en corto a GND1, sin señal)
python software/acquire_signals.py --port $puerto --seconds 3 --waveform dc --tag con_afe_reposo_cero

# 2. Escala 10 V (Jumper D5 a GND, señal en Borne 4 Vin_10V: 5 Vpp o 14 Vpp @ 50 Hz, Offset 0V)
python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag con_afe_escala10v_50hz

# 3. Escala 1 V (Jumper D4 a GND, señal en Borne 5 Vin_1V: 1.4 Vpp @ 50 Hz, Offset 0V)
python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag con_afe_escala1v_50hz

# 4. Escala 0.1 V (Jumper D2 a GND, señal en Borne 6 Vin_0.1V: 140 mVpp @ 50 Hz, Offset 0V)
python software/acquire_signals.py --port $puerto --seconds 5 --waveform sine --tag con_afe_escala0v1_50hz

# 5. Triangular 50 Hz en AFE (Simetría de optotransistores IL300 y balance positivo/negativo)
python software/acquire_signals.py --port $puerto --seconds 5 --waveform triangle --tag con_afe_linealidad_triang
```

### 🔹 Escenario D: Análisis Offline de Datos Guardados
```bash
# Analiza cualquier CSV previamente capturado y emite el informe de métricas
python software/acquire_signals.py --analyze software/captures/<archivo_samples.csv>
```


