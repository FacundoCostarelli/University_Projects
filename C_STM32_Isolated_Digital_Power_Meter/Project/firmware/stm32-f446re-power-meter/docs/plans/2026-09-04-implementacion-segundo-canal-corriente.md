# Plan de implementación del segundo canal ADC de corriente

Fecha: 4 de septiembre de 2026  
Especificación de referencia:
[`docs/specs/2026-09-04-segundo-canal-adc-corriente.md`](../specs/2026-09-04-segundo-canal-adc-corriente.md)

## 1. Resultado esperado

Al terminar este plan, el firmware debe adquirir 10 000 pares V/I por segundo
mediante ADC1 en modo scan, conservar bloques estables de 128 pares, transmitir
las muestras crudas intercaladas y calcular sobre ventanas contiguas de 2000
pares:

- tensión RMS en V;
- corriente RMS en A;
- potencia activa en W;
- potencia aparente en VA;
- factor de potencia;
- THD de tensión y corriente;
- frecuencia y niveles DC de diagnóstico.

La calibración se deja centralizada como ganancia y offset por canal, usando la
estructura `Calibration` existente. Para THD se reutiliza `thd_calculate()` y se
implementa la extracción armónica que todavía falta. El plan termina con la
caracterización en placa; no incluye ADC dual simultáneo, persistencia Flash ni
un espectro FFT de propósito general.

## 2. Condiciones previas

Antes de conectar señales reales se debe confirmar:

- que corriente entra por `ADC1_IN1 / PA1 / A1`;
- que tensión permanece en `ADC1_IN0 / PA0 / A0`;
- que ambos front-ends limitan la entrada a `0 ... VDDA`;
- polaridad y punto de bias del canal de corriente;
- rango físico aproximado de cada canal.

La implementación digital y sus pruebas host pueden comenzar con PA1 como mapa
provisional y calibración identidad. La prueba eléctrica queda bloqueada hasta
confirmar estos puntos.

## 3. Reglas de ejecución

- Mantener cada hito compilable y probado.
- No procesar directamente memoria propiedad del DMA.
- Mantener el orden lógico `V[t], I[t]` en adquisición, procesamiento y
  protocolo.
- No mezclar una ventana anterior a un overrun con muestras posteriores.
- No presentar calibración identidad como medición física válida.
- Agregar primero la prueba que demuestra el comportamiento nuevo o, cuando no
  sea posible aislarla, agregarla en el mismo cambio.
- No modificar la definición de Q durante esta implementación.

## 4. Hito 0: establecer una línea base

### Objetivo

Demostrar que cualquier falla posterior fue introducida por el cambio de dos
canales y no estaba presente previamente.

### Acciones

1. Ejecutar el test host actual de `signal_tools`.
2. Ejecutar un build limpio del firmware.
3. Registrar tamaños de Flash/RAM del ELF.
4. Registrar el valor inicial de:
   - `ADC_ACQUISITION_DMA_BUFFER_LENGTH`;
   - tamaño de `AdcOwnedBlock`;
   - tamaño máximo de trama UART;
   - `adc_acquisition_overrun_count`;
   - `telemetry_dropped_frame_count`.
5. Si el build falla por archivos regenerados de CubeIDE, corregir primero la
   configuración reproducible sin mezclarla con el segundo canal.

### Verificación

```bash
gcc -std=c11 -Wall -Wextra -Werror \
  -DARM_MATH_CM4 -DARM_MATH_LOOPUNROLL \
  -ICore/Inc -IDrivers/CMSIS/Include \
  -IDrivers/CMSIS/DSP/Include -IDrivers/CMSIS/DSP/PrivateInclude \
  tests/test_signal_tools.c Core/Src/signal_tools.c \
  Drivers/CMSIS/DSP/Source/StatisticsFunctions/arm_rms_f32.c \
  Drivers/CMSIS/DSP/Source/StatisticsFunctions/arm_mean_f32.c \
  Drivers/CMSIS/DSP/Source/BasicMathFunctions/arm_dot_prod_f32.c \
  Drivers/CMSIS/DSP/Source/BasicMathFunctions/arm_offset_f32.c \
  -lm -o /tmp/test_signal_tools
/tmp/test_signal_tools
make -C Debug clean
make -C Debug all -j4
```

