# Auditoría técnica del firmware del medidor de potencia

Fecha de auditoría: 2 de septiembre de 2026.

Auditoría realizada en modo de solo lectura. No se modificó ningún archivo del proyecto durante el relevamiento. Para comprobar la compilabilidad del código se trabajó sobre una copia temporal fuera del repositorio.

## 1. Resumen ejecutivo

El firmware actual es un prototipo funcional de adquisición y streaming para **un único canal ADC**, no un medidor monofásico de potencia completo.

### Qué funciona actualmente

- Inicialización del STM32F446RE a 84 MHz.
- Adquisición de `ADC1_IN0/PA0`, 12 bits, disparada por TIM2 a 10 kS/s.
- DMA circular de 256 muestras dividido en dos bloques de 128.
- Transmisión binaria por USART2 TX a 921600 baud mediante DMA.
- Tramas de muestras con versión, secuencia, timestamp, CRC-16, COBS y delimitador.
- Cálculo integrado de RMS total, RMS AC, media DC y frecuencia por cruces ascendentes para ese único canal.
- Un test host básico que compila con `-Werror` y termina correctamente.

Evidencia principal: `Core/Src/adc_acquisition.c:20-129`, `Core/Src/main.c:431-505` y `tests/test_signal_tools.c:13-93`.

### Implementado pero no integrado

- API de procesamiento de dos canales intercalados.
- Potencia activa, aparente, un cálculo denominado reactivo y factor de potencia.
- Fórmula de THD a partir de amplitudes armónicas suministradas externamente.
- Estructuras de calibración lineal.

El linker elimina esas funciones de potencia y THD del ELF porque el flujo real no las llama. La adquisición y `main` fijan explícitamente `ADC_CHANNEL_COUNT = 1`. Evidencia: `Core/Src/signal_tools.c:239-328` y `Core/Src/main.c:50-57`.

### Incompleto

- Calibración: solo ganancia y offset; persistencia es un stub y no se cargan coeficientes en `main`.
- Frecuencia: estimador sencillo, vulnerable a ruido, armónicos y múltiples cruces.
- Manejo de errores: contadores internos y bloqueo en `Error_Handler`, sin diagnóstico transmitido.
- Configuración CubeMX: no representa el DMA, TIM2 ni la configuración ADC efectiva.

### Ausente

- Segundo canal físico de corriente/tensión.
- Adquisición simultánea V/I y compensación de fase.
- Conversión física independiente a volts y amperes.
- FFT, ventana espectral, identificación de fundamental y extracción de armónicos.
- THD integrado de tensión y corriente.
- Potencia de distorsión.
- Factor de desplazamiento.
- RX, comandos y configuración remota en el firmware. La aplicación de PC existe en el proyecto global, pero no estaba incluida en el árbol auditado.
- Persistencia y procedimiento de calibración contra Fluke 435-II.
- Evidencia de ejecución en placa o comparación contra instrumento patrón.

Fuera del árbol de firmware inspeccionado existe evidencia práctica básica del enlace extremo a extremo: adquisición real desde la STM32, decodificación COBS/CRC, seguimiento de secuencia, cálculo y representación en la interfaz de PC. Esta evidencia se incorpora como información suministrada del proyecto global; el código y los tests de la aplicación no pudieron revisarse en esta auditoría.

### Principal riesgo técnico

La arquitectura de adquisición actual no proporciona el par V/I sincronizado necesario para calcular potencia. Además, entrega punteros directamente sobre mitades del DMA que pueden comenzar a sobrescribirse mientras `main` aún las procesa, sin detectar necesariamente esa corrupción.

### Próximo hito alcanzable

Una versión mínima de dos canales que capture pares V/I con temporización conocida, conserve bloques inmutables durante su procesamiento y valide en host y hardware Vrms, Irms y P antes de abordar FFT, Q y THD.

No aparece ninguna referencia trifásica en los archivos vigentes inspeccionados. Si existe en documentación externa o histórica debe marcarse como **documentación desactualizada**, no como funcionalidad faltante.

## 2. Flujo real del firmware

