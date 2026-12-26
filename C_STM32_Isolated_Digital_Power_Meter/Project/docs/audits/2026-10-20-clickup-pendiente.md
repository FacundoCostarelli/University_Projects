# Actualización de ClickUp — pantalla TFT — pendiente — 2026-10-20

> **Ampliado el 21/10/2026** con los ensayos de ese día (§1.1) y los cambios
> que implican en §2 y §3. Sigue sin aplicarse nada en ClickUp.

> **Documento de continuación.** Lista las tareas de ClickUp relacionadas con
> la pantalla que hay que actualizar después de los cambios del 20/10/2026 en
> `feat/pantalla-tft` (PR #6). **No se aplicó nada en ClickUp:** el MCP no
> estuvo disponible en la sesión en que se redactó. Los IDs y los estados de
> partida salen de [la actualización del 19/10](2026-10-19-clickup-pendiente.md),
> **no de una lectura nueva del tablero**: antes de tocar nada, releer cada
> tarea, conservar los cambios posteriores y no mover responsables, fechas ni
> dependencias sin pedido explícito.

---

## 1. Qué cambió el 20/10 (para los comentarios)

Evidencia en el repositorio, rama `feat/pantalla-tft`, PR #6 en borrador:

- **Ensayos en placa con el panel conectado y HSE:** B1, B2 y B9 aprobados
  (0 saltos, 0 tramas faltantes, 0 ventanas con `ADC_DISCONTINUITY`). B3, B4,
  B8 y B10 siguen pendientes.
  [Estado](../status/2026-10-20-ensayos-b1-b2-b9-hse.md).
- **Indicador de rango en el pie** y `SAT` de vuelta a guiones: el sobre-rango
  no es saturación del front-end.
  [Estado](../status/2026-10-20-indicador-de-rango-y-sat.md).
- **Respuestas de Enzo implementadas**
  ([estado](../status/2026-10-20-banderas-sobre-rango-y-reloj.md)):
  V e I con el RMS de alterna; sobre-rango calculado en el firmware (bit 12);
  bandera de reloj HSI de respaldo con la frecuencia en guiones (bit 13);
  registro de bits verificado en compilación; `range_id` = rango cuya
  calibración se aplicó; `CALIBRATION_IDENTITY` = calibración no validada para
  el rango activo.
- **Verificación:** Debug y Release 0 errores y 0 warnings con la CLI de
  STM32CubeIDE; 6 suites C de host y 127 pruebas pytest (113 del visor, 9 del
  estimador de fs y 5 del registro de bits) aprobadas.
- **No acredita** calibración metrológica ni validación contra el Fluke 435-II.

### 1.1. Qué cambió el 21/10

Evidencia en el repositorio, misma rama
([estado](../status/2026-10-21-ensayos-b1-120s-range-id-y-transporte.md)):

- **`range_id` con la llave abierta después de 100 V: aprobado en placa.**
  `flags=0x80000CF8` (campo de rango en 4, `RANGE_UNSTABLE`, `INVALID`),
  `RANGE_UNSTABLE` en 29 de 50 ventanas y `Vdc=−37,87`, que corresponde a la
  calibración de 100 V. Es ensayo físico.
- **B1 de 120 s: a repetir con el script nuevo.** 0 `ADC_DISCONTINUITY` y 0
  ventanas con `CLOCK_HSI_FALLBACK` en 599, pero 1 trama truncada y 1 salto de
  8 tramas pegado a ella: pérdida de bytes camino a la PC, no del firmware.
  No cumple el criterio de 0 saltos tal cual. B1 sigue aprobada por la
  corrida de 10 s del 20/10; la de 120 s es la que caracteriza la base de
  tiempo con HSE.
- **Pantalla con la entrada abierta y `D5` a `GND`:** `V` 0,14–0,23 V, `I`
  0,047–0,057 A, `Rango: 10V`, `f` y `SAT` en guiones; sin el cable, todo en
  guiones. Coincide con B5 y B9.
- **Smoke test de placa y visor corregidos** (herramientas de PC, no
  firmware): la frecuencia de muestreo sale de una recta sobre la última trama
  de cada lectura, sin el sesgo de ~70 ms de las tandas de 4096 bytes; el
  error de escala se declara sólo por encima de la incertidumbre más
  ±100 ppm de tolerancia de los relojes de referencia; el script y el visor
  piden 256 KiB de buffer de recepción, y el diagnóstico separa los bytes
  perdidos en la PC del descarte de tramas en el firmware.
- **Criterio de B10 corregido:** en el banco el umbral equivale en todos los
  rangos a 1,108 Vrms en el pin, así que pasar a `D6` con la señal alta no
  apaga el rojo; la prueba del descarte es bajar la señal y pasar a `D6`
  antes de los 2 s.
- **Prueba de host nueva:** calibración nominal de cada rango fijada con
  valores escritos a mano.
- **El firmware no cambió.** Verificación: Debug y Release 0/0; 6 suites C
  de host; 145 pruebas pytest (115 del visor, 17 del estimador de fs, 8 del
  transporte y 5 del registro de bits).

**Ojo al releer:** Enzo aplicó el 21/10 la sincronización del
[19/10](2026-10-19-clickup-pendiente.md#6-cierre--2026-10-21) y cambió
descripciones de «Etapa 3 – DSP/STM32», «software de PC» y «Validación». Las
acciones de abajo sobre esas tareas son **comentarios**, que no pisan esas
descripciones.

## 2. Tareas a actualizar

| Tarea | ID / enlace | Estado al 19/10 | Acción propuesta |
|---|---|---|---|
| Probar librería de display | [86e1grand](https://app.clickup.com/t/86e1grand) | in progress | Comentar B1, B2, B9 aprobados con el panel físico y HSE (más B5, B6 y B7 del 19/10). **Sigue en progreso:** faltan B3, B4, B8 y B10. Reemplazar en la descripción «falta panel ILI9341 físico», que ya no es cierto. **21/10:** comentar `range_id` aprobado, la pantalla con la entrada abierta y el criterio de B10 corregido; B1 de 120 s a repetir con el script nuevo. |
| Integrar display con firmware | [86e1grank](https://app.clickup.com/t/86e1grank) | complete | Sin cambio de estado. Comentar los cambios del 20/10: V/I con RMS de alterna, sobre-rango y reloj como banderas del firmware, registro de bits. La evidencia registrada el 19/10 cita «SAT»: aclarar que `SAT` volvió a guiones el 20/10 por falta de detector. |
| Diseñar pantalla principal | [86e1granj](https://app.clickup.com/t/86e1granj) | complete | Sin cambio de estado. Comentar el indicador de rango del pie y la frecuencia en guiones con HSI. |
| Etapa 4 – Display/Carcasa | [86e1gqw8g](https://app.clickup.com/t/86e1gqw8g) | — | Actualizar la descripción: panel conectado y ensayado parcialmente; siguen faltando los ensayos pendientes, gabinete e impresión 3D. |
| Etapa 3 – DSP/STM32 | [86e1gqw7u](https://app.clickup.com/t/86e1gqw7u) | — | Comentar las banderas nuevas (bits 12 y 13), `range_id` aplicado y la semántica de `CALIBRATION_IDENTITY`. **21/10:** `range_id` con la llave abierta, aprobado en placa. Sin cambio de estado: falta calibración y validación. Su descripción la actualizó Enzo el 21/10: no reemplazarla. |
| software de PC + integración 1→2 canales | [86e33bzze](https://app.clickup.com/t/86e33bzze) | — | Comentar que el visor muestra los avisos de sobre-rango y de reloj HSI con la misma bandera que la pantalla. **21/10:** el visor pide 256 KiB de buffer de recepción (pyserial pide 4096 en Windows, menos de 100 ms del caudal). Su descripción la actualizó Enzo el 21/10: no reemplazarla. |
| Seleccionar display | [86e1granc](https://app.clickup.com/t/86e1granc) | complete | Sin cambios. |

## 3. Tareas que no existen y conviene crear

Sólo con pedido explícito; antes, buscar en el tablero si ya hay alguna
equivalente (por ejemplo dentro de «Calcular error» o «Estimar
incertidumbre»).

| Tarea propuesta | Origen | Dependencias |
|---|---|---|
| Calibración por rango del canal de tensión (cinco rangos, contra el Fluke 435-II) | pendientes de Enzo, punto 8.2 | Comparar con Fluke 435 Series II ([86e1grapv](https://app.clickup.com/t/86e1grapv)) |
| Calibración del canal de corriente (SCT-013-100 a través del AFE R01) | pendientes de Enzo, punto 8.3 | Etapa de lectura de Corriente ([86e1tj86y](https://app.clickup.com/t/86e1tj86y)) |
| Detector de saturación del front-end para `SAT` | pendientes de Enzo, punto 4 | — |
| Ensayos en placa pendientes de la pantalla: B3, B4, B8, B10, caída al HSI y repetición de B1 de 120 s con el script nuevo (`range_id` con la llave abierta salió de la lista: aprobado el 21/10) | estados del 20/10 y del 21/10 | Probar librería de display |
| Encadenar la transmisión UART desde la interrupción (mejora futura) | pendientes de Enzo, punto 7 | — |

## 4. Criterio (el mismo del 19/10)

- No marcar nada completo por la existencia de código (regla de `AGENTS.md`).
- Separar evidencia de repositorio, declaraciones documentales y ensayos
  físicos: B1, B2 y B9 son ensayos físicos; las banderas nuevas son código con
  pruebas de host, todavía **sin** ensayo en placa, salvo `range_id` con la
  llave abierta (ensayo físico del 21/10). Las correcciones del smoke test son
  herramientas de PC: verificadas contra capturas modeladas, sin corrida en
  placa todavía.
- Todo comentario aclara que no acredita calibración metrológica.

## 5. Al retomar

1. Confirmar que el MCP de ClickUp responde y que queda cuota.
2. Releer las tareas de §2 con una sola consulta filtrada.
3. Aplicar los comentarios y descripciones, sin cambiar estados salvo lo
   indicado.
4. Registrar en este archivo lo aplicado y lo que quedó, como en el del 19/10.


## 6. Cierre — 2026-10-29

Aplicadas todas las actualizaciones pendientes vía MCP de ClickUp tras la sincronización de `feat/pantalla-tft` (PR #6) y el merge del PR #11:

1. **[Probar librería de display](https://app.clickup.com/t/86e1grand) (86e1grand):** Descripción actualizada reflejando la aprobación en hardware de B1 (10 s y 120 s con HSE), B2 y B9 con panel ILI9341 conectado, y `range_id` verificado. Comentario registrado. Estado conservado en in progress (restan B3, B4, B8 y B10 con el panel físico).
2. **[Integrar display con firmware](https://app.clickup.com/t/86e1grank) (86e1grank):** Comentario registrado con V/I en RMS AC, SAT de vuelta a guiones, banderas 12 y 13, y registro de bits con `_Static_assert`. Estado conservado en complete.
3. **[Diseñar pantalla principal](https://app.clickup.com/t/86e1granj) (86e1granj):** Comentario registrado con el indicador de rango en el pie, sobre-rango en video inverso rojo (2 s retenido) y presupuesto de redibujado verificado en host. Estado conservado en complete.
4. **[Etapa 4 – Display/Carcasa](https://app.clickup.com/t/86e1gqw8g) (86e1gqw8g):** Descripción actualizada indicando ensayos aprobados con panel físico conectado. Estado conservado en in progress.
5. **[Etapa 3 – DSP/STM32](https://app.clickup.com/t/86e1gqw7u) (86e1gqw7u):** Comentario registrado con las banderas 12/13, `range_id` y el merge del PR #11 (registro v2 y retardo fraccionario aprobado en placa P1–P4). Descripción de Enzo preservada. Estado conservado en in progress.
6. **[Completar software de PC e integrar firmware STM32 de 1→2 canales](https://app.clickup.com/t/86e33bzze) (86e33bzze):** Comentario registrado con el buffer de 256 KiB, banderas de sobre-rango/reloj y 119 pruebas pytest. Descripción de Enzo preservada. Estado conservado en in progress.
7. **[Caracterizar y compensar el desfase V-I — GitHub #10](https://app.clickup.com/t/86e3unaq7) (86e3unaq7) y [Corregir continuidad temporal y pérdidas — GitHub #12](https://app.clickup.com/t/86e3unaq5) (86e3unaq5):** Comentarios de avance técnico registrados con los resultados del PR #11.
