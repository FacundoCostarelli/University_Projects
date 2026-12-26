# Auditoría técnica del software de PC — Power Meter monofásico

**Fecha:** 2 de septiembre de 2026  
**Instrumento:** Power Meter — UTN Medidas I (R4053), Grupo 5  
**Alcance:** software de PC, protocolo disponible y firmware relacionado  
**Método:** inspección recursiva, pruebas automatizadas, ejecución offscreen, integración mediante pseudoterminal y compilación del prototipo DSP host  

> Esta auditoría describe únicamente funciones ejecutadas o verificables. La existencia de una tarjeta, botón, opción o archivo no se considera evidencia de funcionalidad completa.

## 1. Resumen ejecutivo

La aplicación de PC puede ejecutarse. Está desarrollada en Python con PyQt6,
pyqtgraph y pyserial. Se inició correctamente en modo gráfico offscreen y
permaneció activa durante la prueba.

Puede conectarse a una fuente serie simulada. En una integración mediante
pseudoterminal recibió tramas binarias, alcanzó `ACQUIRING`, creó dos curvas y
mostró Vrms y frecuencia:

```text
state ACQUIRING
frames 42
curves 2
buffer_lengths [2100, 2100]
Vrms 1,541 V
frequency 50,03 Hz
```

Durante la auditoría no estuvo disponible el proyecto STM32 correcto. Por eso
no fue posible inspeccionar ni reproducir desde el workspace auditado la prueba
con la NUCLEO-F446RE. Esta limitación de evidencia no significa que el firmware
target no exista: el responsable del proyecto confirma que existe un firmware
actual de un canal, transmite datos reales y produjo la captura observada. La
tarea correcta es integrar ese firmware probado con la evolución a dos canales,
no crear el firmware desde cero.

### Pantallas operativas

Solo existe una pantalla principal que combina:

- Estado y control de conexión.
- Tarjetas de mediciones.
- Oscilograma.
- Resumen de alertas.
- Monitor UART.
- Diálogo de configuración y perfiles.

No existen pantallas independientes de armónicos, calibración, registro de
ensayos, reproducción de sesiones o administración de mediciones.

### Datos realmente visualizables

- Muestras ADC multicanal crudas.
- Dos primeras curvas etiquetadas como tensión y corriente.
- Vrms total.
- RMS AC de tensión.
- Nivel DC de tensión.
- Frecuencia.
- Secuencia, tasa de muestreo y estado de adquisición.

### Funciones placeholder o incompletas

- Irms, P, Q, S y factor de potencia son tarjetas placeholder.
- D, THD y espectro armónico no existen en la GUI ni en el protocolo implementado.
- Guardado de log, formato CSV/JSON, inclusión de muestras y metadatos son solamente preferencias.
- La calibración está mencionada, pero no existe un flujo operativo.
- Algunas alarmas configurables no controlan el comportamiento real.
- La exportación existente exporta perfiles, no ensayos ni mediciones.

### Principal bloqueo

El bloqueo principal para cerrar esta auditoría es no haber recibido el proyecto
STM32 correcto y, por tanto, no haber podido contrastar su implementación campo
por campo con el protocolo Python. Existe evidencia operativa previa de un canal;
queda incorporar ese proyecto a la revisión y evolucionarlo a tensión y corriente.

Además, `MSG_MEASUREMENTS` solo transporta magnitudes de tensión y frecuencia;
no puede transportar Irms, P, Q, S, D, FP o THD sin ampliar el protocolo.

## 2. Flujo real de datos

```text
STM32 real de un canal
   └── Existe y transmite datos reales según evidencia del proyecto
       No fue entregado al auditor y su código no pudo inspeccionarse
       Evolución pendiente: integrar un segundo canal de corriente

Simulador o puerto serie
   ↓
pyserial.Serial.read()
   ↓
SerialWorker en QThread
   ↓
StreamDecoder
   ├── delimitador 0x00
   ├── COBS
   ├── CRC-16/CCITT-FALSE
   ├── versión/tipo/longitud
   └── SampleFrame o MeasurementFrame
   ↓
Señales Qt hacia MainWindow
   ├── SampleFrame → buffers deque → clipping → curvas
   └── MeasurementFrame → tarjetas Vrms/RMS AC/DC/frecuencia
   ↓
QTimer → refresco de pyqtgraph
   ↓
Registro/exportación de ensayo: AUSENTE
```

