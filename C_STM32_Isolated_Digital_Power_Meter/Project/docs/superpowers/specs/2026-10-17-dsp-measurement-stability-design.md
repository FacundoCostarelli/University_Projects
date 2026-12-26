# Especificación de Diseño: Estabilización Metrológica de Frecuencia, Potencia, Factor de Potencia y THD (DSP STM32)

- **Fecha:** 2026-10-17
- **Estado:** Propuesto para revisión
- **Módulos afectados:**
  - `firmware/stm32-f446re-power-meter/Core/Src/signal_tools.c`
  - `firmware/stm32-f446re-power-meter/Core/Inc/signal_tools.h`
  - `firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c`
  - `firmware/stm32-f446re-power-meter/tests/test_signal_tools.c`

---

## 1. Problema y Causa Raíz

Al inyectar señales periódicas estables desde un generador de funciones ($50\,\text{Hz}$, $1\,\text{Vpp}$ con offset DC de $+1.65\,\text{V}$, formas de onda senoidal y cuadrada) en los canales de tensión (`PA0`) y corriente (`PA1`) del STM32F446RE, se observaron variaciones importantes e intermitentes en el **THD**, la **frecuencia estimada** y el **Factor de Potencia ($\cos\varphi$)**, a pesar de que la señal de entrada permanece estacionaria.

El diagnóstico sistemático (`systematic-debugging`) identificó cuatro causas raíz en la cadena DSP actual:

1. **Cruces por cero sin histéresis ni tiempo muerto en `frequency_estimate()` (`signal_tools.c:255-291`)**:
   - El algoritmo actual detecta cualquier transición `signal[i - 1] <= 0.0f && signal[i] > 0.0f` sin banda de histéresis (Schmitt trigger) ni separación mínima entre cruces.
   - Cuando el muestreo cae cerca de $0\,\text{V}$ (tras restar el offset DC) en presencia de $\pm 1\text{--}3\text{ LSB}$ de ruido de cuantización/térmico o ringing en flancos de onda cuadrada, se producen cruces espurios adicionales (`crossing_count` salta de $10$ a $11$ o $12$).
   - Esto provoca que `frequency_hz` salte instantáneamente de $50.0\,\text{Hz}$ a $\sim 55.5\,\text{Hz}$ o $\sim 61.5\,\text{Hz}$ durante esa ventana.

2. **Desalineación multiplicativa de bins armónicos en `calculate_harmonics_rfft()` (`signal_processor.c:60-120`)**:
   - La posición del armónico $h$ en la RFFT de 2048 puntos se calcula como $\text{target\_bin} = h \cdot f_1 \cdot 2048 / f_s$, sumando únicamente $\pm 1\text{ bin}$ alrededor de `center_bin`.
   - Cualquier perturbación $\Delta f_1$ en la frecuencia fundamental se multiplica por $h$ (para $h = 39$ en una onda cuadrada, $\Delta f_1 = 0.25\,\text{Hz}$ equivale a $\Delta f_{39} = 9.75\,\text{Hz} \approx 2\text{ bins}$). Además, con una ventana de Hann de 2000 muestras rellenada con ceros (zero-padding) a 2048 puntos, el lóbulo principal tiene un ancho efectivo mayor que en una FFT sin padding, por lo que $\pm 1\text{ bin}$ pierde energía en los armónicos altos cuando la frecuencia no cae exactamente en el centro de un bin.

3. **Efecto de truncamiento no coherente (ventana rectangular fija de 2000 muestras) sobre DC, RMS, $P$, $S$ y $\text{FP}$**:
   - El microcontrolador utiliza el oscilador interno `HSI` ($\pm 1\%$ de tolerancia). Por lo tanto, frente a una señal externa de $50.000\,\text{Hz}$, la frecuencia relativa al reloj de muestreo real ($f_s \neq 10000.0\,\text{Hz}$ exactos) no encierra un número entero exacto de períodos en $N = 2000$ muestras.
   - La fracción de ciclo sobrante rota en fase ventana tras ventana, introduciendo un batido periódico en la media DC estimada, en el valor eficaz AC y en la potencia activa $P$.

