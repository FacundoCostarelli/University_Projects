# Revisión integral del instrumento monofásico — 2026-09-05

> **Actualización documental:** consultar la [conciliación de los documentos agregados](2026-09-05-conciliacion-documental-r01.md). Precisa fabricación encargada, pinza SCT-013-060, variante fija de U10, sustitución MORNSUN, pruebas TFT previas y discrepancias con el paquete fabricado. Los hallazgos originales se conservan como evidencia del árbol auditado.

## Resultado y alcance

El proyecto ya dispone de hardware R01 ruteado, firmware STM32F446 con dos entradas y procesamiento CMSIS-DSP, y visor de PC. La implementación todavía requiere correcciones de alimentación y trazabilidad antes de considerarse un instrumento validado. Se revisaron esquema/netlist/PCB, configuración ARM/CubeMX, adquisición, DSP, telemetría, parser, representación y pruebas. No se modificó el circuito ni el firmware de producción durante esta auditoría.

Alcance confirmado por el responsable: **monofásico en 2026**; trifásico como posible ampliación en 2027, sin compromiso. Base inmutable: `f5de9cd`, que incorpora los commits `830b6b0` (exclusiones), `d2e39ef` (firmware), `c6ca0f8` (hardware), `0be04ce` (PC) y `f5de9cd` (documentación). Son commits locales: no se publicó ni sincronizó GitHub por falta de autenticación HTTPS.

Las referencias anteriores a archivos sin seguimiento describen el momento del relevamiento inicial; los componentes ya están versionados. Este informe supersede las afirmaciones de ese relevamiento sobre build ARM y ERC/DRC todavía no ejecutados.

## Comprobaciones realizadas

| Comprobación | Resultado | Límite de la evidencia |
|---|---|---|
| ERC KiCad 10.0.3, todas las severidades | 0 violaciones en cuatro hojas | Dos reglas ignoradas: `four_way_junction`, `lib_symbol_mismatch` |
| DRC y paridad esquema/PCB | 0 violaciones, 0 conexiones pendientes, 0 diferencias | Reglas existentes; sin certificación de aislamiento ni ensayo físico |
| Netlist | Exportada, componentes y redes contrastados | Comprueba conectividad, no funcionamiento analógico |
| Visor PC | 74 pruebas aprobadas, repetidas durante auditoría | Pruebas sintéticas/offscreen; sin dispositivo conectado |
| Test DSP original | Compilado y ejecutado correctamente con CMSIS | Cobertura limitada de integración y casos extremos |
| Compilación ARM independiente | 41 fuentes, compilación y enlace correctos con `-Os`, Cortex-M4F, ABI hard | Receta de auditoría; no equivale a regenerar CubeIDE Debug/Release |
| Tamaño ARM | text 42344 B, data 92 B, bss 63180 B | No mide stack máximo, ciclos ni margen temporal real |
| Advertencias ARM `-Wall -Wextra` | Tres parámetros `Banks` sin usar en HAL Flash | Ninguna advertencia de código propio en esta receta |
| Build documentado | `make -C Debug all -j4` falla: directorio inexistente | Reproducción en árbol entregado |
| Barrido THD por pipeline real | A 49/50/51/60/99/100 Hz: 0,0999692–0,1004643 para 0,1 esperado | Señal cuantizada sintética, fase fija, tercer armónico; no representa todo el dominio |
| Coordinación de ventanas | Dos fallos reproducidos | Se extrae `process_adc_block` real con dobles del DSP y transporte |
| Parser y GUI | Tres fallos reproducidos | Datos inyectados, sin UART física |

Evidencias en [evidence/2026-09-05](evidence/2026-09-05/). Los scripts de prueba no corrigen los defectos.

## Hallazgos confirmados

Prioridades: **P1** corregir antes de validación/integración final; **P2** corregir para robustez o cumplimiento del alcance. Las brechas que requieren especificaciones o medidas se separan más abajo.

### H01 — P1 — U10 no especifica el regulador de 3,3 V requerido

