# Prueba de descarte por buffers UART ocupados

**Fecha:** 29 de septiembre de 2026  
**Hallazgo:** F01 de la auditoría de firmware y software del 28/09

## Objetivo

Verificar que, cuando los dos buffers de transmisión UART están ocupados, una
trama descartada consume igualmente un número de secuencia y que las tramas
posteriores permiten detectar el hueco en el receptor.

## Harness

El caso está implementado en
`firmware/stm32-f446re-power-meter/tests/test_telemetry_buffer_drop.c`. El harness
enlaza `Core/Src/telemetry.c` con un doble de `HAL_UART_Transmit_DMA()` y:

1. encola dos tramas, dejando una transmitiendo y otra lista;
2. encola una tercera trama, que debe descartarse;
3. comprueba `telemetry_dropped_frame_count == 1`;
4. completa la primera transmisión y habilita la segunda;
5. decodifica las dos tramas capturadas y exige secuencias `0` y `1`.

El resultado esperado demuestra que la trama descartada no reutiliza la
secuencia `2`; el receptor puede observar el salto cuando llegue una trama
posterior.

## Ejecución

La prueba debe compilarse con la misma toolchain ARM del firmware, incluyendo
`tests/test_telemetry_buffer_drop.c` y
`Core/Src/telemetry.c`, junto con los headers HAL/CMSIS del proyecto. En esta
sesión no pudo ejecutarse porque el entorno no tiene `arm-none-eabi-gcc`, GCC
host, MinGW ni WSL disponibles.

Por lo tanto, F01 permanece **resuelto en código y con harness preparado**,
pero la ejecución del caso de buffers ocupados sigue pendiente. El smoke test
de la NUCLEO tampoco fuerza esa condición.

---

## Actualización del 19 de octubre de 2026 — la prueba ya se ejecuta

Lo de arriba queda como antecedente: la ejecución **ya no está pendiente**.

El harness se compila ahora contra los sustitutos de
`firmware/stm32-f446re-power-meter/tests/host_stubs`, que proveen el `UART_HandleTypeDef`
y los intrínsecos de sección crítica que `telemetry.c` necesita, y corre con
GCC de host dentro de `python tools/build_firmware.py --test`. Resultado:
**aprobado**. Se le agregó una comprobación: después de liberar el segundo
buffer, la trama siguiente sale con la secuencia `3`, de modo que el hueco que
el descarte deja es observable desde el receptor.

Eso convierte a F01 en **resuelto y ejecutado**, y da la explicación del
síntoma que apareció en la placa tres semanas después: los 7 saltos de
secuencia del ensayo B2 del 18/10/2026, con 0 tramas inválidas y sin ninguna
discontinuidad del ADC. El análisis está en
[docs/status/2026-10-19-diagnostico-saltos-de-secuencia-b2.md](../../status/2026-10-19-diagnostico-saltos-de-secuencia-b2.md).

Lo que la prueba sigue sin decir es **cada cuánto** ocurre el descarte: eso
depende de cuánto bloquee el lazo principal, porque `telemetry_poll()` es lo
único que arranca la transmisión siguiente. El smoke test de la NUCLEO
tampoco fuerza la condición a propósito, pero ahora cuenta las ventanas con
`MEAS_FLAG_ADC_DISCONTINUITY` y las tramas faltantes, con lo que distingue una
pérdida de muestras de una pérdida de tramas.