1. `Reset_Handler` transfiere control a `main`.
2. `HAL_Init()` inicializa HAL y SysTick.
3. `SystemClock_Config()` configura HSI+PLL, CPU a 84 MHz, APB1 a 42 MHz y timer APB1 a 84 MHz. Evidencia: `Core/Src/main.c:439-445` y `511-566`.
4. Se inicializan GPIO, DMA1 y USART2 TX a 921600 baud. Evidencia: `Core/Src/main.c:451-455`, `578-619` y `629-637`.
5. Se verifica el CRC con el vector `123456789`. Un fallo lleva a `Error_Handler()`. Evidencia: `Core/Src/main.c:458-461`.
6. `SignalProcessor` se configura con **un solo canal**, referencia fija de 3,3 V, escala 4095, ventana de 2000 muestras y calibración identidad. Evidencia: `Core/Src/main.c:463-475`.
7. `adc_acquisition_init()` configura ADC1, canal 0, PA0, 12 bits, alineación derecha, sample time de 84 ciclos, flanco ascendente de TIM2 TRGO y TIM2 con `PSC=83`, `ARR=99`. El MSP configura DMA2 Stream 0 circular, halfword y prioridad alta. Evidencia: `Core/Src/adc_acquisition.c:20-61` y `Core/Src/stm32f4xx_hal_msp.c:90-124`.
8. `HAL_ADC_Start_DMA()` inicia un buffer de 256 `uint16_t`; después se habilita TIM2. Evidencia: `Core/Src/adc_acquisition.c:64-75`.
9. Las callbacks de mitad y fin marcan una mitad de 128 muestras como disponible y asignan un timestamp sintético acumulativo. Evidencia: `Core/Src/adc_acquisition.c:103-128`.
10. El bucle principal obtiene el puntero a la mitad disponible y llama `queue_adc_block()`. Evidencia: `Core/Src/main.c:488-500`.
11. Cada muestra se convierte usando `code × 3.3 / 4095` y se acumula hasta completar 2000 muestras. Al completar calcula RMS total, media DC, RMS AC y frecuencia por cruces ascendentes. Evidencia: `Core/Src/signal_tools.c:126-177`.
12. Siempre se construye una trama `MSG_SAMPLES`. Cada 2000 muestras se agrega una `MSG_MEASUREMENTS`. Ambas usan CRC y COBS. Evidencia: `Core/Src/main.c:216-287` y `290-387`.
13. Dos buffers UART alternan entre `FREE`, `BUILDING`, `READY` y `TRANSMITTING`; USART2 transmite por DMA1 Stream 6. Evidencia: `Core/Src/main.c:84-104`, `389-423` y `687-703`.

El flujo requerido queda interrumpido en la adquisición: solo existe una muestra escalar de PA0 por instante. No se generan pares V/I, por lo que el flujo nunca llega a potencia, factor de potencia, FFT, armónicos, THD ni potencia de distorsión.

## 3. Matriz de avance

| Subsistema | Estado | Evidencia | Funciona realmente | Pendiente | Riesgo |
|---|---|---|---|---|---|
| Inicialización STM32 | Implementado sin verificar | `main`, `SystemClock_Config`, líneas 431-566 | Compila en reconstrucción corregida; sin prueba en placa | Verificación de clocks y arranque real | Medio |
| ADC | Parcial | `adc_acquisition_init`, líneas 20-51 | Un canal ADC1_IN0 | Agregar V e I; mapa explícito | Crítico |
| Timer de muestreo | Implementado sin verificar | `TIM2->PSC/ARR/CR2`, líneas 53-59 | Configuración calculada a 10 kHz | Medir frecuencia real y jitter | Medio |
| DMA | Parcial | MSP líneas 110-124; callbacks 103-128 | Circular, mitad/completo para un canal | Garantizar propiedad e inmutabilidad del bloque | Alto |
| Buffers ADC | Parcial | `dma_buffer[256]`, líneas 13-18 | Ping-pong lógico sobre un buffer circular | Evitar lectura mientras DMA sobrescribe | Alto |
| Conversión de unidades | Parcial | `adc_rms_accumulator_update`, líneas 148-152 | Convierte a voltaje del pin ADC | Escalas del front-end y amperes | Crítico |
| Calibración | Placeholder | `calibration_save/load`, líneas 31-41 | Solo identidad fija en el flujo real | Ganancia/offset por canal, fase, persistencia y validación | Alto |
| RMS | Implementado sin verificar | `arm_rms_f32`, líneas 43-53 y 157-165 | Integrado para canal 0; test host básico pasa | Validación sintética amplia y hardware | Medio |
| Frecuencia | Parcial | `frequency_estimate`, líneas 201-237 | Integrada, por cruces ascendentes | Ruido, rango bajo, armónicos, timeout y confianza | Alto |
| P | Implementado sin verificar | `power_calculate_active`, líneas 257-269 | Test aislado pasa; no está en el flujo enlazado | Integrar V/I calibrados y sincronizados | Crítico |
| Q | Parcial | `power_calculate_reactive`, líneas 297-302 | No integrado; solo magnitud `sqrt(S²-P²)` | Definición válida para no sinusoidales y signo | Crítico |
| S | Implementado sin verificar | Líneas 271-274 | Test aislado pasa; no integrado | Integrar Vrms e Irms físicos | Alto |
| D | Ausente | No hay símbolo ni campo | No | Definición y cálculo coherente con Q | Alto |
| Factor de potencia | Implementado sin verificar | Líneas 276-295 | Test trivial pasa; no integrado | PF total real y factor de desplazamiento | Alto |
| FFT | Ausente | README líneas 263-265 y 288-290 | No | FFT, tamaño, ventana y escalado | Alto |
| THD | Parcial | `thd_calculate`, líneas 239-255 | Solo fórmula con amplitudes ya dadas | Obtener armónicos de V/I e integrar | Alto |
| Comunicación con PC | Parcial | `main`, líneas 145-423; `PROTOCOL.md`; evidencia práctica externa al árbol auditado | TX estructurado y enlace básico STM32-PC demostrado | RX/comandos en firmware y revisión reproducible del cliente PC | Medio |
| Manejo de errores | Placeholder | Contadores y `Error_Handler`, líneas 711-720 | Detiene CPU; contadores solo por debugger | Estado, clipping, errores DMA/UART y recuperación | Alto |
| Tests | Parcial | `tests/test_signal_tools.c`, líneas 13-93; prueba práctica STM32-PC informada | Test host y recorrido extremo a extremo básico | Tests automatizados de protocolo, DMA, espectro, límites y validación metrológica | Alto |

