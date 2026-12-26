# Auditoría de firmware y software frente a la bibliografía

**Fecha:** 28 de septiembre de 2026  
**Alcance:** firmware STM32, DSP host, visor UART y compatibilidad
firmware-PC  
**Método:** inspección del árbol vigente, extracción local de documentos con
Python/MarkItDown y `pypdf`, ejecución de pruebas existentes y contraste
requisito-implementación-evidencia.

## 1. Alcance y fuentes

La auditoría cubre el instrumento monofásico vigente: un canal de tensión y
uno de corriente. No se considera la ampliación trifásica.

Se revisaron:

- `firmware/stm32-f446re-power-meter/`: ADC, TIM2, DMA, cola de bloques, procesamiento
  RMS/potencia/THD, calibración y telemetría.
- `firmware/host/`: algoritmos de referencia y módulos históricos.
- `software/uart_adc_viewer/`: decoder, asociación temporal, unidades,
  visualización, alarmas y pruebas.
- `firmware/stm32-f446re-power-meter/PROTOCOL.md` y
  `software/uart_adc_viewer/PROTOCOL.md`.
- `docs/reports/UTN_Academic_Project_Preliminary_Report_ME1_2026.pdf`,
  `docs/reports/1era_Entrega_Proyecto_ME1_G5_2026.pdf` y
  `docs/reports/Documentacion_Preliminar_PCB_R01.docx`, extraídos a texto
  fuera del repositorio mediante MarkItDown.
- Bibliografía local de `docs/papers/`, incluidos JCGM 100, 101, 102, 106,
  200, GUM-1, GUM-5 y GUM-6, extraída mediante MarkItDown/pypdf.
- `docs/references/ieee-power-meter-references.md` y documentación vigente del
  proyecto.

IEEE 1459 e IEC 61000-4-7/4-30 están referenciadas en el repositorio, pero no
se dispone de una copia local completa de esas normas. Por ello se usan como
requisitos declarados y no se afirma conformidad normativa.

## 2. Estado de evidencia

| Comprobación | Resultado | Límite |
|---|---|---|
| Pruebas del visor PC | 74 pruebas aprobadas | No sustituyen hardware ni ensayo prolongado |
| Extracción de documentos | Tres documentos de proyecto y bibliografía JCGM legibles | La extracción no valida tablas, figuras ni ecuaciones gráficas |
| Firmware ARM | Existe receta de build independiente histórica satisfactoria | El build CubeIDE documentado no se verificó en Windows durante esta revisión |
| Probes históricos | `probe_viewer.py` reproduce unidades/huecos/parser; los probes C requieren GCC disponible | No se atribuye una prueba C fallida al firmware |
| Hardware | Se conserva documentación R01 y Gerber recibido | No se verificó placa montada ni BOM as-built |
| Metrología | No hay comparación ejecutada contra Fluke 435-II | No hay exactitud ni incertidumbre demostradas |

El comando de pruebas del visor debe ejecutarse desde
`software/uart_adc_viewer`; ejecutado desde ese directorio resultó:

```text
Ran 74 tests in 6.346s
OK
```

## 3. Matriz de trazabilidad

