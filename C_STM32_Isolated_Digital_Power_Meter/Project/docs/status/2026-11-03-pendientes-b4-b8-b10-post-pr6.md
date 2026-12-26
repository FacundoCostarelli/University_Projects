# Pendientes B4, B8 y B10 después del PR #6

## Contexto

El PR #6 (`feat/pantalla-tft`) fue mergeado en `main` el 03/11/2026. Los
ensayos de pantalla y generador quedaron integrados; este documento conserva
los últimos puntos de seguimiento para continuar el trabajo en un PR separado.

## Pendientes

- **B3: aprobada por Enzo** el 30/10, con la pantalla y el generador del
  26/10 ([comentario en el PR #6](https://github.com/ebelmonteutn/power-meter/pull/6#issuecomment-6530852290)). La comparación con el visor que
  pedía su criterio se cubre en B4.
- **B4:** completar y documentar la verificación pendiente, con la pantalla y
  el visor a la vez: la senoidal de 50 Hz en el rango de 10 V (la señal de
  B3), 30 Hz, 100 Hz y la cuadrada.
- **B8: aprobado el 04/11/2026** deteniendo `TIM2` en caliente, porque con el
  núcleo detenido `HAL_GetTick()` no avanza. La corrida queda como línea de
  base del #12 ([estado](2026-11-04-ensayo-b8-tim2-detenido.md)).
- **B10:** completar y documentar la verificación pendiente.

## Guías

- [B8 con `TIM2` detenido en caliente](../testing/2026-11-04-guia-b8-tim2-detenido.md),
  como se corrió el 04/11.
- [Laboratorio: B4, B10 y la cuadrada de 2 Vpp](../testing/2026-11-05-guia-laboratorio-b4-b10.md),
  con la medición del 3V3 y un bloque opcional con el AFE (M1, M2, `J15` y la
  etiqueta de la pinza).

## Mensajes técnicos trasladados

El último resumen del PR #6 indicó:

- La prueba con generador del 26/10 mostró un error común de aproximadamente
  `-0,6 %` en tensión y corriente, además de un THD de `47,2 %` con onda
  cuadrada.
- El indicador de rango en rojo con una cuadrada de `2 Vpp` debe repetirse con
  el script para confirmar el bit 12; el umbral implementado supone una
  senoidal. La foto fue en el rango de 10 V (`D5`), según Enzo (04/11); la
  prueba de host `check_square_over_range()` cubre ahora 1 V y 10 V.
- Rangos de las fotos del 26/10, confirmados por Enzo el 04/11: 1.ª (1 Vpp,
  recortada) en 10 V, 2.ª (senoidal de 2 Vpp) en 1 V, 3.ª (cuadrada, rango en
  rojo) en 10 V y 4.ª (3 Vpp) en 100 V.
- La corrección de la tensión sin nada conectado fue sólo el cambio de `R7` a
  5k6, en el hardware; ya está contemplada en la predicción de M2.
- El tiempo de `process_adc_block` de la P3 (1,39 a 3,11 ms) no tiene anotada
  la configuración y no se puede recuperar. En Release, que es lo que se
  graba, cumple igual; el margen en Debug con el retardo activo se mide con la
  instrumentación permanente del #12.
- La propuesta para B8 es detener `TIM2` en caliente.
- Como puntos de atención se mencionaron la prioridad del DMA de los ADC, la
  recuperación de amplitud de la ventana Hann, la saturación del AFE, la
  ventana coherente ante variaciones de frecuencia y la implementación del
  CRC-16 v2.

Este archivo es un registro de trabajo; no declara aprobados B4 ni B10.