Ningún subsistema se califica como “Completo y verificado” porque no existe evidencia de ejecución sobre la NUCLEO ni validación externa.

## 4. Evidencia técnica

### Compilación y dependencias

El comando documentado `make -C Debug all -j4` falla con:

```text
makefile:65: *** multiple target patterns. Stop.
```

La regla contiene una dependencia y un `-T` con ruta Windows absoluta `D:\Proyectos\...`, incompatible con GNU Make en este entorno. Evidencia: `Debug/makefile:65-66`.

Además, las reglas usan `-fcyclomatic-complexity`, opción no reconocida por el `arm-none-eabi-gcc` instalado. Evidencia: `Debug/Core/Src/subdir.mk:43` y reglas equivalentes de Drivers.

En una copia temporal, reemplazando solo la ruta por `../STM32F446RETX_FLASH.ld` y retirando esa opción, una reconstrucción limpia terminó correctamente, sin warnings con `-Wall`:

```text
text 21864, data 92, bss 19748, total 41704 bytes
```

Por tanto:

- El código fuente compila y enlaza.
- El proyecto entregado no compila directamente con el comando documentado.
- La evidencia ELF incluida es previa, del 31 de agosto de 2026, y no sustituye un build reproducible.

El build incluye los cuatro módulos propios y únicamente cuatro kernels CMSIS-DSP: RMS, media, offset y producto punto. Evidencia: `Debug/objects.list:1-30` y `.cproject:37-55`.

No se detectaron fuentes propias excluidas deliberadamente. `tests/` no es una entrada de fuentes CubeIDE, correctamente separado del firmware. Evidencia: `.cproject:80-83` y `160-163`.

El test host documentado, incluyendo `signal_processor.c`, se compiló con `gcc -std=c11 -Wall -Wextra -Werror` y terminó con código 0, sin salida ni warnings.

### Configuración CubeMX frente a configuración real

El `.ioc` solo declara ADC1, NVIC, RCC, SYS y USART2. No declara TIM2 ni DMA. También conserva sample time de 3 ciclos, mientras el código ejecutado selecciona 84 ciclos. Evidencia: `stm32-f446re-power-meter.ioc:1-20` y `Core/Src/adc_acquisition.c:45-48`.

Regenerar el proyecto desde CubeMX podría eliminar o contradecir partes esenciales de la adquisición.

### Adquisición

La frecuencia nominal se deriva de:

```text
84 MHz / ((83 + 1) × (99 + 1)) = 10 kHz
```

Evidencia: `Core/Src/adc_acquisition.c:53-59` y `stm32-f446re-power-meter.ioc:141-145`.

ADC clock nominal: 84 MHz / 4 = 21 MHz. Una conversión con 84 ciclos de muestreo más aproximadamente 12 ciclos de conversión ocupa unos 4,6 µs, por debajo del período de 100 µs. Esto es una inferencia de la configuración, no una medición física.

No hay detección de muestras 0/4095, clipping, saturación, errores ADC transmitidos, calibración de Vref, canal de corriente, secuencia ADC con dos ranks ni dual ADC simultáneo. Evidencia: `Core/Src/adc_acquisition.c:28-51` y `Core/Src/main.c:50-57`.

### Calibración y unidades

La conversión actual entrega voltaje en el pin ADC usando una referencia ideal fija de 3,3 V. No aplica relación del IL300, divisor, amplificador, transductor de corriente ni incertidumbre de Vref. Evidencia: `Core/Src/signal_tools.c:148-152` y `Core/Src/main.c:52-54`.