| ID | Requisito de la bibliografía/documentación | Implementación actual | Estado |
|---|---|---|---|
| R01 | Medición de tensión y corriente instantánea y RMS | ADC intercalado de dos canales, acumuladores RMS por canal | Parcial: falta calibración física |
| R02 | Potencia activa por promedio de `v[n]i[n]` | `power_calculate()` sobre ventanas físicas sin DC | Implementado, no validado metrológicamente |
| R03 | Distinguir potencia activa, aparente, reactiva y de distorsión | Se transmiten P/S/FP; Q/D no se transmiten | Incumplido para Q/D |
| R04 | Frecuencia variable, incluida la especificación académica 0–100 Hz | THD y calidad limitan la fundamental a 30–100 Hz | Incumplido respecto del alcance documentado |
| R05 | RMS verdadero con señales no senoidales | RMS total y AC; ventana fija de 2000 pares | Parcial: faltan barridos de frecuencia, ruido y armónicos |
| R06 | Armónicos/THD con ventana y tratamiento espectral justificables | RFFT 2048, Hann sobre 2000 muestras, agrupación de tres bins alrededor de cada múltiplo | Parcial: no demuestra IEC 61000-4-7 ni presupuesto de error |
| R07 | ADC, muestreo y anti-aliasing coherentes | 10 kS/s, ADC 12 bits, filtro analógico nominal cercano a 4.95 kHz | No validado: falta respuesta/fase/aliasing de conjunto |
| R08 | Calibración, trazabilidad e incertidumbre | Ganancia/offset en RAM; persistencia stub | Incumplido |
| R09 | Comunicación íntegra y detección de pérdidas | CRC/COBS, secuencia y timestamps; contador local de descartes | Parcial: descarte UART no se transporta |
| R10 | El software debe conservar discontinuidades temporales y unidades | Buffer gráfico reconstruye tiempos uniformes y `_value()` sólo cambia etiqueta | Incumplido |
| R11 | Validación contra patrón y modelo de incertidumbre | Fluke 435-II definido como referencia; sin ensayo ni presupuesto | Pendiente |

## 4. Hallazgos confirmados

### F01 — Alta — Pérdidas UART invisibles en la secuencia

**Evidencia:** `firmware/stm32-f446re-power-meter/Core/Src/telemetry.c`,
`telemetry_queue_samples()`, `telemetry_queue_measurement()` y
`telemetry_queue_power_measurement()`.

La secuencia se incrementa después de obtener un buffer UART. Cuando no hay
buffer libre, la función incrementa `telemetry_dropped_frame_count` y retorna
sin consumir secuencia. El PC puede observar secuencias consecutivas aunque se
haya perdido una medición o bloque.

**Impacto:** la continuidad temporal y la trazabilidad del stream quedan
subestimadas; contradice la necesidad de identificar datos faltantes en una
medición continua.

**Cierre objetivo:** consumir una secuencia por bloque lógico producido, o
transportar un contador/estado de descartes en `MSG_STATUS`/`MSG_POWER_MEASUREMENTS`
y probar buffers UART ocupados.

### F02 — Alta — El visor comprime huecos temporales

**Evidencia:** `software/uart_adc_viewer/adc_viewer/main_window.py`,
`_samples()` y `_update_plot()`.

Los timestamps se guardan para asociar mediciones, pero el gráfico construye
`times` uniformes a partir del índice y la tasa nominal. Dos bloques separados
temporalmente se presentan como vecinos.

El probe histórico reproduce un caso con timestamps 0 y 12800 us que termina
con los valores `[100, 101, 200, 201]` y `gap_lost = 0`.

**Impacto:** una forma de onda visualmente continua puede contener una pérdida,
reinicio o cambio de tasa. Esto afecta diagnóstico y trazabilidad.

**Cierre objetivo:** conservar tiempos por muestra o segmentar/reiniciar la
curva al detectar salto de timestamp, secuencia o tasa.

### F03 — Alta — Conversión de unidades incompleta

**Evidencia:** `main_window.py:_value()`.

La función formatea el valor recibido y agrega la unidad seleccionada, pero no
aplica factor de conversión. El caso reproducido de 1.5 V con unidad mV se
muestra como `1,500 mV` en vez de `1500 mV`.

**Impacto:** presentación numérica incorrecta en tarjetas y resultados
potencialmente engañosos para el operador.

**Cierre objetivo:** definir unidades base, factores V/mV y A/mA, y cubrir
tarjetas, ejes y exportación con regresiones.

### F04 — Alta — Buffer del parser sin límite antes del delimitador

**Evidencia:** `software/uart_adc_viewer/adc_viewer/protocol.py`,
`StreamDecoder.feed()`.