Evidencia principal:

- `adc_viewer/serial_worker.py:35`: lectura y señales.
- `adc_viewer/protocol.py:178`: decoder incremental.
- `adc_viewer/main_window.py:162`: recepción en GUI.
- `adc_viewer/main_window.py:175`: buffers y curvas.
- `adc_viewer/main_window.py:207`: refresco gráfico.

No existe procesamiento eléctrico local en la aplicación. Las muestras no se
convierten de cuentas ADC a volts o amperes; las cuatro magnitudes visibles
llegan calculadas en `MSG_MEASUREMENTS`.

Aunque la documentación indica asociación mediante `timestamp_us`, la GUI
actual no correlaciona `SampleFrame` y `MeasurementFrame`: muestra la última
medición recibida. Una tarjeta y la forma de onda podrían corresponder a bloques
distintos.

El flujo termina después de la visualización: no hay sesión, archivo de
muestras, resultados persistidos ni exportación de mediciones.

## 3. Matriz de avance

| Subsistema | Estado | Evidencia | Funciona realmente | Pendiente | Riesgo |
|---|---|---|---|---|---|
| Instalación | Parcial | `requirements.txt` | Instalación por pip documentada | Python y entorno reproducible | Medio |
| Inicio de aplicación | Completo y verificado | `app.py` | Inicio offscreen | Windows nativo | Bajo |
| Gestión del puerto | Parcial | `main_window.py:135` | Enumeración, conexión y cierre simulados | Hardware Windows/STM32 | Alto |
| Parser | Completo y verificado | `protocol.py:159` | COBS y mensajes 0x01/0x02 | Limitar buffer parcial | Medio |
| Validación de tramas | Parcial | `protocol.py:125` | CRC, versión, longitud y dimensiones | NaN, infinito y `adc_bits` | Alto |
| Reconexión | Implementado sin verificar | `main_window.py:149` | Timer y backoff conectados | Ensayo real y límite correcto | Alto |
| Simulador | Parcial | `tools/simulator.py` | `MSG_SAMPLES` válido | V/I monofásico, mediciones y fallos | Medio |
| Overview | Parcial | `main_window.py:59` | Estado, tarjetas, alertas y gráfico | Resumen completo | Medio |
| Waveforms | Parcial | `main_window.py:207` | Curvas, trigger, escalas y pausa | V/A, cursores y discontinuidades | Medio |
| Harmonics | Ausente | Sin clases o widgets | No | FFT, espectro y THD V/I | Alto |
| Calibration | Placeholder | `settings_dialog.py:169` | Separación conceptual | Flujo Fluke 435-II | Alto |
| Measurements | Parcial | `protocol.py:39` | Vrms, RMS AC, DC y frecuencia | Irms, P, Q, S, D, FP y THD | Crítico |
| Alarmas | Parcial | `main_window.py:183` | CRC, clipping, secuencia, timeout y frecuencia | Saturación y `MSG_STATUS` | Medio |
| Persistencia | Parcial | `config.py:74` | Preferencias y perfiles | Calibración y sesiones | Medio |
| Registro | Placeholder | `config.py:42` | Monitor limitado en memoria | Archivo técnico y ensayo | Alto |
| Exportación | Placeholder | `config.py:148` | Preferencias JSON | Mediciones CSV/JSON | Alto |
| Tests | Parcial | `tests/` | 45 pruebas aprobadas | Carga, Windows y hardware | Medio |
| Empaquetado | Ausente | Sin `.spec` o instalador | No | Ejecutable e instalador | Medio |
| Firmware STM32 | No determinable en esta auditoría | El proyecto correcto no fue entregado; existe evidencia real de un canal | Sí, para captura de un canal, según el responsable | Auditar el proyecto existente y evolucionar a dos canales | Alto |

