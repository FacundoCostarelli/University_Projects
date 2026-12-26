# Actualizaciones pendientes de ClickUp — 2026-09-05

> **Superado — 2026-09-08.** Las nueve actualizaciones documentales se aplicaron correctamente, se subieron los adjuntos (auditoría integral, conciliación documental y las 14 evidencias de `docs/audits/evidence/2026-09-05/`) y se conciliaron los estados con el responsable. Antecedente conservado textualmente.

La lectura de las tareas fue satisfactoria. Las nueve actualizaciones fueron rechazadas por la API; el reintento de `validar resultados` devolvió `Rate limit exceeded. Please wait 1274 minutes before trying again.` No se confirmó ninguna escritura ni se adjuntaron archivos. Antes de reintentar, releer las descripciones y conservar cualquier cambio posterior. No cambiar responsables, fechas, dependencias ni estados por esta actualización documental.

Adjuntos pendientes para validar resultados: auditoría integral, conciliación documental y evidencias. Los documentos originales permanecen en el repositorio local.

## validar resultados

https://app.clickup.com/t/86e1gr03c

Auditoría integral: H01–H11 y B01–B05 abiertos. Evidencia en docs/audits/evidence/2026-09-05: ERC/DRC sin violaciones bajo reglas existentes; build ARM independiente correcto; 74 pruebas PC y reproducciones de clipping, timestamp, huecos, unidades, parser y frontera THD. No equivale a validación física ni metrológica. La conciliación documental agrega el requisito 0–100 Hz del PDF frente al THD 30–100 Hz actual. Definir dominio por magnitud y ensayos; cerrar alimentación/rango y H03–H07 antes de validar el conjunto.

## Diseñar placa final monofásica (tensión + corriente)

https://app.clickup.com/t/86e22exae

Hardware P0 (Documentacion_Preliminar_PCB_R01.docx, 05/09) declara PCB enviada a JLCPCB; recepción y ensamble pendientes. Selecciona SCT-013-060, MORNSUN URA2415YMD-10WR3 con adaptador y AMS1117-3.3. El árbol local f5de9cd tiene ERC/DRC sin violaciones, pero falta identificar y comparar Gerber enviados. P0 dice que falta filtro I; netlist sí contiene R_A2/R_B2/C_A2/C_B2. Registrar versión fabricada y BOM as-built. Escala original limita idealmente a 5,38 A; rework 40/60 A aún por congelar. CTRL de PCB.3 está unido a Vin: no llevar 24 V al CTRL MORNSUN; documentar conductor abierto según datasheet y tensión J13. Pendientes compensación U10, adaptación, D1 DNP, protección externa, rotulado y alimentación única de Nucleo.

## Etapa 2 – Aislación

https://app.clickup.com/t/86e1gqw0u

Nueva documentación R01 selecciona pinza SCT-013-060 y MORNSUN URA2415YMD-10WR3; la PCB conserva símbolo REC10K. Conciliar adaptador y montaje antes de energizar. Pad CTRL PCB.3 unido a Vin; revisar opción de CTRL abierto y no trasladar 24 V a control (datasheet: abierto o 3,5–12 V). AMS1117-3.3 previsto pero símbolo genérico y compensación pendientes. Fabricación JLCPCB declarada; faltan recepción, protección externa, BOM as-built y ensayos. Ver conciliación y auditoría en validar resultados.

## Etapa 3 – DSP/STM32

https://app.clickup.com/t/86e1gqw7u

Auditoría sobre f5de9cd: build ARM independiente enlazado, sin advertencias propias en esa receta; build documentado Debug no reproducible. H03 clipping en ventana equivocada; H04 timestamp y continuidad tras overrun; H05 descartes sin hueco de secuencia; H09 frontera THD 30 Hz; H10 build; H11 40 vs 50 armónicos. Reproducciones y aceptación en docs/audits/2026-09-05-revision-integral-monofasica.md. PDF nuevo exige conciliar 0–100 Hz con THD 30–100 Hz. TFT tiene antecedente de pruebas físicas, falta integrar su proyecto con adquisición actual.

## Completar software de PC e integrar firmware STM32 de 1→2 canales

https://app.clickup.com/t/86e33bzze

Auditoría integral sobre f5de9cd: 74 pruebas aprobadas, pero reproducciones adicionales confirman H06 compresión de huecos temporales, H07 etiqueta de unidad sin conversión y H08 crecimiento ilimitado del parser sin delimitador. H05 firmware puede ocultar descartes de telemetría a la secuencia. Criterios: respetar timestamps y discontinuidades, conversión coherente V/mV y A/mA, límite de trama con resincronización. Escalas deberán corresponder a pinza SCT-013-060 y rework final documentados; aún no calibrados. Informe y conciliación en validar resultados.

## Etapa 4 – Display/Carcasa

https://app.clickup.com/t/86e1gqw8g

El PDF 1era_Entrega_Proyecto_ME1_G5_2026.pdf (§§3.4 y 4.1, pp. 17–24 y 42) documenta selección ILI9341 240×320, inicialización física y ocho pruebas de primitivas, con render reportado de ~28 ms. Esto precisa el relevamiento anterior: existe desarrollo TFT probado según el informe, aunque su driver no está integrado al firmware auditado, que conserva hooks. Identificar/importar proyecto y versión de las pruebas, revisar pines, DMA, relojes y memoria, y validar adquisición sostenida con display activo. No se repitieron ensayos físicos en esta revisión.

## Integrar display con firmware

https://app.clickup.com/t/86e1grank

El PDF 1era_Entrega_Proyecto_ME1_G5_2026.pdf (§§3.4 y 4.1, pp. 17–24 y 42) documenta selección ILI9341 240×320, inicialización física y ocho pruebas de primitivas, con render reportado de ~28 ms. Esto precisa el relevamiento anterior: existe desarrollo TFT probado según el informe, aunque su driver no está integrado al firmware auditado, que conserva hooks. Identificar/importar proyecto y versión de las pruebas, revisar pines, DMA, relojes y memoria, y validar adquisición sostenida con display activo. No se repitieron ensayos físicos en esta revisión.

## Seleccionar display

https://app.clickup.com/t/86e1granc

El PDF 1era_Entrega_Proyecto_ME1_G5_2026.pdf (§§3.4 y 4.1, pp. 17–24 y 42) documenta selección ILI9341 240×320, inicialización física y ocho pruebas de primitivas, con render reportado de ~28 ms. Esto precisa el relevamiento anterior: existe desarrollo TFT probado según el informe, aunque su driver no está integrado al firmware auditado, que conserva hooks. Identificar/importar proyecto y versión de las pruebas, revisar pines, DMA, relojes y memoria, y validar adquisición sostenida con display activo. No se repitieron ensayos físicos en esta revisión.

## undefined

https://app.clickup.com/t/86e1grand

El PDF 1era_Entrega_Proyecto_ME1_G5_2026.pdf (§§3.4 y 4.1, pp. 17–24 y 42) documenta selección ILI9341 240×320, inicialización física y ocho pruebas de primitivas, con render reportado de ~28 ms. Esto precisa el relevamiento anterior: existe desarrollo TFT probado según el informe, aunque su driver no está integrado al firmware auditado, que conserva hooks. Identificar/importar proyecto y versión de las pruebas, revisar pines, DMA, relojes y memoria, y validar adquisición sostenida con display activo. No se repitieron ensayos físicos en esta revisión.