`self.buffer.extend(data)` acumula bytes indefinidamente mientras no aparezca
`0x00`. El probe histórico retuvo 1048576 bytes sin error.

**Impacto:** una UART equivocada, ruido sostenido o emisor textual puede
producir crecimiento ilimitado de memoria.

**Cierre objetivo:** imponer el máximo COBS derivado del protocolo, descartar
hasta el próximo delimitador, contabilizar el error y aceptar después una trama
válida.

### F05 — Alta — Calibración física y persistencia ausentes

**Evidencia:** `firmware/stm32-f446re-power-meter/Core/Src/signal_tools.c`,
`calibration_save()` y `calibration_load()`, ambas con retorno de error;
`signal_processor.c`, configuración de canales.

El procesamiento calcula unidades a partir de `reference_voltage / maximum_code`
y coeficientes lineales iniciales. No existe almacenamiento no volátil,
versión, CRC ni procedimiento implementado para coeficientes de tensión,
corriente, offset o fase.

**Impacto:** los resultados no son todavía mediciones trazables del AFE R01 y
la comparación con Fluke 435-II no puede cerrarse.

**Cierre objetivo:** modelo por canal y rango, almacenamiento versionado,
validación de límites, compensación de fase y ensayo con incertidumbre GUM.

### F06 — Alta — Q y D no tienen definición/transporte completos

**Evidencia:** `signal_tools.c:power_calculate_reactive()` calcula
`sqrt(S²-P²)`; `telemetry.h` transmite P, S y FP, pero no Q ni D; la GUI deja
Q y D como pendientes.

La identidad usada sólo representa una magnitud de potencia no activa bajo
condiciones limitadas. En señales no sinusoidales mezcla componentes que la
bibliografía del proyecto exige distinguir.

**Impacto:** no satisface el conjunto de magnitudes definido en el anteproyecto
ni permite afirmar una implementación coherente con IEEE 1459.

**Cierre objetivo:** seleccionar y documentar una definición normativa,
calcularla con componentes fundamental/armónicas consistentes y versionar el
mensaje.

### F07 — Alta — Dominio de frecuencia incompatible con el requisito académico

**Evidencia:** `signal_processor.c` define
`SIGNAL_FUNDAMENTAL_MIN_HZ = 30.0f` y
`SIGNAL_FUNDAMENTAL_MAX_HZ = 100.0f`; la extracción de THD invalida por debajo
de 30 Hz.

La primera entrega académica declara frecuencia fundamental variable entre 0 y
100 Hz. El filtro estricto de firmware no permite ese dominio.

**Impacto:** una señal válida según el alcance documentado se reporta como THD
inválido o queda fuera del cálculo.

**Cierre objetivo:** definir el dominio por magnitud, método para frecuencia
cercana a cero, cantidad de ciclos/ventana y pruebas en 0, 10, 30, 50, 100 Hz
y valores cercanos.

### F08 — Media — THD no demuestra el procedimiento IEC declarado

**Evidencia:** `calculate_harmonics_rfft()` usa RFFT de 2048 puntos, ventana Hann
de 2000 muestras, zero-padding y suma de energía de tres bins alrededor del
múltiplo estimado.

El método puede ser útil como estimador de prototipo, pero no se documentan
agrupación espectral, interarmónicos, sincronización de ventana, corrección de
ganancia de ventana, resolución efectiva ni incertidumbre suficiente para
afirmar IEC 61000-4-7.

**Impacto:** THD puede ser numéricamente plausible sin ser comparable con un
analizador de calidad de energía.

**Cierre objetivo:** especificar el método frente a IEC 61000-4-7, probar
frecuencia fuera de bin, armónicos cercanos, interarmónicos y señales
distorsionadas, y reportar el error de estimación.

### F09 — Media — Ventana fija y frecuencia por cruces no cubren todo el caso