Estados empleados: Completo y verificado, Implementado sin verificar, Parcial,
Placeholder, Ausente y No determinable.

## 4. Compatibilidad firmware-PC

No se proporcionó al auditor el proyecto STM32 correcto. La columna Firmware
refleja la especificación propuesta y la confirmación del responsable de que
existe un firmware real de un canal. Los detalles de implementación siguen como
`No determinable` hasta inspeccionar ese proyecto.

| Elemento | Firmware | Software de PC | Compatible | Acción necesaria |
|---|---|---|---|---|
| Transporte | Existe enlace real de un canal; código no inspeccionado | Puerto serie pyserial | Verificado por captura, no por auditoría de código | Incorporar firmware actual y documentar interfaz física |
| USB nativo | No implementado | No implementado | No | Definir CDC si corresponde |
| Baud rate | 921600 propuesto | 921600 predeterminado | Documentalmente sí | Probar en Windows |
| Configuración | 8N1, sin flow control | Defaults equivalentes | Documentalmente sí | Confirmar firmware |
| Framing | COBS + `0x00` | COBS + `0x00` | Documentalmente sí | Comparar trama real |
| Versión | No determinable sin el proyecto correcto | `PROTOCOL_VERSION = 1` | No determinable campo por campo | Comparar firmware actual con protocolo v1 |
| Muestras | El firmware de un canal transmite datos reales | `MSG_SAMPLES = 0x01` | Compatible con la captura observada | Verificar código y extender a V/I |
| Mediciones | `MSG_MEASUREMENTS = 0x02` | Implementado parcialmente | Parcial | Extender magnitudes |
| Secuencia | `uint16`, global | Módulo 65536 | Sí en especificación | Verificar reinicio real |
| Timestamp | `uint32` µs | Recibido | Parcial | Correlacionar bloques |
| Canales | 2: V e I | 1–16; CH0=V, CH1=I | Sí en estructura | Formalizar mapa monofásico |
| Muestras/canal | 128 recomendado | 1–4096 | Sí | Ensayar caudal |
| Muestreo | 10 kS/s propuesto | Campo `uint32` | Sí | Confirmar timer |
| ADC | 12 bits | Campo `adc_bits` | Parcial | Validar rango recibido |
| Tipo de muestra | `uint16_t` | `uint16` little-endian | Sí | — |
| Intercalado | V0,I0,V1,I1... | Slicing por canal | Sí | — |
| Endianness | Little-endian | Formatos `<...` | Sí | — |
| CRC | CCITT-FALSE | Implementado y probado | Sí | Validar vector en STM32 |
| Resincronización | COBS | Recupera tras `0x00` | Sí | Ensayo con pérdida real |
| `MSG_STATUS` | Reservado | No implementado | No | Definir payload |
| `MSG_CONFIG` | Reservado | No implementado | No | Definir comandos |
| `MSG_ERROR` | Reservado | No implementado | No | Definir payload |
| PC→STM32 | No definido | No hay escritura | No | Definir control y ACK |
| Irms/P/Q/S/D/FP/THD | No definido | No decodificado | No | Protocolo versionado |

A 921600 baud, dos canales de 10 kS/s y 16 bits requieren aproximadamente
40 kB/s más overhead, frente a unos 92,16 kB/s físicos en UART 8N1. El caudal
nominal es viable, pero no está ensayado con hardware ni bajo carga prolongada.

## 5. Evidencia técnica

### Entorno auditado

```text
Python 3.12.3
PyQt6 6.6.1
pyqtgraph 0.13.4
pyserial 3.5
WSL2/Linux
```

Los mínimos declarados son PyQt6 6.7 y pyqtgraph 0.13.7. El entorno auditado no
satisface formalmente esos mínimos, aunque la aplicación y las pruebas
funcionaron.

`pip check` informó una dependencia global ajena al visor (`tables` sin
`blosc2`). El proyecto no importa `tables`, por lo que no se considera bloqueo.