4. **Falta de piso mínimo de señal en `power_calculate_factor()` (`signal_tools.c:465-484`) y comparación estricta de frontera en $30\,\text{Hz}$ / $100\,\text{Hz}$ (Hallazgo H09)**:
   - `SIGNAL_TOOLS_EPSILON` ($10^{-6}$) es demasiado pequeño frente al producto del ruido de cuantización del ADC en vacío ($\sim 10^{-3}\,\text{VA}$), produciendo valores erráticos de $\text{FP}$ cuando uno de los canales tiene amplitud despreciable.
   - En los bordes del rango armónico ($30.0\,\text{Hz}$ y $100.0\,\text{Hz}$), un redondeo de punto flotante como $29.999998\,\text{Hz}$ invalida espuriamente el THD y $Q_1/D$.

---

## 2. Objetivos y Criterios de Éxito

1. **Rechazo de chatter en cruces por cero**: En vectores deterministas de señal de $50\,\text{Hz}$, $1\,\text{Vpp}$, con ruido cuantizado reproducible de hasta $5\,\text{mV}_{\text{rms}}$ medidos sobre el vector, `frequency_estimate()` debe quedar a no más de $0.05\,\text{Hz}$ del valor nominal. Este criterio cubre los vectores definidos, no cualquier ruido o transitorio.
2. **Estabilidad de THD en senoidal y cuadrada**: Bajo desvíos de frecuencia de muestreo de hasta $\pm 1\%$ (reloj `HSI`), la variación ventana a ventana del THD para una onda cuadrada ideal o con ruido de cuantización debe mantenerse acotada dentro de $\pm 0.25$ puntos porcentuales, y para una senoidal pura por debajo de $0.5\%$.
3. **Coherencia de ciclo entero en magnitudes agregadas**: Cuando la frecuencia estimada es válida ($\ge 30\,\text{Hz}$), el offset DC, RMS AC y potencias agregadas $P, S, \text{FP}, N$ deben evaluarse sobre el mismo número entero de períodos completos. `Q_1` y $D$, que se obtienen mediante fasores fundamentales en `calculate_fundamental_power()`, también deben usar ese mismo prefijo coherente. El THD conserva la ventana completa y su ventana Hann; su estabilidad se valida por separado.
4. **Cierre del hallazgo H09**: Una señal de exactamente $30.0\,\text{Hz}$ o $100.0\,\text{Hz}$ con distorsión armónica no debe ser rechazada por error de redondeo float32 del estimador de frecuencia.
5. **Portabilidad y arquitectura**: Mantener el cumplimiento estricto de la guía de estilo C de la cátedra (Allman, `< 40` líneas por función, sin variables globales nuevas, Doxygen en español, `arm_*` encapsulado en `signal_tools.c`).

---

## 3. Diseño Detallado por Componente

### 3.1. Estimador de frecuencia con histéresis adaptativa (`signal_tools.c`)

En `frequency_estimate(const float *signal, uint32_t sample_count, float sample_rate_hz)`:

1. **Cálculo de nivel RMS previo y piso de señal**:
   - Se obtiene `signal_rms = rms_calculate(signal, sample_count)`.
   - Si `signal_rms < FREQUENCY_MIN_RMS` (`1.0e-3f`), retorna `0.0f` (señal ausente o puro ruido).
2. **Banda de histéresis adaptativa**:
   - Se define `hysteresis = 0.15f * signal_rms`.
   - Una máquina de estados con bandera `armed` (inicializada en `false`) sólo se arma (`armed = true`) cuando una muestra desciende por debajo de `-hysteresis`.
   - El cruce ascendente por cero (`signal[i - 1] <= 0.0f && signal[i] > 0.0f`) sólo se acepta si `armed == true`.
   - Al aceptar un cruce, se interpola linealmente la posición fraccionaria entre `i - 1` e `i` y se desarma el detector (`armed = false`) hasta que la señal vuelva a bajar de `-hysteresis`.