**Evidencia:** `signal_tools.c:frequency_estimate()` cuenta cruces ascendentes
sin histéresis ni rechazo de ruido; la ventana es configurable pero el proyecto
vigente usa 2000 muestras a 10 kS/s.

La bibliografía del proyecto exige formas no senoidales y frecuencia variable.
Una ventana de 200 ms puede contener pocos ciclos a baja frecuencia y los
cruces pueden multiplicarse con ruido o armónicos.

**Impacto:** error de frecuencia y fundamental incorrecta para el cálculo de
THD y la selección de armónicos.

**Cierre objetivo:** comparar estimador de cruces y estimador espectral,
establecer confianza y cubrir ruido, armónicos, 0–100 Hz y cambios de frecuencia.

### F10 — Media — Compatibilidad bibliográfica no equivale a validación

El visor tiene soporte para `MSG_POWER_MEASUREMENTS` y 74 pruebas automatizadas,
pero no hay evidencia de adquisición sostenida real con firmware y PCB R01,
comparación contra Fluke 435-II, calibración trazable ni presupuesto GUM.

Los documentos extraídos también contienen estados históricos de ACS712,
MCP6002 y TFT. Esos antecedentes no deben trasladarse al firmware STM32/R01
vigente sin evidencia de integración.

## 5. Aspectos favorables verificados

- La adquisición vigente usa dos ranks ADC, DMA circular y una cola de bloques
  copiados fuera de la memoria que el DMA puede sobrescribir.
- El protocolo usa CRC-16/CCITT-FALSE, COBS, versión, secuencia, timestamp y
  little-endian de forma coherente entre firmware y Python para las tramas
  implementadas.
- El decoder valida CRC, dimensiones, resolución ADC, valores finitos y
  rangos básicos.
- El cálculo de potencia activa está separado mediante una API DSP y no llama
  directamente a funciones `arm_*` desde la aplicación.
- El visor expone flags de clipping, discontinuidad, calibración y THD inválida
  cuando el firmware los transmite.
- Las pruebas del visor cubren 74 casos y pasan desde su directorio correcto.

## 6. Prioridad de cierre

1. Resolver continuidad: descartes UART, timestamps, huecos gráficos y parser.
2. Congelar escalas físicas, calibración y fase del conjunto R01.
3. Definir P/Q/S/D/FP conforme al alcance académico y transmitir todas las
   magnitudes necesarias.
4. Resolver el dominio 0–100 Hz y especificar el método THD frente a IEC.
5. Medir rendimiento ARM, pérdidas, jitter, stack y adquisición sostenida.
6. Validar contra Fluke 435-II y construir el presupuesto de incertidumbre.
7. Actualizar paper, README y documentación de protocolo sólo con resultados
   medidos.

Documentar una propuesta, aprobar tests sintéticos o generar un PDF no cierra
un requisito metrológico ni acredita conformidad IEEE/IEC.

## 7. Seguimiento de cierre — 29 de septiembre de 2026

Trabajo realizado en la rama `fix/auditoria-2026-09-28`, con un commit por
hallazgo. Las secciones 1 a 6 se conservan como registro original de la
auditoría; esta sección no las reemplaza.

### 7.1 Entorno de verificación

| Comprobación | Resultado | Límite |
|---|---|---|
| Build ARM independiente (receta de `evidence/2026-09-05/build_arm.py`, GCC 13.3 de STM32CubeIDE 1.19) | 42 fuentes compiladas y enlazadas; 0 warnings en código del proyecto (3 en HAL de ST) | No es el build CubeIDE (H10 sigue abierto) |
| Pruebas del visor (venv con requirements y PyQt6 6.7) | `Ran 84 tests … OK` (74 previas + 10 nuevas) | Pruebas sintéticas; sin UART física |
| Pruebas C en host | No ejecutadas: no hay gcc de host, MinGW ni WSL | `test_calibration_record.c` sólo se compiló y enlazó con ARM GCC |
| Hardware | `Debug/stm32-f446re-power-meter.elf` programado en NUCLEO-F446RE; captura por COM6 de 395 tramas de muestras y 25 mediciones de potencia en 5 s, sin saltos de secuencia | Smoke test de comunicación básica; no prueba buffers UART ocupados, R01 montado ni metrología |