El arranque con `QT_QPA_PLATFORM=offscreen timeout 3s python3 app.py` permaneció
activo hasta el timeout, sin excepción de aplicación. Se observó una advertencia
ambiental RDRND no originada por el código.

### Tests

Comando ejecutado:

```bash
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -v
```

Resultado:

```text
Ran 45 tests
OK
```

Cubren codec, CRC, COBS, fragmentación, ruido, mediciones, secuencia, rollover,
configuración, GUI offscreen, clipping, timeout, desconexión simulada, worker y
trigger. No cubren reconexión completa con fallos repetidos, escritura serie,
saturación de colas Qt, carga prolongada ni hardware Windows.

### Firmware host

Los módulos C se recompilaron en `/tmp` con `gcc -Wall -Wextra -Wpedantic
-std=c11` y ejecutaron RMS, P/Q/S/FP, THD, frecuencia y calibración lineal.
Esto valida prototipos matemáticos host, no firmware STM32 ni integración GUI.

`firmware/host/dsp/fft/fft.c` y `filters/filters.c` están vacíos. Las funciones
de persistencia de calibración devuelven siempre error.

### Rendimiento del oscilograma

Con dos buffers de 500.000 muestras:

```text
10 actualizaciones: 0,582 s
Promedio: 58,2 ms por actualización
Período predeterminado: 40 ms
```

El refresco no sostiene el intervalo configurado con buffers llenos.

### Datos no finitos

Se construyeron tramas válidas con CRC correcto y valores IEEE-754 no finitos:

```text
nan accepted
inf accepted
-inf accepted
```

El decoder no aplica `isfinite()` ni límites físicos.

## 6. Problemas encontrados

### Críticos

#### C1. El firmware STM32 correcto no estuvo disponible para auditoría

- **Impacto:** no puede verificarse desde código la adquisición real, el caudal
  ni la compatibilidad campo por campo.
- **Evidencia externa al workspace:** existe un firmware de un canal que transmite
  datos reales y produjo la captura de la aplicación.
- **Causa del diagnóstico original:** se auditó un conjunto incompleto de fuentes.
- **Acción:** incorporar el proyecto existente a la revisión, establecer una línea
  base reproducible y evolucionarlo de un canal a dos.
- **Dependencias:** acceso al proyecto STM32 vigente, hardware y mapa V/I.

#### C2. Faltan las magnitudes principales

- **Impacto:** todavía no es un medidor de potencia completo.
- **Evidencia:** `MeasurementFrame` contiene solo Vrms, RMS AC, DC y frecuencia.
- **Acción:** definir mensajes para Irms, P, Q, S, D, FP y THD V/I.

### Altos

#### A1. Registro y exportación de ensayos ausentes

Las preferencias de registro no tienen escritor real. No hay trazabilidad ni
reproducción de sesiones.

#### A2. Armónicos y THD ausentes

No hay vista ni procesamiento FFT en PC; el módulo FFT del host está vacío.

#### A3. Calibración Fluke 435-II ausente

No hay entrada de referencia, errores, incertidumbre, historial ni escritura y
lectura de coeficientes STM32.

#### A4. NaN e infinito aceptados

Valores inválidos pueden llegar a las tarjetas y alarmas como si fueran una
medición real.

#### A5. Preferencias visibles sin comportamiento real

Las siguientes opciones se persisten o aparecen en el diálogo, pero no modifican
el flujo real:

- `preserve_capture`.
- `visual_pause_only`.
- `card_refresh_ms`.
- `lost_warning_threshold`.
- `timeout_warning`.
- `sound`.
- `save_log`.
- `max_file_bytes`.
- Opciones de exportación.
- Unidades configurables.
- `clear_parser_on_reconnect`.

Cada opción debe conectarse a un comportamiento probado u ocultarse hasta que
esté implementada. Mantener controles que se guardan pero no actúan genera una
falsa expectativa de funcionamiento.

#### A6. Riesgo de sobrecarga gráfica

