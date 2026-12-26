# Conciliación de GitHub y ClickUp — 21 de octubre de 2026

## Alcance

Este documento registra la conciliación entre el estado publicado en GitHub y
el seguimiento administrativo de ClickUp. La existencia de una issue, un PR,
un milestone o una tarea no constituye por sí sola evidencia de implementación
validada ni de ensayo físico aprobado.

El alcance de la entrega 2026 continúa siendo **monofásico**, con un canal de
tensión y uno de corriente. La validación metrológica requiere evidencia de la
cadena completa R01 y comparación contra el Fluke 435-II.

## Milestones e issues de GitHub

### Calibración y validación metrológica

Este milestone agrupa las actividades necesarias para caracterizar ambos
canales y su relación de fase:

- [Issue #8 — Calibrar el canal de tensión y documentar la transferencia ADC → V](https://github.com/ebelmonteutn/power-meter/issues/8).
- [Issue #9 — Confirmar SCT-013-100, calibrar el canal de corriente y preparar la persistencia del registro](https://github.com/ebelmonteutn/power-meter/issues/9).
- [Issue #10 — Caracterizar y compensar el desfase angular V-I](https://github.com/ebelmonteutn/power-meter/issues/10).

Las tres issues permanecen abiertas. Sus criterios de aceptación exigen
mediciones, repetibilidad, incertidumbre, coeficientes documentados y flags de
calibración activados únicamente después de la validación correspondiente.

### Cierre experimental y entrega

Este milestone agrupa la corrección de robustez, los ensayos sostenidos, la
validación metrológica final y la documentación:

- [Issue #12 — Corregir continuidad temporal y detección de pérdidas](https://github.com/ebelmonteutn/power-meter/issues/12).
- [Issue #13 — Corregir conversión de unidades en el visor](https://github.com/ebelmonteutn/power-meter/issues/13).
- [Issue #14 — Validar adquisición sostenida en NUCLEO-F446RE](https://github.com/ebelmonteutn/power-meter/issues/14).
- [Issue #15 — Validar RMS, potencia y factor de potencia frente al Fluke 435-II](https://github.com/ebelmonteutn/power-meter/issues/15).
- [Issue #16 — Consolidar resultados experimentales y actualizar la documentación final](https://github.com/ebelmonteutn/power-meter/issues/16).

La issue #16 depende conceptualmente de la #15: la documentación final debe
usar resultados medidos, errores e incertidumbres ya validados.

## Pull requests y evidencia técnica

### PR #4 — estabilización metrológica del DSP

[PR #4](https://github.com/ebelmonteutn/power-meter/pull/4) está **mergeado**.
Implementa la histéresis adaptativa de frecuencia, la ventana coherente, el
piso de señal y la tolerancia de frontera de H09. La evidencia publicada
incluye pruebas de host, pruebas del visor, build ARM y smoke test en
NUCLEO-F446RE.

Este PR cierra la implementación de la estabilización DSP, pero no acredita la
calibración física de tensión, corriente o fase.

### PR #5 — selector físico de rango de tensión

[PR #5](https://github.com/ebelmonteutn/power-meter/pull/5) está **mergeado**.
Implementa el selector físico, el antirrebote, la actualización dinámica de
calibración, la telemetría del rango y la auto-conmutación del visor. La
conmutación a 100 V fue verificada en la NUCLEO-F446RE sin saltos de secuencia
ni caídas de tramas.

Este PR valida la funcionalidad del selector y su transporte, pero no acredita
la calibración metrológica del canal de tensión ni la exactitud del instrumento.

### PR #6 — correcciones de ensayos en placa

[PR #6](https://github.com/ebelmonteutn/power-meter/pull/6) permanece **abierto**.
Sus cambios se relacionan con ensayos en placa, base de tiempo, detección de
saturación y banderas de rango. La revisión del PR no reemplaza los ensayos
pendientes de calibración, adquisición sostenida ni comparación con el Fluke.

## Estado conciliado de ClickUp

Las tareas principales continúan en progreso cuando sus entregables todavía
requieren evidencia experimental:

| Área | Estado | Interpretación |
|---|---|---|
| Etapa 3 — DSP/STM32 | En progreso (avanzada) | DSP y selector implementados; calibración física, fase, Flash y Fluke pendientes |
| Etapa de lectura de corriente | En progreso | La SCT-013-100 y la transferencia del canal todavía no están calibradas |
| Etapa 2 — Aislación | En progreso (avanzada) | AFE R01 integrado; offset, fase, aislamiento y calibración metrológica pendientes |
| Issues #10, #12, #13, #14, #15 y #16 reflejadas en ClickUp | To do | Actividades nuevas aún no ejecutadas o no validadas |

No se marcaron como completadas las tareas nuevas de ClickUp. Los PR #4 y #5
aportan implementación y evidencia parcial, pero no cierran automáticamente
las validaciones experimentales. La issue #6 de GitHub no forma parte de esta
conciliación porque las issues nuevas de cierre comienzan en la #8.

## Responsables y fechas

La revisión de commits y pull requests establece la fecha de implementación o
de evidencia técnica, pero no necesariamente una fecha límite administrativa.
Por eso, estas fechas deben conservarse como trazabilidad y no reutilizarse
automáticamente como `due date` de una tarea todavía pendiente:

| Actividad | Evidencia | Fecha de implementación o evidencia | Estado de validación |
|---|---|---:|---|
| Estabilización metrológica del DSP | PR #4, commit `289b7cf` | 2026-10-19 | Implementación completada; validación física V/I/fase pendiente |
| Selector físico de rango de tensión | PR #5, commit `08e7c79` | 2026-10-19 | Implementación y verificación en NUCLEO-F446RE completadas |
| Correcciones técnicas del TFT, reloj, SAT y flags | Commit `6047e5d`; PR #6 abierto | 2026-10-19 | Evidencia parcial; ensayos sostenidos y cierre del PR pendientes |
| Adquisición simultánea Dual ADC | Informe `docs/validation/adc-simultaneous-acquisition-report.md` | 2026-10-21 | Homologación de adquisición documentada; calibración y validación metrológica pendientes |
| Protocolos y matriz de calibración | Commits `bc5e2a0`, `eb76c26`, `a14567b` y `37a2a97` | 2026-10-21 | Preparación documental completada; ensayos y resultados finales pendientes |

Las tareas que correspondan a implementación ya mergeada pueden conservar como
responsable al autor o responsable técnico que figure en ClickUp y registrar la
fecha de merge como fecha de evidencia. Las tareas de calibración, ensayos
sostenidos, comparación con Fluke y documentación final deben permanecer sin
marcar como completadas hasta cumplir sus criterios de aceptación.

El responsable y la fecha de fin de cada tarea deben definirse en ClickUp
según la asignación real y el cronograma acordado. No se deben inferir de la
fecha de un commit ni de la existencia de un PR.

## Tareas anteriores de ClickUp

La conciliación previa de ClickUp del 19–21/10/2026 registra tareas anteriores
que sí fueron marcadas como completadas porque tenían evidencia documental,
pruebas o implementación suficientemente delimitada. Estas tareas no deben
reabrirse por las nuevas issues de calibración, salvo que aparezca evidencia
contradictoria o que el alcance original incluya una validación física todavía
pendiente.

### Tareas anteriores marcadas como completadas

| Tarea | Evidencia | Fecha de evidencia | Límite |
|---|---|---:|---|
| Calcular P, Q, S y D | PR #4, `test_signal_tools.c` y telemetría v2 | 2026-10-19 | No acredita calibración física |
| Calcular THD | RFFT Hann de 2048 puntos y pruebas de host | 2026-10-19 | Dominio y validación metrológica final siguen documentados aparte |
| Configurar toolchain ARM | CubeIDE Debug/Release 0/0 y `build_arm.py` | 2026-10-19 | La reproducibilidad desde checkout limpio debe conservarse como criterio |
| Implementar UART streaming y logging | USART2 DMA, COBS/CRC v2 y `board_smoke_test.py` sin pérdidas | 2026-10-19 | No sustituye la validación sostenida completa |
| Integrar display con firmware | PR #3, commit `6047e5d`, ILI9341 integrado en `main` | 2026-10-19 | El panel físico y la coexistencia sostenida deben verificarse |
| Seleccionar display | ILI9341 240×320 y cableado documentado | 2026-10-19 | No implica ensayo final con el panel conectado |
| Diseñar pantalla principal | Tres páginas y `test_tft_layout.c` | 2026-10-19 | La validación física del display queda separada |
| Definir protocolo de ensayo | `docs/testing/2026-10-19-guia-adquisicion-senales-simultaneas.md` | 2026-10-19 | Ejecutar el procedimiento no equivale a aprobar todos los resultados |
| Definir alcance y objetivos del proyecto | README y paper | 2026-10-19 | Alcance vigente: monofásico en 2026 |
| Redactar introducción | Borrador del paper en `docs/paper/power_meter_paper.tex` | 2026-10-19 | El paper final depende de resultados medidos |

### Tareas anteriores que permanecen en progreso

| Tarea | Evidencia actual | Estado |
|---|---|---|
| Probar librería de display | Pruebas de host y NUCLEO; falta panel ILI9341 físico | En progreso |
| Adquirir seno de prueba | Capturas físicas e informe de adquisición disponibles | Completada en la conciliación del 21/10 |
| Medir con generador | Capturas e informe disponibles; resta completar criterios del ensayo | En progreso |
| Validar resultados | Informe de adquisición: Etapa 1 homologada y Etapa 2 del AFE parcialmente válida | En progreso |
| Redactar conclusiones | Conclusiones provisionales; faltan resultados metrológicos finales | En progreso |
| Etapa 2 — Aislación | R01 integrado y ensayado; offset, aislamiento, fase y calibración pendientes | En progreso |
| Etapa 3 — DSP/STM32 | DSP, toolchain, UART, selector y adquisición simultánea respaldados; calibración y Fluke pendientes | En progreso |
| Etapa de lectura de corriente | SCT-013-100 identificada de forma declarativa; canal saturado sin offset calibrado | En progreso |
| Software PC e integración de dos canales | Visor y protocolo v2 disponibles; integración física y robustez de huecos/unidades pendientes | En progreso |

### Tareas anteriores que deben permanecer pendientes

Entre las tareas que no deben marcarse como completadas sin nuevos ensayos se
encuentran:

- calcular error y estimar incertidumbre con datos de referencia;
- comparar con el Fluke 435-II;
- medir la red monofásica;
- validar el aislamiento mediante el procedimiento aprobado;
- validar la adquisición sostenida con el TFT físico;
- caracterizar la transferencia y el rango del canal de corriente;
- calibrar tensión, corriente y fase con sus coeficientes persistentes.

La fecha de evidencia de una tarea anterior indica cuándo se documentó su
implementación o resultado parcial. No equivale a la fecha de vencimiento, a la
fecha de cierre administrativo ni a la aprobación metrológica del instrumento.

## Criterio de cierre

Una actividad podrá marcarse como completada únicamente cuando:

1. el procedimiento y las condiciones del ensayo estén definidos;
2. exista evidencia reproducible en hardware o software, según corresponda;
3. se hayan evaluado error, repetibilidad e incertidumbre cuando aplique;
4. los informes y datos de respaldo estén versionados; y
5. el resultado no contradiga las restricciones de seguridad ni el alcance
   monofásico de la entrega 2026.