### Criterio de cierre

Test host y build pasan sin warnings nuevos, o los problemas preexistentes
quedan documentados antes de avanzar.

## 5. Hito 1: definir el contrato de dos canales

### Objetivo

Eliminar constantes duplicadas y hacer que un bloque describa inequívocamente
128 pares V/I.

### Archivos

- `Core/Inc/adc_acquisition.h`
- `Core/Src/adc_acquisition.c`
- `Core/Src/main.c`
- `tests/test_signal_tools.c` o un nuevo `tests/test_signal_processor.c`

### Cambios

1. Agregar `AdcLogicalChannel` con:
   - `ADC_CHANNEL_VOLTAGE = 0`;
   - `ADC_CHANNEL_CURRENT = 1`.
2. Definir:
   - `ADC_ACQUISITION_CHANNEL_COUNT = 2`;
   - `ADC_ACQUISITION_SAMPLES_PER_CHANNEL = 128`;
   - `ADC_ACQUISITION_VALUES_PER_BLOCK = 256`;
   - `ADC_ACQUISITION_DMA_BUFFER_LENGTH = 512`.
3. Extender `AdcAcquisitionBlock` con `channel_count`,
   `samples_per_channel` y `sample_rate_hz`.
4. Eliminar de `main.c` las constantes locales que repitan esos valores.
5. Agregar `_Static_assert` para comprobar:
   - dos canales;
   - 256 valores por bloque;
   - longitud DMA par;
   - capacidad de telemetría suficiente.
6. Mantener el timestamp por bloque en 12 800 us.

### Pruebas

- Verificar por compilación que `SignalProcessor` y telemetría admiten dos
  canales.
- Probar que un bloque artificial declara 2 canales y 128 muestras por canal.
- Probar el índice de muestra con datos marcadores:

```text
entrada: 100, 200, 101, 201, 102, 202
V:       100,      101,      102
I:            200,      201,      202
```

### Criterio de cierre

No queda una constante funcional `ADC_CHANNEL_COUNT = 1`, y todos los módulos
interpretan `samples_per_channel` como cantidad de pares temporales, no como
cantidad total de `uint16_t`.

## 6. Hito 2: adquirir el segundo canal mediante ADC1 scan

### Objetivo

Obtener bloques DMA con 128 pares en orden V/I sin alterar la propiedad de
buffers.

### Archivos

- `Core/Src/adc_acquisition.c`
- `Core/Src/stm32f4xx_hal_msp.c`
- `stm32-f446re-power-meter.ioc`
- eventualmente `Core/Inc/main.h` si se agregan etiquetas de pin

### Cambios

1. Configurar ADC1 con scan habilitado y dos conversiones.
2. Configurar rank 1 como `ADC_CHANNEL_0` y rank 2 como `ADC_CHANNEL_1`.
3. Mantener 12 bits, trigger TIM2 TRGO, sample time de 84 ciclos y
   `EOCSelection = ADC_EOC_SEQ_CONV`.
4. Configurar PA0 y PA1 como entradas analógicas sin pull.
5. Cambiar el buffer circular a 512 `uint16_t`.
6. Cambiar cada bloque de la cola a 256 `uint16_t`.
7. Copiar exactamente 256 valores en cada callback.
8. En callback completo, publicar desde `dma_buffer[256]`.
9. Completar los metadatos de `AdcAcquisitionBlock` al entregarlo al consumidor.
10. Actualizar el `.ioc` para representar PA0, PA1, ambos ranks, DMA y TIM2.

### Riesgo específico

CubeMX puede regenerar código que difiera de la inicialización manual actual.
Después de modificar el `.ioc`, regenerar en una rama o copia controlada y
revisar el diff antes de aceptar cambios.

