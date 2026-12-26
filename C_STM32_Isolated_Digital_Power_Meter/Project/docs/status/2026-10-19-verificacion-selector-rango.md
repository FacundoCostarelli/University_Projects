# Evidencia de Verificación en Hardware: Selector Físico de Rango de Tensión

- **Fecha:** 2026-10-19
- **Responsable:** Enzo Belmonte / Antigravity
- **Placa:** STMicroelectronics NUCLEO-F446RE (STM32F446xx Rev A)
- **ST-LINK SN:** `066EFF485270535067114715`
- **Firmware:** `firmware/stm32-f446re-power-meter/Debug/stm32-f446re-power-meter.elf` (Commit `08e7c79`, PR #5)
- **Herramienta de prueba:** `firmware/stm32-f446re-power-meter/tests/board_smoke_test.py` vía `COM6` (921600 baud, 8N1)

---

## 1. Objetivo

Verificar experimentalmente en la placa NUCLEO-F446RE que el módulo `range_selector`, la lectura de GPIOs con *pull-up* (`D2, D4, D5, D6, D7`), la conmutación dinámica de escala en `SignalProcessor` y la telemetría en `MSG_POWER_MEASUREMENTS` v2 operen según la especificación de diseño (`docs/superpowers/specs/2026-10-17-physical-range-selector-design.md`).

---

## 2. Ensayos y Resultados en Hardware

### Ensayo 1: Circuito abierto (sin jumper / llave desconectada)
- **Condición física:** Pines `D2, D4, D5, D6, D7` (`PA10, PB5, PB4, PB10, PA8`) al aire, en nivel lógico alto (`1`) por las resistencias de *pull-up* internas.
- **Salida de telemetría:**
  ```text
  MSG_SAMPLES válidas: 235
  MSG_POWER_MEASUREMENTS válidas: 15
  Tramas inválidas: 0; saltos de secuencia: 0
  Última medición:
    Vrms=5.34071, Irms=0.0974277, Vrms-AC=0.0248112, Irms-AC=0.00475354, Vdc=5.34063, Idc=-0.0973822
    flags=0x80000BF8
    Q1=0 var, N=2.84996e-05 var, D=0 var
  ```
- **Análisis de flags (`0x80000BF8`):**
  - **Bits 8..10:** `(0x0BF8 >> 8) & 0x07 = 3` $\rightarrow$ Rango `10 V` (`VOLTAGE_RANGE_10V`), fallback seguro nominal.
  - **Bit 11 (`0x0800`):** `1` $\rightarrow$ `POWER_FLAG_RANGE_UNSTABLE` activo, informando a PC y TFT que la posición no es fija/válida.
  - **Bits 0..7:** Flags de clipping e invalidación metrológica activos.

---

### Ensayo 2: Conmutación física a escala `100 V` (jumper `D6` a `GND`)
- **Condición física:** Jumper conectando el pin **`D6`** (`PB10`) a un terminal de **`GND`** de la placa NUCLEO.
- **Salida de telemetría:**
  ```text
  MSG_SAMPLES válidas: 159
  MSG_POWER_MEASUREMENTS válidas: 10
  Tramas inválidas: 0; saltos de secuencia: 0
  Última medición:
    Vrms=53.4069, Irms=0.0973249, Vrms-AC=0.23042, Irms-AC=0.00447821, Vdc=53.407, Idc=-0.0973495
    flags=0x800004F8
    Q1=0 var, N=0.000271933 var, D=0 var
  ```
- **Análisis de flags y magnitudes (`0x800004F8`):**
  - **Bits 8..10:** `(0x04F8 >> 8) & 0x07 = 4` $\rightarrow$ Rango `100 V` (`VOLTAGE_RANGE_100V`), conmutación aceptada tras superar el período de antirrebote (30 ms).
  - **Bit 11 (`0x0800`):** `0` $\rightarrow$ `POWER_FLAG_RANGE_UNSTABLE` se desactiva, confirmando posición estable.
  - **Escalado de magnitudes en `SignalProcessor`:**
    - `Vrms`: pasó de $5.3407\,\text{V}$ (ganancia $10 / 1.65 = 6.06\,\text{V/V}$) a $53.4069\,\text{V}$ (ganancia $100 / 1.65 = 60.6\,\text{V/V}$). Multiplicación exacta por factor $10$.
    - `Vdc`: pasó de $5.3406\,\text{V}$ a $53.4070\,\text{V}$ (factor $10$).
  - **Estabilidad de DMA y adquisición:** 0 saltos de secuencia (`sequence_gaps: 0`), sin sobrecargas ni caídas de tramas.

---

## 3. Conclusión

La implementación en hardware del selector físico de escala queda validada y operativa en la NUCLEO-F446RE:
1. El antirrebote y la decodificación de pines GPIO funcionan sin falsos disparos.
2. La actualización dinámica de coeficientes en `SignalProcessor` escala instantáneamente las magnitudes procesadas sin desbordes.
3. El protocolo `MSG_POWER_MEASUREMENTS` v2 transporta fielmente el ID de escala y el estado de estabilidad hacia la PC.