La calibración integrada se fija explícitamente a `{1.0, 0.0}` y no llama `calibration_init()`. `calibration_save()` y `calibration_load()` siempre devuelven error. No existen CRC, versión, límites o región Flash para coeficientes. Evidencia: `Core/Src/main.c:463-475` y `Core/Src/signal_tools.c:10-41`.

No existe coeficiente de fase ni interpolación o delay fraccional.

### Procesamiento

RMS total y AC están correctamente diferenciados: RMS total sobre la señal unipolar, DC como media y RMS AC después de restar la media. Evidencia: `Core/Src/signal_tools.c:155-167`.

La ventana fija es de 2000 muestras, es decir 200 ms. No se sincroniza con un número entero de ciclos de la frecuencia detectada. Para 50 Hz contiene diez ciclos, pero a frecuencia variable puede producir error de borde. Evidencia: `Core/Src/main.c:54`.

La frecuencia se calcula con cruces ascendentes e interpolación lineal. No usa histéresis, filtrado, umbral mínimo ni rechazo de cruces espurios. Para frecuencias bajas, una ventana de 200 ms puede no contener dos cruces ascendentes y devuelve cero; para ondas no sinusoidales o ruidosas puede contar cruces extra. Evidencia: `Core/Src/signal_tools.c:201-237`.

Definiciones de potencia presentes:

- `P = (1/N) Σ v[n]i[n]`.
- `S = Vrms × Irms`.
- PF total = `P/S`, limitado a `[-1,1]`.
- Lo denominado `Q = sqrt(S²-P²)`, siempre no negativo.

Evidencia: `Core/Src/signal_tools.c:257-328`.

Ese `Q` solo coincide con la magnitud de la potencia reactiva convencional bajo condiciones sinusoidales. Con distorsión, `sqrt(S²-P²)` contiene conjuntamente potencia reactiva y de distorsión; además pierde el signo inductivo/capacitivo. Por eso no satisface el requisito de separar Q y D.

La fórmula de THD implementa:

```text
THD = sqrt(Σ Ah², h=2..H) / abs(A1)
```

pero no hay FFT ni productor de `harmonics[]`. Evidencia: `Core/Src/signal_tools.c:239-255`.

Las defensas ante punteros nulos, tamaños cero y división por un `S` casi nulo son razonables, pero entradas `NaN` o infinitas no se rechazan. El procesamiento usa `float`; algunas sumas auxiliares de RMS y THD usan `double`, aunque en Cortex-M4F las operaciones double se ejecutan por software. Evidencia: `Core/Src/signal_tools.c:56-114`, `239-255` y `276-295`.

### Ejecución en tiempo real, RAM y Flash

El bloque ADC dura 12,8 ms. Una mitad será reutilizada 25,6 ms después, mientras se completa una mitad distinta cada 12,8 ms.

Las callbacks solo actualizan flags, contadores y timestamps; el procesamiento, CRC, COBS y arranque UART ocurren en `main`, lo cual evita carga pesada dentro de ISR. Evidencia: `Core/Src/adc_acquisition.c:103-128` y `Core/Src/main.c:290-423`.

No hay medición con DWT, GPIO o profiler. Por tanto, la carga CPU real y el margen de peor caso son **no determinables**. La compilación Debug usa `-O0`, lo cual empeora el margen. Evidencia: `Debug/Core/Src/subdir.mk:43`.

La reconstrucción limpia corregida ocupa:

- Flash: `text + data = 21.956 bytes`, aproximadamente 4,2% de 512 KiB.
- RAM estática: `data + bss = 19.840 bytes`, aproximadamente 15,1% de 128 KiB.
- `SignalProcessor` ocupa cerca de 16 KiB porque reserva dos ventanas de 2000 floats aunque solo usa un canal.
- Stack configurado: 1024 bytes; heap: 512 bytes.

Evidencia de capacidades: `STM32F446RETX_FLASH.ld:38-49`. El stack estático máximo individual observado en la reconstrucción fue 88 bytes, pero no se midió la profundidad combinada de interrupciones.

### Comunicación con la PC

La interfaz efectiva es USART2 TX, sin recepción, a 921600 8N1 y DMA. Aunque PA3 se configura como función UART, `huart2.Init.Mode` es `UART_MODE_TX`. Evidencia: `Core/Src/main.c:588-614` y `Core/Src/stm32f4xx_hal_msp.c:170-207`.

El protocolo tiene versión 1, tipos de mensaje, little-endian explícito, secuencia de 16 bits, timestamp de 32 bits, CRC-16/CCITT-FALSE, COBS y `0x00` para resincronización. Evidencia: `Core/Src/main.c:37-68`, `145-287` y `PROTOCOL.md:1-82`.