`_update_plot()` convierte el historial completo de cada `deque` a `list` en
cada refresco, incluso si solo se muestran 10.000 puntos.

#### A7. Reintentos potencialmente ilimitados

`_opened()` reinicia `reconnect_attempts` antes de recibir una trama válida. Un
dispositivo que abre y falla inmediatamente puede eludir el máximo configurado.

### Medios

- Muestras y mediciones no se correlacionan por timestamp.
- Varias preferencias son affordances sin consumidor operativo.
- El contador de CRC puede subcontar varias tramas corruptas en un solo `read()`.
- El resumen de alertas omite clipping, frecuencia y desconexión.
- Saltos superiores a 4096 se interpretan como reinicio del emisor.
- El simulador genera tres canales y solo `MSG_SAMPLES`.
- No existen CI, empaquetado ni validación Windows.

### Bajos

- README y documentación contienen valores o descripciones desincronizados.
- La tabla de controles documenta una ventana máxima de 0,10 s, pero la GUI permite 60 s.

### Referencias trifásicas desactualizadas

El alcance vigente es monofásico. Deben marcarse como desactualizadas:

- `README.md` raíz: placa final trifásica y tres canales V + tres canales I.
- `MICROCONTROLLER_INTEGRATION.md`: nombres “tensión fase A” y “corriente fase A”.
- Planificaciones anteriores que mencionan placa trifásica.
- La referencia trifásica de `AGENTS.md`.

## 7. Estimación de avance

| Área | Avance | Justificación |
|---|---:|---|
| Comunicación PC | 70% | Worker, estados, parser y PTY operativos; falta hardware real |
| Interfaz | 45% | Overview usable; faltan módulos principales |
| Gráficos | 55% | Curvas, trigger, escalas y pausa; faltan V/A, cursores y espectro |
| Calibración | 5% | Solo separación conceptual |
| Registro y exportación | 5% | Solo configuración y perfiles |
| Tests | 60% | 45 tests; falta carga, Windows y hardware |
| Integración firmware auditada | 20% | Existe evidencia real de un canal, pero el proyecto correcto no fue inspeccionado |
| Producto mínimo completo | 30% | Monitor ADC funcional, no medidor de potencia completo |

Los porcentajes ponderan flujo ejecutable y criterios de uso en laboratorio, no
cantidad de archivos o widgets.

## 8. Roadmap

| Prioridad | Tarea | Resultado | Criterio de aceptación | Dependencias | Archivos probables |
|---|---|---|---|---|---|
| P0 | Congelar alcance monofásico y protocolo v2 | Contrato V/I completo | Documento aprobado campo por campo | Definiciones metrológicas | `PROTOCOL.md`, firmware, `protocol.py` |
| P0 | Incorporar y baselinar firmware STM32 actual | Proyecto real de un canal reproducible | Compila, transmite y reproduce la captura | Acceso al proyecto vigente | Proyecto STM32 existente |
| P0 | Evolucionar firmware de uno a dos canales | Adquisición V/I integrada | Dos canales coherentes y sostenidos | Firmware base y front-end I | Proyecto STM32 existente |
| P0 | Extender mediciones | Irms, P, Q, S, D, FP y THD | Valores transmitidos y mostrados | DSP y protocolo | `protocol.py`, `main_window.py` |
| P0 | Registro incremental | Ensayo recuperable | CSV/JSON con datos y metadatos | Modelo de sesión | Nuevos módulos storage/session |
| P1 | Validación numérica | Rechazo seguro | Tests NaN, infinito y ADC inválido | Protocolo | `protocol.py` |
| P1 | Correlación temporal | Curvas y tarjetas del mismo bloque | Test intercalado/reordenado | Timestamp | Modelo de adquisición |
| P1 | Optimizar gráfico | Refresco menor al período | Menos de 20 ms al buffer máximo | Buffer eficiente | `main_window.py` |
| P1 | Espectro armónico | Armónicos y THD V/I | Señal conocida reproduce amplitudes | FFT y ventana | Nueva vista Harmonics |
| P1 | Calibración Fluke | Coeficientes trazables | Guardar, aplicar y releer del STM32 | `MSG_CONFIG` | Nueva vista Calibration |
| P1 | Reconexión robusta | Reintentos finitos | Test abrir-fallar-agotar | Worker simulado | Worker y ventana principal |
| P2 | Simulador completo | Casos normales y fallos | CLI parametrizable y replay | Protocolo estable | `tools/simulator.py` |
| P2 | Empaquetado Windows | Aplicación instalable | Prueba Windows 10/11 | Dependencias congeladas | PyInstaller/CI |
| P2 | Sincronizar documentación | Alcance monofásico coherente | Sin referencias trifásicas vigentes | Decisión aprobada | README y guías |

