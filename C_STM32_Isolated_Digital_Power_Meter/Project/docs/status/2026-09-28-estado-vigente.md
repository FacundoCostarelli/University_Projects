# Estado vigente del proyecto — 28 de septiembre de 2026

Este documento actualiza el estado del repositorio después de la reorganización
de hardware y la generación de entregables KiCad. El relevamiento de
[2026-09-05](2026-09-05-estado-proyecto.md) se conserva como antecedente
histórico; cuando exista una diferencia, prevalece este documento y la
auditoría técnica correspondiente.

## Alcance vigente

La entrega 2026 continúa siendo un instrumento **monofásico**, con un canal de
tensión y uno de corriente. La ampliación trifásica queda fuera del alcance
comprometido de esta entrega.

## Estado resumido

| Área | Estado vigente | Evidencia o límite |
|---|---|---|
| Estructura KiCad | R01 y R02 separados en proyectos independientes | `hardware/IL300_Isolated_AFE/R01/` y `R02/` |
| Diseño fabricado | R01 | El hardware enviado a fabricar corresponde a R01; recepción, montaje y BOM as-built aún deben documentarse |
| Proyecto equivalente | R02 | Equivalente eléctricamente a R01; cambia nombres del esquemático y de las redes, no representa una nueva fabricación |
| Enlaces internos KiCad | Revisados | Hojas jerárquicas y referencias PCB apuntan a archivos de su propia revisión |
| ERC R01/R02 | 0 violaciones en la ejecución CLI realizada | No demuestra seguridad eléctrica ni funcionamiento analógico |
| DRC/paridad | 0 violaciones en la evidencia disponible de R02 | Las reglas existentes no certifican aislamiento ni el conjunto fabricado |
| PDF de esquemas | Generados con KiCad CLI | R01 y R02 disponibles en sus respectivos directorios |
| BOM | CSV, Excel y PDF por revisión | Generados desde los esquemáticos; la BOM as-built todavía no está confirmada |
| Firmware ARM | Compilación CubeIDE headless (Windows) y receta independiente (Linux/WSL) verificadas; pruebas C en host 100% aprobadas | Ensayo sostenido en placa con front-end y calibración física |
| Visor PC | Pruebas automatizadas existentes (94 aprobadas) | Persisten hallazgos de continuidad temporal, unidades y parser |
| Bibliografía del paper | Se archivó una copia local de OpenZmeter | La copia respalda antecedentes de arquitectura y calidad de energía; no valida el hardware ni los resultados propios |
| Validación metrológica | Pendiente | No hay todavía calibración trazable ni comparación física contra Fluke 435-II |

### Actualización del 29 de septiembre de 2026

El firmware `Debug/stm32-f446re-power-meter.elf` fue programado y verificado mediante
ST-LINK/SWD en una NUCLEO-F446RE. La placa transmitió por `COM6` 395 tramas de
muestras y 25 mediciones de potencia en una captura de 5 s, sin saltos de
secuencia. La evidencia completa está en
[programación y smoke test de la NUCLEO-F446RE](../audits/evidence/2026-09-29-programacion-nucleo-f446re.md).

Esto confirma programación y comunicación básica, no calibración ni validación
metrológica. La frecuencia observada y los flags de la medición quedan
pendientes de ensayo con señal patrón y del diagnóstico del front-end R01.

### Actualización del 13 de octubre de 2026