`03_power_isolation.kicad_sch:3630` usa `Regulator_Linear:AMS1117`, valor `AMS1117`, descripción de salida ajustable. Netlist: U10.1/ADJ a GND2, U10.3 a +5V y U10.2 a Vcc_3, sin divisor de ajuste. La variante ajustable regula nominalmente aproximadamente 1,25 V respecto de ADJ; no proporciona los 3,3 V esperados. Si la intención es montar una variante fija, falta especificarla en símbolo/valor/BOM. No se inspeccionó el componente físico.

Impacto: Vcc_3 alimenta U7/U11 y los sesgos del acondicionamiento; la alimentación y escalas pueden quedar incorrectas. **Aceptación:** fijar fabricante y variante exacta (o diseñar el ajuste), sincronizar esquema/PCB/BOM y medir Vcc_3 al arranque y bajo carga. Fuente: datasheet original AMS, copia de consulta [S1], pp. 2, 3 y 6.

### H02 — P1 — Compensación de salida de U10 sin justificar

En Vcc_3 solamente aparecen C11 y C3 de 0,1 µF cada uno como capacitores a masa. No hay capacitor de salida de reserva comparable al recomendado para el AMS1117. La hoja de datos [S1], sección Stability, requiere capacitor de compensación y propone 22 µF de tantalio para cubrir sus condiciones. No se demuestra que 0,2 µF distribuido sea estable; **no se afirma haber observado oscilación**.

**Aceptación:** seleccionar capacitancia/ESR según la variante y fabricante reales, situarla junto al regulador y verificar estabilidad/transitorios con osciloscopio. Registrar tolerancia, carga y temperatura del ensayo.

### H03 — P1 — Saturación asignada a la ventana equivocada

En `Core/Src/main.c`, `process_adc_block` recorre las 128 parejas completas para acumular clipping antes de procesar el cierre de la ventana de 2000 parejas. Al cerrar una ventana en medio de un bloque, transfiere todas las marcas a la ventana que termina y luego las borra, aunque algunas muestras pertenecen a la siguiente.

Reproducción: única saturación en muestra global 2000 (primera de la segunda ventana). Salida real de la función con dobles: ventana 1 `voltage_clipped=1`, ventana 2 `voltage_clipped=0`. Ver `main-window-probe.txt`.

**Aceptación:** acumular las marcas con las mismas fronteras que RMS/potencia. Probar saturaciones en índices 1999, 2000 y 2001; solo deben marcarse las ventanas que contienen esos índices. Los flags globales de calibración no sustituyen este diagnóstico.

### H04 — P1 — Reinicio por overrun conserva timestamp anterior

La función anterior llama `signal_processor_reset` al observar cambios del contador overrun, pero no actualiza `rms_window_timestamp_us`. La siguiente medición usa como origen la ventana anterior al reinicio. Reproducción controlada: entrada desde 1000000 µs, timestamp de la medición 400000 µs. Ver `main-window-probe.txt`.

Además, el contador global puede cambiar mientras aún se consumen bloques anteriores al hueco en la cola; observarlo no identifica por sí solo dónde falta una muestra.

**Aceptación:** detectar continuidad usando timestamps de los bloques consumidos, reiniciar en la frontera temporal correcta y reconstruir el origen de ventana. Probar pérdida con cola pendiente, varios descartes y rollover. Ninguna ventana debe concatenar períodos separados sin diagnóstico.

### H05 — P1 — Pérdidas locales de telemetría invisibles para la secuencia

En `Core/Src/telemetry.c`, las tres funciones de encolado obtienen un buffer antes de incrementar `sequence`. Si no existe buffer, incrementan `telemetry_dropped_frame_count` y retornan sin consumir secuencia. Los siguientes paquetes pueden ser consecutivos aunque se haya descartado un bloque. El contador no se transporta en `MSG_STATUS`.

Es un hallazgo por lectura de las ramas de descarte; no se midió su frecuencia en placa. **Aceptación:** exponer contador/estado de pérdidas o identificar todos los bloques de adquisición independientemente del éxito de encolado. Forzar buffers ocupados y comprobar que PC detecta el descarte y preserva el hueco temporal.

### H06 — P1 — El visor comprime los huecos temporales

