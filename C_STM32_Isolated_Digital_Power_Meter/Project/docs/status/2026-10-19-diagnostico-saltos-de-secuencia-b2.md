# Diagnóstico de los saltos de secuencia del ensayo B2 — 19 de octubre de 2026

- **Autor del trabajo:** Francisco
- **Rama:** `feat/pantalla-tft`
- **Alcance:** los 7 saltos de secuencia que apareció el ensayo B2 al pulsar
  `B1` unas tres veces por segundo, en `firmware/stm32-f446re-power-meter`
- **Qué NO se tocó:** reloj, ADC, TIM2, DMA de la medición, constantes de
  calibración, algoritmos de DSP y `telemetry.c`

Documentación relacionada:
[hallazgos para Enzo](2026-10-18-pendientes-enzo-integracion-tft.md) ·
[plan de la integración](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md) ·
[prueba de descarte por buffer UART](../audits/evidence/2026-09-29-telemetry-buffer-drop.md)

---

## 1. Lo que se observó en la placa

| Ensayo | Resultado |
|---|---|
| **B1** — 10 s sin tocar nada | 785 bloques, 0 tramas inválidas, **0 saltos** |
| **B2** — 30 s pulsando `B1` ~3 veces por segundo | 2351 bloques, 0 tramas inválidas, **7 saltos**, `PM` nunca encendido |
| **B5** — entrada abierta | guiones en f, Q, D, THDu, THDi e ind/cap |
| **B6** — `A0` a 3V3 y a GND | `CLP` en rojo y guiones donde corresponde |
| **B7** — reset | vuelve a `RUN` con números; `INIT` no se alcanzaba a ver |

Los saltos aparecen **sólo** al cambiar de página: la misma corrida sin tocar
el botón da cero. Noventa pulsaciones produjeron siete saltos, es decir uno
cada trece cambios de página: no es un fallo determinista sino una
coincidencia, y eso es parte del diagnóstico.

### Repetición de B2 con la corrección

| Ensayo | Resultado |
|---|---|
| **B2** — 30 s pulsando `B1` ~3 veces por segundo | 30,06 s, **2358 bloques** (esperados ~2349), **0 saltos**, **0 tramas faltantes**, **0 de 151 ventanas con `ADC_DISCONTINUITY`** ✅ |

La única trama inválida fue la primera, «trama COBS truncada», porque el
script empezó a leer a mitad de una trama. Eso era el script, no el enlace, y
ya no ocurre: ahora descarta lo que llega antes del primer delimitador.

Se reverificaron además **B5** —FP en guiones con la entrada abierta— y **B7**
—`ADQ:INIT` visible después del reset—, el cambio de página sin restos de la
anterior, y `CLP` retenido unos 2 s después de soltar `A0` de 3V3.