A un canal, la trama de muestras consume aproximadamente 21,6 kB/s, más unos 0,14 kB/s de mediciones, frente a aproximadamente 92,16 kB/s de capacidad UART 8N1: cerca de 24% nominal. Hay margen de transporte.

En el firmware inspeccionado no existen receptor o parser de comandos, ACK/NACK, configuración de calibración, mensaje de estado/error real ni anuncio de mapa V/I.

La aplicación PC sí existe en el proyecto global y hay evidencia práctica básica de adquisición real, decodificación COBS/CRC, seguimiento de secuencia, cálculo y representación. Como su código no estaba dentro del árbol auditado, no fue posible revisar su implementación, automatización de tests, manejo de errores ni compatibilidad reproducible. La conclusión correcta es, por tanto, **existente y probada de forma básica, pero no verificable internamente con este repositorio**.

### Tests y validación

`tests/test_signal_tools.c` comprueba casos mínimos de calibración lineal, RMS, RMS AC, acumulador, procesamiento intercalado, media, offset, frecuencia, THD, potencia y algunos argumentos inválidos. Evidencia: `tests/test_signal_tools.c:13-93`.

No cubre:

- senos de frecuencia y fase variables;
- formas no sinusoidales realistas;
- ruido y múltiples cruces;
- límites 0-100 Hz;
- clipping y saturación;
- signo de potencia;
- THD derivado de FFT;
- protocolo CRC/COBS;
- callbacks y overrun DMA;
- temporización o carga CPU;
- hardware real;
- comparación con Fluke 435-II.

## 5. Problemas encontrados

### Críticos

#### C1. Solo se adquiere un canal

- Evidencia: `ADC_CHANNEL_COUNT=1`, un único rank ADC y `ADC_CHANNEL_0`; `Core/Src/main.c:50-57` y `Core/Src/adc_acquisition.c:28-48`.
- Impacto: no se pueden calcular Irms, P, Q, S, D ni PF.
- Causa probable: el firmware evolucionó desde un prototipo de streaming ADC.
- Acción recomendada: definir dos entradas físicas y una estrategia de adquisición V/I con desfase conocido.
- Dependencias: front-end IL300, asignación de pines y requisitos de precisión de fase.

#### C2. Q no es separable de D para señales no sinusoidales

- Evidencia: `sqrt(S²-P²)` en `Core/Src/signal_tools.c:297-302`.
- Impacto: reportaría como reactiva toda potencia no activa y nunca entrega signo.
- Causa probable: uso de una identidad sinusoidal como definición general.
- Acción recomendada: acordar formalmente la norma o definición, por ejemplo Budeanu o IEEE 1459, y calcular Q y D de manera coherente.
- Dependencias: FFT, fundamental, armónicos y especificación docente.

#### C3. No existe calibración física ni de fase

- Evidencia: identidad fija y stubs de persistencia; `Core/Src/main.c:463-475` y `Core/Src/signal_tools.c:31-41`.
- Impacto: los valores actuales son volts del ADC, no volts y amperes del instrumento; P y Q serían inválidas.
- Causa probable: todavía no se definieron la etapa analógica final ni el almacenamiento no volátil.
- Acción recomendada: modelo por canal, validación, fase, almacenamiento versionado y protocolo de calibración.
- Dependencias: hardware final y Fluke 435-II.

### Altos

#### A1. El build entregado no es reproducible

- Evidencia: ruta Windows en `Debug/makefile:65-66` y opción no soportada en `Debug/Core/Src/subdir.mk:43`.
- Impacto: `make -C Debug all -j4` falla.
- Causa probable: artefactos generados por otra instalación o versión de CubeIDE.
- Acción recomendada: regenerar o corregir la configuración persistente y verificar un clean build.
- Dependencias: versión concreta de CubeIDE y toolchain.

#### A2. Posible sobrescritura silenciosa del bloque ADC

- Evidencia: `adc_acquisition_take_block()` borra el flag antes de que el consumidor procese el puntero directo al DMA; `Core/Src/adc_acquisition.c:77-101`.
- Impacto: si el procesamiento supera el margen, el DMA puede alterar muestras durante RMS o serialización sin incrementar el contador.
- Causa probable: flags de disponibilidad usados también como indicador de propiedad.
- Acción recomendada: ownership explícito, copia a buffer de trabajo, cola de descriptores o DMA multibuffer.
- Dependencias: medición de WCET y futura carga FFT.

#### A3. FFT, fundamental, armónicos y THD real ausentes