`main_window.py:_samples` agrega valores al buffer sin comprobar el timestamp esperado; `_update_plot` reconstruye tiempos uniformes solamente con el índice y la tasa. El registro de timestamps se usa para asociación de tarjetas, no para dibujar la continuidad real.

Reproducción: dos pares de muestras a 10 kS/s con timestamps 0 y 12800 µs y secuencias consecutivas; buffer final `[100,101,200,201]`, pérdidas contadas 0. El gráfico presenta continuidad donde falta tiempo. Se combina con H05, pero también ocurre ante reinicios/cambios de tasa.

**Aceptación:** representar discontinuidad, segmentar o reiniciar la captura al detectar huecos; conservar tiempos. Probar pérdida, reinicio, rollover y cambio de tasa sin unir extremos como vecinos.

### H07 — P1 — Cambio de unidad solo cambia la etiqueta

`main_window.py:_value` formatea el número recibido y agrega la unidad configurada, sin conversión. La prueba con `voltage_unit=mV` y medición 1,5 V muestra **1,500 mV**, en lugar de 1500 mV.

**Aceptación:** unidades cerradas y factores de conversión coherentes, o limitar explícitamente a unidades base. Probar V/mV y A/mA en tarjetas, ejes y exportación. Las escalas gráficas por canal son un ajuste diferente y no corrigen automáticamente las tarjetas.

### H08 — P2 — Parser con acumulación ilimitada sin delimitador

`protocol.py:StreamDecoder.feed` extiende un bytearray sin límite si no llega `0x00`. La prueba conserva 1048576 bytes sin registrar errores. Un puerto equivocado, emisor ASCII o avería puede producir crecimiento sostenido de memoria.

**Aceptación:** derivar tamaño máximo codificado desde el protocolo, descartar una trama excesiva y resincronizar al próximo delimitador con contador de error. Probar ráfagas largas y recuperación posterior con trama válida. No se necesita cambiar el framing COBS.

### H09 — P2 — THD inválido en el límite de 30 Hz por redondeo

`signal_processor.c:calculate_power_quality` rechaza valores menores que 30,0 Hz con comparación estricta. Con señal nominal 30 Hz y tercer armónico 10%, el estimador produce 29,999998 Hz; THD se reporta 0 con flag inválido. No es cero THD real.

El test anterior prueba los límites de la API de frecuencia, pero el caso de distorsión pasa por `harmonics_extract`, mientras producción usa otra ruta RFFT. **Aceptación:** definir tolerancia de frontera compatible con la incertidumbre del estimador y probar el pipeline real con 30/100 Hz, fases y frecuencias vecinas.

### H10 — P2 — Build de entrega no reproducible con el comando documentado

`firmware/stm32-f446re-power-meter/README.md` indica `make -C Debug all -j4`; Debug está ignorado y no existe. El .ioc contiene dos entradas/84 ciclos, pero no representa TIM2 ni DMA usados manualmente. `.cproject` sí contiene HAL/CMSIS y flags target; no corresponde decir que no existe toolchain.

La receta independiente `build_arm.py` logró enlazar el código, lo que reduce la incertidumbre de compilación; no garantiza regeneración CubeIDE. **Aceptación:** ofrecer build persistente o instrucciones completas de generación; probar Debug/Release desde checkout limpio y comparar adquisición antes/después de regenerar .ioc.

### H11 — P2 — Límite armónico diferente del anunciado

`Core/Inc/signal_tools.h` fija `HARMONICS_MAX_COUNT=40`; la sección histórica del README anuncia análisis hasta armónico 50. A 50 Hz, producción llega hasta 2 kHz en su cálculo armónico, no a 2,5 kHz.

**Aceptación:** acordar rango vigente y presupuesto de error; alinear requisitos, firmware y documentación, o implementar y validar los armónicos restantes. No aumentar el límite sin evaluar el filtro y el aliasing.

## Brechas de diseño y validación que no son fallos físicos demostrados

### B01 — Protección de red y aislamiento no cerrados

