# Physical Range Selector Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implementar la selección de rango de tensión por llave selectora física en los pines Arduino `D2, D4, D5, D6, D7` (`PA10, PB5, PB4, PB10, PA8`) con escala por defecto `10 V` ($\pm 10\,\text{V}$), actualizando dinámicamente el escalado en el STM32 y sincronizando automáticamente el visor de PC (`uart_adc_viewer`) mediante `MSG_POWER_MEASUREMENTS` v2.

**Architecture:** Se crea el módulo independiente `range_selector.h/.c` con antirrebote de $30\,\text{ms}$ y respaldo lógico `10 V` luego de $100\,\text{ms}$ sin posición activa. Una nueva posición única se acepta tras 30 ms estables, incluso si aparece antes de vencer los 100 ms. Mientras no haya una posición estable válida, el firmware marca la medición inválida. `J18` se cablea conforme al pinout del netlist R01, sujeto a cotejo con el PCB recibido. En `signal_processor.c` se agrega `signal_processor_set_channel_calibration()` para aplicar coeficientes nominales y reiniciar la ventana. Los coeficientes no acreditan calibración física.

**Tech Stack:** C11, STM32F4xx HAL, Python 3.11+ / PyQt6 / pytest.

**Spec:** `docs/superpowers/specs/2026-10-17-physical-range-selector-design.md`

## Global Constraints

- Código en inglés, comentarios y bloques Doxygen (`/*! @brief ... */`) en español.
- Estilo C de la cátedra: llaves Allman, `snake_case` para funciones/variables, `UPPER_CASE` para macros/enums, `PascalCase` para structs/typedefs, punteros `Type *p`, variables declaradas al inicio de cada función, sin variables globales en módulos de librería, funciones de menos de 40 líneas.
- No modificar el tamaño de `MSG_POWER_MEASUREMENTS` v2 (72 bytes).
- La escala lógica de respaldo tanto en firmware (`range_selector_init`) como en `software/uart_adc_viewer/adc_viewer/config.py` (`DEFAULT_VOLTAGE_RANGE`) es **`10 V`** (`VOLTAGE_RANGE_10V = 3`). Los coeficientes son nominales; el firmware mantiene `MEAS_FLAG_INVALID` mientras el selector no informe una posición estable.

## Review Focus

- Transición *break-before-make* (`active_low_mask == 0x00`) de menos de $100\,\text{ms}$ al girar entre dos posiciones (ej. de `1 V` a `100 V`): no debe caer transitoriamente a `10 V` ni reiniciar la ventana dos veces.
- Múltiples bits en bajo simultáneamente (`active_low_mask = 0x03`, contacto puenteado): debe ignorarse y mantener la escala activa previa.
- Tramas `MSG_POWER_MEASUREMENTS` con `voltage_range_id == 0` (tramas grabadas o simulador sin selector): el visor de PC no debe sobrescribir la selección manual del usuario cuando `voltage_range_id == 0`.
- Cambio de rango en `signal_processor_set_channel_calibration()`: debe invocar `signal_processor_reset()` para que ninguna ventana combine muestras de dos ganancias distintas.
- Pin `D3` (`PB3` / `SWO_Pin`) de la Nucleo-F446RE: no debe reconfigurarse ni incluirse en la máscara de pines del selector.
- Arranque con todos los contactos abiertos: rango lógico 10 V, estado de selector inválido y mediciones inválidas hasta 30 ms de posición única estable.
- Cambio de posición: si aparece una posición nueva antes de los 100 ms de espera por circuito abierto, aceptarla tras sus 30 ms estables; no sumar 100 + 30 ms. Durante contacto abierto, rebote o estado múltiple, invalidar resultados.
- Cableado primario basado en netlist local: `J18.1=GND1`, `J18.2=220Vrms`, `.3=100V`, `.4=10V`, `.5=1V`, `.6=0.1V`. Verificar contra paquete fabricado y medir continuidad/aislamiento antes de conectar.

---

### Task 1: Módulo `range_selector` y actualización dinámica en `signal_processor` (Host C TDD)

**Files:**
- Create: `firmware/stm32-f446re-power-meter/Core/Inc/range_selector.h`
- Create: `firmware/stm32-f446re-power-meter/Core/Src/range_selector.c`
- Modify: `firmware/stm32-f446re-power-meter/Core/Inc/signal_processor.h:54-68`
- Modify: `firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c:233-286`
- Modify: `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`
- Modify: `tools/build_firmware.py` y `docs/audits/evidence/2026-09-05/build_arm.py` (si listan fuentes C explícitamente)