- Evidencia: no hay llamadas FFT; THD solo recibe amplitudes precomputadas; `Core/Src/signal_tools.c:239-255`.
- Impacto: no cumple análisis armónico ni señales no sinusoidales.
- Causa probable: solo se integraron los kernels CMSIS-DSP usados por RMS, media, offset y producto punto.
- Acción recomendada: diseñar longitud, ventana, normalización, interpolación y selección de bins según frecuencia detectada.
- Dependencias: definición del rango armónico y frecuencia de muestreo.

#### A4. Frecuencia no robusta en todo el rango requerido

- Evidencia: necesita más de un cruce ascendente dentro de 200 ms; `Core/Src/signal_tools.c:201-237`.
- Impacto: valores bajos pueden producir cero; ruido y armónicos pueden elevar artificialmente la frecuencia.
- Causa probable: estimador mínimo sin prefiltrado ni confianza.
- Acción recomendada: período adaptativo, filtrado o histéresis y estimador espectral o PLL.
- Dependencias: amplitud mínima y latencia admitida.

#### A5. El cliente PC no está auditable en este árbol y el firmware no tiene canal de comandos

- Evidencia: UART solo TX y el árbol inspeccionado no contiene el software PC; `Core/Src/main.c:588-614`. Como evidencia externa al árbol, el proyecto global ya demostró adquisición, decodificación COBS/CRC, seguimiento de secuencia, cálculo y representación.
- Impacto: el streaming y la visualización básica están demostrados, pero todavía no puede auditarse aquí la robustez del cliente ni configurarse o calibrarse el instrumento desde el firmware.
- Causa probable: separación entre los repositorios o árboles de firmware y aplicación PC.
- Acción recomendada: incorporar una referencia versionada al cliente y sus pruebas; agregar RX y parser de comandos cuando se defina la configuración remota.
- Dependencias: contrato definitivo del protocolo.

### Medios

#### M1. `.ioc` desactualizado respecto del código

- Evidencia: sample time de 3 ciclos y ausencia de TIM/DMA en `stm32-f446re-power-meter.ioc:1-20`.
- Impacto: una regeneración puede perder configuración esencial.
- Causa probable: TIM2 y DMA se agregaron manualmente después de generar el proyecto.
- Acción recomendada: sincronizar CubeMX con la configuración real.
- Dependencias: resolver primero la estrategia final V/I.

#### M2. Timestamp sintético, no leído de hardware

- Evidencia: incremento fijo de `next_block_timestamp_us`; `Core/Src/adc_acquisition.c:103-128`.
- Impacto: no registra pausas, reinicios del timer, jitter ni muestras perdidas.
- Causa probable: simplificación inicial del protocolo.
- Acción recomendada: contador de conjuntos y/o timer hardware capturado.
- Dependencias: semántica definitiva del timestamp.

#### M3. Sin detección de clipping ni calidad de datos

- Evidencia: las muestras se consumen sin inspeccionar límites; `Core/Src/signal_tools.c:149-175`.
- Impacto: mediciones inválidas pueden parecer válidas.
- Causa probable: `MSG_STATUS` está reservado pero no implementado.
- Acción recomendada: flags por bloque, contadores y mensaje `MSG_STATUS`.
- Dependencias: umbrales del front-end y protocolo.

#### M4. Build Debug a `-O0` y sin WCET

- Evidencia: `Debug/Core/Src/subdir.mk:43`.
- Impacto: margen temporal desconocido, especialmente al incorporar dos canales y FFT.
- Causa probable: configuración estándar de Debug.
- Acción recomendada: perfilar Debug y Release y fijar presupuesto por etapa.
- Dependencias: firmware integrado de dos canales.

### Bajos

#### B1. GPIO RX se configura aunque UART opera solo TX

- Evidencia: ambos pines se inicializan en MSP, pero el modo es TX en `main`; `Core/Src/stm32f4xx_hal_msp.c:181-207` y `Core/Src/main.c:602-603`.
- Impacto: confusión documental y reserva innecesaria del pin.
- Causa probable: configuración CubeMX inicial de USART asíncrona.
- Acción recomendada: alinear la configuración con el uso presente o implementar RX.
- Dependencias: decisión sobre comandos desde PC.

## 6. Estimación de avance

Los porcentajes representan cumplimiento funcional verificable respecto del instrumento monofásico requerido, no cantidad de código.