RV1 está marcado `exclude_from_board`; no forma parte de la PCB pese a aparecer en el esquema. Puede ser montaje externo intencional: falta documentar ubicación, cableado y verificación. No se encontró fusible como componente en esta netlist; debe definirse la protección del conjunto, incluyendo cualquier protección externa.

R15 es 30 MΩ en footprint 0805 genérico sin referencia de fabricante/datasheet. Por el divisor ideal de 40 MΩ, a 220 Vrms soporta aproximadamente 165 Vrms, 233,35 V pico y 0,908 mW. La baja potencia no establece la tensión admisible ni capacidad frente a transitorios. Falta seleccionar referencia con tensión de trabajo y características documentadas; no se concluye que cualquier resistencia 0805 falle.

El proyecto tiene clearance general de 0,4 mm y clase HV_INPUT de 0,5 mm; no hay archivo de reglas personalizadas de barrera. El DRC aprobado verifica esos ajustes, no una especificación de aislamiento del instrumento. Definir condiciones de uso y distancias requeridas, contrastarlas con el layout completo y luego ensayar. La aislación declarada del IL300 [S2] o del convertidor [S3] no califica automáticamente el equipo completo.

### B02 — Filtro antialiasing y ancho de banda por justificar

La red de ambos canales tiene R_A/R_B=10 kΩ, C_A=4,7 nF y C_B=2,2 nF en Sallen-Key seguidor. Modelo ideal: f0≈4949,48 Hz, Q≈0,7308; atenuación aproximada 2,81 dB a 5 kHz, 7,77 dB a 7,5 kHz y 8,75 dB a 8 kHz. A Fs=10 kS/s, 8 kHz se pliega a 2 kHz. El RC posterior 100 Ω/1 nF atenúa muy poco en ese rango.

Estos cálculos describen la etapa ideal y no incluyen el IL300, operacional, fuente de señal ni tolerancias. Falta definir interferencia máxima y error permitido para decidir si basta el rechazo total. **Validación:** barrido de amplitud/fase de toda la cadena y prueba de aliasing con señal fuera de banda; revisar Fs/filtro si el presupuesto no cierra.

### B03 — Escalas, sensor y desfase sin calibración trazable

La netlist corresponde a entrada por pinza, pero no registra modelo, rango ni sensibilidad. La etapa sumadora ideal, con fuente de baja impedancia y Vcc_3=3,3 V, da aproximadamente `Vout=13*Vin+1,65 V`; el rango ideal de entrada antes de alcanzar los rieles es ±0,127 V, sin margen real de salida. Hace falta comprobar la pinza y sus condiciones de carga.

Firmware aplica ganancia 1 y offset -1,65 por canal, no una calibración de instrumento. Configura `CALIBRATION_VALIDATED=0` y `PHASE_CALIBRATED=0`; esto se transporta y el visor advierte, lo cual es correcto. `CURRENT_CHANNEL_DELAY_US` vale cero y se descarta: no hay compensación de fase. ADC secuencial: 84 ciclos de muestreo más conversión a reloj nominal 21 MHz implican aproximadamente 4,57 µs entre canales; confirmar con temporización real antes de usarlo como corrección.

PC inicia con ganancia gráfica 1 y offset 0: las cuentas crudas aparecen bajo ejes V/A hasta configurar escala. Las preferencias de escala gráfica no actualizan la calibración del firmware. **Aceptación:** perfil por rango/sensor, coherencia gráfica-tarjetas, calibración V/I y fase con incertidumbre e identificación de coeficientes.

### B04 — Potencias y presentación pendientes de definición final

Producción elimina media de ambos canales antes de P/S/FP: son resultados de las componentes AC aunque las tarjetas también muestran RMS total. Documentar esta definición y cómo tratar una componente DC real. La función histórica denominada Q usa `sqrt(S²-P²)` sin signo; Q y D no se transportan, y el visor los deja sin valor. No asumir que esa función separa reactiva y distorsión en señales no sinusoidales.

### B05 — Límites de integración, ensayos y convenciones

No se ejecutaron adquisición real sostenida, medición de jitter, perfil temporal en Cortex-M4, prueba de stack, regeneración CubeIDE, prueba nativa Windows, respuesta analógica, aislamiento físico ni comparación con Fluke 435-II. Deben medirse pérdidas y plazos con FFT activa; el tamaño del ELF no demuestra rendimiento.