### Pruebas en placa

1. Conectar una señal continua distinta y segura a cada canal, por ejemplo dos
   niveles dentro de `0 ... 3,3 V`.
2. Inspeccionar un bloque y confirmar alternancia estable V/I.
3. Verificar que cada callback corresponde a 128 pares.
4. Confirmar que `next_block_timestamp_us` avanza 12 800 us.
5. Introducir una demora artificial en el consumidor y confirmar que aumenta
   el contador de overrun sin corromper un bloque en uso.

### Criterio de cierre

La captura entrega 128 pares ordenados, la cola conserva ownership explícito y
un overrun descarta un bloque completo.

## 7. Hito 3: procesar V e I con calibraciones independientes

### Objetivo

Reutilizar `SignalProcessor` para producir resultados por canal, con nombres y
unidades correctos en la integración.

### Archivos

- `Core/Inc/signal_processor.h`
- `Core/Src/signal_processor.c`
- `Core/Inc/signal_tools.h`
- `Core/Src/signal_tools.c`
- `Core/Src/main.c`
- `tests/test_signal_tools.c` o nuevos tests específicos

### Cambios

1. Centralizar temporalmente estas constantes:

```c
#define VOLTAGE_CAL_GAIN          1.0f
#define VOLTAGE_CAL_OFFSET        0.0f
#define CURRENT_CAL_GAIN          1.0f
#define CURRENT_CAL_OFFSET        0.0f
#define CURRENT_CHANNEL_DELAY_US  0.0f
```

2. Construir un arreglo de dos `SignalChannelConfig` y pasarlo a
   `signal_processor_init()`.
3. Mapear explícitamente:
   - resultado 0 a variables con sufijo `_v`;
   - resultado 1 a variables con sufijo `_a`.
4. Usar el RMS AC calibrado como Vrms/Irms de la señal física con bias removido.
5. Conservar media DC calibrada como diagnóstico del punto de operación.
6. Agregar `calibration_is_valid()` o validación equivalente:
   - todos los coeficientes finitos;
   - `fabs(gain) >= 1.0e-6f`.
7. Mantener `calibration_save/load()` como no soportadas.
8. Documentar que `ADC_REFERENCE_VOLTAGE = 3.3f` debe ser coherente con la
   usada al obtener los coeficientes.

### Pruebas host

- Dos canales constantes con códigos diferentes.
- Ganancia distinta para V e I.
- Offset de corriente que convierta el bias ADC en 0 A.
- Ganancia negativa para comprobar polaridad.
- Rechazo de `NaN`, infinito, cero y ganancia casi cero.
- Ventana de 2000 muestras que cruza varios bloques de 128 pares.

### Criterio de cierre

Cada canal completa la misma ventana y devuelve resultados finitos en su unidad
física; una calibración inválida impide presentar la medición como válida.

## 8. Hito 4: agregar la ventana sincronizada y potencia

### Objetivo

Calcular P, S y PF sobre las mismas 2000 muestras físicas usadas para Vrms e
Irms.

### Decisión de diseño

Extender `SignalProcessor` para que sea dueño de dos ventanas físicas
sincronizadas:

```c
float voltage_window[2000];
float current_window[2000];
uint32_t pair_count;
```

Esta opción reutiliza directamente `power_calculate()` y hace visible la
correspondencia de pares. Antes de implementarla, verificar el presupuesto de
RAM en el `.map`: las dos ventanas agregan aproximadamente 16 000 bytes. Si no
cabe con margen suficiente, reemplazar los dos buffers redundantes de
`AdcRmsAccumulator` por estas ventanas; no crear cuatro ventanas de 2000 floats.

### Archivos

- `Core/Inc/signal_processor.h`
- `Core/Src/signal_processor.c`
- `Core/Src/signal_tools.c`
- `Core/Src/main.c`
- tests de procesamiento

### Cambios

1. Por cada par raw:
   - convertir código a volts ADC;
   - aplicar calibración de tensión;
   - aplicar calibración de corriente;
   - almacenar ambas muestras en el mismo índice.
