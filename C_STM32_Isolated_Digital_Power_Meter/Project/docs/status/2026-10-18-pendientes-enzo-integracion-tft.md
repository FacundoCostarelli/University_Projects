# Hallazgos para Enzo tras la integración del display TFT — 18 de octubre de 2026

- **Autor del trabajo:** Francisco
- **Rama:** `feat/pantalla-tft`, creada desde `main` en `3d954cf`
- **Alcance:** integración del display ILI9341 en `firmware/stm32-f446re-power-meter`
- **Qué NO se tocó:** reloj, ADC, TIM2, DMA de la medición, constantes de
  calibración y algoritmos de DSP. Los puntos de abajo son cosas que
  aparecieron al revisar esa parte y que quedan para quien la mantiene.

Documentación relacionada:
[cableado del display](../hardware/tft-ili9341-cableado.md) ·
[plan de la integración](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md) ·
[diagnóstico de los saltos de secuencia de B2](2026-10-19-diagnostico-saltos-de-secuencia-b2.md)

> **Agregado el 19/10/2026:** el punto 7 sale de los primeros ensayos en
> placa, y es el único de esta lista que ya costó un síntoma visible. El
> punto 3 suma, del mismo día, el error de la base de tiempo **medido** en
> placa: ya no es una tolerancia de catálogo.

> **Agregado el 20/10/2026:** el **punto 4 vuelve a estar abierto**: el
> detector que se le había puesto a `SAT` medía sobre-rango, no saturación del
> front-end, así que `SAT` volvió a guiones y la comparación se mudó al
> indicador de rango nuevo del pie (sección 4.1). El **punto 8** es nuevo y
> son tres consultas que no se pueden resolver desde el display: qué significa
> `voltage_range_id = 0`, qué afirma `CALIBRATION_IDENTITY` ahora que el canal
> de tensión tiene ganancia de rango, y qué hacer con el canal de corriente,
> que sigue en identidad.

> **Respuestas de Enzo y decisiones — 20/10/2026.** Enzo respondió las
> consultas abiertas; lo implementado está en
> [banderas de sobre-rango y de reloj](2026-10-20-banderas-sobre-rango-y-reloj.md)
> y en el PR #6.
>
> | Consulta | Respuesta / decisión | Dónde quedó |
> |---|---|---|
> | ¿RMS total o de alterna en la pantalla? | **De alterna** (`voltage_ac_rms_v`, `current_ac_rms_a`): así V, I, S y FP cierran entre sí | punto 6 |
> | ¿Dónde se calcula el sobre-rango? | **En el firmware**, con bit propio en `flags`; la pantalla y el visor leen la bandera | punto 4.1 |
> | ¿Se informa la caída al HSI de respaldo? | **Sí**, con bit propio; la pantalla deja la frecuencia en guiones y el visor advierte | punto 3 |
> | ¿Cómo evitar un bit nuevo sin registrar? | Se mantiene la regla de guiones y **falla la compilación** si un bit de `telemetry.h` no está registrado en el adaptador | punto 5 |
> | 8.1: ¿`range_id = 0` sin posición válida? | **Queda como está**; se documenta que es el rango cuya calibración se aplicó y que `RANGE_UNSTABLE` dice si corresponde a una posición leída | punto 8.1 |
> | 8.2: ¿qué afirma `CALIBRATION_IDENTITY`? | **«Calibración no validada para el rango activo»**, sin cambiar el bit; la calibración por rango es una tarea aparte | punto 8.2 |
> | 8.3: ¿canal de corriente en identidad? | Tarea aparte, como la calibración por rango | punto 8.3 |
> | 7: ¿encadenar la transmisión desde la interrupción? | **No por ahora**: B2 dio 0 saltos. `telemetry.c` no se toca; queda como mejora futura | punto 7 |
>
> **Pendiente de integrar:** según Francisco, Enzo corrigió el 19/10 la tensión
> que aparecía sin nada conectado y el bias de `PA0`. Al integrar `main` en
> `feat/pantalla-tft` el 20/10 ese cambio **no estaba subido** a ninguna rama
> del repositorio, así que todo lo anterior se hizo sin él. Cuando se suba, se
> integra con otro merge y hay que revisar si choca con el RMS de alterna de la
> pantalla o con el sobre-rango, que usan el mismo canal.
>
> **29/10/2026: sigue sin estar.** El merge de `main` del 29/10 (`62dd6a1`, sin
> conflictos) trajo sólo `SECURITY.md` y la conciliación de GitHub y ClickUp
> del 21/10, y ninguna rama del remoto tiene commits fuera de
> `feat/pantalla-tft`. Falta que Enzo diga si la corrección fue sólo el cambio
> de `R7` de 4k7 a 5k6 (hardware, respuesta P2 del 24/10) o si hay firmware sin
> subir. Si llega firmware, además del RMS de alterna y del sobre-rango hay que
> revisar el umbral con la calibración aplicada (D8), la tabla de calibración
> por rango y los textos del visor.
>
> **04/11/2026: cerrado.** Enzo confirmó que la corrección fue sólo el cambio
> de `R7` a 5k6: fue sólo hardware y no hay firmware sin subir. Ese cambio ya
> está contemplado en la predicción del reposo de `PA0` que verifica M2
> ([plan de calibración, D2 y respuesta P2](../superpowers/plans/2026-10-21-calibracion-por-rango.md)),
> así que no queda nada por integrar.

