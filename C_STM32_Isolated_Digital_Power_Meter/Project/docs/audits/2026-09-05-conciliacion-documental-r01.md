# Conciliación documental de R01 — 2026-09-05

> **Actualización posterior:** la selección documental P0 de SCT-013-060 (60 A/1 V) que se concilia en este informe no identifica la pinza física disponible. El responsable identifica esa pinza como SCT013-100 (100 A/1 V), variante incluida en la hoja local de YHDC. Verificar etiqueta, compatibilidad con AFE R01 y calibración; ver [propuesta de calibración](../specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md).

## Fuentes y alcance

Complementa la [auditoría integral](2026-09-05-revision-integral-monofasica.md), sin modificar sus evidencias originales ni atribuir ensayos nuevos a esta revisión. Se contrastó el texto de los dos documentos incorporados por el responsable con la netlist auditada y el firmware versionado en `f5de9cd`.

- [Hardware P0, ME1-G5-HW-AFE-DOC-001](../reports/Documentacion_Preliminar_PCB_R01.docx), 5 de septiembre: configuración prevista, fabricación declarada, montaje, rework y BOM preliminar.
- [Primera entrega académica](../reports/1era_Entrega_Proyecto_ME1_G5_2026.pdf), 48 páginas: declara cubrir el trabajo hasta agosto de 2026 (§1.2). Aporta antecedentes de ensayos de tensión y TFT; sus estados de firmware y sensor no describen por sí solos la revisión actual.

Los originales se conservan. La extracción de texto permite revisar afirmaciones y tablas; no constituye inspección de las fotografías ni de los archivos efectivamente enviados al fabricante.

## Cambios en la interpretación de la auditoría

| Tema | Evidencia nueva | Estado conciliado y pendiente |
|---|---|---|
| Fabricación | Hardware P0, §§1 y 4, declara envío a JLCPCB | Fabricación encargada según el responsable/documento. Faltan orden, paquete de fabricación identificado, recepción y BOM realmente montada. El ERC/DRC corresponde al árbol local, no acredita identidad con los Gerber enviados. |
| H01: U10 | P0, §§3.3 y 8.1, especifica AMS1117-3.3 | La intención de variante fija queda documentada. La netlist mantiene AMS1117 genérico; falta fabricante/MPN, sincronización y medición. No se presume montada una variante ajustable. |
| H02: compensación | P0, §6.1, propone capacitores y ESR según fabricante | Existe plan de rework, sin evidencia de ejecución ni ensayo de estabilidad. |
| B03: pinza | P0, §3.2, selecciona SCT-013-060, 60 A/1 V | Selección documental P0; no confirma la pinza física disponible, identificada posteriormente como SCT013-100, 100 A/1 V y recogida en la hoja local de YHDC. Verificar etiqueta, transferencia con el AFE, rango definitivo y calibración. ACS712 del PDF (§3.6) queda como antecedente. |
| B01: protección | P0 prevé protección primaria y selección de rango externas | La ubicación externa está declarada; faltan implementación, coordinación, MPN y comprobaciones del conjunto. |
| Display | PDF, §§3.4 y 4.1, pp. 17–24 y 42, reporta inicialización y ocho pruebas de primitivas en placa | Hay pruebas físicas documentadas de un desarrollo TFT. El firmware auditado sólo integra hooks: faltan importar/identificar ese proyecto, revisar recursos y validar adquisición con display activo. |
| Tensión | PDF, §4.3, p. 43, reporta ensayos con generador y osciloscopio | Antecedente funcional útil; no demuestra calibración ni validación física de R01 fabricada. La sustitución MCP6022→MCP6002 reportada en el prototipo no debe aplicarse tácitamente a la BOM R01. |

## Discrepancias que deben cerrarse antes del montaje

### Fuente MORNSUN y control

P0 selecciona `URA2415YMD-10WR3`, mientras la netlist conserva `REC10K-2415DAW_H2`. La compatibilidad documentada para RECOM en la auditoría no valida la sustitución. Debe verificarse el adaptador contra la pieza y el footprint real.

