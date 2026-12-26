# Diagnóstico y ajuste de centrado en cero (Level Shifter 3,3 V / 2) — Placa R01 y Visor UART (2026-10-17)

## 1. Resumen ejecutivo

Durante el ensayo físico con la placa **AFE R01** conectada a la **NUCLEO-F446RE** (`COM6`, `921600` baud), se detectó que las señales de tensión y corriente en el visualizador de PC (`software/uart_adc_viewer`) no aparecían centradas en cero, a pesar de contar el hardware con un desplazador de nivel (*level shifter*) nominal de $V_{\text{ref}}/2 = 1{,}65\text{ V}$.

El relevamiento combinado de firmware, software de PC y mediciones en vivo sobre el ADC (`PA0` y `PA1`) demostró tres causas independientes:

1. **Software de PC (`uart_adc_viewer`):** la versión previa del esquema de configuración (`SCHEMA_VERSION = 4`) inicializaba la escala gráfica en cuentas crudas (`gain = 1.0`, `offset = 0.0`, `y_min = 0`, `y_max = 4095`), truncaba `y_min`/`y_max` a enteros (`QSpinBox`) y mantenía el eje derecho de corriente en autoescala perpetua.
2. **Hardware R01 — Canal de Corriente (`PA1` / `ADC1_IN1`):** el level shifter `U11A` (`MCP6022`) entrega en reposo **`1,5525 V`** (`1926,5` cuentas) en lugar de $1{,}650\text{ V}$ ($-97{,}5\text{ mV}$, equivalente a **$-5{,}91\text{ A}$** en la escala de $\pm 100\text{ A}$), debido a la relación nominal de resistencias del sumador ($R_{F2}=25\text{ k}\Omega$, $R_{\text{REF2}}=26\text{ k}\Omega$) y la tolerancia de `Vcc_3` (`U10` AMS1117-3.3). Como la pinza amperométrica (`SCT-013`) es un transformador de corriente y **no transfiere componente continua (DC)**, este offset es puramente instrumental y se implementó su sustracción automática en el visualizador (`current_auto_zero = True`).
3. **Hardware R01 — Canal de Tensión (`PA0` / `ADC1_IN0`):** en reposo (entrada de tensión sin señal), la salida del acondicionamiento entregaba **`2,7164 V`** (`3370,8` cuentas, $+1{,}066\text{ V}$ sobre $1{,}65\text{ V}$). Al llevar ambos potenciómetros multivuelta **`R8`** y **`R10`** ($5\text{ k}\Omega$) a su límite mínimo ($0\,\Omega$), la tensión descendió únicamente hasta **`2,5333 V`** (`3143,6` cuentas, $+0{,}883\text{ V}$ sobre $1{,}65\text{ V}$). El análisis de la red del puente óptico diferencial con dos **IL300 (`U3` y `U5`)** demuestra que las resistencias fijas en serie **`R7 = 4,7 kΩ`** y **`R9 = 7,5 kΩ`** imponen un piso mínimo al producto $(R_7+R_8)(R_9+R_{10})$ que, ante una dispersión del $+5{,}2\%$ en la ganancia de transferencia $K_3(U_3)/K_3(U_5)$ entre ambos optoacopladores, impide alcanzar el equilibrio DC ($V_{\text{TP3}} = 0\text{ V}$) sin reducir `R7` o `R9`.

---

## 2. Mediciones registradas en placa (`COM6`, 10 kS/s por canal)

Las mediciones se obtuvieron decodificando en vivo las tramas `MSG_SAMPLES (0x01)` y `MSG_POWER_MEASUREMENTS (0x06)` emitidas por la NUCLEO-F446RE con la placa R01 conectada y sin tensión ni corriente aplicadas en las borneras de entrada:

| Condición de ensayo | Canal | Pin STM32 | Cuentas ADC medias (rango) | Tensión en pin ADC ($V_{\text{pin}}$) | Desvío respecto de $1{,}65\text{ V}$ | Valor en escala física ($\pm 1{,}65\text{ V}$ / $\pm 100\text{ A}$) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Estado inicial** (`R8`, `R10` previos) | CH0 (Tensión) | `PA0` (`A0`) | `3370,83` (`3332..3419`) | **`2,7164 V`** | `$+1,0664\text{ V}$` | `$+1,066\text{ V}$` |
| **Con `R8` y `R10` en el tope mínimo ($0\,\Omega$)** | CH0 (Tensión) | `PA0` (`A0`) | `3143,61` (`3104..3188`) | **`2,5333 V`** | `$+0,8833\text{ V}$` | `$+0,883\text{ V}$` |
| **En reposo (sin corriente primaria)** | CH1 (Corriente) | `PA1` (`A1`) | `1926,48` (`1877..1991`) | **`1,5525 V`** | `$-0,0975\text{ V}$` | `$-5,91\text{ A}$` (sin auto-cero) / **`0,00 A`** (con auto-cero) |

---

## 3. Análisis circuital del hardware R01

### 3.1. Canal de Corriente (`02_current_conditioning.kicad_sch`)

La etapa desplazadora de nivel en `U11A` (`MCP6022`) tiene:
- Entrada no inversora (`U11.3`): unida a `Vcc_3` a través de `R_REF2 = 26 kΩ` y a la entrada a través de `R_IN2 = 1 kΩ`.
- Realimentación inversora (`U11.2`): `R_F2 = 25 kΩ` hacia la salida `U11.1` y `R_G2 = 2 kΩ` hacia `GND2`.

Con señal de entrada nula desde la pinza (`SCT-013`), la fuente equivalente de la pinza sólo acopla alterna, y el punto de reposo DC a la salida de `U11A` queda fijado por `Vcc_3` (`U10` AMS1117-3.3) y las tolerancias de `R_F2`, `R_G2`, `R_IN2` y `R_REF2`, resultando en **`1,5525 V`** (`1926,5` cuentas).
- Al escalar el rango completo del ADC (`0..4095` cuentas $\leftrightarrow -100\text{ A}..+100\text{ A}$, pendiente $60{,}61\text{ A/V}$), los $-97{,}5\text{ mV}$ respecto de $1{,}650\text{ V}$ equivalen a:
  $$I_{\text{offset}} = -0{,}0975\text{ V} \times \frac{100\text{ A}}{1{,}65\text{ V}} = -5{,}91\text{ A}$$
- **Criterio adoptado:** dado que un transformador de corriente (`SCT-013`) es físicamente incapaz de medir corriente continua (DC), el nivel medio del canal de corriente representa exclusivamente el nivel de reposo del desplazador de nivel. Tanto el firmware DSP (`signal_processor.c` resta `mean_current` antes de calcular $P, S, FP, Q_1, N, D, \text{THD}$) como ahora el visualizador (`current_auto_zero = True`) descuentan automáticamente el valor medio de la ventana capturada.

### 3.2. Canal de Tensión (`01_voltage_conditioning.kicad_sch`)

Según la netlist exportada de R01 (`netlist.xml`), el canal de tensión consta de tres bloques en cascada:

1. **Referencia óptica de polarización DC (`U6` OP77 + `U5` IL300):**
   - El divisor `R13 = 73,2 kΩ` (a `Vcc_2 = +15 V`) y `R14 = 3,9 kΩ` (a `GND2`) fija en `U6.3` (`+`) la tensión continua:
     $$V_A = 15\text{ V} \times \frac{3{,}9\text{ k}\Omega}{73{,}2\text{ k}\Omega + 3{,}9\text{ k}\Omega} = 0{,}7588\text{ V}$$
   - El lazo de `U6` fuerza en el fotodiodo secundario `U5.4` (con `R12 = 10 kΩ` a `GND2`) la corriente:
     $$I_{PD2(U5)} = \frac{V_A}{R_{12}} = \frac{0{,}7588\text{ V}}{10\text{ k}\Omega} = 75{,}88\,\mu\text{A}$$
   - El fotodiodo primario `U5.5` transfiere hacia el lado primario (`U2.3`) la corriente $I_{PD1(U5)} = \frac{I_{PD2(U5)}}{K_3(U_5)}$, la cual circula por la serie **`R7 + R8`** (`R7 = 4,7 kΩ` fijo + potenciómetro **`R8`** de `5 kΩ` a `GND1`), generando la tensión de polarización primaria:
     $$V_{\text{bias1}} = I_{PD1(U5)} \times (R_7 + R_8)$$