2. Al llegar a 2000 pares:
   - calcular medias DC;
   - calcular Vrms e Irms según la convención de señal física;
   - ejecutar `power_calculate()` sobre V/I calibrados;
   - copiar el resultado a una estructura estable;
   - reiniciar `pair_count`.
3. Mantener el signo de P y PF.
4. No publicar Q como resultado aceptado del instrumento.
5. Exponer una única operación para tomar atómicamente todos los resultados de
   la ventana.
6. Agregar una operación de reset que borre ambas ventanas ante discontinuidad.

### Pruebas host

Generar referencias independientes en `double` para:

- senos V/I en fase: PF cercano a `+1`;
- corriente invertida: P y PF negativos;
- desfase de 90 grados: P cercano a cero;
- amplitudes diferentes;
- offsets ADC distintos eliminados por calibración;
- ventana partida en tamaños 128 + ... + resto;
- reset a mitad de ventana seguido por una ventana completa válida;
- S cercana a cero: PF `0` y resultado inválido.

### Criterio de cierre

P equivale al promedio de productos instantáneos de pares calibrados y S/PF
coinciden con la referencia `double` dentro de tolerancias explícitas.

## 9. Hito 5: extraer armónicos y calcular THD V/I

### Objetivo

Producir THD de tensión y corriente desde la misma ventana física de 2000 pares,
reutilizando `thd_calculate()`.

### Archivos

- `Core/Inc/signal_tools.h`
- `Core/Src/signal_tools.c`
- `Core/Inc/signal_processor.h`
- `Core/Src/signal_processor.c`
- tests de procesamiento armónico

### Cambios

1. Agregar una API independiente para extraer amplitudes armónicas, por ejemplo:

```c
bool harmonics_extract(const float *signal,
                       uint32_t sample_count,
                       float sample_rate_hz,
                       float fundamental_hz,
                       float *harmonics,
                       uint32_t harmonic_capacity,
                       uint32_t *harmonic_count);
```

La función devuelve `HarmonicsStatus`; `harmonics[0]` es A1, la capacidad mínima
es 2 y `harmonic_count` queda en cero ante cualquier error.

2. Remover la media DC antes del análisis.
3. Aplicar Hann simétrica
   `w[n] = 0.5 * (1 - cos(2*pi*n/(N-1)))`.
4. Devolver amplitud pico normalizada como
   `(2/sum(w))*sqrt(C²+S²)`.
5. Estimar `fundamental_hz` desde tensión buscando la máxima energía proyectada
   entre 30 y 100 Hz, primero cada 0,1 Hz y luego mediante interpolación
   parabólica del máximo y sus vecinos.
6. Exigir error absoluto `<= 0,05 Hz` en pruebas sintéticas.
7. Calcular por proyección seno/coseno los armónicos 1 a 40.
8. Omitir desde el primer armónico que alcance Nyquist.
9. Acumular en `float` para usar la FPU del Cortex-M4F; calcular las referencias
   independientes de tests en `double`.
10. Usar la frecuencia estimada desde tensión para ambos canales.
11. Rechazar A1 menor que `VOLTAGE_THD_MIN_FUNDAMENTAL_V` o
    `CURRENT_THD_MIN_FUNDAMENTAL_A`; los valores físicos quedan pendientes del
    hardware y cada test host debe proporcionar el suyo.
12. Pasar las amplitudes resultantes a `thd_calculate()`.
13. Guardar `voltage_thd` y `current_thd` como cocientes, no porcentajes.
14. Propagar flags separados de THD inválida para V e I.
15. Ante error transmitir THD `0.0f`; una frecuencia V inválida invalida ambas
    THD y A1 de corriente insuficiente invalida sólo THD I.

### Pruebas host

Usar una referencia independiente en `double` y cubrir:

- seno puro: THD cercana a cero;
- fundamental + segundo armónico conocido;
- fundamental + tercero y quinto conocidos;
- combinaciones donde la THD esperada sea `sqrt(A2² + ...)/A1`;
- amplitudes distintas para V e I;
- frecuencias de 30, 50, 60 y 100 Hz, incluida una no alineada con bins;
- error del estimador de frecuencia `<= 0,05 Hz`;
- componente DC superpuesta;
- distintas fases iniciales, ruido y THD baja;
- fundamental ausente o demasiado pequeña;
- frecuencia fuera de 30...100 Hz;
- omisión en Nyquist probando el extractor genérico con una frecuencia de
  muestreo/parámetros artificiales; el rango 30...100 se valida en el procesador;
- invariancia del cociente ante cambio de escala de la señal.

Usar tolerancia absoluta `<= 0,002` para THD sintética sin ruido y declarar una
tolerancia específica para los casos con ruido. `thd_calculate()` no se puede
usar para producir los valores esperados del mismo test.

### Medición de rendimiento

Medir el tiempo de 80 armónicos, cada uno con componentes seno y coseno sobre
2000 muestras, en Debug y Release. Evitar calcular funciones trigonométricas por
muestra: usar recurrencia o tablas verificadas. El análisis se ejecuta cada
200 ms, pero bloquea el consumidor; su peor tiempo en Release debe ser menor a
6,4 ms y no producir overruns. Si no cumple, sustituir internamente la extracción
por RFFT CMSIS-DSP sin cambiar el contrato, y exigir los mismos vectores y
tolerancias —incluidos casos off-bin— antes de aceptar la sustitución.

### Criterio de cierre

THD V/I coincide con las señales sintéticas dentro de tolerancias, se invalida
ante fundamental insuficiente y el costo temporal medido no causa pérdida de
adquisición.

## 10. Hito 6: ampliar telemetría

### Objetivo

Transmitir dos canales crudos y una medición de potencia sin romper la trama
histórica de un canal.

### Archivos

- `Core/Inc/telemetry.h`
- `Core/Src/telemetry.c`
- `Core/Src/main.c`
- `PROTOCOL.md`
- tests nuevos de CRC/COBS/telemetría
- cliente PC, si está disponible en otro árbol

### Cambios en `MSG_SAMPLES`

1. Enviar `channel_count = 2`.
2. Enviar `samples_per_channel = 128`.
3. Serializar 256 `uint16_t` en el orden recibido.
4. Confirmar tamaño crudo de 530 bytes.
5. Mantener protocolo versión 1, CRC y COBS.

### Cambios en mediciones

1. Conservar `MSG_MEASUREMENTS (0x02)` para compatibilidad.
2. Agregar `MSG_POWER_MEASUREMENTS (0x06)` con el layout exacto definido en la
   especificación.
3. Agregar una estructura `TelemetryPowerMeasurement` con nombres y unidades
   explícitos.
4. Serializar los diez floats —incluidos `voltage_thd` y `current_thd`—,
   `flags` y CRC sin copiar la representación de la
   estructura C directamente.
5. Mantener una única secuencia compartida por todos los tipos de mensaje.
6. Actualizar `PROTOCOL.md` y el receptor en el mismo hito.

### Pruebas host

- Vector conocido de trama de muestras con dos canales.
- Longitud exacta antes y después de COBS.
- Orden de cada `uint16_t` y de los campos binary32.
- CRC independiente.
- Decodificación por el cliente.
- Rechazo de `channel_count`, longitudes o CRC inválidos.
- Rollover de secuencia y timestamp.
- THD inválida serializada como `0.0f` con flag específico y global.

### Verificación de capacidad

Medir en ejecución, además del cálculo teórico:

- ocupación UART promedio y máxima;
- `telemetry_dropped_frame_count`;
- tiempo para CRC + COBS de una trama de 530 bytes;
- memoria estática agregada por buffers de telemetría.

### Criterio de cierre

El cliente reconstruye ambos canales y la medición completa; no hay pérdidas de
UART en una ejecución sostenida sin carga artificial.

## 11. Hito 7: clipping, discontinuidades y flags

### Objetivo