| Área | Avance estimado | Justificación |
|---|---:|---|
| Adquisición | **35%** | Timer, ADC y DMA de un canal están implementados; falta el segundo canal, sincronización V/I, fase, clipping y validación física |
| Procesamiento | **25%** | RMS y frecuencia básica integrados; P/S/PF solo aislados; Q no es adecuada en distorsión; FFT, armónicos, THD integrado y D ausentes |
| Calibración | **10%** | Existe transformación lineal, pero el flujo usa identidad; no hay amperes, fase, persistencia ni Fluke |
| Comunicación | **65%** | Streaming TX estructurado y recorrido práctico STM32-PC demostrado, incluida decodificación COBS/CRC, secuencia, cálculo y representación; faltan RX, comandos, estados y auditoría reproducible del cliente |
| Tests | **20%** | El test host básico pasa y existe evidencia práctica extremo a extremo; faltan pruebas automatizadas amplias, espectro, tiempo real y comparación con patrón |
| Integración total | **28%** | La adquisición, el procesamiento básico de un canal y el enlace con la interfaz funcionan; siguen faltando el par V/I y las funciones metrológicas que convierten el sistema en vatímetro |

## Qué es realmente prioritario

### 1. Corregir el build y sincronizar CubeMX

El `.ioc` no representa TIM2, DMA ni el tiempo de muestreo real. Esto es peligroso porque una regeneración podría romper la adquisición. Además, el build generado contiene una ruta absoluta de Windows al linker script y una opción de compilación no soportada por el toolchain disponible.

El primer objetivo debe ser obtener una única configuración reproducible que permita regenerar y compilar el proyecto sin perder la adquisición existente.

### 2. Pasar a dos canales V/I

Este es el bloqueo funcional principal. Hasta que no existan muestras sincronizadas de tensión y corriente no pueden integrarse realmente:

- Irms.
- Potencia activa P.
- Potencia reactiva Q.
- Potencia aparente S.
- Potencia de distorsión D.
- Factor de potencia.
- THD de corriente.

La selección del mecanismo de adquisición debe incluir la medición del desfase intra-scan o el uso de una modalidad simultánea cuando la exactitud requerida no admita ese desfase.

### 3. Resolver correctamente los buffers DMA

El riesgo de que el DMA sobrescriba una mitad mientras se procesa es real. Ahora puede no manifestarse porque la carga computacional es baja, pero al incorporar dos canales y FFT aumentarán el tiempo de procesamiento y la probabilidad de errores silenciosos.

Antes de sumar esa carga debe establecerse un modelo explícito de propiedad de buffers: una mitad no puede volver a quedar disponible para el DMA mientras siga siendo consumida, o sus datos deben copiarse a un buffer de trabajo estable.

### 4. Aplicar calibración física

Actualmente los valores representan tensión en el pin ADC, no la tensión ni la corriente reales de entrada. Hace falta una transformación independiente por canal:

$$
V_{\text{real}} = G_V\left(V_{\text{ADC}} - O_V\right)
$$

$$
I_{\text{real}} = G_I\left(V_{\text{ADC,I}} - O_I\right)
$$

Después debe agregarse la corrección del desfase entre canales. Los signos, unidades y ubicación exacta del offset dentro del modelo deben quedar documentados y ser consistentes con los coeficientes obtenidos durante la calibración.

### 5. Integrar primero los cálculos que ya existen

Una vez disponibles V e I sincronizadas y calibradas, el orden recomendado de integración es:

1. Vrms e Irms.
2. Potencia activa P.
3. Potencia aparente S.
4. Factor de potencia total.
5. Frecuencia fundamental.

Estos resultados permiten construir una primera versión mínima de vatímetro y validar la cadena completa antes de introducir procesamiento espectral. Recién después conviene avanzar con FFT, armónicos, THD, la definición correcta de Q y la separación de D.

### Lo que no se priorizaría todavía

No es prioritario implementar ahora un sistema completo de comandos UART, ACK/NACK y configuración remota. La configuración visual, escalas de representación, timeouts de la interfaz, alarmas visuales y preferencias de usuario pertenecen al software de PC y pueden persistirse localmente.

El RX del STM32 será necesario cuando se requiera alguna de estas operaciones:

- Enviar coeficientes de calibración.
- Configurar la frecuencia de muestreo.
- Iniciar o detener la adquisición desde la PC.
- Solicitar identificación, versión o información de estado del firmware.
- Cambiar parámetros internos del procesamiento.

Tampoco conviene completar todavía toda la persistencia Flash de calibración. Primero deben definirse el hardware y el front-end finales, caracterizarse ambos canales y obtenerse coeficientes reales. Hasta entonces alcanza con una interfaz de calibración bien definida y coeficientes de desarrollo controlados, evitando consolidar prematuramente un formato Flash que luego deba migrarse.

## 7. Roadmap hacia una versión mínima validable

### 1. Tareas bloqueantes

#### Build reproducible y configuración única

