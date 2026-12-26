# Especificación de Diseño: Cambio de Escala de Tensión por Llave Selectora Física (STM32 + Visor PC)

- **Fecha:** 2026-10-17
- **Estado:** Implementado, verificado en hardware (NUCLEO-F446RE) e integrado en `main` (PR #5)
- **Módulos afectados:**
  - `firmware/stm32-f446re-power-meter/Core/Inc/range_selector.h` *(nuevo)*
  - `firmware/stm32-f446re-power-meter/Core/Src/range_selector.c` *(nuevo)*
  - `firmware/stm32-f446re-power-meter/Core/Inc/signal_processor.h`
  - `firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c`
  - `firmware/stm32-f446re-power-meter/Core/Inc/telemetry.h`
  - `firmware/stm32-f446re-power-meter/Core/Inc/main.h`
  - `firmware/stm32-f446re-power-meter/Core/Src/main.c`
  - `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`
  - `software/uart_adc_viewer/adc_viewer/config.py`
  - `software/uart_adc_viewer/adc_viewer/protocol.py`
  - `software/uart_adc_viewer/adc_viewer/main_window.py`
  - `software/uart_adc_viewer/tests/test_config.py`
  - `software/uart_adc_viewer/tests/test_main_window.py`

---

## 1. Propósito y Alcance

En el esquema/netlist local R01, `J18` es un conector de seis pines: el pin 1 es `GND1` y los pines 2 a 6 son, respectivamente, `Vin_220Vrms`, `Vin_100V`, `Vin_10V`, `Vin_1V` y `Vin_0.1V`. La llave propuesta tiene un polo primario que selecciona uno de esos nodos y un polo auxiliar aislado que informa la posición al STM32. Esta asignación describe el diseño CAD local; antes de cablear la placa fabricada se debe cotejar con su paquete/Gerber recibido y confirmar continuidad y aislamiento. No constituye autorización para conectar tensión de red ni evidencia de seguridad eléctrica.

El objetivo de este diseño es:
1. Leer y filtrar con antirrebote (*debounce*) la posición de la llave selectora en el STM32F446RE sobre los pines Arduino **`D2`, `D4`, `D5`, `D6` y `D7`** (preservando `D3`/`PB3` para `SWO`).
2. Usar **`10 V` ($\pm 10\,\text{V}$ nominales de fondo de escala)** como valor de respaldo de la escala lógica cuando ningún pin esté activo. Este respaldo no significa que la ruta analógica esté seleccionada: con la llave desconectada no se garantiza una medición válida y se debe marcar la medición como inválida hasta detectar una posición estable.
3. Actualizar dinámicamente la calibración nominal del canal de tensión en `SignalProcessor` (reiniciando la ventana de acumulación al cambiar de rango para evitar mezclar muestras de escalas distintas) y publicar la escala activa hacia el visor de PC mediante el campo `flags` de `MSG_POWER_MEASUREMENTS (0x06)` v2. La integración TFT queda fuera de alcance mientras no exista un driver integrado en el proyecto STM32 vigente.

---

## 2. Asignación de Pines Hardware y Tabla de Escalas

### 2.1. Mapa de pines en NUCLEO-F446RE (`CN9` Arduino Digital)

Todos los pines se configuran en `MX_GPIO_Init()` como `GPIO_MODE_INPUT` con `GPIO_PULLUP` (activos en nivel bajo `GPIO_PIN_RESET` cuando la llave cierra a `GND`):

| Posición | Conector Arduino | Pin STM32 | Macro en `main.h` | `VoltageRangeId` | Etiqueta en Visor PC (`VOLTAGE_RANGES`) | Fondo de escala nominal ($\pm V_{\text{FS}}$) | Ganancia nominal (`V / V_adc`) | Offset nominal (`V`) |
| :---: | :---: | :---: | :--- | :---: | :--- | :---: | :---: | :---: |
| — | *(Sólo SW)* | — | — | `0` (`VOLTAGE_RANGE_ADC_DIRECT`) | `"ADC (±1,65 V)"` | $1.65\,\text{V}$ | $1.0\,\text{V/V}$ | $-1.65\,\text{V}$ |
| **1** | **`D2`** | **`PA10`** | `RANGE_0V1_Pin` (`GPIOA`, `GPIO_PIN_10`) | `1` (`VOLTAGE_RANGE_0V1`) | `"0,1 V"` | $0.10\,\text{V}$ | $0.10 / 1.65 = 0.06060606\,\text{V/V}$ | $-0.10\,\text{V}$ |
| **2** | **`D4`** | **`PB5`** | `RANGE_1V_Pin` (`GPIOB`, `GPIO_PIN_5`) | `2` (`VOLTAGE_RANGE_1V`) | `"1 V"` | $1.00\,\text{V}$ | $1.00 / 1.65 = 0.60606061\,\text{V/V}$ | $-1.00\,\text{V}$ |
| **3 (Default)** | **`D5`** | **`PB4`** | `RANGE_10V_Pin` (`GPIOB`, `GPIO_PIN_4`) | `3` (`VOLTAGE_RANGE_10V`) | **`"10 V"`** | **$10.0\,\text{V}$** | **$10.0 / 1.65 = 6.06060606\,\text{V/V}$** | **$-10.0\,\text{V}$** |
| **4** | **`D6`** | **`PB10`** | `RANGE_100V_Pin` (`GPIOB`, `GPIO_PIN_10`) | `4` (`VOLTAGE_RANGE_100V`) | `"100 V"` | $100.0\,\text{V}$ | $100.0 / 1.65 = 60.6060606\,\text{V/V}$ | $-100.0\,\text{V}$ |
| **5** | **`D7`** | **`PA8`** | `RANGE_220VRMS_Pin` (`GPIOA`, `GPIO_PIN_8`) | `5` (`VOLTAGE_RANGE_220VRMS`) | `"220 Vrms (±400 V)"` | $400.0\,\text{V}$ | $400.0 / 1.65 = 242.424242\,\text{V/V}$ | $-400.0\,\text{V}$ |

> **Nota sobre `D3` (`PB3`):** Se deja intacto como `SWO_Pin` para no interferir con la interfaz de depuración ST-LINK.

### 2.2. Guía de Cableado Físico (Llave Rotativa de 2 Polos × 5 Posiciones)

La llave selectora rotativa utiliza **dos polos mecánicamente sincronizados y eléctricamente aislados**:
- **Polo A (lado primario, AFE):** común a la entrada de señal `Vin`; las cinco posiciones se conectan a los nodos de rango de `J18`. El retorno de la señal va a `J18.1 (GND1)`. El orden de pines de rango es `J18.2 = 220 Vrms`, `J18.3 = 100 V`, `J18.4 = 10 V`, `J18.5 = 1 V`, `J18.6 = 0,1 V`. Confirmar que el componente de llave sea *break-before-make* y que su tensión, corriente, distancias de fuga y aislamiento sean aptos para la tensión de trabajo antes de definirlo como hardware.
- **Polo B (lado lógico Nucleo):** común a `GND` de la Nucleo; cada posición va a su GPIO correspondiente. No conectar ningún terminal del Polo A con el Polo B, `GND1` ni `GND` de la Nucleo.

```text
   LADO PRIMARIO (AFE R01 - J18)                LADO LÓGICO AISLADO (NUCLEO-F446RE - CN9)
   =============================                =========================================
                                                Pin 4 de CN6 o Pin 7 de CN7 (GND Nucleo)
   Entrada Vin (señal)                              GND Nucleo (CN6.4 o CN7.7)
            │                                         │
       [Común Polo A]                           [Común Polo B]
            │                                         │
     ┌──────┼──────┬──────┬──────┐             ┌──────┼──────┬──────┬──────┐
    Pos1   Pos2   Pos3   Pos4   Pos5          Pos1   Pos2   Pos3   Pos4   Pos5
     │      │      │      │      │             │      │      │      │      │
     ▼      ▼      ▼      ▼      ▼             ▼      ▼      ▼      ▼      ▼
    0,1V   1V     10V   100V   220Vrms         D2     D4     D5     D6     D7
   (J18.6)(J18.5)(J18.4)(J18.3)(J18.2)       (PA10) (PB5)  (PB4)  (PB10)  (PA8)
```

- **Polo B:** usa los *pull-ups* internos del STM32 y cierra a `GND` sólo el GPIO de la posición seleccionada. `D3/PB3` queda reservado para `SWO`.
- **Sin llave o con posición no válida:** el selector lógico conserva `10 V` como rango de respaldo, pero la adquisición debe marcarse inválida y el visor no debe presentarla como una medición válida. El Polo A abierto no selecciona un nodo de `J18`.
- **Límite de evidencia:** el dibujo es una propuesta basada en el netlist local R01. No demuestra que el PCB recibido coincida, ni que la llave o el conjunto cumplan aislamiento/protección. No conectar tensión peligrosa hasta completar esas verificaciones.

### 2.3. Relación de conversión en `SignalProcessor`

En `SignalProcessor`, cada código crudo del ADC ($c \in [0, 4095]$) se convierte a magnitud física mediante:
$$v_{\text{física}}(c) = c \cdot \left(\frac{V_{\text{ref}}}{4095} \cdot \text{gain}\right) + \text{offset}$$
Como primera aproximación nominal, con $V_{\text{ref}} = 3.3\,\text{V}$, se propone $\text{gain} = \frac{V_{\text{FS}}}{1.65\,\text{V}}$ y $\text{offset} = -V_{\text{FS}}$. Esto sólo modela una transferencia lineal simétrica ideal del nodo seleccionado al ADC; no prueba la ganancia, el offset, la linealidad ni el margen de entrada del AFE real. Los coeficientes deberán obtenerse por rango mediante calibración trazable y validarse antes de reportar valores como mediciones físicas.

El modelo ideal predice que:
- $c = 0 \implies v_{\text{física}} = -V_{\text{FS}}$
- $c = 2047.5 \implies v_{\text{física}} = 0.0\,\text{V}$
- $c = 4095 \implies v_{\text{física}} = +V_{\text{FS}}$

Los límites de visualización en `VOLTAGE_RANGES` son nominales y deben mantenerse coherentes con el rango seleccionado; no son evidencia de calibración.

---

## 3. Arquitectura del Módulo `range_selector` (Firmware STM32)

### 3.1.Tipos e Interfaz Pública (`range_selector.h`)

```c
#ifndef POWERMETER_CORE_INC_RANGE_SELECTOR_H_
#define POWERMETER_CORE_INC_RANGE_SELECTOR_H_

#include "signal_tools.h"

#include <stdbool.h>
#include <stdint.h>

#define RANGE_SELECTOR_DEBOUNCE_MS      30U
#define RANGE_SELECTOR_OPEN_FALLBACK_MS 100U
#define RANGE_SELECTOR_PIN_MASK_ALL     0x1FU

typedef enum
{
  VOLTAGE_RANGE_ADC_DIRECT = 0,
  VOLTAGE_RANGE_0V1 = 1,
  VOLTAGE_RANGE_1V = 2,
  VOLTAGE_RANGE_10V = 3,
  VOLTAGE_RANGE_100V = 4,
  VOLTAGE_RANGE_220VRMS = 5
} VoltageRangeId;

typedef struct
{
  VoltageRangeId active_range;
  VoltageRangeId candidate_range;
  uint32_t candidate_since_ms;
  uint32_t open_since_ms;
  bool open_waiting;
  bool position_valid;
  bool initialized;
} RangeSelector;

void range_selector_init(RangeSelector *selector);
bool range_selector_update(RangeSelector *selector,
                           uint8_t active_low_mask,
                           uint32_t now_ms,
                           VoltageRangeId *new_range);
VoltageRangeId range_selector_get_active(const RangeSelector *selector);
bool range_selector_is_position_valid(const RangeSelector *selector);
void range_selector_get_calibration(VoltageRangeId range_id,
                                    Calibration *calibration);

#endif /* POWERMETER_CORE_INC_RANGE_SELECTOR_H_ */
```

### 3.2. Lógica de Decodificación y Antirrebote (`range_selector.c`)

1. **Entrada `active_low_mask` (5 bits, `bit 0 = D2/0,1V`, `bit 1 = D4/1V`, `bit 2 = D5/10V`, `bit 3 = D6/100V`, `bit 4 = D7/220Vrms`)**:
   - Un bit en `1` dentro de `active_low_mask` indica que el pin correspondiente fue leído en nivel bajo (`GPIO_PIN_RESET`, contacto cerrado a `GND`).
2. **Resolución de estados de los pines**:
   - **Un único bit activo (`0x01`, `0x02`, `0x04`, `0x08`, `0x10`)**: corresponde unívocamente a `VOLTAGE_RANGE_0V1` .. `VOLTAGE_RANGE_220VRMS`.
   - **Ningún bit activo (`0x00`, circuito abierto o transición *break-before-make*)**: `position_valid` pasa inmediatamente a falso y la adquisición se marca inválida. Antes de 100 ms se conserva `active_range`. Si permanece abierto durante al menos 100 ms, `VOLTAGE_RANGE_10V` (`ID = 3`) se convierte en el rango lógico de respaldo; el estado sigue inválido mientras no haya un contacto estable. En el arranque se aplica igual: sólo un contacto único estable vuelve válida la posición.
   - **Múltiples bits activos simultáneamente (cortocircuito o transición *make-before-break*)**: se mantiene `active_range`, `position_valid` pasa a falso y la adquisición se marca inválida. La siguiente posición única debe superar el antirrebote antes de volver a válida.
3. **Filtro de antirrebote (`RANGE_SELECTOR_DEBOUNCE_MS = 30 ms`)**:
   - Cuando una posición única aparece, debe mantenerse estable durante al menos $30\,\text{ms}$ (`(uint32_t)(now_ms - candidate_since_ms) >= RANGE_SELECTOR_DEBOUNCE_MS`). Si aparece antes de vencer la espera de circuito abierto, se selecciona al completar esos 30 ms; no se espera primero los 100 ms. Rebotes y lecturas múltiples mantienen `position_valid == false`.
   - Al cumplirse el plazo, `position_valid` pasa a verdadero, `*new_range = active_range` y `range_selector_update()` retorna `true`, incluso si la posición recuperada coincide con el rango lógico anterior. Así la aplicación reinicia la ventana tras cualquier intervalo inválido; sólo actualiza coeficientes si cambió `active_range`.
- Al perder la posición estable, se invalida la adquisición inmediatamente. Tras recuperar una posición estable, se descarta la ventana parcial y sólo se vuelven a publicar resultados válidos cuando se complete una ventana bajo esa posición. La detección por GPIO no sustituye la validación de la secuencia mecánica y eléctrica de conmutación.

### 3.3. Actualización en caliente en `SignalProcessor`

En `signal_processor.h` / `signal_processor.c` se agrega:
```c
bool signal_processor_set_channel_calibration(SignalProcessor *processor,
                                              uint8_t channel,
                                              const Calibration *calibration);
```
- Valida `processor != NULL`, `calibration != NULL`, `channel < processor->channel_count`, `isfinite(calibration->gain)`, `isfinite(calibration->offset)` y `fabsf(calibration->gain) >= 1.0e-6f`.
- Actualiza `config.calibration`, recalcula `physical_units_per_code` y `physical_offset` del canal e invoca `signal_processor_reset(processor)` para descartar cualquier ventana parcial adquirida con la escala anterior.

---

## 4. Transporte en Protocolo UART y Sincronización con el Visor de PC

### 4.1. Codificación en `flags` de `MSG_POWER_MEASUREMENTS (0x06)` v2

Para mantener intacto el tamaño de trama de `MSG_POWER_MEASUREMENTS` v2 (72 bytes de payload), el identificador `VoltageRangeId` (`0..5`) se transporta en los bits `8..10` del campo `flags` (`uint32_t`):

En `firmware/stm32-f446re-power-meter/Core/Inc/telemetry.h`:
```c
#define MEAS_FLAG_VOLTAGE_RANGE_SHIFT   8U
#define MEAS_FLAG_VOLTAGE_RANGE_MASK    (0x7UL << MEAS_FLAG_VOLTAGE_RANGE_SHIFT)
#define MEAS_FLAG_ENCODE_VOLTAGE_RANGE(id) \
  ((((uint32_t)(id)) << MEAS_FLAG_VOLTAGE_RANGE_SHIFT) & MEAS_FLAG_VOLTAGE_RANGE_MASK)
```

En `software/uart_adc_viewer/adc_viewer/protocol.py`:
```python
POWER_FLAG_VOLTAGE_RANGE_SHIFT = 8
POWER_FLAG_VOLTAGE_RANGE_MASK = 0x7 << POWER_FLAG_VOLTAGE_RANGE_SHIFT
```
Y se añade la propiedad `voltage_range_id: int` en `PowerMeasurementFrame` que extrae `(self.flags & POWER_FLAG_VOLTAGE_RANGE_MASK) >> POWER_FLAG_VOLTAGE_RANGE_SHIFT`.

### 4.2. Comportamiento en `uart_adc_viewer` (`config.py` y `main_window.py`)

1. **Escala por defecto `10 V` en `config.py`**:
   - Se actualiza `DEFAULT_VOLTAGE_RANGE = "10 V"`.
   - Se añade el mapa bidireccional entre `VoltageRangeId` (`1..5`) y las claves de `VOLTAGE_RANGES`:
     ```python
     VOLTAGE_RANGE_BY_ID: dict[int, str] = {
         1: "0,1 V",
         2: "1 V",
         3: "10 V",
         4: "100 V",
         5: "220 Vrms (±400 V)",
     }
     ```
2. **Sincronización automática en `MainWindow._power_measurement()`**:
   - Si `block.voltage_range_id` está en `VOLTAGE_RANGE_BY_ID` (`1..5`) y el nombre de rango correspondiente difiere de `self.config.values["scaling"]["voltage_range"]`, se invoca `self.set_voltage_range(target_range)` automáticamente y se registra un evento informativo en el monitor UART (`"Escala física seleccionada: <rango>"`).
   - Si `block.voltage_range_id == 0` (tramas legadas o modo manual), el visor conserva la escala elegida manualmente por el operador en el combo `Rango V`.

---

## 5. Estrategia de Pruebas

1. **Pruebas unitarias de Firmware en Host (`test_signal_tools.c`)**:
   - Inicialización de `RangeSelector` en `VOLTAGE_RANGE_10V` (`ID = 3`, ganancia $6.060606\,\text{V/V}$, offset $-10.0\,\text{V}$).
   - Rechazo de rebotes menores a $30\,\text{ms}$ y aceptación a los $\ge 30\,\text{ms}$ para las 5 posiciones (`D2`, `D4`, `D5`, `D6`, `D7`).
   - Retención de escala durante transición abierta (*break-before-make*) de $50\,\text{ms}$ y caída a `VOLTAGE_RANGE_10V` tras $\ge 100\,\text{ms}$ sin pines activos.
   - Rechazo de lecturas con múltiples bits activos simultáneamente.
   - Verificación de `signal_processor_set_channel_calibration()` comprobando el reinicio de la ventana y el nuevo escalado físico.
2. **Pruebas automatizadas de Visor PC (`pytest software/uart_adc_viewer`)**:
   - Verificar que `DEFAULT_VOLTAGE_RANGE == "10 V"`.
   - Verificar en `test_protocol.py` la decodificación de `voltage_range_id` desde `flags`.
   - Verificar en `test_main_window.py` que al recibir un `PowerMeasurementFrame` con `voltage_range_id` codificado en `flags`, el combo `voltage_range_box` y la escala del oscilograma cambian automáticamente a la escala reportada por el STM32.
3. **Compilación ARM STM32**:
   - Verificar `0 errors, 0 warnings` en Debug y Release con `python tools/build_firmware.py --build`.
