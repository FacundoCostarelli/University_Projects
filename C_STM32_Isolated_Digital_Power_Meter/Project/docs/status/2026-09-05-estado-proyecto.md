# Estado del proyecto — 5 de septiembre de 2026

## Actualización el 8 de septiembre de 2026

La sincronización documental con ClickUp quedó completada: nueve actualizaciones de descripción aplicadas, adjuntos de auditoría y conciliación cargados en `validar resultados`, y estados conciliados. Se cerraron Etapa 1, módulos de Etapa 2 verificados y el diseño de placa final monofásica; permanecen en progreso las tareas con defectos de auditoría abiertos (H05, H09, H10, H11, B04) y toda validación física pendiente. El repositorio local está sincronizado con GitHub (`origin/main`, sin commits locales pendientes).

## Actualización posterior al relevamiento inicial

La [auditoría integral](../audits/2026-09-05-revision-integral-monofasica.md) registra ERC/DRC sin violaciones y build ARM independiente satisfactorio, con límites detallados y once hallazgos abiertos. Estas verificaciones superseden las menciones inferiores a pruebas no ejecutadas. Los cinco commits hasta `f5de9cd` versionan hardware, firmware, visor y documentación; siguen siendo locales al momento de esta actualización.

La [conciliación documental](../audits/2026-09-05-conciliacion-documental-r01.md) incorpora los documentos agregados por el responsable: PCB encargada a JLCPCB según Hardware P0, selección documental de pinza SCT-013-060, módulos MORNSUN mediante adaptación y AMS1117-3.3 previsto. **Actualización posterior:** la pinza física disponible está identificada como SCT-013-100, 100 A/1 V; consultar la [propuesta de calibración](../specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md) para verificar la hoja de datos de la unidad, su transferencia con el AFE y calibración. La referencia a SCT-013-060 en este estado describe la selección documental de septiembre, no la pieza física disponible. Falta conciliar el paquete fabricado con el árbol local y registrar montaje y ensayos. La primera entrega académica aporta pruebas físicas previas de TFT y tensión; la integración TFT en el firmware actual continúa pendiente.

Las secciones siguientes conservan el relevamiento inicial como antecedente; en caso de discrepancia prevalecen esta actualización y los informes enlazados.

## Alcance vigente

Entrega 2026: instrumento **monofásico**, un canal de tensión y uno de corriente. Confirmado por el responsable el 2026-09-05. La versión trifásica es una posible ampliación para 2027, sin compromiso ni dependencia para la entrega actual. Las decisiones trifásicas anteriores se conservan como antecedentes supersedidos.

## Hardware

Diseño vigente: `hardware/IL300_Isolated_AFE/R01/`, revisión R01 del 2026-09-05. Incluye esquema de tensión con IL300, OP77 y MCP6022; acondicionamiento para pinza amperométrica; fuentes con REC10K-2415DAW_H2, LM7805 y AMS1117; conectores STM32 y PCB con componentes y pistas. El prototipo R00 sigue siendo un antecedente histórico. La selección ACS712/ACS756 y OP07 no describe por sí sola la revisión actual.

Pendientes: documentar modelo y sensibilidad de pinza, revisar esquema/PCB y barrera, ERC/DRC, cierre del layout y fabricación, calibración de ganancia/offset/fase y ensayos físicos. No se ejecutaron ERC/DRC ni pruebas físicas en este relevamiento.

## Firmware

`firmware/host/` conserva el prototipo Linux. Existe además `firmware/stm32-f446re-power-meter/`, proyecto CubeIDE para STM32F446RE con HAL y CMSIS-DSP. Implementa dos canales ADC, TIM2, DMA circular con cola de bloques estables, UART DMA y protocolo COBS/CRC. Integra RMS total/AC, DC, frecuencia, P, S, FP y THD V/I. La RFFT usa 2048 puntos sobre 2000 muestras con ventana Hann. Los resultados se transmiten cada 200 ms.

Pendientes: build ARM reproducible desde cero, sincronizar TIM2/DMA en .ioc y comprobar regeneración; validación sostenida de dos canales en placa; escalas físicas calibradas y fase; definición final de Q/D; filtros y calibración persistente. El adaptador de display existe, pero sus hooks no implementan un driver físico.

## Software de PC

`software/uart_adc_viewer/` contiene visor multicanal, lectura serie, parser, oscilograma, preferencias, alarmas y soporte de mediciones de potencia. Hay validación numérica, buffers circulares y correlación temporal.

Pendientes: registro/exportación de ensayos, mensajes de estado/configuración/error, validación real sostenida de dos canales, calibración y prueba nativa Windows. Q/D no se transportan en el mensaje de potencia vigente.

## Verificación de esta sesión

- Test DSP host compilado con las fuentes CMSIS según el README del proyecto STM32: aprobado.
- `python3 -m unittest discover -s tests` en el visor: 74 pruebas aprobadas.
- No se ejecutó build ARM ni ensayo en placa ni comparación Fluke 435-II.
- `git pull --ff-only` falló por autenticación HTTPS de GitHub, también fuera del sandbox.
- Los directorios STM32, visor y hardware R01 estaban sin seguimiento en Git; la evidencia corresponde al árbol local, no a un commit publicado.

## ClickUp

Se actualizaron 21 tareas entre firmware, software, hardware y display, con estado vigente y antecedentes conservados. Las tareas de implementación permanecen en progreso cuando falta validación; no se cerraron por la mera existencia de archivos. La placa final fue renombrada a monofásica. Se conservaron responsables, fechas y dependencias.

El 08/09 se cerraron por evidencia: Etapa 1 – Acondicionamiento, los módulos de Etapa 2 con implementación verificada (incluida la fuente aislada montada) y el diseño de placa final monofásica (enviado a fabricar). Se mantienen con defectos abiertos: THD, P/Q/S/D, toolchain ARM y UART streaming (H05/H09/H10/H11/B04). La validación de resultados, la lectura de corriente y la validación de aislación siguen pendientes de ensayo físico.

- [Etapa 3](https://app.clickup.com/t/86e1gqw7u)
- [Software PC](https://app.clickup.com/t/86e33bzze)
- [Hardware y aislación](https://app.clickup.com/t/86e1gqw0u)
- [Placa final monofásica](https://app.clickup.com/t/86e22exae)

El informe académico PDF es un antecedente: este documento registra los cambios de implementación y alcance para su próxima revisión, sin alterar el original.