1. **Build CubeIDE oficial reproducible (H10 resuelto localmente):** Se verificó la compilación y enlace automatizados mediante la CLI headless oficial de STM32CubeIDE (`stm32cubeidec.exe`) en Windows, generando los ejecutables `Debug/stm32-f446re-power-meter.elf` y `Release/stm32-f446re-power-meter.elf` con cero errores y advertencias.
2. **Pruebas C en host ejecutadas:** Se compilaron y ejecutaron con éxito en Linux nativo / WSL tanto `test_signal_tools.c` (potencias $P, S, Q_1, N, D$, THD, frecuencia y RMS) como `test_calibration_record.c` (serialización, deserialización y CRC-32), confirmando la exactitud de los algoritmos de procesamiento.
3. **Herramientas STM32 identificadas:** Se validó el acceso a `STM32_Programmer_CLI.exe` (v2.22.0), `STM32CubeMX.exe` y la cadena `arm-none-eabi-gcc` 14.3.1 en Windows (`D:\`), además del toolchain nativo en Linux/WSL.

### Actualización del 17 de octubre de 2026

1. **Adquisición simultánea Dual ADC (`ADC1` + `ADC2`) implementada y flasheada (`bbb8243`):** Se migró la captura de tensión (`PA0`) y corriente (`PA1`) desde modo *Scan* secuencial en `ADC1` ($\Delta t = 4.571\,\mu\text{s}$) a modo Dual Regular Simultáneo (`ADC_DUALMODE_REGSIMULT`, `ADC_DMAACCESSMODE_2` de 32 bits sobre `ADC_CDR`) disparado por `TIM2_TRGO` a $10\,\text{kHz}$. Se verificó compilación sin advertencias en `Debug`/`Release`, flasheo en NUCLEO-F446RE y recepción continua por `COM6` (`board_smoke_test.py`).
2. **Especificaciones y planes listos para implementar:** Se documentaron y planificaron la [estabilización metrológica del DSP](../superpowers/plans/2026-10-17-dsp-measurement-stability.md) y el [selector físico de rango de tensión en `D2..D7`](../superpowers/plans/2026-10-17-physical-range-selector.md).
3. **Hoja de ruta para Francisco:** El detalle de las pruebas de banco pendientes del modo Dual ADC (identidad de canales con DC conocido y caracterización de skew con señal común coherente), los planes SDD a ejecutar y la **integración del driver del display TFT (ILI9341)** sobre los hooks de `display_adapter.c` se encuentran en [pendientes para Francisco (2026-10-17)](2026-10-17-pendientes-francisco.md).

### Actualización del 19 de octubre de 2026

1. **Resolución técnica de hallazgos del Display TFT:** Se completó el blindaje de código de usuario frente a CubeMX, preservación de base de tiempo HSE Bypass a 84 MHz, detector de saturación SAT en adquisición y normalización de flags de escala.
2. **Selector físico de escala de tensión implementado y validado en hardware (PR #5):**
   - Módulo `range_selector` con antirrebote de 30 ms y lectura con pull-up en pines `D2, D4, D5, D6, D7` (`PA10, PB5, PB4, PB10, PA8`).
   - Actualización dinámica en `SignalProcessor` con reset de ventana de acumulación ante conmutación de escala.
   - Telemetría v2 con `voltage_range_id` y `POWER_FLAG_RANGE_UNSTABLE`.
   - Soporte y auto-conmutación en el visor de PC (`uart_adc_viewer`).
   - Verificación física en NUCLEO-F446RE: conmutación probada a escala `100 V` puenteando `D6` a `GND` (flags `0x80000BF8` a `0x800004F8`, factor x10 en $V_{\text{rms}}$ y $V_{\text{dc}}$, 0 caídas de tramas). Evidencia en [verificación en hardware del selector](2026-10-19-verificacion-selector-rango.md).


## Evidencia incorporada al repositorio

### Hardware y entregables

- [Proyecto KiCad R01](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.kicad_pro).
- [Proyecto KiCad R02](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02.kicad_pro), equivalente documentada de R01 con nombres de esquemático y redes renombrados.
- [Esquemático PDF R01](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.pdf).
- [Esquemático PDF R02](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02.pdf).
- [BOM R01 en CSV](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.csv),
  [Excel](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.xlsx) y
  [PDF](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_BOM.pdf).
- [BOM R02 en CSV](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02_BOM.csv),
  [Excel](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02_BOM.xlsx) y
  [PDF](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02_BOM.pdf).
- [ERC R01](../../hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01_ERC.json).
- [ERC R02](../../hardware/IL300_Isolated_AFE/R02/IL300_Isolated_AFE_R02_ERC.json).
- [Área para el paquete Gerber y drills de fabricación R01](../../hardware/IL300_Isolated_AFE/R01/manufacturing/README.md).
- El paquete recibido declara proyecto `IL300_Isolated_AFE`, revisión `R01`,
  KiCad 10.0.3 y dimensiones de 115.05 mm por 75.05 mm; su correspondencia
  documental con R01 fue verificada mediante el `.gbrjob` y los encabezados
  Gerber. Todavía falta confirmar que sea el ZIP enviado y conciliarlo con
  fabricación, montaje y BOM as-built.

La exportación de BOM con campos extendidos de KiCad 10 produjo `bad_any_cast`.
La BOM reproducible vigente usa los campos mínimos `Reference`, `Value`,
`Footprint` y `QUANTITY`. No debe interpretarse como una confirmación de
fabricante, MPN o montaje real.

### Organización y trazabilidad

- R00 permanece como prototipo histórico en
  `hardware/analog-front-end/IL300_Isolated_AFE_Proto_R00/`.
- Las simulaciones LTspice históricas seleccionadas se conservan en
  `hardware/analog-front-end/simulations/reference/`.
- La carpeta de origen temporal `Nueva carpeta/` fue eliminada después de
  seleccionar sus fuentes útiles.
- La bibliografía técnica para el paper está en
  [referencias del medidor](../references/ieee-power-meter-references.md).
- Se formalizó el criterio de magnitudes eléctricas y potencias según IEEE Std 1459-2010 en
  [definiciones de potencias adoptadas](../references/definiciones_potencias_IEEE1459.md).
- Se incorporó la copia local del artículo de OpenZmeter,
  Sustainability 10(11), 4038 (2018),
  citado como antecedente de medidor monofásico de bajo costo, FFT, armónicos
  y calidad de energía. Su incorporación no constituye validación del diseño
  R01 ni de sus mediciones.
- La plantilla y copia de trabajo del paper están en
  [docs/paper](../paper/README.md).

## Qué está validado por software o herramientas

Estas comprobaciones son reproducibles desde el árbol del repositorio, pero no
equivalen a una validación física:

1. La jerarquía R01/R02 fue separada y sus enlaces internos fueron inspeccionados.
2. KiCad CLI generó los PDF de esquemas R01 y R02.
3. KiCad CLI generó las BOM CSV de ambas revisiones con la configuración
   compatible de campos mínimos.
4. KiCad CLI generó reportes ERC R01/R02 sin violaciones en la ejecución
   registrada.
5. Se generaron BOM en Excel y PDF de impresión para cada revisión.
6. El script `tools/generate_bom_pdf.py` fue ejecutado sobre las dos BOM.
7. La auditoría anterior registró 74 pruebas del visor PC aprobadas y una
   compilación ARM independiente satisfactoria, con los límites indicados en
   [la auditoría integral](../audits/2026-09-05-revision-integral-monofasica.md).

## Qué sigue pendiente de validación física o metrológica

### Hardware fabricado R01

- Identificar el paquete Gerber enviado a fabricación y compararlo con R01.
- Confirmar recepción, montaje, rework y BOM as-built.
- Fijar fabricante y variante exacta de U10, incluyendo la compensación requerida.
- Resolver la adaptación de la fuente MORNSUN y el estado seguro de CTRL.
- Verificar la etiqueta de la pinza física identificada como SCT013-100 (SCT-013, 100 A / 1 V), su burden y transferencia con el AFE R01; determinar rango seguro y calibrar. La SCT-013-060 de 60 A / 1 V corresponde a la selección documental P0 anterior.
- Resolver protección primaria, fusible, varistor externo y rotulado de red.
- Verificar distancias de aislamiento, barrera y comportamiento frente a
  transitorios.
- Medir alimentación, respuesta analógica, saturación, ruido, ancho de banda y
  fase del conjunto montado.

R02 no debe usarse para afirmar fabricación, montaje o ensayo físico. Sus
archivos sirven para documentar la nomenclatura alternativa y deben mantenerse
comparables con R01 mediante una verificación de conectividad y diferencias.

### Firmware y adquisición

- Corregir los hallazgos H03–H07 de ventanas, overrun, descartes, timestamps y
  unidades.
- Limitar y resincronizar el parser según H08.
- Resolver la frontera THD de 30 Hz y alinear el dominio declarado.
- Decidir y documentar el límite armónico: 40 implementado frente a 50
  anunciado en documentación histórica.
- Obtener un build ARM reproducible desde checkout limpio y comprobar la
  regeneración CubeIDE.
- Medir pérdidas, latencia, jitter, uso de CPU y margen de stack con dos canales
  y FFT activa.

### Medición y validación

- Definir perfiles de calibración para tensión, corriente, offset y fase. La propuesta de calibración de tensión y corriente está documentada en [`docs/specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md`](../specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md) para el sensor físico de 100 A / 1 V; el próximo paso es la integración con persistencia Flash y la compensación de fase.
- Validar RMS, potencia activa, aparente, factor de potencia y THD con señales
  conocidas y cargas definidas.
- Comparar contra el Fluke 435-II registrando modelo, calibración, condiciones
  y criterio de aceptación.
- Construir el presupuesto de incertidumbre y separar error del sensor,
  acondicionamiento, ADC, fase y algoritmo.
- Criterio normativo definido (IEEE Std 1459-2010 adoptado, F06) en [`docs/references/definiciones_potencias_IEEE1459.md`](../references/definiciones_potencias_IEEE1459.md); el próximo paso es implementar el cálculo espectral de $Q_1$, $N$ y $D$ en firmware y su transporte en telemetría y GUI.

### Presentación e integración

- Validar adquisición sostenida con el TFT activo antes de afirmar integración.
- Implementar o excluir formalmente el driver físico del display.
- Agregar registro/exportación de ensayos y mensajes de estado/error.
- Sincronizar el paper, README y reportes con resultados medidos, sin trasladar
  antecedentes de R00 o del prototipo TFT a R01.

## Orden recomendado de trabajo

1. Congelar configuración fabricada, montaje, alimentación, rango y protección.
2. Corregir H03–H07 y agregar regresiones para los casos reproducidos.
3. Resolver H08–H11 y establecer el build ARM reproducible.
4. Implementar potencias bajo el criterio normativo definido (IEEE Std 1459-2010 adoptado, F06) y avanzar en la calibración física según la propuesta documentada en `docs/specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md`.
5. Caracterizar respuesta, fase, aliasing, calibración e incertidumbre.
6. Validar contra el instrumento patrón y registrar los ensayos.
7. Cerrar display, persistencia, exportación y paper.

Documentar una propuesta, generar un PDF o obtener ERC/DRC sin violaciones no
cierra por sí mismo estos pendientes.