> **Agregado el 21/10/2026 — choques con los protocolos de calibración.** Al
> integrar `main` el 21/10 entraron los tres protocolos de banco de Enzo
> (`docs/calibration/`). Cada uno termina en un paso de incorporación al
> firmware que choca con lo que ya está decidido o implementado en esta rama.
> **Enzo está de acuerdo con los tres choques y pidió que los resolvamos
> nosotros.** Se resolvieron en `feat/calibracion-por-rango` (PR #11), ya mergeado en esta rama (`b5650e7`).
> Ver el [punto 9](#9-choques-entre-los-protocolos-de-calibración-y-el-firmware).

> [!NOTE] Actualización de resolución técnica — 19 de octubre de 2026 (Enzo)
> - **Punto 1 (Protección .ioc y USER CODE):** RESUELTO. `hdma_usart2_tx`, `MX_DMA_Init()` y `HAL_ADC_MspInit/DeInit` fueron blindados dentro de bloques USER CODE (`PV`, `SysInit`, `4`, `1`). Una regeneración de CubeMX ya no destruye periféricos, adquisición dual ni telemetría.
> - **Punto 2 (NVIC Priority Group):** RESUELTO. Sincronizado `NVIC.PriorityGroup=NVIC_PRIORITYGROUP_4` en `stm32-f446re-power-meter.ioc` y en `HAL_MspInit 1`.
> - **Punto 3 (Reloj HSE vs HSI):** RESUELTO. `SystemClock_Config()` configurado a HSE Bypass (8 MHz del ST-LINK MCO con PLLM=8, SYSCLK=84 MHz exacta) con respaldo automático y seguro a HSI interno si HSE no responde.
> - **Punto 4 (Detector de saturación analógica SAT):** **NO resuelto, revertido el 20/10/2026.** Se había implementado en `medidas_adaptador.c` comparando $V_{\text{RMS}} > 95\%$ del fondo de escala del rango activo. Esa comparación no es un detector de saturación del front-end: es un **sobre-rango**, que afirma otra cosa. `SAT` volvió a guiones y la comparación se mudó al indicador de rango del pie. Ver la sección 4, reescrita.
> - **Punto 5 (Flags de rango e invalidez):** RESUELTO. `MEAS_FLAG_RANGE_UNSTABLE` (bit 11) y `MEAS_FLAG_VOLTAGE_RANGE_MASK` (bits 8..10) agregados a `telemetry.h`, reflejados en `medidas_adaptador.h/.c` y validados con `_Static_assert` en `display_tft.c`. Tests automatizados en `test_medidas_adaptador.c`.
> - **Punto 6 (Calibración física):** Ensayos pendientes en banco con instrumental patrón (Fluke 435-II).
> 
> **Verificación:** Compilación oficial CubeIDE (Debug y Release: 0 errores, 0 warnings), 5 suites C de host aprobadas en WSL, 102 pruebas pytest aprobadas y validado en NUCLEO-F446RE con `board_smoke_test.py` (0 pérdidas, 0 overruns, 0 saltos de secuencia).

---

## 1. El `.ioc` está desincronizado del código, y regenerar rompería la medición

**Prioridad: alta.** Es un problema preexistente, anterior a esta integración,
pero conviene cerrarlo antes de volver a abrir CubeMX.

`stm32-f446re-power-meter.ioc` declara únicamente `ADC1`, `NVIC`, `RCC`, `SYS` y
`USART2`. No conoce `ADC2`, ni el modo dual, ni `TIM2`, ni ningún DMA. Todo eso
vive en código escrito a mano **fuera de bloques USER CODE**, de modo que una
regeneración desde CubeMX lo sobrescribiría:

| Qué | Dónde | Qué pasaría al regenerar |
|---|---|---|
| `MX_DMA_Init()` | `Core/Src/main.c` | Se borraría entera. No figura en `ProjectManager.functionlistsort`, así que CubeMX no la reconoce como propia. Con ella se pierden el reloj de DMA1 y el NVIC de `DMA1_Stream6` y `USART2`: **la telemetría deja de transmitir.** |
| `DMA_HandleTypeDef hdma_usart2_tx;` | sección de variables generadas de `main.c` | Se borraría. |
| Bloque de `hdma_usart2_tx` dentro de `HAL_UART_MspInit()` | `Core/Src/stm32f4xx_hal_msp.c` | Se sobrescribiría: queda `USART2` sin DMA. |
| `HAL_ADC_MspInit()` completo | `Core/Src/stm32f4xx_hal_msp.c` | CubeMX lo regeneraría a partir del `.ioc`, es decir sin DMA, sin `PA1` y con `ADC1` en dos ranks: **se destruye la adquisición dual simultánea.** |

Además `ADC1.NbrOfConversionFlag=2` con dos ranks contradice directamente el
modo `ADC_DUALMODE_REGSIMULT` que configura el código.

Por eso esta integración **no tocó el `.ioc`** (decisión D2 del plan) y metió
todo el hardware del display en un archivo propio, `Core/Src/tft_platform.c`,
igual que `adc_acquisition.c` hace con la cadena de medición. El `.ioc` sigue
sin reflejar el hardware real, ahora también en lo que respecta a `SPI1`, los
GPIO del panel y `DMA2_Stream3`.

**Tarea sugerida:** reconciliar el `.ioc` con el hardware real en una tarea
aparte, declarando `ADC2` y el modo dual, `TIM2`, los tres streams de DMA,
`SPI1` y los GPIO del display, y moviendo el código de inicialización que hoy
está fuera de bloques USER CODE a donde una regeneración no lo alcance. Hasta
entonces, **no regenerar desde CubeMX** sin revisar después con `git diff` que
la lista de arriba siga intacta.

## 2. El grupo de prioridades del NVIC anulaba las prioridades ya asignadas

**Prioridad: media. Ya corregido en esta rama, pero conviene que lo sepas.**

`HAL_MspInit()`, generado desde el `.ioc`, fijaba `NVIC_PRIORITYGROUP_0`. Ese
grupo **no reserva ningún bit de preempción**: con él, ninguna interrupción
puede interrumpir a otra, y los números de prioridad sólo deciden el orden
entre interrupciones que llegan simultáneamente.

El código de medición ya asignaba prioridad 0 a `DMA2_Stream0` (ADC) y 1 a
`USART2` y `DMA1_Stream6`, es decir que la intención de que la adquisición
pudiera desplazar a la telemetría **ya estaba escrita, pero no tenía efecto**.
Funcionaba igual porque todos los handlers son cortos.

Con el display sumando un tercer consumidor de interrupciones eso dejaba de ser
aceptable, así que ahora se fija `NVIC_PRIORITYGROUP_4` desde
`/* USER CODE BEGIN MspInit 1 */`, sin editar la llamada generada. Los números
que ya estaban escritos pasan a ser niveles de preempción reales:

| Interrupción | Prioridad | Quién la asigna |
|---|---|---|
| `DMA2_Stream0` (ADC) | 0 | `adc_acquisition.c`, sin cambios |
| `USART2`, `DMA1_Stream6` | 1 | `MX_DMA_Init()` en `main.c`, sin cambios |
| `SPI1`, `DMA2_Stream3` (display) | 2 | `tft_platform.c` |
| `EXTI15_10` (`B1`) | 5 | `tft_platform.c` |

Si en algún momento el `.ioc` se reconcilia (punto 1), conviene fijar el grupo
4 directamente ahí y quitar la línea del bloque USER CODE.

## 3. El reloj sigue en HSI: la frecuencia y el muestreo heredan su error

**Prioridad: alta para la trazabilidad metrológica. No es un problema del
display.**

`SystemClock_Config()` usa el **HSI** como fuente del PLL, aunque el `.ioc`
declara `HSE` y `LSE` como osciladores externos.

La exactitud del HSI, según la hoja de datos oficial de ST
(`docs/datasheets/ST_STM32F446xC-E_DS10693_Rev11.pdf`, §6.3.10, Tabla 41
«HSI oscillator characteristics», parámetro ACC_HSI):

| Condición | Mín | Máx | Nota de la tabla |
|---|---|---|---|
| T_A = 25 °C | −1 % | +1 % | calibrado en fábrica, **piezas sin soldar** |
| T_A = −10 a 85 °C | −4 % | +4 % | garantizado por caracterización |
| T_A = −40 a 105 °C | −8 % | +4,5 % | garantizado por caracterización |

Los tres renglones están especificados con `V_DD` = 3,3 V y **PLL apagado**
(nota 1 de la tabla). El ±1 % que suele citarse es el del primer renglón, y
no es el que corresponde a una pieza montada: para el rango de temperatura en
que se usa el instrumento, la banda especificada es **−4 % a +4 %**.

Consecuencias directas sobre la medición, no sobre la pantalla:

- La **frecuencia de muestreo real** no es 10 000 Hz sino 10 000 Hz con esa
  misma tolerancia —±1 % a 25 °C, hasta ±4 % en el rango de temperatura—,
  porque `TIM2` se deriva del mismo reloj.
- La **frecuencia de línea estimada** arrastra ese mismo error de escala:
  sobre 50 Hz son ±0,5 Hz a 25 °C y hasta ±2 Hz en el rango de temperatura,
  mucho más que la resolución de 0,01 Hz que ahora muestra la pantalla. El
  número que se lee tiene más dígitos que exactitud, y lo mismo vale para el
  que informa el visor de la PC.
- Las magnitudes integradas en el tiempo y la ventana coherente de 2000
  muestras heredan la misma incertidumbre.

Esto ya estaba señalado en la documentación del proyecto de la pantalla
(`CONTEXTO.md` §4) y sigue abierto. La pantalla no lo empeora ni lo mejora: sólo
lo hace visible, porque ahora el valor se lee en la placa.

> **20/10/2026:** con HSE el punto quedó resuelto el 19/10, pero el respaldo al
> HSI era silencioso. Ahora el firmware lo lee del RCC al arrancar y activa
> `MEAS_FLAG_CLOCK_HSI_FALLBACK` (bit 13) con `MEAS_FLAG_INVALID`; la pantalla
> muestra la frecuencia con guiones y el visor advierte. Falta verlo en la
> placa forzando la caída.

### Dato medido en placa — 19 de octubre de 2026

La repetición del ensayo B2 cuenta los bloques de muestras contra el reloj de
la PC: **2358 bloques en 30,06 s**, o 78,443 bloques/s, que con 128 muestras
por bloque son una **frecuencia de muestreo efectiva de 10 041 Hz, +0,41 %**
sobre los 10 000 Hz nominales. Las tres corridas del día dieron el mismo
exceso, del orden del 0,4 % y siempre del mismo signo.

Ese exceso es atribuible al HSI, y la cadena de relojes permite afirmarlo
porque **no tiene un solo redondeo**:

| Etapa | Cuenta | Resultado |
|---|---|---|
| PLL desde HSI | 16 MHz / `PLLM` 16 × `PLLN` 336 / `PLLP` 4 | 84 MHz de SYSCLK |
| Reloj de `TIM2` | APB1 = HCLK/2 = 42 MHz, ×2 por tener prescaler ≠ 1 | 84 MHz |
| `TIM2->PSC` = 83 | 84 MHz / 84 | 1 MHz |
| `TIM2->ARR` = 99 | 1 MHz / 100 | 10 kHz |

Todas las divisiones son exactas, de modo que la frecuencia de muestreo es
10 kHz × (f_HSI / 16 MHz) y el +0,41 % medido **es** la desviación del HSI:
unos **16,065 MHz**. Queda dentro del ±1 % de T_A = 25 °C, y con holgura
dentro del −4/+4 % que la tabla especifica para una pieza montada, así que no
hace falta buscar otra causa.

Del otro lado del cable no hay con qué explicarlo. El reloj de la PC es de
cuarzo, con errores de partes por millón, y los dos sesgos del script van en
el sentido contrario —descarta la trama partida del arranque y no lee la que
queda en el buffer al terminar—, es decir que el exceso real es **al menos**
el medido. Una trama sobre 2358 es 0,04 %, diez veces menos que el efecto.

Consecuencias, ahora con el número medido en lugar de la tolerancia:

- Una línea de 50,00 Hz se lee **49,80 Hz**: 0,20 Hz baja, veinte veces la
  resolución de 0,01 Hz que muestran la pantalla y el visor.
- La ventana coherente de 2000 muestras dura **199,2 ms**, no 200 ms, y con
  ella toda magnitud integrada en el tiempo.
- `board_smoke_test.py` informa ahora la frecuencia efectiva y el corrimiento
  equivalente en Hz, así que cada corrida lo vuelve a medir: sirve para
  comparar placas, o la misma placa fría y caliente. (El 20/10 ese cálculo se
  corrigió: medía contra la duración de la corrida y se comía el error de
  borde. Ver la nota de contraprueba al final de este punto.)

Dos advertencias sobre qué es y qué no es este número. **No es trazable**: el
reloj de la PC acota el error, no lo certifica. Y **es una sola condición**,
una placa a temperatura ambiente, de modo que no alcanza como factor de
corrección: el HSI deriva con la temperatura además de su tolerancia de
fábrica.

El ensayo **B3** puede confirmarlo desde el otro extremo: con el generador a
50,00 Hz, la frecuencia estimada debería leerse 49,80 Hz. Si la lee, el
diagnóstico cierra con dos medidas independientes.

**Tarea sugerida:** pasar el PLL a `HSE` con el cristal de la NUCLEO, o
documentar explícitamente la incertidumbre de la base de tiempo en el informe
de calibración y acotar los dígitos que se declaran como significativos. Es
condición previa para cualquier medición trazable contra el Fluke 435-II.

> **Atendido**, según la nota de resolución del encabezado: `6047e5d` pasa el
> PLL a HSE Bypass, con respaldo en cristal directo y, si ninguno responde,
> en el HSI. Dos cosas que eso deja abiertas. El dato medido de arriba
> caracteriza la configuración **HSI**, que sobrevive como camino de
> respaldo: si HSE no arranca, el instrumento mide con ese +0,41 % y **no hay
> nada en la telemetría que lo diga**, así que conviene transportar la fuente
> de reloj efectiva. Y queda la contraprueba natural del hallazgo: repetir
> B1 y B2 con HSE y verificar, con el mismo método, que el exceso de bloques
> desaparece.

> **Contraprueba del 20/10, y una corrección del método.** B1 y B2 se
> repitieron con HSE: **el exceso proporcional a la duración no está más**.
> Lo que quedó en su lugar es un **déficit fijo de dos o tres bloques** en las
> dos corridas, de 10 s y de 30 s, y eso no es el reloj: un error de escala
> escala con la duración, y una pérdida en los bordes de la corrida no. El
> método «bloques totales sobre duración total» de arriba no sabía
> distinguirlos, y con HSE informaba −0,37 % en 10 s y −0,09 % en 30 s, de
> donde deducía que una línea de 50 Hz se leería 50,19 Hz: falso.
>
> `board_smoke_test.py` mide ahora el tramo **entre la primera y la última
> trama de muestras**, cuenta los bloques de ese tramo con los números de
> secuencia, informa la incertidumbre del resultado y **calla la lectura
> equivalente de 50 Hz cuando el desvío no la supera**. El análisis está en
> [ensayos B1, B2 y B9 con HSE §2](2026-10-20-ensayos-b1-b2-b9-hse.md#2-la-frecuencia-de-muestreo-efectiva-que-informaba-el-script-era-falsa).
>
> Dos cosas que esto deja en claro sobre el dato medido más arriba. La
> medición del 19/10 con HSI **sigue en pie**: ahí el sesgo de borde restaba
> bloques mientras el reloj los sumaba, así que el +0,41 % era una cota
> inferior, como ya decía este punto. Y la contraprueba **todavía no tiene su
> número**: las dos corridas del 20/10 demuestran que el exceso del HSI
> desapareció, pero su frecuencia efectiva salió del método viejo, de modo que
> caracterizar la base de tiempo con HSE pide una corrida nueva con el script
> corregido, y preferentemente larga: la incertidumbre del tramo es un tiempo
> fijo dividido por la duración de la corrida.

## 4. No existe detector de saturación de la cadena analógica

**Prioridad: media.** La barra de estado del instrumento tiene cinco
indicadores. Cuatro salen de detectores reales:

| Indicador | Fuente real |
|---|---|
| `CLP` | prueba de recorte por ventana en `main.c`, muestra ≤ 4 o ≥ 4091, canal por canal |
| `PM` | `adc_acquisition_overrun_count` → `MEAS_FLAG_ADC_DISCONTINUITY` |
| `CAL` | `MEAS_FLAG_CALIBRATION_IDENTITY` |
| `ADQ` | antigüedad del último resultado publicado |

`SAT`, en cambio, se refiere a la **saturación del front-end analógico anterior
al ADC**, y para eso no hay ningún detector en el firmware. Un amplificador
saturado puede entregar una señal perfectamente dentro de 0–3,3 V, de modo que
el detector de clipping del ADC no la ve.

Mostrar `SAT` apagado afirmaría que no hay saturación, y eso no se puede
afirmar. Por eso la pantalla **muestra guiones en gris tenue** en ese lugar en
vez de la sigla apagada (decisión D5 del plan), y no se simula el detector.

### Corrección del 20/10/2026: el detector que se agregó no era éste

El 19/10 se dio el punto por resuelto comparando `V_RMS` contra el 95 % del
fondo de escala del rango activo y encendiendo `SAT` con eso. **Se revirtió.**
La comparación es útil, pero no afirma lo que `SAT` afirma:

| | Qué dice | Qué la causa |
|---|---|---|
| Saturación del front-end | el amplificador dejó de ser lineal | ganancia mal elegida, señal fuera del rango de entrada del IL300/OP77, alimentación insuficiente |
| Sobre-rango | el rango elegido se queda chico | la llave está en una posición demasiado sensible para la señal |

Son independientes en los dos sentidos, y por eso una no puede ocupar el lugar
de la otra:

- Un front-end saturado **recorta** la señal, y lo que llega al ADC después del
  recorte tiene un RMS **menor** que el de la señal verdadera. El detector
  encendía justo cuando el RMS era grande, es decir que podía estar apagado
  precisamente en el caso que pretendía cubrir.
- Y al revés: con un rango chico el RMS supera el umbral aunque toda la cadena
  analógica esté trabajando perfectamente lineal.

Con el detector de rango ocupando `SAT`, la pantalla afirmaba «no hay
saturación del front-end» cada vez que la tensión estaba por debajo del 95 %
del fondo de escala, que es exactamente la afirmación que el punto 4 dice que
no se puede hacer. Por eso **`alarma_sat` vale siempre `MED_ALARMA_SIN_DETECTOR`
otra vez** y el badge vuelve a los guiones.

Lo que sí se conservó es la comparación, con el nombre y el lugar que le
corresponden: un **indicador de rango en el pie**, `Rango: 10V`, que pasa a
rojo en video inverso cuando la tensión se sale del rango activo. Está descrito
en la sección 4.1.

**La tarea de este punto sigue abierta**, y ahora con un lugar libre donde
ponerla: el badge `SAT`. Cuando exista un detector real —el camino razonable
es una comparación en el propio front-end R01, o un criterio de forma de onda
sobre las muestras, como un achatamiento de la cresta que el recorte del ADC
no ve— alcanza con que `medidas_adaptador.c` devuelva `MED_ALARMA_INACTIVA` o
`MED_ALARMA_ACTIVA` en lugar de `MED_ALARMA_SIN_DETECTOR`: la pantalla ya lo
dibuja, y `test_medidas_adaptador.c` verifica hoy que no lo haga antes de
tiempo.

### 4.1. El indicador de rango del pie (20/10/2026)

El pie de la pantalla, que antes tenía el número de página y la ayuda del
botón, muestra ahora el rango activo en el hueco del medio:

```
 Pag 1/3        Rango: 10V        B1: siguiente
```

- Los rótulos son `0.1V`, `1V`, `10V`, `100V` y `220V`, uno por posición de la
  llave.
- **Sin posición válida, `----`.** Entran ahí los dos casos: la bandera
  `MEAS_FLAG_RANGE_UNSTABLE` activa, y un `voltage_range_id` que no
  corresponda a ninguna posición. Con la llave entre dos contactos el
  instrumento no sabe con qué escala está midiendo, y afirmar un rango falso
  haría leer mal todos los números de la pantalla. Es la misma regla de
  guiones que gobierna el resto del instrumento.
- **Un resultado viejo también deja el rango en guiones.** El rango viaja en
  las banderas de la medición, así que con `ADQ:----` lo último que se supo de
  la llave es tan viejo como los números y la llave pudo haberse movido.
- **El sobre-rango pinta el indicador en rojo en video inverso**, y se retiene
  dos segundos como `CLP` y `PM`: con el rango al límite, la ventana que lo
  supera puede caer entre dos refrescos de 250 ms, y lo que hay que poder ver
  es que el rango se quedó chico, no si lo está en este instante exacto.
- El umbral es `0,95 · V_FS/√2` del rango activo, con `V_FS` el fondo de escala
  **de pico** que declara `range_selector.h`.
- **Se evalúa con el RMS de alterna, no con el total.** La continua que mide el
  instrumento es el punto medio de 1,65 V con que el acondicionamiento centra
  la señal en la entrada del ADC: no consume excursión de señal, y contarla
  daría un sobre-rango permanente en los rangos de 0,1 V y 1 V, donde esa
  continua sola ya supera el fondo de escala. `MeasurementView` transporta
  ahora `voltage_ac_rms_v`, que la telemetría ya calculaba.

El indicador vive **fuera del área de contenido**, igual que la barra de
estado, por dos razones: sobrevive a un cambio de página sin repintarse, y el
sobre-rango se ve en el acto aunque llegue con un redibujado en curso.

> **20/10/2026, más tarde — supersede lo de arriba en cuanto a dónde se
> calcula:** por decisión de Enzo el umbral ya no se evalúa en el adaptador. Lo
> calcula el firmware (`range_selector_is_over_range()`, con el RMS de alterna
> y sólo con posición válida) y lo transmite en el bit 12,
> `MEAS_FLAG_VOLTAGE_OVER_RANGE`. La pantalla conserva la retención de 2 s y su
> descarte al cambiar de rango; el visor muestra el mismo aviso. El umbral vive
> en un solo lugar y las dos interfaces no pueden discrepar.

## 5. `MEAS_FLAG_INVALID` está activa de forma permanente

**Prioridad: baja, es informativo.**

`base_measurement_flags()` activa `MEAS_FLAG_INVALID` en cada medición, porque
`CALIBRATION_VALIDATED` y `PHASE_CALIBRATED` son `0` en `main.c`. Se revisaron
las ocho asignaciones de esa bandera y en todas viene acompañada de una bandera
específica, así que por sí sola no aporta información.

La pantalla, por lo tanto, **no la usa como regla global**: si lo hiciera,
estaría siempre en guiones y el instrumento no serviría de nada. Toma la validez
de las banderas específicas e informa la falta de calibración con `CAL:PEND`,
que es exactamente lo que significa.

Pero sí invalida **todas** las magnitudes cuando la invalidez no se puede
atribuir a ninguna magnitud concreta, por cualquiera de estas dos vías:

1. **Un bit de `flags` que el adaptador no conoce**, con o sin
   `MEAS_FLAG_INVALID`. Si no se sabe qué significa el bit, tampoco se sabe si
   los números siguen valiendo.
2. **`MEAS_FLAG_INVALID` sin ninguna de las ocho causas conocidas.**

Hacen falta las dos. La regla 2 por sí sola **no sirve mientras falte la
calibración**: `MEAS_FLAG_CALIBRATION_IDENTITY` está siempre activa, de modo que
la condición nunca se cumple y una causa nueva pasaría inadvertida.

> ### Lo que esto te pide al agregar una causa de invalidez
>
> **Cada causa nueva necesita su propio bit, además de `MEAS_FLAG_INVALID`.**
> El display no puede distinguir dos causas que comparten bandera: si una causa
> nueva se apoya sólo en `MEAS_FLAG_INVALID`, queda indistinguible de la falta
> de calibración, que es permanente.
>
> El caso concreto es el **selector físico de rango**. Su especificación dice
> que invalida las mediciones mientras no haya una posición única estable, y no
> define una bandera propia para eso. Tal como está, durante un cambio de rango
> la pantalla no tendría forma de saber que los valores no sirven. Con la regla
> 1 queda cubierto igual en cuanto el selector active cualquier bit nuevo, pero
> lo correcto es darle un bit explícito, por ejemplo
> `MEAS_FLAG_RANGE_UNSTABLE`, y sumarlo a `FLAGS_CAUSAS_CONOCIDAS` en
> `Core/Src/medidas_adaptador.c`.
>
> **Y la contracara:** si alguna vez se transportan **datos** en `flags` en
> lugar de anomalías, esos bits hay que sumarlos a `FLAGS_CONOCIDAS`, o la
> regla 1 va a dejar la pantalla en guiones de forma permanente. Hay un caso ya
> especificado y todavía no implementado: el mismo documento del selector
> reserva los **bits 8..10 para `voltage_range_id`** (`0..5`). El día que eso se
> implemente, hay que agregar esa máscara de tres bits a `FLAGS_CONOCIDAS`: es
> una línea. Se dejó así a propósito, porque de las dos formas de fallar, ésta
> es la segura: la pantalla se va a guiones en vez de mostrar números que no
> puede respaldar, y el síntoma es inmediato y evidente.

Las nueve banderas que el adaptador conoce hoy están en `FLAGS_CONOCIDAS`, y las
ocho que puede atribuir a una magnitud concreta en `FLAGS_CAUSAS_CONOCIDAS`,
ambas en `Core/Src/medidas_adaptador.c`. `Core/Src/display_tft.c` verifica con
nueve `_Static_assert` que sus valores coincidan con los de `telemetry.h`.

> **Supersedido el 20/10/2026.** Las dos listas se mudaron a
> `medidas_adaptador.h` como `MEDIDAS_FLAGS_REGISTRADAS` y `MEDIDAS_FLAGS_CAUSAS`,
> e incluyen los bits 12 y 13. `telemetry.h` define `MEAS_FLAG_DEFINED_MASK`
> con todos sus bits, y `display_tft.c` exige con `_Static_assert` que sea igual
> a `MEDIDAS_FLAGS_REGISTRADAS`: **un bit definido y no registrado ya no deja la
> pantalla en guiones, rompe el build.** `tests/test_telemetry_flags.py` cubre
> lo que la compilación no ve (un `MEAS_FLAG_*` olvidado en la máscara) y que el
> visor y el smoke test conozcan cada bit. La regla de que un bit desconocido
> invalida todo se mantiene. Ver
> [§4 del estado del 20/10](2026-10-20-banderas-sobre-rango-y-reloj.md#4-registro-de-bits).

## 6. Lo que la pantalla muestra hoy no son volts ni amperes

**Prioridad: baja, es informativo, y es consecuencia del punto 3 y de la
calibración pendiente.**

Con `VOLTAGE_CAL_GAIN = 1.0f` y `VOLTAGE_CAL_OFFSET = -1.65f`, lo que
`voltage_rms_v` entrega son **volts en el pin del ADC**, no volts de línea. Lo
mismo con la corriente, y las potencias son el producto de esos dos.

En la práctica, con 220 V de línea la pantalla va a mostrar algo del orden de
`0.500` y no `220.00`. Es correcto que sea así, y `CAL:PEND` lo declara, pero
conviene no sorprenderse en el banco.

> **Corrección del 20/10/2026 — esto vale hoy sólo para la corriente.** Desde
> que el selector físico de rango está integrado, cada cambio de posición
> carga en el canal de **tensión** la ganancia nominal del rango
> (`range_selector_get_calibration()`), que para 10 V es `10,0 / 1,65 = 6,06`.
> Con 2 Vpp en `PA0` y el rango de 10 V, la pantalla lee **≈ 4,29 V**, no
> 0,707. El canal de **corriente** sí sigue en identidad, con
> `CURRENT_CAL_GAIN = 1.0f`. Las dos cosas y lo que implican para las potencias
> están en el punto 8.

> **20/10/2026 — V e I con el RMS de alterna.** Por decisión de Enzo la
> pantalla muestra `voltage_ac_rms_v` y `current_ac_rms_a` en lugar del RMS
> total, de modo que V, I, S y FP cierran entre sí. Lo dicho arriba sobre las
> unidades sigue valiendo.

Es también la razón por la que `medidas_t` guarda V, I, P, Q, S y D en
**mili-unidades** y el formateador elige los decimales según la magnitud: con un
solo decimal esos valores se leerían `0.5` y `0.2` y no habría con qué
compararlos contra el visor de la PC. El mismo campo de seis caracteres muestra
`0.500` sin calibrar y `230.10` calibrado.

## 7. La telemetría depende de la latencia del lazo principal

**Prioridad: media. Apareció en el ensayo B2 del 18/10/2026 y ya está
mitigado del lado de la pantalla, pero la causa raíz sigue en pie.**

B2 (30 s pulsando `B1` unas tres veces por segundo) dio **7 saltos de
secuencia**, con 0 tramas inválidas y `PM` nunca encendido. No se perdieron
muestras: lo que se perdió fueron tramas, descartadas por `telemetry.c` con
los dos buffers de transmisión ocupados. El análisis completo, con los
números del enlace y del SPI, está en
[el diagnóstico del 19/10](2026-10-19-diagnostico-saltos-de-secuencia-b2.md).

El mecanismo, en una línea: **`telemetry.c` sólo arranca la transmisión
siguiente cuando el lazo principal llama a `telemetry_poll()`**.
`telemetry_uart_tx_complete()` libera el buffer y baja `uart_tx_busy`, pero no
encadena nada. Cada iteración que bloquea *T* milisegundos deja entonces la
UART inactiva hasta *T* milisegundos después de terminar cada trama, de modo
que el tiempo que tarda cualquier otra tarea del lazo **se le resta al enlace**.
Con una trama de muestras cada 12,8 ms que ocupa 5,79 ms, el 45 % de ocupación
nominal pasaba al 83 % durante un cambio de página, y cuando el cambio
coincidía con el cierre de una ventana de medición —que encola dos tramas de
una vez, cada 200 ms— los dos buffers no alcanzaban.

La pantalla ya bajó su techo de bloqueo por iteración de 4,83 ms a 1,74 ms
—1,13 ms de la etapa más cara más 0,61 ms del refresco completo de la barra y
el pie que puede caer encima—, con el presupuesto verificado etapa por etapa
en `test_tft_layout.c`, y con eso la cuenta cierra con 2,7 ms de margen. Pero el acoplamiento sigue ahí, y
cualquier tarea futura del lazo lo vuelve a tensar.

**Tareas sugeridas**, en orden de relación beneficio/riesgo:

1. **Llamar a `telemetry_poll()` al final de
   `telemetry_uart_tx_complete()`.** Vuelve la telemetría insensible a la
   latencia del lazo. El `uart_tx_busy` que ya existe hace la llamada segura
   desde las dos partes: el lazo sale de `telemetry_poll()` sin tocar nada si
   el flag está alto, y el ISR sólo puede correr mientras hay una
   transmisión en curso, es decir con el flag alto.
2. **Un tercer buffer de transmisión.** 536 bytes de RAM sobre los 128 KB del
   F446. Convierte el pico de dos tramas del cierre de ventana en latencia en
   vez de pérdida.
3. **Transportar `telemetry_dropped_frame_count`.** El contador existe y se
   mantiene, pero no sale de la placa: la PC no puede distinguir una trama
   descartada por el firmware de unos bytes perdidos en la PC, porque las dos
   se ven como un salto de secuencia. Hoy se deduce de que no haya ninguna
   trama inválida, que es un argumento sólido pero indirecto. Requiere
   versionar el formato y tocar el visor, así que va último.

> **Decisión del 20/10/2026: `telemetry.c` no se toca.** La repetición de B2
> con la pantalla acotada dio 0 saltos, y B1, B2 y B9 con HSE también. La tarea
> 1 de arriba —llamar a `telemetry_poll()` desde
> `telemetry_uart_tx_complete()`, es decir encadenar la transmisión desde la
> interrupción— queda anotada como **mejora futura**, igual que las tareas 2 y
> 3. Conviene retomarla antes de sumar trabajo al lazo principal.

Dos cosas que este hallazgo dejó hechas y que conviene conocer:

- **`tests/test_telemetry_buffer_drop.c` ya corre en host.** Estaba escrito
  desde el 29/09 como harness del hallazgo F01 de la auditoría del 28/09,
  pero nunca se había ejecutado por falta de compilador. Ahora se compila
  contra los sustitutos de `tests/host_stubs` y entra en
  `python tools/build_firmware.py --test`: demuestra que con los dos buffers
  ocupados la trama se descarta consumiendo la secuencia, y que la siguiente
  sale con un hueco.
- **`board_smoke_test.py` cuenta las ventanas con `ADC_DISCONTINUITY`** —y con
  cada una de las otras ocho banderas— durante toda la corrida, además de las
  tramas faltantes, las esperadas por duración y la frecuencia de muestreo
  efectiva. Es lo que separa una pérdida de muestras de una pérdida de tramas
  sin tener que interpretar nada.

## 8. Tres cosas del selector y de la calibración que hay que confirmar

**Prioridad: media. Abiertas el 20/10/2026 al poner el indicador de rango en
el pie. Ninguna bloquea la pantalla, pero las tres cambian lo que el
instrumento afirma, y ninguna se puede resolver desde el display.**

### 8.1. ¿Qué significa `voltage_range_id = 0` con la posición inválida?

`base_measurement_flags()` codifica siempre
`MEAS_FLAG_ENCODE_VOLTAGE_RANGE(range_selector_get_active(...))`, y
`range_selector_get_active()` devuelve el **rango de respaldo** —10 V— cuando
la llave está abierta o en rebote. En paralelo activa `MEAS_FLAG_RANGE_UNSTABLE`.
De modo que hoy, con la llave al aire, la telemetría transporta
`voltage_range_id = 3` (que es un rango real) junto con la bandera que dice que
no hay que creerle.

La pantalla resuelve la ambigüedad dándole prioridad a la bandera: con
`RANGE_UNSTABLE` muestra `----` sin mirar el identificador. Pero quedan dos
preguntas que son tuyas, no del display:

1. ¿Conviene que el identificador transporte **`0`** cuando no hay posición
   válida, en vez del rango de respaldo? Sería más honesto —`VOLTAGE_RANGE_ADC_DIRECT`
   ya ocupa el 0— y haría que el dato se interprete igual sin tener que mirar
   dos campos. El riesgo es que `0` hoy significa «ADC directo», que es un
   modo legítimo, así que habría que elegir: o reservar el 0 para «sin
   posición» o agregar un séptimo valor.
2. ¿El **procesamiento** usa también el rango de respaldo mientras la posición
   es inválida? Si lo hace, las magnitudes de esas ventanas se calculan con la
   ganancia de 10 V, lo cual está bien porque de todos modos se invalidan,
   pero conviene que esté dicho en algún lado.

El display funciona con cualquiera de las dos respuestas: lo que necesita es
que la respuesta exista y esté documentada.

> **Respuesta de Enzo (20/10/2026):** queda como está —no se reserva el 0 ni se
> agrega un séptimo valor— y se documenta la semántica: **`range_id` es el
> rango cuya calibración se aplicó, y `RANGE_UNSTABLE` dice si corresponde a
> una posición leída.** Eso responde también la pregunta 2: el procesamiento
> usa la calibración del último rango aceptado, que con la llave abierta desde
> el arranque es la de 10 V.
>
> Al documentarlo apareció que el código no lo cumplía: con la llave abierta
> más de 100 ms, `range_selector_get_active()` cae a 10 V mientras la
> calibración sigue siendo la del último rango aceptado, y eso era lo que se
> transmitía. Con el acuerdo de Francisco, `main.c` transmite ahora el rango
> aplicado (`applied_voltage_range`). Con posición válida no cambia nada. Queda
> por verificarlo en la placa: ver
> [§5 del estado del 20/10](2026-10-20-banderas-sobre-rango-y-reloj.md#5-range_id-con-posición-inválida).

### 8.2. `CALIBRATION_IDENTITY` está activa, pero el canal de tensión ya tiene ganancia

`main.c` define `CALIBRATION_VALIDATED = 0U`, así que
`base_measurement_flags()` activa `MEAS_FLAG_CALIBRATION_IDENTITY` en cada
medición y la pantalla muestra `CAL:PEND`. Pero el canal de tensión **ya no
está en identidad**: desde que existe el selector, cada cambio de posición
llama a `range_selector_get_calibration()` y carga una ganancia real, que para
el rango de 10 V es `10,0 / 1,65 = 6,0606`.

Las dos cosas no son contradictorias si `CALIBRATION_IDENTITY` se lee como «no
hay calibración **trazable**», que es probablemente lo que querés decir: la
ganancia es nominal, calculada del divisor de diseño, y no está verificada
contra el Fluke 435-II. Pero el nombre dice otra cosa, y hay una consecuencia
práctica inmediata: **en el banco, con el rango de 10 V, la pantalla ya no
muestra volts en el pin del ADC.** Con 2 Vpp en `PA0` lee ≈ 4,29 V, no 0,707.
Eso contradice lo que dice hoy la sección 6 de este documento y lo que dice el
README.

Lo que haría falta decidir: o la bandera pasa a llamarse por lo que afirma
—algo como `CALIBRATION_UNTRACEABLE`—, o se agrega una segunda bandera que
distinga «identidad» de «nominal sin verificar». La pantalla puede mostrar las
dos cosas distintas; hoy no puede, porque le llega una sola.

> **Respuesta de Enzo (20/10/2026):** ninguna de las dos. El bit no cambia y se
> documenta que significa **«calibración no validada para el rango activo»**
> (`telemetry.h`, `main.c`, `medidas.h` y `PROTOCOL.md`); el visor dejó de
> decir «calibración en identidad». La calibración por rango queda como tarea
> aparte:

> **Tarea abierta — calibración por rango (20/10/2026).** El bit se queda como
> está y significa «calibración no validada para el rango activo». Lo que
> falta es la calibración misma: ganancia y offset de cada uno de los cinco
> rangos del canal de tensión, verificados contra el Fluke 435-II, con su
> incertidumbre, y guardados de modo que `CALIBRATION_VALIDATED` pueda
> decidirse **por rango** y no con una constante global. Mientras falte para el
> rango activo, el bit sigue encendido. Va aparte de la integración de la
> pantalla, igual que la del canal de corriente (8.3).

### 8.3. El canal de corriente sí sigue en identidad

`CURRENT_CAL_GAIN = 1.0f`, y el selector no toca ese canal. De modo que con el
rango de 10 V la tensión sale escalada por 6,06 y la corriente no sale escalada
por nada: **la potencia que muestra la pantalla es el producto de una magnitud
con ganancia nominal por otra en volts de pin.** No es volts × amperes ni
volts-de-pin × volts-de-pin: es una mezcla, y no tiene unidad física.

No es un error de la pantalla ni del selector; es el estado intermedio
esperable mientras la calibración de corriente está pendiente. Pero conviene
decidir si vale la pena que el canal de corriente tome también su escala
nominal —la pinza SCT-013-100 da 1 V por 100 A, así que la ganancia nominal es
inmediata— para que P, Q, S y D vuelvan a tener unidad mientras llega la
calibración trazable. Si no, conviene dejar anotado que las potencias no son
comparables con nada hasta entonces.

> **Tarea abierta — calibración del canal de corriente (20/10/2026).** Queda
> como tarea aparte, junto con la calibración por rango de 8.2: escala de la
> SCT-013-100 a través del AFE R01, verificada contra el Fluke 435-II. Hasta
> entonces P, Q, S y D no tienen unidad física y `CAL:PEND` sigue encendido.

Relacionado: la pinza física disponible es la **SCT-013-100** y el diseño P0
de R01 había seleccionado la **SCT-013-060**; la referencia está en
[la propuesta de calibración de corriente](../specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md).

## 9. Choques entre los protocolos de calibración y el firmware

Agregado el 21/10/2026. Los protocolos son
[canal de tensión](../calibration/protocolo-calibracion-canal-tension.md),
[canal de corriente](../calibration/protocolo-calibracion-canal-corriente.md) y
[desfasaje angular](../calibration/protocolo-calibracion-desfase-angular.md),
con su [auditoría](../calibration/2026-10-21-auditoria-protocolos-calibracion.md).
El procedimiento de banco —presets, puntos, planillas, regresión, criterios
de aceptación— no está en discusión; lo que choca es **cómo se cargan los
resultados en el firmware**.

| # | Qué dice el protocolo | Con qué choca |
|---|---|---|
| 9.1 | Tensión, §8: escribir los pares $(m_k, 	ext{offset}_k)$ de cada escala en un `switch` dentro de `range_selector_get_calibration()`. Corriente, §7: escribirlos en `CURRENT_CAL_GAIN` y `CURRENT_CAL_OFFSET` de `main.c`. | `range_selector_get_calibration()` ya no tiene `switch`: calcula la calibración **nominal** de cada rango desde el fondo de escala, y `test_medidas_adaptador.c` la fija a mano (`2fe8555`). Si los coeficientes medidos reemplazan a los nominales en el código, se pierde el respaldo y no queda forma de saber, en la placa, qué rango está calibrado y cuál no. `CalibrationRecord` existe para eso, pero hoy guarda un solo par por canal. |
| 9.2 | Tensión, §8, y corriente, §7.3: después de la validación conjunta, `#define CALIBRATION_VALIDATED 1U` en `main.c`. | La decisión de Enzo del 20/10 (punto 8.2): `CALIBRATION_IDENTITY` significa **«calibración no validada para el rango activo»** y se decide **por rango**, no con una constante global. Con el `#define` en 1, el bit se apagaría también en los rangos que nunca pasaron por el banco. |
| 9.3 | Desfasaje, §4.2: asignar `CURRENT_CHANNEL_DELAY_US` y, cumplida la Etapa B, `#define PHASE_CALIBRATED 1U`. | `main.c` descarta la macro con `(void)CURRENT_CHANNEL_DELAY_US;`: no hay compensación de retardo en `signal_processor.c`. El protocolo ya lo advierte (HF-01), pero el paso queda escrito como si bastara con cambiar el número. Apagar `PHASE_UNCALIBRATED` antes de que el retardo se aplique haría que la pantalla y el visor muestren el signo de Q1 como válido sin compensación, y la Etapa B no se puede correr sin ella. |

> **Respuesta de Enzo (21/10/2026):** está de acuerdo con los tres choques y
> pidió que los resolvamos nosotros.

> **Tarea abierta — PR aparte (21/10/2026).** No entra en el PR #6, que sigue
> siendo la integración de la pantalla. Se trabaja en
> `feat/calibracion-por-rango`, creada desde `feat/pantalla-tft`, con el plan
> en `docs/superpowers/plans/2026-10-21-calibracion-por-rango.md` de esa rama:
> coeficientes por rango en `CalibrationRecord` —los cinco de tensión y los de
> `CurrentRangeId`— con la nominal como respaldo; `CALIBRATION_IDENTITY`
> decidido por el rango activo; `CURRENT_CHANNEL_DELAY_US` aplicado en la
> medición antes de poder apagar `PHASE_UNCALIBRATED`; y la corrección de los
> pasos de incorporación al firmware de los tres protocolos.

> **Resuelto en firmware y en los protocolos (24/10/2026), PR #11 integrado el 26/10 (b5650e7).** Los tres choques quedan resueltos en `feat/calibracion-por-rango`;
> ver el [estado del 24/10](2026-10-24-calibracion-por-rango.md).
> - **9.1:** el registro v2 guarda un par por `VoltageRangeId` y por
>   `CurrentRangeId`, compilado en `calibration_data.c` desde un JSON de
>   [`docs/calibration/datos/`](../calibration/datos/README.md);
>   `range_selector_get_calibration()` sigue siendo la nominal de respaldo.
> - **9.2:** `CALIBRATION_VALIDATED` y `PHASE_CALIBRATED` ya no existen; los
>   bits 3 y 4 los decide `calibration_table_flags()` por rango.
> - **9.3:** el retardo se aplica con un filtro de retardo fraccionario y sólo
>   en las escalas con la fase validada (100 V y 220 V).
>
> Los protocolos conservan su procedimiento de banco; los pasos de carga
> anteriores quedan marcados como supersedidos. **Ningún coeficiente medido
> está cargado:** el registro sigue vacío hasta que el banco apruebe una
> calibración.

> **Segunda respuesta de Enzo (24/10/2026)** sobre lo que quedaba del rework
> de `R7` ([plan, «Segunda respuesta de Enzo»](../superpowers/plans/2026-10-21-calibracion-por-rango.md#segunda-respuesta-de-enzo-2410)):
> - **`R9` sin tocar; `R8` y `R10` como el 17/10.** Vale la predicción del
>   reposo de `PA0`: unos 1,52 V si `R8` es de 3k3, o unos 1,70 V si es de
>   5k. El valor de `R8` sigue sin confirmar. M2 confirma la predicción y,
>   por el valor que mida, identifica `R8`. La media de 1,8177 V del 19/10
>   no encaja con ninguna de las dos y queda para M2. No es un efecto del
>   recorte: en esa captura `CH0` fue de 2009 a 2498 cuentas (29/10).
> - **Pin de `J15`:** no se sabe. M2 mide en el pin `A0` de la NUCLEO. El
>   pin se determina con el multímetro en continuidad, con el AFE sin
>   alimentación, y con eso se corrige el protocolo de tensión.
> - **×13,5 o 100 A, y la fecha de M1 y M2:** quedan para más adelante.
>   Las dos ventanas de ganancia de corriente siguen como están.