### 7.2 Estado por hallazgo

| ID | Estado | Explicación |
|---|---|---|
| F01 | **Resuelto** (código; harness preparado) | El descarte por falta de buffer UART consume secuencia, y el visor lo contabiliza como pérdida. El caso determinista está preparado en `tests/test_telemetry_buffer_drop.c` y documentado en `docs/audits/evidence/2026-09-29-telemetry-buffer-drop.md`; exige secuencias transmitidas 0 y 1 después de descartar la tercera trama. El entorno actual no tiene compilador para ejecutarlo y el smoke test de la NUCLEO no forzó buffers ocupados. |
| F02 | **Resuelto** | Tiempo real por muestra desde `timestamp_us`, con extensión del desborde de 32 bits. La curva se corta ante salto de timestamp, secuencia o tasa; el caso del probe (0 y 12800 µs) quedó como regresión (`8638863`). |
| F03 | **Resuelto** | Factores V/mV y A/mA en las tarjetas y validación de la unidad configurada. Los ejes grafican en unidades base con prefijo SI. No hay exportación de ensayos que convertir (`28486b7`). |
| F04 | **Resuelto** | Buffer del parser limitado a 131 607 bytes, con descarte hasta el próximo `0x00`, un error contabilizado y resincronización (`28630e0`). |
| F05 | **Pendiente** (parcial) | Se definió el formato versionado del registro (44 B, CRC-32, límites provistos por la aplicación) en `calibration_record.{h,c}` (`979ac02`). El responsable declara disponer físicamente de un sensor de 100 A / 1 V; la propuesta de calibración de tensión y corriente está documentada en `docs/specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md`. El antecedente documental SCT-013-060 de 60 A / 1 V queda en conflicto y requiere resolución mediante identificación del componente. Faltan sector Flash y linker script, integración con `calibration_save/load`, tabla de rangos, coeficientes medidos, compensación de fase, evidencia completa y ensayo GUM. |
| F06 | **Pendiente** (criterio normativo adoptado) | Se registró la consulta docente (`docs/specs/2026-09-29-consulta-potencia-reactiva-distorsion-thd.md`) y se formalizó la adopción de IEEE Std 1459-2010 en `docs/references/definiciones_potencias_IEEE1459.md`: $Q = Q_1 = V_1 I_1 \sin\varphi_1$ (reactiva fundamental con signo), potencia no activa $N = \sqrt{\max(0, S^2 - P^2)}$ y potencia de distorsión $D = \sqrt{\max(0, N^2 - Q_1^2)}$. $N$ no depende de calibración de fase y es calculable en tiempo real. Quedan pendientes la implementación en firmware (cálculo espectral de fundamentales, $Q_1$, $D$), la actualización de tramas de telemetría y GUI, y la calibración física de fase. |
| F07 | **Pendiente** | Requiere decisión del equipo sobre el dominio 0–100 Hz por magnitud. La pinza SCT-013 no transmite continua. El barrido del 05/09 muestra que 30 Hz exactos se estiman como 29,999998 Hz y THD queda inválido. Sin cambios de código. |
| F08 | **Pendiente** (parcial, validación ampliada) | Método documentado sin afirmar conformidad IEC (`firmware/stm32-f446re-power-meter/docs/specs/2026-09-29-metodo-thd.md`). El modelo `evidence/2026-09-28/thd_model.py` ahora cubre fundamentales fuera de bin, tercer armónico e interarmónico de 75 Hz, y compara el estimador vigente con una agrupación de 5 Hz/7 bins. La implementación sigue usando RFFT de 2048, Hann y 3 bins; faltan contraste normativo exacto, ejecución sobre firmware/datos y presupuesto de error. |
| F09 | **Pendiente** | Agregar histéresis o un estimador espectral cambia el algoritmo de medición, y debe validarse con pruebas en host y datos registrados, que no pudieron ejecutarse en este entorno. |
| F10 | **Pendiente** | La NUCLEO fue programada y comunicó 395 tramas de muestras y 25 mediciones de potencia sin saltos de secuencia en 5 s (`docs/audits/evidence/2026-09-29-programacion-nucleo-f446re.md`). Esto acredita programación y comunicación básica, no adquisición sostenida con R01, comparación contra Fluke 435-II ni presupuesto GUM. |