Evitar que una captura saturada o incompleta parezca una medición válida.

### Archivos

- `Core/Inc/adc_acquisition.h`
- `Core/Src/adc_acquisition.c`
- `Core/Inc/signal_processor.h`
- `Core/Src/signal_processor.c`
- `Core/Inc/telemetry.h`
- `Core/Src/telemetry.c`
- `Core/Src/main.c`
- tests

### Cambios

1. Contar por canal códigos `<= 4` y `>= 4091`.
2. Propagar al resultado flags de clipping V e I.
3. Detectar un salto comparando el contador de overrun o, preferiblemente,
   agregando un número de bloque monotónico a `AdcAcquisitionBlock`.
4. Ante discontinuidad:
   - resetear la ventana sincronizada completa;
   - descartar el resultado incompleto;
   - marcar la primera ventana completa posterior.
5. Definir y usar los flags de la especificación.
6. Marcar `MEAS_FLAG_CALIBRATION_IDENTITY` mientras continúen `1/0`.
7. Marcar `MEAS_FLAG_PHASE_UNCALIBRATED` hasta medir el retardo.
8. Marcar `MEAS_FLAG_VOLTAGE_THD_INVALID` o
   `MEAS_FLAG_CURRENT_THD_INVALID` según corresponda.
9. Activar `MEAS_FLAG_INVALID` ante clipping, discontinuidad, calibración
   inválida o resultado no finito.

### Pruebas

- Un solo código en 0 activa clipping bajo del canal correcto.
- Un solo código en 4095 activa clipping alto.
- Valores 5 y 4090 no activan clipping.
- Un salto no mezcla muestras de ambos lados.
- Los flags se conservan hasta publicar la ventana correspondiente.
- `NaN` o infinito nunca se serializan como una medición válida.

### Criterio de cierre

Toda medición transmitida permite distinguir una ventana íntegra y calibrada de
una ventana afectada por saturación, pérdida o configuración provisional.

## 12. Hito 8: integración y regresión

### Objetivo

Comprobar el recorrido completo antes de calibrar físicamente.

### Acciones

1. Ejecutar todos los tests host con `-Wall -Wextra -Werror`.
2. Ejecutar build limpio Debug y, si existe, Release.
3. Revisar el archivo `.map`:
   - uso total de RAM;
   - tamaño de ventanas de señal;
   - buffers ADC y UART;
   - margen de stack/heap.
4. Instrumentar o medir:
   - callback ADC;
   - copia de 256 valores;
   - procesamiento de bloque;
   - cierre de ventana de 2000 pares;
   - extracción de 40 armónicos para V e I;
   - CRC + COBS;
   - latencia máxima del bucle principal.
5. Confirmar que el peor caso cabe dentro de los 12,8 ms por bloque.
6. Ejecutar streaming durante al menos 30 minutos.
7. Verificar contadores, secuencias y timestamps al terminar.
8. Regenerar desde el `.ioc` en un entorno controlado y confirmar que mantiene
   ambos canales y la adquisición.

### Criterio de cierre

No hay regresiones, overruns ni descartes UART bajo carga nominal; existe margen
de CPU y RAM documentado.

## 13. Hito 9: calibración y validación en banco

### Objetivo

Reemplazar los valores identidad por coeficientes del hardware final y conocer
el desfase V/I real.

### Paso 1: offset

1. Estabilizar térmicamente el equipo.
2. Aplicar cero físico a cada canal.
3. Capturar al menos 10 ventanas.
4. Calcular media y dispersión del código/voltaje ADC.
5. Obtener el offset usando `y = gain*x + offset`.
6. Repetir al inicio, mitad y fin del ensayo para evaluar deriva.

### Paso 2: ganancia

1. Aplicar dos valores trazables con signo sin saturar.
2. Calcular:

```text
gain   = (physical_2 - physical_1) / (adc_volts_2 - adc_volts_1)
offset = physical_1 - gain * adc_volts_1
```