**Interfaces:**
- Consumes: `Calibration`, `SignalProcessor`, `signal_processor_reset()`
- Produces:
  - `void range_selector_init(RangeSelector *selector);`
  - `bool range_selector_update(RangeSelector *selector, uint8_t active_low_mask, uint32_t now_ms, VoltageRangeId *new_range);`
  - `VoltageRangeId range_selector_get_active(const RangeSelector *selector);`
  - `bool range_selector_is_position_valid(const RangeSelector *selector);`
  - `void range_selector_get_calibration(VoltageRangeId range_id, Calibration *calibration);`
  - `bool signal_processor_set_channel_calibration(SignalProcessor *processor, uint8_t channel, const Calibration *calibration);`

- [x] **Step 1: Write the failing tests in `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`**

Agregar asserts en `test_signal_tools.c` verificando:
1. `range_selector_init(&selector)` fija `range_selector_get_active(&selector) == VOLTAGE_RANGE_10V` y `range_selector_get_calibration(VOLTAGE_RANGE_10V, &cal)` entrega `gain == 10.0f / 1.65f` y `offset == -10.0f`.
2. Con `active_low_mask = 0x01U` (`D2` / `0,1 V`), a `t = 10 ms` y `t = 29 ms` retorna `false`, y a `t = 40 ms` retorna `true` con `new_range == VOLTAGE_RANGE_0V1`.
3. Al iniciar con `active_low_mask = 0x00U`, el rango lógico queda en 10 V pero `range_selector_is_position_valid()` es falso; tras 100 ms + 30 ms se mantiene ese respaldo y sigue inválido.
4. Desde un rango activo, al abrir todos los contactos, la posición se invalida inmediatamente. Si una posición única aparece antes de 100 ms, se acepta al cumplir 30 ms estables sin esperar el fallback; si el circuito sigue abierto 100 ms, el rango lógico vuelve a 10 V y permanece inválido.
5. Una posición nueva con rebote reinicia el antirrebote; no se considera válida hasta 30 ms estables. Al cerrar el contacto estable, la posición pasa a válida y se informa una sola vez, incluso si vuelve al rango lógico previo. En ese caso también se reinicia la ventana, sin reaplicar coeficientes idénticos.
6. Con dos bits activos (`active_low_mask = 0x03U`), se invalida la posición y conserva el rango lógico previo sin aplicar una calibración nueva.
7. `signal_processor_set_channel_calibration(&processor, 0U, &cal)` actualiza la escala del canal 0 y limpia `pair_count`.

- [x] **Step 2: Run host unit tests to verify failure**

Run: `python tools/build_firmware.py --test`
Expected: FAIL (`range_selector.h: No such file or directory`).

- [x] **Step 3: Implement `range_selector.h`, `range_selector.c`, and `signal_processor_set_channel_calibration()`**

Crear `range_selector.h` y `range_selector.c` siguiendo la sección 3 de la spec (`docs/superpowers/specs/2026-10-17-physical-range-selector-design.md`) e implementar `signal_processor_set_channel_calibration()` en `signal_processor.c`. Añadir `range_selector.c` al comando de compilación de `test_signal_tools` en `tools/build_firmware.py`.

- [x] **Step 4: Run host unit tests to verify they pass**

Run: `python tools/build_firmware.py --test`
Expected: PASS.

---

### Task 2: Integración GPIO (`D2, D4, D5, D6, D7`) y `flags` en Firmware STM32

**Files:**
- Modify: `firmware/stm32-f446re-power-meter/Core/Inc/main.h:60-78`
- Modify: `firmware/stm32-f446re-power-meter/Core/Inc/telemetry.h:20-35`
- Modify: `firmware/stm32-f446re-power-meter/Core/Src/main.c:20-98,102-116,263-315,456-496`

**Interfaces:**
- Consumes: `RangeSelector`, `signal_processor_set_channel_calibration()`
- Produces: Lectura de `PA10 (D2)`, `PB5 (D4)`, `PB4 (D5)`, `PB10 (D6)` y `PA8 (D7)` con `GPIO_PULLUP`, actualización en el lazo `while (1)` y empaquetado de `MEAS_FLAG_ENCODE_VOLTAGE_RANGE(active_range)` en `measurement_flags`.

- [x] **Step 1: Define GPIO pins in `main.h` and range flag macros in `telemetry.h`**

En `main.h`:
- Definir `RANGE_0V1_Pin` (`GPIO_PIN_10`, `GPIOA`), `RANGE_1V_Pin` (`GPIO_PIN_5`, `GPIOB`), `RANGE_10V_Pin` (`GPIO_PIN_4`, `GPIOB`), `RANGE_100V_Pin` (`GPIO_PIN_10`, `GPIOB`), `RANGE_220VRMS_Pin` (`GPIO_PIN_8`, `GPIOA`).