Ningún hallazgo se descartó.

### 7.3 Bibliografía

- Las referencias [1] (Chatterjee y Dalapati, CALCON 2020,
  doi:10.1109/CALCON49167.2020.9106506) y [2] (Mujumdar y Joshi, ICSET 2010,
  doi:10.1109/ICSET.2010.5684468) se completaron con metadatos verificados en
  los registros Crossref de cada DOI, en `docs/references/` y en el paper
  (`5d2d292`). El título de [1] estaba truncado. Además, [1] obtiene la
  potencia media en el marco α-β y no mediante el promedio de `v[n]i[n]`
  implementado.
- Corrección adicional: OpenZmeter estaba atribuido a “A. A. Siddiqui et al.”.
  Según Crossref, el primer autor es E. Viciana (`97e925e`).
- Se formalizó la adopción de los criterios de IEEE Std 1459-2010 en
  `docs/references/definiciones_potencias_IEEE1459.md` para la descomposición de
  $Q_1$, $N$ y $D$. Siguen sin copia local completa IEC 61000-4-7/4-30. No se afirma
  conformidad normativa de calidad de energía.

### 7.4 Matriz de trazabilidad actualizada

| ID | Estado al 29/09 |
|---|---|
| R01 | Parcial: falta calibración física (formato de registro definido, F05) |
| R02 | Implementado, no validado metrológicamente |
| R03 | Criterio normativo definido (IEEE Std 1459-2010 adoptado, F06); pendiente cálculo espectral de $Q_1$/$D$ e integración en telemetría y GUI |
| R04 | Incumplido respecto del alcance documentado (F07 pendiente de decisión) |
| R05 | Parcial: faltan barridos de frecuencia, ruido y armónicos |
| R06 | Parcial: método documentado; sin demostración IEC ni presupuesto de error |
| R07 | No validado |
| R08 | Incumplido: sin persistencia ni coeficientes medidos |
| R09 | Mejorado: los descartes UART son visibles como salto de secuencia; el contador no se transporta |
| R10 | Cumplido en software: discontinuidades temporales y unidades (F02, F03, F04), con pruebas sintéticas |
| R11 | Pendiente |

### 7.5 Próximos pasos inmediatos

1. **Cálculo y transporte de magnitudes no activas (F06):**
   - Con el **criterio normativo definido (IEEE Std 1459-2010 adoptado, F06)** en [definiciones_potencias_IEEE1459.md](../references/definiciones_potencias_IEEE1459.md), implementar en el firmware STM32 el cálculo de componentes fundamentales ($V_1$, $I_1$, desfase $\varphi_1$), la potencia reactiva de la fundamental $Q = Q_1 = V_1 I_1 \sin\varphi_1$, la potencia no activa $N = \sqrt{\max(0, S^2 - P^2)}$ y la potencia de distorsión derivada $D = \sqrt{\max(0, N^2 - Q_1^2)}$, e integrarlas en la telemetría y en la interfaz gráfica.