3. **Separación de cruces y rango válido**:
   - No se agrega un hold-off fijo: un período fijo de 20 muestras excluiría frecuencias válidas entre 500 Hz y Nyquist y rompería el caso de prueba a Nyquist. La histéresis es el único filtro de chatter. Se cuentan los cruces armados y la frecuencia resultante se acepta solo si es finita y está en `(0, sample_rate_hz / 2]`. La función no puede garantizar inmunidad a transitorios que atraviesen toda la banda; esa limitación se cubre con pruebas y queda documentada.
   - Inicializar el detector armado cuando la primera muestra sea menor o igual que cero; en otro caso, armarlo al observar una muestra menor o igual a `-hysteresis`. Un cruce aceptado lo desarma hasta la siguiente excursión negativa suficiente. Para estimar frecuencia por períodos entre cruces ascendentes se necesitan al menos dos cruces aceptados; por lo tanto, las pruebas de frecuencia usan ventanas con al menos dos períodos y distintas fases. Una ventana con un único período solo verifica el comportamiento de `signal_coherent_sample_count()`, no una estimación de frecuencia que el método no puede obtener.

### 3.2. Ventana de ciclos enteros para DC, RMS AC y Potencias (`signal_tools.c` y `signal_processor.c`)

Se añade en `signal_tools.h` / `signal_tools.c` la función auxiliar pura:
```c
uint32_t signal_coherent_sample_count(uint32_t sample_count,
                                      float sample_rate_hz,
                                      float frequency_hz);
```
- **Comportamiento**:
  - Si `frequency_hz` está fuera del intervalo válido o si en `sample_count` entran menos de 2 ciclos completos, devuelve `sample_count` sin cambios.
  - En caso contrario, calcula el número de ciclos completos $K = \lfloor \frac{\text{sample\_count} \cdot f}{f_s} \rfloor$ y devuelve el número entero de muestras $N_{\text{coh}} = \text{round}(K \cdot \frac{f_s}{f})$, acotado a $[2, \text{sample\_count}]$.
  - Ejemplo: para $f = 50.25\,\text{Hz}$, $f_s = 10000\,\text{Hz}$, $N = 2000$: $K = \lfloor 10.05 \rfloor = 10\text{ ciclos}$, $N_{\text{coh}} = \text{round}(10 \times 199.005) = 1990\text{ muestras}$.
- **Aplicación en `adc_rms_accumulator_update()` y `calculate_power_quality()`**:
  - Primero se remueve la media preliminar sobre las $N$ muestras para estimar `frequency_hz` con `frequency_estimate()`.
  - Con `frequency_hz` conocida, se obtiene `coherent_count = signal_coherent_sample_count(window_size, sample_rate_hz, frequency_hz)`.
  - En `adc_rms_accumulator_update()`, guardar la media preliminar de ventana completa, quitarla para estimar frecuencia y calcular la media residual del prefijo coherente. El offset DC informado es la suma de ambas medias; quitar la media residual del prefijo produce `ac_rms_volts`. En `calculate_power_quality()`, las ventanas aún no están modificadas: calcular media sobre el prefijo, remover esa media de las `window_size` muestras para conservar datos centrados para analizadores espectrales, y llamar `power_calculate()` con el prefijo.
  - `calculate_fundamental_power()` y `fundamental_phasors_estimate()` reciben `coherent_count`, de modo que $Q_1/D$ usan el mismo prefijo que $P/S/FP/N$. THD usa la ventana Hann completa; no se afirma que la coherencia de potencia vuelva coherente su espectro.
  - Si `coherent_count == sample_count`, conservar exactamente el comportamiento existente. No se modifica `rms_volts` total, que sigue representando la ventana completa antes de quitar DC.

### 3.3. Piso mínimo de validez en Factor de Potencia (`signal_tools.c`)

En `power_calculate()` (`signal_tools.c:627-654`):
- Si `voltage_rms < POWER_MIN_CHANNEL_RMS` (`1.0e-3f`) o `current_rms < POWER_MIN_CHANNEL_RMS` (`1.0e-3f`), se fuerza `active_power = 0.0f`, `apparent_power = 0.0f`, `power_factor = 0.0f` y `nonactive_power = 0.0f`. La prueba verifica las cuatro salidas debajo del umbral y un caso apenas por encima de él para fijar el comportamiento de frontera (`<`, no `<=`).
- Esto evita que el ruido del ADC en un canal desconectado o con señal nula produzca un $\cos\varphi$ aleatorio distinto de cero.