## Las próximas cinco acciones

1. Rechazar NaN, infinito y valores incompatibles con la resolución ADC.
2. Reiniciar el contador de reconexión después de una trama válida, no al abrir
   el puerto.
3. Conectar cada preferencia persistente visible a comportamiento real u ocultarla.
4. Reemplazar la conversión completa `deque → list` por buffers circulares NumPy
   con extracción limitada a la ventana visible.
5. Correlacionar muestras y mediciones mediante `timestamp_us`.

Estas cinco correcciones de PC son acotadas, verificables, no dependen del
segundo canal y deben completarse antes de agregar pantallas nuevas.

### Actualización de implementación

Las cinco correcciones fueron implementadas después de esta auditoría:

1. El codec rechaza NaN, infinito, RMS/frecuencia negativos, resoluciones ADC
   inválidas y muestras que exceden el máximo declarado por `adc_bits`.
2. `reconnect_attempts` se reinicia al recibir una trama válida y ya no al abrir
   el puerto.
3. Las preferencias realizables quedaron conectadas. Las opciones de registro,
   exportación, pausa completa y limpieza opcional del parser se ocultaron hasta
   disponer de backend.
4. Se agregó `SampleRingBuffer`, basado en NumPy. El benchmark con dos buffers
   de 500.000 muestras bajó de aproximadamente 58,2 ms a 1,8 ms por refresco.
5. Las mediciones se muestran únicamente después de asociarse con un bloque de
   muestras mediante `timestamp_us`; se soporta cualquiera de los dos órdenes de
   llegada.

La suite ampliada ejecutó 60 pruebas correctamente y una integración PTY con dos
canales finalizó en `ACQUIRING`, con 44 tramas, dos curvas, cero mediciones sin
asociar y Vrms actualizado.

Después de ellas: incorporar el firmware real de un canal, compararlo byte a
byte con el decoder y evolucionarlo de forma controlada a dos canales V/I.

## Prueba mínima de extremo a extremo

1. Generar tensión y corriente con amplitud y desfase conocidos.
2. Adquirir ambos canales con simultaneidad o desfase documentado.
3. Transportar bloques intercalados mediante el protocolo definitivo.
4. Verificar COBS, CRC, secuencia y timestamp.
5. Mostrar ambas formas de onda en unidades calibradas.
6. Calcular o recibir Vrms, Irms, P, Q, S, D, FP, frecuencia y THD.
7. Inyectar CRC inválido, salto de secuencia y clipping.
8. Confirmar alertas y contadores.
9. Registrar muestras, magnitudes, versiones y metadatos.
10. Exportar CSV o JSON y reproducir/verificar el archivo.

El estado actual cubre parcialmente los pasos 3–5 y 7. El paso 10 no puede
completarse porque la exportación de mediciones todavía no existe.

## Fuentes inspeccionadas

- `software/uart_adc_viewer/adc_viewer/`
- `software/uart_adc_viewer/tests/`
- `software/uart_adc_viewer/tools/simulator.py`
- `software/uart_adc_viewer/PROTOCOL.md`
- `software/uart_adc_viewer/MICROCONTROLLER_INTEGRATION.md`
- `firmware/host/`
- ClickUp: “Etapa 3 – DSP/STM32”.
- ClickUp: “Configurar toolchain ARM”.