En `telemetry.h`:
- Definir `MEAS_FLAG_VOLTAGE_RANGE_SHIFT 8U`, `MEAS_FLAG_VOLTAGE_RANGE_MASK (0x7UL << 8U)` y `MEAS_FLAG_ENCODE_VOLTAGE_RANGE(id)`.

- [x] **Step 2: Configure pull-up inputs and poll `range_selector` in `main.c`**

En `MX_GPIO_Init()` (`main.c`):
- Configurar `PA8 | PA10` en `GPIOA` y `PB4 | PB5 | PB10` en `GPIOB` como `GPIO_MODE_INPUT` con `GPIO_PULLUP`.
En `main.c`:
- Inicializar `range_selector_init(&voltage_range_selector)` y usar `range_selector_get_calibration(VOLTAGE_RANGE_10V, ...)` como calibración inicial del canal 0 (`10 V` por defecto).
- En el lazo principal, leer los 5 pines, armar `active_low_mask` y llamar a `range_selector_update(&voltage_range_selector, active_low_mask, HAL_GetTick(), &new_range)`. Ante pérdida de validez, marcar inválida la adquisición. Cuando vuelve a válido, reiniciar la ventana; aplicar `signal_processor_set_channel_calibration()` sólo si `new_range` difiere de la calibración activa.
- En `base_measurement_flags()`, incluir `MEAS_FLAG_ENCODE_VOLTAGE_RANGE(range_selector_get_active(&voltage_range_selector))` y `MEAS_FLAG_INVALID` cuando `range_selector_is_position_valid()` sea falso. Mantener inválidos los resultados mientras el contacto esté abierto, rebotando o ambiguo, y descartar la ventana parcial al aceptar un nuevo rango.
- Confirmar `J18` contra el hardware fabricado antes de cablear. No conectar tensión hasta documentar identificación del paquete, continuidad y aislamiento entre ambos polos y respecto de la Nucleo.

- [x] **Step 3: Build STM32 firmware in Debug and Release**

Run: `python tools/build_firmware.py --build`
Expected: PASS (`0 errors, 0 warnings` en Debug y Release).

---

### Task 3: Escala por defecto `10 V` y cambio automático de rango en `uart_adc_viewer`

**Files:**
- Modify: `software/uart_adc_viewer/adc_viewer/config.py:25-43`
- Modify: `software/uart_adc_viewer/adc_viewer/protocol.py:15-40,120-165`
- Modify: `software/uart_adc_viewer/adc_viewer/main_window.py:18-26,295-317`
- Test: `software/uart_adc_viewer/tests/test_config.py`
- Test: `software/uart_adc_viewer/tests/test_protocol.py`
- Test: `software/uart_adc_viewer/tests/test_main_window.py`

**Interfaces:**
- Consumes: `MEAS_FLAG_VOLTAGE_RANGE_MASK` (`0x7 << 8`) en `MSG_POWER_MEASUREMENTS` v2
- Produces: `DEFAULT_VOLTAGE_RANGE = "10 V"`, `VOLTAGE_RANGE_BY_ID`, `PowerMeasurementFrame.voltage_range_id` y actualización automática de `MainWindow.set_voltage_range()`.

- [x] **Step 1: Write failing tests in `test_config.py`, `test_protocol.py`, and `test_main_window.py`**

1. En `test_config.py`: verificar `DEFAULT_VOLTAGE_RANGE == "10 V"` y que una configuración por defecto inicia en `"10 V"` (`y_min == -10.0`, `y_max == 10.0`).
2. En `test_protocol.py`: verificar que un `PowerMeasurementFrame` con `flags = (4 << 8)` expone `frame.voltage_range_id == 4`.
3. En `test_main_window.py`: verificar que al procesar un `PowerMeasurementFrame` con `flags = (5 << 8)`, `window.voltage_range_box.currentText()` cambia automáticamente a `"220 Vrms (±400 V)"`, y que con `flags = 0` (`voltage_range_id == 0`) se preserva la escala manual actual.

- [x] **Step 2: Run pytest to verify failure**

Run: `python -m pytest software/uart_adc_viewer`
Expected: FAIL en los nuevos tests.

- [x] **Step 3: Implement `DEFAULT_VOLTAGE_RANGE = "10 V"`, `voltage_range_id`, and auto-switching in `main_window.py`**

Actualizar `config.py`, `protocol.py` y `main_window.py` según la sección 4 de la spec.

- [x] **Step 4: Run full pytest suite to verify**

Run: `python -m pytest software/uart_adc_viewer`
Expected: PASS (100% de las pruebas aprobadas).