La tabla de P0 §5.1 propone MORNSUN.1/CTRL → PCB.3 y a la vez permite dejarlo abierto. La netlist muestra **PCB.3 unido a PCB.1 en +9V**, en ambos módulos: no es un pad de control independiente. Si J13 se eleva a 24 V y se conecta CTRL a ese pad, se aplican 24 V al control. MORNSUN especifica habilitación con CTRL abierto o a 3,5–12 V respecto de la masa de entrada; 24 V queda fuera de ese intervalo. La opción de CTRL abierto exige dejar el conductor del pin de control sin conectar y aislado. Formalizar la tensión de J13 y el esquema del adaptador antes de energizar. [Hoja MORNSUN, p. 2](https://www.mornsun-power.com/public/uploads/pdf/URB_YMD-10WR3.pdf).

### Escala de corriente

Con la sensibilidad declarada en P0 y la ganancia original 13, el límite ideal es `1,65 / (13 × sqrt(2)) × 60 = 5,38 A RMS`. No cubre el objetivo de 40 A. P0 propone ganancia 1,5 para 40 A o ganancia 1 para 60 A; ambas siguen siendo propuestas de población. Registrar la opción elegida y validar margen de salida, respuesta y calibración antes de actualizar las escalas del firmware. B03 pasa de falta de identificación a incompatibilidad de rango documentada y calibración pendiente.

### Filtro de corriente

P0 §6 afirma que U11 no tiene un filtro equivalente al de tensión. La netlist local sí contiene `R_A2=R_B2=10 kΩ`, `C_A2=4,7 nF` y `C_B2=2,2 nF`, conectados a la etapa U11B. Se mantiene B02 para el diseño local. Comparar el paquete enviado a JLCPCB con ese diseño para resolver si P0 describe otra versión. No dar por ausente el filtro ni por presente en la placa encargada sin esa comparación.

### D1, rotulado y alimentación del STM32

P0 registra D1 sin poblar, etiqueta correctiva 220 V F-N y una única fuente maestra para STM32. Son instrucciones de montaje pendientes de evidencia. La netlist confirma que D1.1 y D1.2 están a GND1, D1.6 a Vin_0.1V y D1.3–5 sin conectar; conservar su revisión de pinout/clamp antes de poblar. La alimentación definitiva debe registrar conexiones de J12/J15 y configuración de la Nucleo.

## Requisitos que el PDF obliga a conciliar

El PDF, §§1.1 y 3.1.3, plantea una fundamental variable entre 0 y 100 Hz. La ruta THD auditada admite 30–100 Hz: corregir sólo el redondeo de H09 no cubre el requisito de baja frecuencia. Definir por magnitud el dominio válido, cómo se representa DC, la duración de ventana y los ensayos de baja frecuencia. No trasladar la validación sintética alrededor de 50 Hz a todo el rango undimotriz.

El mismo PDF, §§3.3.8–3.3.9, describe el estado histórico host, con ADC/DMA/FFT y comunicación pendientes. Esas afirmaciones están supersedidas por el código actual y la auditoría. Sus magnitudes Q/D y la comparación Fluke siguen requiriendo definición y validación.

## Cierre documental

Se conservan H01–H11 y B01–B05 con las precisiones anteriores; documentar rework no cierra hallazgos. Prioridad: congelar configuración fabricada y montaje, resolver alimentación/rango/protección, corregir continuidad/unidades, y validar el dominio de medición. Registrar en ClickUp las novedades de hardware, firmware, PC, validación y TFT preservando antecedentes y sin marcar pruebas pendientes como completas.

**Sincronización pendiente:** ClickUp permitió leer las tareas pero rechazó las nueve actualizaciones por límite de solicitudes. Los textos están preservados en [el registro pendiente](2026-09-05-clickup-pendiente.md). No se confirmó ninguna escritura ni adjunto. Se registraron las huellas SHA-256 de los originales en [documentos-agregados.sha256](evidence/2026-09-05/documentos-agregados.sha256).