- Resultado esperado: clean build desde CubeIDE y línea de comandos.
- Criterio de aceptación: `make clean all` termina sin errores ni warnings; ELF generado desde cero.
- Archivos probablemente involucrados: `.cproject`, `Debug/makefile`, `Debug/*/subdir.mk`, `.ioc`.

#### Definición metrológica

- Resultado esperado: especificación inequívoca de Q, D, PF total, factor de desplazamiento, armónicos máximos y signo.
- Criterio de aceptación: fórmulas y casos de referencia acordados antes de implementar.
- Archivos probablemente involucrados: `README.md`, `PROTOCOL.md` y una especificación técnica nueva.

### 2. Integración mínima de adquisición

#### Dos canales V/I

- Resultado esperado: bloques con pares V/I y orden documentado.
- Criterio de aceptación: exactamente una muestra de cada canal por instante lógico; desfase intra-scan medido y acotado.
- Archivos probablemente involucrados: `adc_acquisition.c/.h`, `stm32f4xx_hal_msp.c`, `.ioc`, `main.c`.

#### Propiedad segura de buffers

- Resultado esperado: el DMA no modifica un bloque mientras se procesa.
- Criterio de aceptación: prueba forzada de carga sin corrupción; overrun inequívocamente contado.
- Archivos probablemente involucrados: `adc_acquisition.c/.h`, `main.c`.

### 3. Validación con señales sintéticas

#### Suite numérica independiente

- Resultado esperado: pruebas de DC, seno, fase, rectificada, PWM, armónicos, clipping, amplitud cero y frecuencias 1-100 Hz.
- Criterio de aceptación: RMS, P, S y PF dentro de tolerancias definidas contra cálculo double externo; sin NaN no reportado.
- Archivos probablemente involucrados: `tests/test_signal_tools.c` y nuevos fixtures/tests.

#### FFT, armónicos y THD

- Resultado esperado: espectro de V/I con ventana y escalado documentados.
- Criterio de aceptación: amplitud fundamental y THD correctas para frecuencias coherentes y no coherentes con bins.
- Archivos probablemente involucrados: `signal_tools.c/.h`, `signal_processor.c/.h` y fuentes CMSIS-DSP necesarias.

### 4. Pruebas de hardware

#### Adquisición y tiempo real

- Resultado esperado: comprobación con generador, osciloscopio o analizador lógico.
- Criterio de aceptación: 10 kS/s medidos, sin overruns durante al menos una hora, CPU y latencia bajo límites.
- Archivos probablemente involucrados: instrumentación temporal en `main.c` y `adc_acquisition.c`.

#### Front-end IL300

- Resultado esperado: caracterización de offset, ganancia, linealidad, ancho de banda, fase y saturación.
- Criterio de aceptación: rango seguro y error documentado por canal.
- Archivos probablemente involucrados: documentación de hardware, tests y calibración.

### 5. Comunicación con PC

#### Protocolo bidireccional y cliente de referencia

- Resultado esperado: muestras, mediciones, estado, configuración y errores decodificables.
- Criterio de aceptación: tests de CRC, pérdida o inserción de bytes, resincronización, secuencia y compatibilidad.
- Archivos probablemente involucrados: `main.c`, `PROTOCOL.md`, un módulo de protocolo y la aplicación PC.

### 6. Calibración contra instrumento patrón

#### Modelo persistente por canal

- Resultado esperado: ganancia, offset y fase con versión, CRC y defaults seguros.
- Criterio de aceptación: coeficientes sobreviven reset y datos inválidos se rechazan.
- Archivos probablemente involucrados: `signal_tools.c/.h`, nuevo módulo Flash y protocolo.

#### Comparación Fluke 435-II

- Resultado esperado: tabla de error para amplitud, fase, P, Q, S, PF y THD.
- Criterio de aceptación: tolerancias acordadas en varios niveles, frecuencias y formas de onda.
- Archivos probablemente involucrados: scripts o planillas de validación e informe de resultados.

### 7. Versión final

- Build reproducible Release.
- Diagnóstico y recuperación de errores.
- Documentación sincronizada con `.ioc` y protocolo.
- Ensayo prolongado sin pérdida silenciosa.
- Matriz de trazabilidad requisito-test-resultado.
- Cualquier referencia trifásica histórica marcada explícitamente como desactualizada.

## Las próximas cinco acciones

1. Corregir y fijar el build reproducible; sincronizar `.ioc` con TIM2, DMA y ADC efectivos.
2. Definir la topología de dos canales V/I y medir el desfase de adquisición permitido.
3. Reemplazar la entrega insegura de punteros DMA por un esquema de ownership verificable.
4. Crear una suite sintética de dos canales para RMS, P, S, PF, frecuencia y casos límite.
5. Acordar la definición normativa de Q y D antes de integrar FFT, armónicos y THD.