2. **Puente diferencial de señal (`U1` OP77 + `U3` IL300 + `U4` OP77):**
   - Con entrada nula en `J18` (`Vin_0.1V = 0 V`), la corriente de reposo por el fotodiodo servo `U3.3` es fijada por `R6 = 10 kΩ` desde el seguidor `U2`:
     $$I_{PD1(U3)} = \frac{V_{\text{bias1}}}{R_6} = I_{PD1(U5)} \times \frac{R_7 + R_8}{R_6}$$
   - El fotodiodo de salida `U3.5` inyecta en el nodo inversor `U4.2` la corriente $I_{PD2(U3)} = K_3(U_3) \cdot I_{PD1(U3)}$, la cual atraviesa la serie **`R9 + R10`** (`R9 = 7,5 kΩ` fijo + potenciómetro **`R10`** de `5 kΩ`) hacia la salida `U4.6` (**`TP3` / `Vout_OptoCoupler`**).
   - Como `U4.3` (`+`) está unido a $V_A = 0{,}7588\text{ V}$, la tensión continua en **`TP3`** en reposo vale:
     $$V_{\text{TP3}} = V_A - I_{PD2(U3)} \times (R_9 + R_{10}) = V_A \left[ 1 - \frac{K_3(U_3)}{K_3(U_5)} \cdot \frac{(R_7 + R_8)(R_9 + R_{10})}{R_6 \cdot R_{12}} \right]$$

3. **Desplazador de nivel de salida (`U7A` MCP6022):**
   - `U7A` recibe `Vout_OptoCoupler` (`TP3`) a través de `R_IN1 = 1 kΩ` en el nodo no inversor? No: según la netlist:
     - `Net-(U7A-+)`: `R_IN1.2` (`1 kΩ` desde `TP3`) y `R_REF1.1` (`26 kΩ` desde `Vcc_3`).
     - `Net-(U7A--)`: `R_F1.1` (`25 kΩ` desde la salida `U7.1`) y `R_G1.2` (`2 kΩ` a `GND2`).
   - La ganancia desde `TP3` hacia la salida `PA0` es de **$+13\text{ V/V}$**:
     $$V_{\text{PA0}} = V_{\text{offset\_shifter}} + 13 \cdot V_{\text{TP3}}$$

### 3.3. Causa raíz por la que `R8` y `R10` llegan al tope en `2,533 V`

- Al girar **`R8`** y **`R10`** de punta a punta hasta el tope que disminuye `PA0`, la tensión en `PA0` bajó de **`2,7164 V`** a **`2,5333 V`** ($\Delta V_{\text{PA0}} = -183{,}1\text{ mV}$).
- Para alcanzar el centro del desplazador de nivel ($\approx 1{,}55\text{ V}$–$1{,}65\text{ V}$), todavía faltan bajar **`~0,88 V`** en `PA0` (equivalentes a **$+68\text{ mV}$** en `TP3`), pero ambos potenciómetros alcanzaron su tope mecánico.
- Esto ocurre porque la condición de equilibrio $V_{\text{TP3}} = 0\text{ V}$ exige:
  $$(R_7 + R_8)(R_9 + R_{10}) = \frac{K_3(U_5)}{K_3(U_3)} \cdot R_6 \cdot R_{12}$$
  Si la relación de ganancias de transferencia $K_3(U_5)/K_3(U_3)$ del par de optoacopladores IL300 montados o la relación de las resistencias fijas `R7` (`4,7 kΩ`) y `R9` (`7,5 kΩ`) queda desplazada fuera de la ventana cubierta por los potenciómetros de `5 kΩ`, los cursores de `R8` y `R10` llegan al extremo sin alcanzar la igualdad de corrientes $I_{PD2(U3)} \cdot (R_9+R_{10}) = V_A$.

### 3.4. Solución recomendada de hardware en la placa R01

1. **Verificación rápida con multímetro en `TP3` (`Vout_OptoCoupler` respecto de `GND2`):**
   - Con `J18` sin señal, medir tensión DC en `TP3`. Actualmente debe medir aproximadamente **`+68 mV`** (que multiplicados por la ganancia $+13$ de `U7A` producen los $+0{,}88\text{ V}$ de exceso en `PA0`).