3. Validar con un tercer punto independiente.
4. Repetir para tensión y corriente.
5. Probar ambos sentidos de corriente si la medición es bidireccional.

### Paso 3: fase

1. Aplicar señales con fase conocida o una misma senoide segura a ambos
   canales.
2. Medir retardo total del front-end y scan.
3. Registrar signo y valor en microsegundos.
4. Convertir el resultado a grados a 50 y 60 Hz.
5. Comparar el error de P contra la tolerancia aceptada.
6. Si no cumple, abrir una tarea separada de compensación digital o ADC dual
   simultáneo.

### Paso 4: comparación metrológica

Completar y ejecutar esta matriz:

| Magnitud | Puntos/rango | Error máximo | Patrón | Resultado |
|---|---|---:|---|---|
| Vrms | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |
| Irms | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |
| P | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |
| PF | cercano a 1 y distinto de 1 | PENDIENTE | PENDIENTE | PENDIENTE |
| THD V | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |
| THD I | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |
| Fase V/I | 50 y 60 Hz | PENDIENTE | PENDIENTE | PENDIENTE |

### Evidencia a guardar

- identificación de placa y front-end;
- versión/commit del firmware;
- coeficientes usados;
- definición de VDDA;
- instrumento patrón y vigencia de calibración;
- datos crudos y resultados procesados;
- temperatura y condiciones de ensayo;
- errores absoluto y relativo por punto;
- retardo V/I medido.

### Criterio de cierre

Los coeficientes dejan de ser identidad, se completan las tolerancias y los
resultados cumplen la matriz aprobada. Si no existe una tolerancia acordada, el
hito sólo puede quedar como caracterización, no como validación.

## 14. Secuencia de entregas sugerida

| Entrega | Contenido | Dependencia |
|---|---|---|
| A | Línea base y contrato de bloque V/I | Ninguna |
| B | ADC scan, DMA y GPIO de dos canales | Confirmar PA1 antes de hardware |
| C | RMS V/I con calibraciones identidad | Entrega B |
| D | Ventana sincronizada, P/S/PF y tests | Entrega C |
| E | Extracción armónica y THD V/I | Entrega D |
| F | Telemetría, cliente y diagnóstico | Entrega E |
| G | Regresión, perfil temporal y soak test | Entrega F |
| H | Calibración y validación en banco | Hardware final + patrón |

Cada entrega debe conservar un firmware compilable. Los cambios de cliente no
se consideran completos hasta que exista un vector binario compartido con el
firmware.

## 15. Checklist final

- [ ] Pin de corriente y rango eléctrico confirmados.
- [ ] ADC1 scan configurado V rank 1 / I rank 2.
- [ ] DMA contiene 512 valores y cada mitad 128 pares.
- [ ] Cola estable copia 256 valores por bloque.
- [ ] Metadatos declaran dos canales y 128 muestras por canal.
- [ ] Procesamiento mantiene ventanas V/I sincronizadas.
- [ ] Calibración se aplica muestra a muestra.
- [ ] Vrms e Irms tienen unidades correctas.
- [ ] P usa promedio de productos instantáneos.
- [ ] S y PF usan la misma ventana.
- [ ] THD V/I se calcula con armónicos 1 a 40 de la misma ventana.
- [ ] THD inválida queda diferenciada por canal.
- [ ] Costo temporal del análisis armónico está medido.
- [ ] `MSG_SAMPLES` de dos canales pasa pruebas de longitud, orden y CRC.
- [ ] `MSG_POWER_MEASUREMENTS` está documentado y decodificado por el cliente.
- [ ] Clipping y discontinuidades invalidan correctamente la medición.
- [ ] Tests host pasan con warnings como errores.
- [ ] Builds Debug/Release pasan.
- [ ] CPU, RAM y UART tienen margen documentado.
- [ ] Soak test de 30 minutos no pierde bloques en carga nominal.
- [ ] Ganancia y offset se midieron con el hardware final.
- [ ] Retardo V/I fue medido y comparado con la tolerancia.
- [ ] Matriz metrológica completada y aprobada.