Persistencia de calibración y filtros siguen pendientes. Display tiene adaptador y hooks vacíos; gabinete y driver físico sin evidencia de implementación. Registro/exportación de ensayos y MSG_STATUS/CONFIG/ERROR siguen ausentes.

Código propio STM32 contiene globals, comentarios en inglés, declaraciones sin Doxygen, guardas distintas de POWERMETER y funciones extensas. Corregir convenciones después de los problemas funcionales, separando fuentes del fabricante. Los documentos históricos se conservaron: requieren una revisión editorial final y actualización del informe académico antes de la entrega.

## Orden de cierre y criterios de validación

1. Resolver U10 y su compensación; fijar pinza, rango y protección/barrera. Verificar alimentación y transferencia analógica de baja tensión.
2. Corregir H03–H07 para que ventanas, pérdidas, timestamps y unidades sean confiables. Agregar pruebas de regresión de los escenarios reproducidos.
3. Resolver parser, frontera THD, build y alcance armónico. Validar sobre checkout limpio.
4. Medir respuesta/fase/aliasing y ejecución real; calibrar por canal/rango. Validar P/S/FP/THD contra señales conocidas y Fluke 435-II con tolerancias acordadas.
5. Cerrar display, persistencia, registro e informe académico según alcance. No trasladar condiciones trifásicas a la entrega monofásica.

## Reproducción

Desde la raíz del repo:

```bash
python3 docs/audits/evidence/2026-09-05/probe_viewer.py
python3 docs/audits/evidence/2026-09-05/probe_main_windows.py
python3 docs/audits/evidence/2026-09-05/build_arm.py
```

El probe de ventanas usa la función original y dobles que controlan el cierre de 2000 muestras: reproduce coordinación, no evalúa el algoritmo DSP ni las interrupciones. Para el barrido THD, usar el comando gcc del README STM32 reemplazando `tests/test_signal_tools.c` por la ruta absoluta de `probe_thd.c`, y ejecutar ese binario. Salidas registradas en `thd-sweep.txt`, `main-window-probe.txt`, `probes.json`, `arm-build.txt` y `documented-build.txt`.

ERC/DRC/netlist se generaron con KiCad 10.0.3 mediante CLI, `--severity-all`, DRC `--schematic-parity`, formato JSON y exportación `kicadxml`, sin guardar modificaciones en el diseño. No se instaló software ni se alteraron fuentes de terceros. Context7 no estuvo disponible entre las herramientas; se contrastaron la CLI y componentes con documentación primaria accesible.

## Fuentes primarias consultadas

- [S1: AMS1117, datasheet de Advanced Monolithic Systems, copia alojada por tercero](https://datasheet4u.com/pdf-down/A/M/S/AMS1117_AdvancedMonolithicSystems.pdf). El enlace del fabricante incluido en el esquema no respondió; la identidad de la variante física debe confirmarse. (28/12/2026: esa copia ya no está disponible; el [datasheet del fabricante](http://www.advanced-monolithic.com/pdf/ds1117.pdf) volvió a responder.)
- [S2: Vishay IL300](https://www.vishay.com/docs/83622/il300.pdf).
- [S3: RECOM REC10K-AW](https://recom-power.com/pdf/Econoline/REC10K-AW.pdf). Pinout del convertidor consistente con netlist; CTRL a 9 V está dentro del intervalo de encendido declarado. No extender la alimentación del conjunto a 24 V sin revisar CTRL y reguladores.
- [S4: CLI oficial KiCad 10](https://docs.kicad.org/10.0/en/cli/cli.html).

## Seguimiento

El seguimiento se centraliza en [validar resultados](https://app.clickup.com/t/86e1gr03c), con referencias desde hardware, firmware, PC y display. La conciliación documental registra las novedades que deben acompañar este informe. Las evidencias originales se conservan en el repositorio. Esta revisión entrega diagnóstico; los hallazgos no quedan corregidos por documentarlos.