2. **Calibración física y persistencia (F05):**
   - La propuesta de calibración de tensión y corriente está documentada en [`docs/specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md`](../specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md) para el sensor físico de 100 A / 1 V; el próximo paso es implementar la persistencia en sector Flash (`calibration_save`/`load`), la medición de coeficientes experimentales y la compensación de fase relativa.

## 8. Seguimiento de cierre — 30 de septiembre de 2026

Trabajo realizado en la rama `feat/potencia-q-d`, a partir de `main`
(`81d7e7e`). Implementa el criterio adoptado en
[`definiciones_potencias_IEEE1459.md`](../references/definiciones_potencias_IEEE1459.md).
Las secciones 1 a 7 se conservan como registro.

### 8.1 Entorno de verificación

| Comprobación | Resultado | Límite |
|---|---|---|
| Build ARM independiente (receta de `evidence/2026-09-05/build_arm.py`, GCC 13.3 de STM32CubeIDE 1.19) | 42 fuentes compiladas y enlazadas; 0 warnings en código del proyecto (3 en HAL de ST) | No es el build CubeIDE (H10 sigue abierto) |
| Pruebas C en host (`tests/test_signal_tools.c`) | Compiladas con ARM GCC y `-Wall -Wextra` sin warnings; **no ejecutadas** | No hay gcc de host, MinGW ni WSL |
| Modelo float32 del estimador (`evidence/2026-09-30/q_d_model.py`, salida en `q-d-model.txt`) | 10 casos analíticos, con aserciones aprobadas | Réplica en NumPy, no ejecuta el firmware |
| Pruebas del visor (venv con PyQt6 6.11) | `Ran 94 tests … OK` (84 previas + 10 nuevas) | Pruebas sintéticas; sin UART física |
| Hardware | Sin ensayo en placa de esta versión | Ver pruebas pendientes en 8.3 |

### 8.2 Estado por hallazgo

| ID | Estado | Explicación |
|---|---|---|
| F06 | **Resuelto en código** (sin validación física) | Se calcula `Q = Q1 = V1·I1·sin φ1` con signo (§2.1), `N = √max(0, S² − P²)` (§2.3, antes mal llamada `reactive_power`) y `D = √max(0, N² − Q1²)` (§2.2). `V1`, `I1` y `φ1` se estiman por proyección Hann en f1, no con las amplitudes sesgadas de la RFFT de 3 bins (F08). `MSG_POWER_MEASUREMENTS` pasa a la versión 2 (72 bytes, Q1/N/D después de `flags`), y el visor acepta v1 y v2. Bit 7 `FUNDAMENTAL_INVALID`: Q1 y D se transmiten en 0 si f1 está fuera de 30–100 Hz o la fundamental es menor que 1 mV o 1 mA; N se transmite siempre. `Q_sign_valid` = negación del bit 4 `PHASE_UNCALIBRATED`. Commits: `69ee42b`, `d590a56`, `1eea6ab`, `e907b39`, `43b30cc`, `6b7fd17`, `ed87ec8` y `ad5ae1e`. **Pendiente:** ejecutar las pruebas C en un host, ensayar en placa, calibrar la fase entre canales (el signo de Q1 es provisorio) y comparar con Fluke 435-II. |
| F07 | **Pendiente** | Sin cambios de código ni de constantes. Q1 y D **heredan** el dominio 30–100 Hz de THD (`SIGNAL_FUNDAMENTAL_MIN_HZ`/`MAX_HZ`): fuera de él se marcan con el bit 7. P, S y N se calculan en el dominio del tiempo sin esa restricción. Sigue requiriendo una decisión del equipo sobre el requisito académico 0–100 Hz y sobre el borde de 30 Hz (estimado como 29,999998 Hz). |

Propiedades numéricas relevantes para la validación, según el modelo:

- Q1 difiere del valor analítico en ≤ 0,0012 % de S, incluso fuera de bin.
- D está mal condicionada cerca de cero: `D ≈ √(2·N·|ΔQ1|)`. Con ruido de
  0,1 % en V e I, una carga senoidal pura muestra `D ≈ 0,85 %` de S. Un D
  pequeño no nulo con carga lineal no indica distorsión por sí solo.