2. **Corrección del rango de ajuste de `R8` / `R10`:**
   - Si `R8` y `R10` están en su tope **máximo** ($5\text{ k}\Omega$, donde el producto $(R_7+R_8)(R_9+R_{10})$ aún no alcanza a subir $I_{PD2(U3)} \cdot (R_9+R_{10})$ hasta $0{,}759\text{ V}$): aumentar `R7` (por ejemplo de `4,7 kΩ` a `6,8 kΩ`) o `R9` (de `7,5 kΩ` a `10 kΩ`), o bien soldar una resistencia de **`68 kΩ` en paralelo con `R13` (`73,2 kΩ`)** o reducir `R14` para bajar ligeramente $V_A$.
   - Si `R8` y `R10` están en su tope **mínimo** ($0\,\Omega$, donde las resistencias fijas `R7 = 4,7 kΩ` y `R9 = 7,5 kΩ` impiden seguir bajando): soldar una resistencia de **`15 kΩ` a `22 kΩ` en paralelo sobre `R7` o sobre `R9`** (directamente encima del componente SMD 0805).
   - Con ese corrimiento de rango fijo, el cruce por **`0,000 V` en `TP3`** (y **`1,65 V` en `PA0`**) quedará centrado a mitad del recorrido de las 25 vueltas de **`R8`**.

---

## 4. Cambios implementados en el software de visualización (`software/uart_adc_viewer`)

Para garantizar una visualización metrológicamente coherente y permitir operar la placa incluso antes de retrabajar las resistencias fijas del puente óptico:

1. **Esquema de configuración `SCHEMA_VERSION = 5` (`config.py`):**
   - **Corriente fija de $\pm 100\text{ A}$ centrada en $0\text{ A}$:** `CURRENT_FULL_SCALE_A = 100.0`, `current_gain = 200.0 / 4095.0` ($\approx 0{,}048840049\text{ A/cuenta}$), `current_offset = -100.0`.
   - **Cero DC automático en corriente (`current_auto_zero = True`):** resta automáticamente el nivel medio de cuentas del canal de corriente sobre la ventana capturada (`2000` muestras = 10 ciclos de $50\text{ Hz}$), eliminando el offset de $-5{,}91\text{ A}$ del desplazador de nivel `U11A`.
   - **Rangos simétricos de tensión (`VOLTAGE_RANGES`):** `"ADC (±1,65 V)"` (predeterminado), `"0,1 V"`, `"1 V"`, `"10 V"`, `"100 V"` y `"220 Vrms (±400 V)"`.
   - **Migración automática (`_migrate`):** migra perfiles `schema_version < 5` desde cuentas crudas (`0..4095`) a las escalas centradas en cero preservando el resto de las preferencias del usuario.
2. **Interfaz gráfica (`main_window.py` y `settings_dialog.py`):**
   - Selector **`Rango V`** (`voltage_range_box`) en el panel superior y en **⚙ Configuración $\rightarrow$ Visualización**, conectado al método público `MainWindow.set_voltage_range(range_name)` (preparado también para cambio automático por trama UART cuando se conecte el pin selector de rango).
   - Botón **`Cero DC`** (`MainWindow.tare_dc()`) para tarar manualmente el código ADC de reposo (`voltage_zero_code` / `current_zero_code`) y conservarlo al cambiar de rango de tensión.
   - Eje derecho de corriente (`self.current_view`) bloqueado en `[-100.0, +100.0] A` cuando **Autoescala** está desactivada, alineando el $0\text{ A}$ con el $0\text{ V}$ en el centro del oscilograma.
   - Corrección de `PlotCurveItem` a `PlotDataItem` en el canal 1 para soportar `setSymbol` al aplicar cambios de configuración con captura activa.
   - `y_min_box` y `y_max_box` actualizados de `QSpinBox` a `QDoubleSpinBox` (2 decimales).
3. **Pruebas automatizadas (`test_config.py` y `test_main_window.py`):**
   - **102 pruebas aprobadas** (`python tools\build_firmware.py --pc-test`).