**Los 2358 bloques son nueve más que los esperados por duración, un 0,4 %.**
No es pérdida ni ganancia de muestras: es la base de tiempo de la placa, que
corre ese 0,4 % rápida porque el PLL se alimenta del HSI. El script informa
ahora la frecuencia de muestreo efectiva, y el análisis está en
[hallazgos para Enzo §3](2026-10-18-pendientes-enzo-integracion-tft.md#3-el-reloj-sigue-en-hsi-la-frecuencia-y-el-muestreo-heredan-su-error).

> **Nota del 20/10.** Esta comparación —bloques recibidos contra bloques
> esperados por duración— mezcla el reloj de la placa con lo que el script
> pierde en los bordes de la corrida, que son dos o tres bloques. Acá el sesgo
> de borde iba **en contra** del efecto, así que el exceso del HSI es al menos
> el informado y el diagnóstico se sostiene; pero el cálculo de frecuencia
> efectiva del script se corrigió, y con él la cifra que hay que citar. Ver
> [ensayos B1, B2 y B9 con HSE §2](2026-10-20-ensayos-b1-b2-b9-hse.md#2-la-frecuencia-de-muestreo-efectiva-que-informaba-el-script-era-falsa).

## 2. ¿Se perdieron muestras o se perdieron tramas?

Son dos pérdidas distintas y no se arreglan igual, pero desde la PC se ven
iguales: el firmware consume un número de secuencia en los dos casos, de modo
que el receptor observa un hueco sin saber de qué lado se produjo.

Tres evidencias dicen que **no se perdieron muestras**:

1. **`PM` nunca se encendió.** Ese indicador sale de
   `adc_acquisition_overrun_count` a través de `MEAS_FLAG_ADC_DISCONTINUITY`,
   que es la bandera que el firmware activa cuando desborda la cola de
   bloques del ADC.
2. **La cuenta de bloques cierra.** 2351 bloques en 30 s son los
   ~78,1 bloques/s que corresponden a 128 muestras por canal a 10 kHz.
3. **La cola del ADC tiene tres bloques de profundidad**, es decir 38,4 ms de
   margen, y ninguna iteración del lazo se acerca a ese número (sección 3).

Y una dice que **lo que se perdió fue una trama entera**: las 0 tramas
inválidas. Unos bytes perdidos en la PC habrían partido alguna trama y roto
su CRC o su longitud. Siete huecos limpios, sin una sola trama inválida, es
la firma de tramas que nunca se transmitieron.

El mecanismo exacto está ahora **demostrado en host**, no sólo razonado:
`tests/test_telemetry_buffer_drop.c` enlaza `telemetry.c` con un doble de la
transmisión por DMA, ocupa los dos buffers, encola una tercera trama y
comprueba que se descarta consumiendo la secuencia, de modo que la trama
siguiente sale con la secuencia 3 y el receptor ve el salto. Ese harness
estaba escrito desde el 29/09 como hallazgo F01 de la auditoría del 28/09,
pero nunca se había ejecutado por falta de compilador; ahora corre en cada
`python tools/build_firmware.py --test`.

Para que B2 pueda **medirlo** en vez de deducirlo, `board_smoke_test.py`
ahora cuenta, durante toda la corrida:

- las ventanas de medición que llegan con `ADC_DISCONTINUITY` (y con cada una
  de las otras ocho banderas);
- las tramas faltantes, sumando el tamaño de cada salto, no sólo cuántos
  saltos hubo;
- las tramas de cada tipo recibidas contra las esperadas por la duración.

Con eso imprime un diagnóstico explícito, y falla la corrida si hubo
discontinuidades. Si B2 vuelve a dar saltos, los dos números separan las
causas sin tener que interpretar nada.

## 3. Por qué el redibujado por etapas no alcanzaba

El redibujado por etapas resolvía el problema que tenía a la vista: no
bloquear el lazo los 26 ms que cuesta limpiar el área de contenido de una
sola vez. Y para la **adquisición** alcanzaba de sobra. Lo que no estaba en
el cálculo es la **telemetría**.

### 3.1. Cuánto bloquea realmente cada iteración

El costo de dibujar es proporcional a los píxeles transmitidos, porque el
driver espera a que el DMA del SPI termine (`ili9341_transmit_wait()`). Con
el SPI1 a 42 MHz y 16 bits por píxel, cada píxel son **0,381 µs**. Los
píxeles por etapa los mide ahora `test_tft_layout.c` contra el sustituto del
driver, etapa por etapa:

| Etapa del diseño anterior | Píxeles | Tiempo |
|---|---|---|
| Una de las 8 franjas de limpieza (240 × 36) | 8640 | **3,29 ms** |
| La etapa final de rótulos (página 1) | 8184 | 3,12 ms |
| El primer tick posterior, que repintaba los seis campos (página 2) | 12 690 | **4,83 ms** |

Esa última fila es la peor, y no era una etapa: era el tick que seguía al
cambio de página. `ui_field_init()` deja los campos con `force`, así que el
primer tick los pintaba completos **en una sola llamada**.

### 3.2. Qué le pasa a la cola de telemetría

Un bloque de muestras se encola cada 12,8 ms y ocupa el enlace 5,79 ms:
534 bytes (530 de trama más COBS y el delimitador) a 921600 baud, 8N1, son
10,85 µs por byte. El enlace está ocupado un 45 % de forma permanente, lo que
parece holgado.

El detalle que importa es que **`telemetry.c` no encadena la transmisión
siguiente desde la interrupción**: `telemetry_uart_tx_complete()` libera el
buffer y baja `uart_tx_busy`, pero quien arranca la trama siguiente es
`telemetry_poll()`, llamado desde el lazo principal. Cada iteración que
bloquea *T* milisegundos deja entonces la UART **inactiva hasta T
milisegundos** después de terminar cada trama. El tiempo de dibujo no se
suma al del enlace: se le resta al enlace.

Con eso, la ocupación efectiva del enlace durante un cambio de página:

| Situación | Cuenta | Ocupación de los 12,8 ms |
|---|---|---|
| Régimen, lazo libre | 5,79 | 45 % |
| Cambio de página, etapas de 3,29 ms | 5,79 + 3,29 | 71 % |
| El tick que repintaba los seis campos | 5,79 + 4,83 | 83 % |

Y el caso que falla: **cada 200 ms la medición cierra una ventana y encola
dos tramas de una vez**, la de potencias (76 bytes, 0,83 ms) y la de
muestras. En ese período hay dos transmisiones y por lo tanto dos tiempos
muertos:

```
5,79 + 0,83 + 3,29 + 4,83  =  14,7 ms   >  12,8 ms disponibles
```

El enlace queda debiendo ~1,9 ms, es decir una trama en cola. Y
`telemetry.c` tiene **dos** buffers de transmisión: uno transmitiendo y uno
en espera no dejan lugar para la tercera trama, que se descarta consumiendo
un número de secuencia. Ése es el salto.

Que sea marginal explica la estadística observada: un cambio de página dura
unos 34 ms, o 2,7 períodos de bloque, y una ventana se cierra cada 15,6
bloques, así que alrededor del 17 % de los cambios de página coinciden con un
cierre de ventana. Noventa pulsaciones dan unas quince coincidencias, y se
observaron siete saltos. El orden de magnitud cierra.

La secuencia más probable del descarte es que la trama de potencias se quede
con el último buffer libre y la de muestras sea la descartada, porque
`process_adc_block()` encola primero las potencias. Los contadores nuevos del
smoke test lo dicen sin ambigüedad: cuentan las tramas de cada tipo
recibidas contra las esperadas.

## 4. La corrección

Dos palancas eran posibles. La que **no** se tocó: `telemetry.c`, dándole un
tercer buffer o encadenando la transmisión desde la interrupción. Es más
robusta, porque vuelve a la telemetría insensible a la latencia del lazo,
pero es un módulo de la cadena de medición y queda como recomendación para
Enzo (sección 6).

La que se aplicó, enteramente del lado de la pantalla: **bajar el techo de
lo que una etapa puede bloquear**, de 4,83 ms a 1,13 ms.

- Las franjas de limpieza pasan de 8 de 36 filas a **29 de 10 filas**: 2400
  píxeles, 0,91 ms cada una. Los 26,2 ms de limpieza no cambian; se reparten
  más fino.
- Los rótulos de cada página se dibujan en **pasos declarados por la página**
  (5, 3 y 4 pasos), uno o dos rótulos cada uno. El paso más caro es
  "Potencia activa", 15 celdas de 11×18: 2970 píxeles, 1,13 ms.
- Los campos se repintan **uno por etapa**. El más caro es la potencia activa
  de la página 1, 7 celdas de 16×26: 2912 píxeles, 1,11 ms.
- El repintado ya no espera al tick siguiente: la etapa que inicializa los
  campos (sin SPI) les volca las últimas medidas, de modo que cada campo se
  pinta una sola vez y ya con su valor. Ésa es la etapa de 4,83 ms que
  desaparece.

El tope quedó escrito como `PANTALLAS_ETAPA_PIXELES_MAX` (3000 píxeles,
1,15 ms) y `test_tft_layout.c` lo verifica **etapa por etapa en los tres
cambios de página**, con el texto más largo que el instrumento puede
mostrar. Una etapa que se pase hace fallar la prueba y dice cuál es.

Medido por esa prueba, el cambio de página completo:

| Página | Etapas | SPI total | Etapa más cara |
|---|---|---|---|
| 1 | 41 | 33,3 ms | 2970 px — 1,13 ms |
| 2 | 39 | 33,1 ms | 2646 px — 1,01 ms |
| 3 | 37 | 31,2 ms | 2056 px — 0,78 ms |

Una iteración puede además refrescar la barra de estado sobre la etapa que le
toque: `display_tft_poll()` ya no suspende el refresco durante el redibujado,
porque la barra vive fuera del área de contenido y una alarma no tiene por qué
esperar. Son 23 celdas de 7×10 en el peor caso —las seis de la barra, el
número de página y el indicador de rango del pie, cambiando a la vez—, 1610
píxeles, 0,61 ms. El peor bloqueo de una iteración queda entonces en
**1,74 ms**, y la cuenta del cierre de ventana pasa a:

```
5,79 + 0,83 + 1,74 + 1,74  =  10,1 ms   <  12,8 ms disponibles
```

Quedan 2,7 ms de margen en el peor período, y la ocupación máxima del enlace
durante un cambio de página baja de 83 % a 59 %. El tick más caro que sigue
existiendo —el de la ventana en que todas las magnitudes cambian a la vez, por
ejemplo cuando pasan todas a guiones— mide 11 722 píxeles, 4,47 ms, y la
prueba lo acota: es un caso aislado, no coincide con un cambio de página, y
entra en el período de un bloque con 8 ms de sobra.

> **Actualizado el 20/10/2026.** El indicador de rango del pie agrega cuatro
> celdas de 7×10 al refresco que puede caer sobre una etapa, de 19 a 23: el
> peor bloqueo de una iteración pasó de 1,64 ms a 1,74 ms y el margen del
> cierre de ventana de 2,9 ms a 2,7 ms. El tope por etapa no cambió, y
> `test_tft_layout.c` sigue midiéndolo etapa por etapa. Las cifras de arriba
> ya son las nuevas.

**Esto es un presupuesto calculado y verificado en host, no una medición en
placa.** La medición en placa es B2 dando 0 saltos, y la repetición del 19/10
los dio (sección 1).

## 5. Las otras dos correcciones de la misma tanda

### 5.1. El FP se va a guiones sin fundamental

Con la entrada abierta, la pantalla mostraba FP = 0,874 en una página y 0,851
en otra, mientras el script informaba entre 0,52 y 0,78 **en la misma
corrida**. No era un error de conversión: es que FP = P/S sale de las
magnitudes **totales**, y con la entrada abierta son dos ruidos. El cociente
de dos ruidos da un número perfectamente plausible y distinto en cada
ventana.

`MEAS_FLAG_FUNDAMENTAL_INVALID` significa que no hay fundamental detectable
(f₁ fuera de 30–100 Hz, V₁ < 1 mV o I₁ < 1 mA). Sin fundamental, "factor de
potencia" no se refiere a nada, así que ahora el campo muestra guiones, igual
que Q, D e ind/cap. P y S siguen siendo válidas: son el valor medio y el
producto de los RMS totales de lo que hay en el pin, y se miden sin suponer
ninguna fundamental.

### 5.2. Las alarmas se retienen dos segundos

La medición cierra una ventana cada 200 ms y la pantalla se refresca cada
250 ms. Una alarma que durase una sola ventana podía caer entre dos refrescos
y no verse nunca. Ahora cada alarma queda encendida un mínimo de
`MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS` (2 s) desde la última ventana en que
se activó, y las ventanas que lleguen entre dos refrescos se acumulan: la que
la activa reinicia la cuenta.

La retención vive en `medidas_adaptador.c`, y cambió dos cosas más que hacían
falta para que funcione:

- **`display_platform_present()` acepta siempre**, también con un redibujado
  en curso. Pedir el reintento parecía prudente, pero publicar sólo escribe
  RAM. Y como el adaptador guarda un único resultado, si durante el
  redibujado cerraban dos ventanas la primera se perdía sin llegar nunca al
  adaptador, y con ella su alarma.
- **La barra de estado se refresca durante el redibujado de página.** Vive
  fuera del área de contenido, así que el redibujado no la pisa y no hay
  razón para posponerla: una alarma tiene que verse en el acto.

Lo que una alarma retenida afirma es «hubo recorte, o pérdida de muestras, en
los últimos dos segundos». La magnitud afectada, en cambio, vuelve a
mostrarse en cuanto la ventana siguiente es sana: la validez sigue siendo por
ventana. Es a propósito, y es lo que hace falta saber para no confiar en una
lectura recién recuperada.

### 5.3. `ADQ:INIT` ya se alcanza a ver

B7 anotó que después del reset la pantalla vuelve a `RUN` con números, pero
que `INIT` no se ve nunca. No era la máquina de estados:
`display_platform_init()` dejaba el temporizador del refresco recién vencido,
así que el primer refresco llegaba 250 ms después de arrancar y la
adquisición cierra su primera ventana a los 200 ms. La pantalla pasaba
directo a `RUN`.

Con el temporizador vencido desde el arranque, la primera iteración del lazo
refresca sin esperar y `ADQ:INIT` con todos los campos en guiones se ve el
cuarto de segundo que dura, que es el criterio que B7 declara. En ese momento
`adc_acquisition_start()` todavía no corrió, así que el refresco no le quita
nada a nadie.

## 6. Recomendación para quien mantiene la telemetría

Tres cosas que no se tocaron y que convendría revisar aparte. Ninguna es
condición para que B2 dé cero saltos, pero las tres suman margen y
observabilidad:

1. **Encadenar la transmisión desde la interrupción.**
   `telemetry_uart_tx_complete()` libera el buffer pero no arranca la trama
   siguiente; lo hace `telemetry_poll()` desde el lazo. Llamar a
   `telemetry_poll()` al final del ISR volvería la telemetría insensible a la
   latencia del lazo principal, que es la causa raíz de este hallazgo. El
   `uart_tx_busy` que ya existe hace que la llamada sea segura desde las dos
   partes.
2. **Un tercer buffer de transmisión.** Son 536 bytes de RAM por buffer sobre
   los 128 KB del F446, y convertirían el pico de dos tramas del cierre de
   ventana en latencia en vez de pérdida. Con dos buffers, encolar dos tramas
   de una vez no deja lugar para la tercera.
3. **Transportar `telemetry_dropped_frame_count`.** El contador existe y se
   mantiene, pero no sale de la placa, de modo que la PC no puede distinguir
   una trama descartada por el firmware de unos bytes perdidos en la PC: las
   dos se ven como un salto de secuencia. Hoy se deduce de que no haya
   tramas inválidas; un campo o una trama de diagnóstico lo volvería
   explícito. Requiere versionar el formato y tocar el visor.

## 7. Cómo volver a verificarlo

```powershell
python tools/build_firmware.py --build        # Debug y Release, 0/0
python tools/build_firmware.py --test         # seis suites de host
python tools/build_firmware.py --flash
python firmware/stm32-f446re-power-meter/tests/board_smoke_test.py COM6 --seconds 30
```

Y el ensayo B2, que es el que decide: 30 s pulsando `B1` unas tres veces por
segundo. El criterio es **0 saltos de secuencia y 0 ventanas con
`ADC_DISCONTINUITY`**; el script ahora lo imprime y falla si alguno no se
cumple. La corrida del 19/10 cumple los dos (sección 1).

Para ver el presupuesto de cada etapa medido, la suite de la pantalla lo
imprime al correr su binario directamente:

```powershell
gcc -std=c11 -Wall -Wextra -DSTM32F446xx `
  -Ifirmware/stm32-f446re-power-meter/tests/host_stubs `
  -Ifirmware/stm32-f446re-power-meter/Core/Inc `
  firmware/stm32-f446re-power-meter/tests/test_tft_layout.c `
  firmware/stm32-f446re-power-meter/Core/Src/tft_pantallas.c `
  firmware/stm32-f446re-power-meter/Core/Src/tft_ui.c `
  firmware/stm32-f446re-power-meter/Core/Src/medidas_fmt.c `
  firmware/stm32-f446re-power-meter/tests/host_stubs/ili9341_stub.c -lm -o test_tft_layout.exe
./test_tft_layout.exe
```