- Con ventanas de ciclos no enteros, P y S (y por lo tanto N y D) tienen
  errores del orden de 0,3–0,7 % de S. Este comportamiento es previo a este
  cambio y está vinculado con F08/F09.

### 8.3 Matriz de trazabilidad actualizada

| ID | Estado al 30/09 |
|---|---|
| R03 | Implementado en código: P, S, FP, Q1 (con signo provisorio), N y D se calculan, transmiten y muestran. Sin validación física ni metrológica. |
| R04 | Sin cambios: incumplido respecto del alcance documentado (F07 pendiente; Q1/D heredan 30–100 Hz) |

El resto de la matriz de 7.4 no cambia.

## 8.4 Verificación de toolchains, build headless y pruebas de host — 13 de octubre de 2026

Se verificó la disponibilidad de herramientas de compilación y ejecución tanto en el entorno Windows nativo como en Linux nativo / WSL, superando las limitaciones operativas registradas en 8.1.

### Entornos y herramientas comprobadas

1. **Windows (herramientas locales instaladas en `D:\`):**
   - **STM32CubeIDE CLI headless:** `D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\stm32cubeidec.exe`.
     Ejecución con `-application org.eclipse.cdt.managedbuilder.core.headlessbuild -import <proyecto> -build all`.
     **Resultado:** Compilación y enlace exitosos de las configuraciones *Debug* y *Release* sin errores ni advertencias (0 errors, 0 warnings), generando `stm32-f446re-power-meter.elf` (text: 42800, data: 92, bss: 63212). Cierra el hallazgo **H10** en el entorno local con CubeIDE instalado.
   - **GNU Tools for STM32 (ARM GCC 14.3.rel1):** `D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\plugins\...\gnu-tools-for-stm32...tools\bin\arm-none-eabi-gcc.exe` y `make.exe`.
   - **STM32CubeProgrammer CLI (v2.22.0):** `D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\plugins\...\cubeprogrammer...tools\bin\STM32_Programmer_CLI.exe`.
   - **STM32CubeMX:** `D:\Program Files\STMicroelectronics\STM32Cube\STM32CubeMX\STM32CubeMX.exe`.

2. **Linux nativo / WSL:**
   - **Compilador de host:** `/usr/bin/gcc` (GCC 13.x).
   - **Compilador cruzado ARM:** `/usr/bin/arm-none-eabi-gcc` y `/usr/bin/make`.
   - **Emulación:** `/usr/bin/qemu-arm` y `/usr/bin/qemu-system-arm`.

### Resultados de pruebas ejecutadas

| Prueba | Comando / Entorno | Resultado |
|---|---|---|
| Pruebas C de procesamiento (`test_signal_tools.c`) | GCC en Linux/WSL (con kernels CMSIS-DSP compilados) | **100% aprobadas** (`ALL SIGNAL TOOLS TESTS PASSED`). Incluye Q1, N, D, THD, potencia activa, aparente, FP, frecuencia y RMS. |
| Pruebas C de registro (`test_calibration_record.c`) | GCC en Linux/WSL (`-std=c11 -Wall -Wextra`) | **Aprobada** (`test_calibration_record PASSED`). Serialización, deserialización y rechazos de CRC/formato. |
| Build ARM independiente | `python3 docs/audits/evidence/2026-09-05/build_arm.py` en Linux/WSL | **42 fuentes compiladas y enlazadas**, 0 errores. |
| Build STM32CubeIDE oficial | `stm32cubeidec.exe` en Windows CLI | **Debug y Release enlazados**, 0 errores, 0 warnings. |
| Suite del visor UART | `python -m pytest software/uart_adc_viewer` (Python 3.14) | **94 pruebas aprobadas** (0 fallos). |