### 3.4. Integración de lóbulo de Hann ($\pm 2\text{ bins}$) y tolerancia de frontera H09 (`signal_processor.c`)

1. **Radio de integración espectral en `calculate_harmonics_rfft()`**:
   - El radio no se considera demostrado por la forma de la ventana solamente. Comparar radios de 1 y 2 bins mediante barrido de fase y frecuencia, señal fundamental más armónicos conocidos, incluyendo armónicos altos hasta el límite de Nyquist. Aceptar `HARMONIC_BIN_RADIUS = 2U` solo si el error de amplitud/THD mejora o se mantiene dentro de la tolerancia fijada y el barrido confirma que no hay solapamiento. Si no, mantener el radio actual y revisar el estimador de frecuencia por separado.
   - La implementación mantiene inicialmente el radio existente de 1 bin. Solo lo cambia a 2 bins si el barrido definido en verificación confirma mejora o cumplimiento de la tolerancia fijada, además de ausencia de solapamiento. En todos los casos `first_bin >= 1U`; la separación teórica de centros no sustituye la verificación del espectro integrado.
2. **Tolerancia en frontera de frecuencia fundamental (Hallazgo H09)**:
   - Se define `#define SIGNAL_FUNDAMENTAL_TOLERANCE_HZ 0.05f`.
   - El rango de aceptación de `fundamental_hz` en `calculate_power_quality()` pasa a ser `[SIGNAL_FUNDAMENTAL_MIN_HZ - SIGNAL_FUNDAMENTAL_TOLERANCE_HZ, SIGNAL_FUNDAMENTAL_MAX_HZ + SIGNAL_FUNDAMENTAL_TOLERANCE_HZ]` (`29.95 Hz .. 100.05 Hz`). Esto evita rechazos por pequeño error numérico cerca de los límites; no garantiza por sí mismo que el estimador siempre produzca una frecuencia dentro de esa tolerancia.

---

## 4. Estrategia de Verificación y Pruebas

1. **Pruebas unitarias en `test_signal_tools.c` (Host GCC)**:
   - **Test de cruce por cero**: Probar fase inicial en ambos lados de la banda con al menos dos períodos completos. Usar secuencia determinista de ruido cuantizado con RMS de hasta 5 mV, semilla fija y sin dependencia de una librería aleatoria. Verificar error de frecuencia máximo de 0.05 Hz y agregar perturbación dentro de la banda que no cree cruces adicionales. La ventana de un solo período prueba únicamente el recorte coherente, pues no contiene dos cruces ascendentes para medir un período.
   - **Test de onda no coherente ($50.25\,\text{Hz}$)**: En al menos 10 fases iniciales, verificar que `signal_coherent_sample_count()` selecciona el prefijo esperado y que RMS AC, $P$, $S$, $FP$, $Q_1$ y $D$ se mantienen dentro de tolerancias explícitas. Medir THD por separado en la ventana completa: establecer su tolerancia con barrido de fase/frecuencia antes de atribuirle estabilidad a la ventana coherente.
   - **Test de frontera H09 ($30.0\,\text{Hz}$ y $100.0\,\text{Hz}$)**: Verificar el pipeline en ambos extremos con señal fundamental y tercer armónico al 10%, `voltage_thd_valid == true`, `fundamental_valid == true` y THD dentro de `0.10 ± 0.005`.
   - **Test del radio armónico**: Barrer frecuencia/fase y armónicos conocidos, comparar radios 1 y 2, validar error de THD y verificar explícitamente que `first_bin >= 1U` y que los intervalos sumados de armónicos adyacentes no se solapan.
   - **Test de canal en vacío**: Con canal de corriente en ruido de $\pm 2\text{ LSB}$, verificar que `power_factor == 0.0f`.
2. **Compilación ARM STM32**:
   - Verificar compilación limpia (`0 errors, 0 warnings`) mediante `python tools/build_firmware.py --build`.
