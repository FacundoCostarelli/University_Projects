# Ensayos del 21/10: B1 de 120 s, pantalla con entrada abierta y `range_id`; correcciones del script — 21 de octubre de 2026

- **Ensayos en placa:** Francisco, con la versión de `feat/pantalla-tft`
  del 20/10 (`78a3aa7`), NUCLEO-F446RE con el panel ILI9341 y base de tiempo
  HSE.
- **Rama:** `feat/pantalla-tft` (PR #6)
- **Qué se tocó:** el smoke test de placa (`board_smoke_test.py`) y sus
  pruebas, el worker serie del visor, una prueba de host nueva de la
  calibración nominal y el criterio de B10. **El firmware no cambió.**

Documentación relacionada:
[ensayos B1, B2 y B9 con HSE](2026-10-20-ensayos-b1-b2-b9-hse.md) ·
[banderas de sobre-rango y de reloj](2026-10-20-banderas-sobre-rango-y-reloj.md) ·
[indicador de rango y `SAT`](2026-10-20-indicador-de-rango-y-sat.md) ·
[diagnóstico de los saltos de B2](2026-10-19-diagnostico-saltos-de-secuencia-b2.md)

> **Agregado más tarde el 21/10: B1 aprobada con HSE.** Se repitió con el
> script corregido (`1de85b0`) y el mismo firmware: dos corridas de 120 s y
> una de 10 s, las tres con 0 tramas inválidas, 0 saltos, 0
> `ADC_DISCONTINUITY` y 0 `CLOCK_HSI_FALLBACK`, y sin error de escala
> declarado. Es también la caracterización de la base de tiempo con HSE que
> faltaba. Ver la [sección 8](#8-b1-repetida-con-el-script-corregido--aprobada).

---

## 1. Resultados en la placa

### B1 de 120 s con `D5` a `GND`

| Medida | Resultado |
|---|---|
| `CLOCK_HSI_FALLBACK` | 0 de 599 ventanas |
| `ADC_DISCONTINUITY` | 0 |
| Frecuencia de muestreo efectiva (estimador del 20/10) | 10 005,8 ± 7,4 Hz, dentro de la incertidumbre |
| Tramas inválidas | **1**, COBS truncada |
| Saltos de secuencia | **1**, con 8 tramas faltantes |

**La adquisición no perdió muestras** (0 `ADC_DISCONTINUITY`) y el reloj no
cayó al HSI en toda la corrida. Lo que se perdió está en el transporte, y la
forma del síntoma lo ubica: el salto está **pegado a la trama truncada**, que
es lo que deja una pérdida de bytes camino a la PC (sección 3). Ocho tramas
son unos 4 KB, que es el buffer de recepción que pyserial le pide al driver
en Windows.

B1 pide 0 saltos, así que **esta corrida no lo cumple tal cual**: el salto
se atribuye a la PC y no al firmware, pero eso es un diagnóstico, no una
corrida limpia. Hay que repetirla con el script corregido.

### Pantalla con `D5` a `GND` y la entrada abierta

| Campo | Lectura |
|---|---|
| `V` | entre 0,14 y 0,23 V |
| `I` | entre 0,047 y 0,057 A |
| Pie | `Rango: 10V` |
| `f` y `SAT` | guiones |
| Sin el cable | todo en guiones |

Coincide con B5 y B9. Con la ganancia nominal de 10 V (6,06) los 0,14–0,23 V
son 23–38 mV eficaces de ruido en el pin; sin fundamental la frecuencia va a
guiones, y `SAT` está en guiones porque no tiene detector. Sin posición de
rango no se muestra ninguna magnitud.

### `range_id` con la llave abierta después de 100 V — aprobado

Corrida de 10 s con `D6` a `GND`, desconectando el cable a la mitad.

| Medida | Resultado |
|---|---|
| `flags` | `0x80000CF8` |
| `RANGE_UNSTABLE` | 29 de 50 ventanas |
| `Vdc` | −37,87 |

`0x80000CF8` se lee así: bits 3 a 7 (`CALIBRATION_IDENTITY`,
`PHASE_UNCALIBRATED`, los dos THD inválidos y `FUNDAMENTAL_INVALID`, todos
esperables con la entrada abierta), **campo de rango en 4, el de 100 V**,
bit 11 `RANGE_UNSTABLE` y bit 31 `INVALID`.

Que sigue la calibración de 100 V lo confirma `Vdc`: −37,87 V con ganancia
60,61 y offset −100 corresponden a 1,025 V en el pin; con la calibración de
10 V el mismo pin daría −3,79 V. Es lo que pide el criterio de
[`552d9b7`](2026-10-20-banderas-sobre-rango-y-reloj.md): `range_id` es el
rango cuya calibración se aplicó, y `RANGE_UNSTABLE` dice que no corresponde
a una posición leída.

## 2. El estimador de frecuencia de muestreo

### Síntoma

La corrida de 10 s dio **10 068,1 ± 66,7 Hz** y afirmó que una línea de
50 Hz se leería 49,66 Hz. Es falso: el reloj es HSE. En las dos corridas el
tramo medido es unos 70 ms más corto que el nominal de sus bloques —67,6 ms
en 10 s y 75,6 ms en 120 s—: un **desfasaje fijo**, que no crece con la
duración y que, dividido por una duración corta, parece un error de escala.

### Causa

El script lee con `read(4096)` y un timeout de 100 ms. Con el caudal del
firmware —534 bytes cada 12,8 ms más las tramas de medición, unos 42 kB/s—
la lectura vuelve cuando junta 4096 bytes, **cada unos 97 ms**, con siete u
ocho tramas, y todas llevan la marca de llegada de la lectura. Esa marca le
corresponde de verdad sólo a la última; la primera de la tanda esperó casi
una lectura entera en el buffer.

El estimador del 20/10 medía entre la primera y la última trama de muestras
de la corrida. La primera es la primera de su tanda y la última es la última
de la suya: al tramo le falta casi una lectura, siempre la misma cantidad.

El modelo del enlace de `test_board_smoke_rate.py` —lecturas de 4096 bytes,
latencia USB de hasta 1 ms, reloj de **10 kHz exactos**— reproduce lo que se
midió:

| Duración | Método del 20/10, modelo | Medido el 21/10 | Estimador nuevo, modelo |
|---|---|---|---|
| 10 s | 10 074–10 080 Hz, tramo 73–78 ms corto | 10 068,1 ± 66,7 Hz, 67,6 ms | 10 000 ± 1,3 Hz |
| 120 s | 10 006,1–10 006,6 Hz, tramo 73–79 ms corto | 10 005,8 ± 7,4 Hz, 75,6 ms | 10 000,00 ± 0,03 Hz |

(Tres semillas por duración; incertidumbres expandidas con k = 2.)

### Corrección

- De cada lectura se usa **sólo la última trama de muestras completa**, que
  es la de menor demora: como mucho una trama de espera más la latencia del
  USB.
- Con todas ellas se ajusta una **recta de tiempo de llegada contra índice
  de bloque**. La pendiente es el período de bloque, y su incertidumbre sale
  de los **residuos**. La demora que queda entra como dispersión y no como
  sesgo, porque no crece con la duración.
- Un **hueco de secuencia parte la recta** en tramos con ordenada propia. La
  cuenta de bloques nunca depende de adivinar si una trama perdida era de
  muestras o de medición, que en el estimador anterior entraba como una
  ambigüedad en la incertidumbre.
- Cada lectura **vacía el buffer** (`read(max(4096, in_waiting))`): si el
  script se atrasa, la última trama de la lectura sigue siendo la más
  reciente y no una que quedó esperando.
- El informe aclara que la medición es **contra el reloj de la PC**. Con
  0,03 Hz de incertidumbre en 120 s, unos 3 ppm, la diferencia entre el
  cristal de la PC y el del ST-LINK —decenas de ppm— ya se ve, y no es un
  error de la placa. Por eso la decisión suma una tolerancia (ver abajo). El
  número sigue sin ser trazable: la referencia es el Fluke 435-II.

### Tolerancia de los relojes de referencia (agregada más tarde el 21/10)

Un error de escala se declara —y se imprime la lectura equivalente de una
línea de 50 Hz— sólo si el desvío supera la **incertidumbre expandida más
±100 ppm** (`REFERENCE_CLOCK_TOLERANCE_PPM`), sumadas en el peor caso. A
10 kHz son 1 Hz de umbral más la incertidumbre: ±1,03 Hz en 120 s.

El valor sale de la pantalla: 100 ppm de una línea de 50 Hz son **0,005 Hz,
la mitad del último dígito** de `50,00 Hz`. Un desvío dentro de esa
tolerancia no se puede notar en la frecuencia mostrada. Es un margen de
decisión, no una incertidumbre estimada de los dos cristales.

**El desvío se sigue informando siempre**, en Hz y en ppm, con tres
veredictos:

| Desvío | Veredicto |
|---|---|
| ≤ U | dentro de la incertidumbre: no hay error de escala medido |
| > U y ≤ U + 100 ppm | mayor que la incertidumbre pero dentro de la tolerancia de los relojes de referencia: no se nota en la frecuencia mostrada |
| > U + 100 ppm | error de escala, con la lectura de 50 Hz equivalente |

Con el modelo de tandas, 120 s: un reloj 30 ppm corrido da +29,2 ppm y el
veredicto del medio; 150 ppm, +149,2 ppm y error de escala; el HSI
(+4100 ppm) se sigue declarando.

Usar todas las tramas en la recta tampoco estaría sesgado —la demora dentro
de una tanda se repite en cada tanda y la recta la promedia—, pero la
dispersión es cinco veces mayor: en el modelo de 10 s, ± 7,1 Hz contra
± 1,3 Hz. Por eso la última de cada lectura.

### Las dos corridas del 21/10

**No se pueden reprocesar**: el script no guardaba las llegadas, sólo el
resumen. Lo que sí se comprueba —y queda fijado en
`test_las_corridas_del_21_10_se_explican_con_10_khz`— es que **un reloj de
10 kHz exactos explica las dos**: el modelo de tandas reproduce el tramo
corto en ~70 ms en las dos duraciones, y las dos frecuencias informadas,
10 068,1 ± 66,7 Hz y 10 005,8 ± 7,4 Hz, contienen lo que da el método viejo
sobre la captura modelada. Sobre esas mismas capturas el estimador nuevo da
10 kHz.

Para que la próxima vez se pueda reprocesar, el script guarda las llegadas
con `--guardar-llegadas ARCHIVO.csv` y las vuelve a analizar sin la placa
con `--analizar ARCHIVO.csv`.

### Pruebas

`test_board_smoke_rate.py` pasa de 9 a **17 pruebas**. Las nuevas:

| Prueba | Qué fija |
|---|---|
| `test_llegadas_en_tandas_sin_sesgo` | con el modelo de tandas de 4096 bytes, a 10 kHz y a 10 041 Hz, en 10 s y en 120 s, cinco semillas: la estimación cubre siempre la frecuencia real y el desvío medio queda por debajo de la incertidumbre |
| `test_tandas_detectan_el_reloj_del_hsi` | las tandas no esconden el error de escala real del HSI |
| `test_las_corridas_del_21_10_se_explican_con_10_khz` | lo de la sección anterior |
| `test_usa_la_ultima_trama_de_cada_lectura` | tandas de ocho con la marca de la última: frecuencia exacta, cuando el método viejo da más de 10 080 Hz |
| `test_la_ultima_de_cada_lectura_achica_la_incertidumbre` | la selección divide la incertidumbre por más de tres |
| `test_diferencia_de_cristales_no_es_error_de_escala` | 30 ppm en 120 s superan la incertidumbre, se informan en ppm y no se declaran error de escala |
| `test_mas_alla_de_la_tolerancia_es_error_de_escala` | 150 ppm sí se declaran, con la lectura de 50 Hz |
| `test_tolerancia_es_medio_digito_de_la_pantalla` | 100 ppm de 50 Hz son 0,005 Hz |

`test_tramas_perdidas_en_el_tramo` cambia: ahora el hueco parte la recta y
la frecuencia sale exacta. `test_llegadas_a_rafagas_ensanchan_la_incertidumbre`
pasa a ser `test_la_demora_de_la_lectura_ensancha_la_incertidumbre`, porque
con la selección de la última trama las tandas ya no ensanchan nada: lo que
ensancha es la demora de la trama que se usa.

## 3. Pérdidas en el transporte

### El buffer de 4096 bytes

Verificado en pyserial 3.5, `serial/serialwin32.py`, línea 74: al abrir el
puerto llama `win32.SetupComm(self._port_handle, 4096, 4096)`. A unos
42 kB/s son menos de 100 ms: si el script se demora ese orden en volver a
leer —el decodificador COBS y el CRC en Python puro, o el planificador del
sistema—, el buffer se llena y el driver descarta bytes.

**El visor abre el puerto de la misma forma**
(`software/uart_adc_viewer/adc_viewer/serial_worker.py`), con el mismo
`read(4096)` y el mismo buffer por defecto.

Los dos piden ahora **256 KiB** al abrir, unos seis segundos de caudal, con
`set_buffer_size(rx_size=…)`. Ese método existe sólo en la implementación
de Windows de pyserial; en Linux el buffer lo fija el driver tty y no se
pide nada. **El driver puede ignorar el pedido**, según la propia
documentación de pyserial, así que la corrección se confirma sólo con una
corrida larga sin saltos pegados a tramas inválidas.

### Diagnóstico de saltos

El script distinguía pérdida de muestras (`ADC_DISCONTINUITY`) de pérdida de
tramas, pero no los dos tipos de pérdida de tramas. Ahora clasifica cada
salto:

| Salto | Qué es | Dónde se arregla |
|---|---|---|
| **pegado a una trama inválida**: entre la última trama válida y ésta llegó al menos una que no pasó COBS o el CRC | pérdida de **bytes** camino a la PC: el hueco partió una trama o unió el principio de una con el final de otra | en la PC: buffer, ritmo de lectura |
| **limpio**, entre dos tramas enteras | **descarte de tramas** en el firmware: `telemetry.c` consume un número de secuencia cuando descarta por buffer UART ocupado | en el firmware |

Una trama con CRC válido y contenido inesperado ya consumió su secuencia y
no cuenta como hueco de bytes. El criterio falla sólo si el driver pierde
exactamente tramas enteras, de delimitador a delimitador, lo que es
improbable con un desborde, que corta donde cae.

Con esta clasificación, la corrida de 120 s del 21/10 habría informado
1 salto pegado a una trama inválida, 8 tramas, y 0 saltos limpios. Los 7
saltos de B2 del 19/10, con 0 tramas inválidas, eran todos limpios: descarte
en el firmware, como ya se había diagnosticado.

`test_board_smoke_transport.py`, nueva, con **8 pruebas**: los dos tipos de
salto por separado y en la misma corrida, que una trama válida en el medio
cierre la ventana de la inválida, la vuelta de los 16 bits, el buffer pedido
con y sin `set_buffer_size`, y que el CSV de `--guardar-llegadas` reproduzca
la estimación. El visor suma 2 pruebas del buffer en `test_serial_worker.py`.

## 4. Calibración nominal por rango fijada a mano

`check_range_nominal_calibration()` en `test_signal_tools.c` compara la
ganancia y el offset de los cinco rangos, del ADC directo y del respaldo de
un identificador desconocido contra **números escritos en decimal**,
sacados del `switch` de `range_selector_get_calibration()` anterior a
`9f13ea8`:

| Rango | Ganancia | Offset |
|---|---|---|
| ADC directo | 1 | −1,65 V |
| 0,1 V | 0,06060606 | −0,1 V |
| 1 V | 0,6060606 | −1 V |
| 10 V | 6,060606 | −10 V |
| 100 V | 60,60606 | −100 V |
| 220 Vrms | 242,4242 | −400 V |
| desconocido | 6,060606 | −10 V |

No se calculan con `range_selector_full_scale_volts()`: si la tabla de
fondos de escala cambiara, la prueba tiene que fallar. **Verificado en
negativo:** con el fondo de 0,1 V cambiado a 0,11 V, la prueba nueva es la
que falla (el 0,1 V no lo cubría ninguna otra).

## 5. Criterio de B10 corregido

El criterio decía que, con el rojo encendido y la señal alta, pasar el cable
de `D5` a `D6` lo apagaba en el acto. **En el banco no puede pasar.** El
generador entra directo al pin, y la ganancia nominal de cada rango lleva el
pin a su fondo de escala: el umbral `0,95 · V_FS/√2`, pasado al pin, vale
en **todos** los rangos

`0,95 · 1,65 / √2 = 1,108 Vrms` en el pin, es decir **3,135 Vpp**.

Con la señal alta, el rango de 100 V también está en sobre-rango, y el rojo
sigue encendido por su propio mérito (es
`test_sobre_rango_vuelve_con_el_rango_nuevo`). Con un AFE delante la misma
tensión física sí entraría en el rango de 100 V; el banco no lo reproduce.

**La prueba del descarte** es bajar la señal y, **antes de que pasen los
2 s** de retención, pasar el cable a `D6`: el rojo tiene que apagarse al
apoyar en `D6`. Si se deja pasar los 2 s, se apaga solo y no prueba nada.

**Margen de la señal:** 3,2 Vpp supera el umbral de 3,135 Vpp por apenas un
**2 %**, del orden de la exactitud de amplitud de un generador y de la
tolerancia de la referencia del ADC. Si el rojo no enciende con 3,2 Vpp, no
es necesariamente una falla: el criterio es que el rojo encienda **si y sólo
si** `V` en la pantalla llega a 6,72. Subir la señal tiene poco margen, porque
`CLP` dispara en 3,297 V de pico: con +1,65 V de continua, unos 3,29 Vpp.

Corregido en el
[plan de integración](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md)
(tabla de pruebas en la placa) y en el
[indicador de rango](2026-10-20-indicador-de-rango-y-sat.md#provocar-el-sobre-rango-sin-recortar-el-adc),
que además decía 3,13 Vpp.

## 6. Verificación hecha

- **Debug y Release: 0 errores y 0 warnings** con la CLI de STM32CubeIDE. El
  firmware no cambió.
- **Seis suites C de host aprobadas** con
  `python tools/build_firmware.py --test`, con la prueba nueva de calibración
  nominal.
- **145 pruebas Python aprobadas** con
  `python tools/build_firmware.py --pc-test`: **115 del visor** (113 + 2 del
  buffer) y **30 del smoke test y del registro de bits** (17 del estimador,
  8 del transporte, 5 del registro), con `test_board_smoke_transport.py`
  enganchada a `--pc-test`.
- **Sin corrida en placa del script corregido.** Lo de las secciones 2 y 3
  está verificado contra capturas modeladas, no contra la placa.

## 7. Pendientes

1. ~~**Repetir B1 de 120 s** con el script corregido y
   `--guardar-llegadas`.~~ **Hecho más tarde el 21/10 y aprobado**: ver la
   [sección 8](#8-b1-repetida-con-el-script-corregido--aprobada).
2. Ver en el visor, en una sesión larga, que no aparezcan tramas truncadas.
3. **B3, B4, B8 y B10** siguen sin correrse; B10 con el criterio de la
   sección 5.
4. Caída al HSI: quitar la señal MCO en `OSC_IN` y comprobar el bit 13 y la
   frecuencia en guiones.

## 8. B1 repetida con el script corregido — aprobada

Agregado más tarde el 21/10. Francisco repitió B1 en la placa con el smoke
test corregido (`1de85b0`: estimador por recta de llegadas, 256 KiB de buffer
y tolerancia de los relojes de referencia) y **el mismo firmware** de las
corridas anteriores, con `D5` a `GND` y base de tiempo HSE. Las llegadas se
guardaron con `--guardar-llegadas` en `software/captures/b1-hse/`, que está
fuera de git (`.gitignore`, como todas las capturas): `b1_120s_1.csv`,
`b1_120s_2.csv` y `b1_10s.csv`.

| Corrida | Tramas inválidas | Saltos | Faltantes | `ADC_DISCONTINUITY` | `CLOCK_HSI_FALLBACK` | fs efectiva (k = 2) | Desvío |
|---|---|---|---|---|---|---|---|
| 120 s, 1.ª | 0 | 0 | 0 | 0 | 0 | 9 999,85 ± 0,07 Hz | −14,8 ppm |
| 120 s, 2.ª | 0 | 0 | 0 | 0 | 0 | 9 999,83 ± 0,06 Hz | −16,8 ppm |
| 10 s | 0 | 0 | 0 | 0 | 0 | 10 000,45 ± 2,91 Hz | +44,8 ppm, dentro de la incertidumbre |

Las tres estimaciones se **reprodujeron sin la placa** con
`board_smoke_test.py --analizar` sobre los CSV guardados: mismos valores,
cada una ajustada en un solo tramo sin huecos (1233 lecturas en las de 120 s,
103 en la de 10 s).

**Lectura.**

- **Transporte:** 0 tramas inválidas y 0 saltos en 4 minutos de corrida, donde
  la del 21/10 a la mañana había perdido 8 tramas pegadas a una trama
  truncada. Es lo que se esperaba si el driver respetó el pedido de 256 KiB,
  y descarta que hubiera descarte en el firmware.
- **Base de tiempo con HSE:** en las dos corridas de 120 s el desvío supera la
  incertidumbre, pero está muy por dentro de los ±100 ppm de tolerancia de
  los relojes de referencia, así que el script no declara error de escala.
  Las dos corridas coinciden entre sí (2 ppm de diferencia, por debajo de la
  incertidumbre de cada una), lo cual dice que el desvío es sistemático y
  repetible. Es compatible con la diferencia entre el cristal de la PC y el
  del ST-LINK, que es de donde sale el HSE: **la medición no puede separar
  cuál de los dos se aparta**, porque mide uno contra el otro. A 50 Hz,
  −17 ppm son 0,0008 Hz, debajo del dígito de la pantalla.
- **La de 10 s** tiene una incertidumbre unas 40 veces mayor, como corresponde
  a una recta sobre 103 lecturas en vez de 1233; su desvío queda dentro.

**B1 queda aprobada con HSE.** Esto cierra también la caracterización de la
base de tiempo con HSE que estaba pendiente. Lo que esta medición **no**
cubre: la exactitud absoluta del cristal del ST-LINK contra una referencia
trazable, que pediría un frecuencímetro o el Fluke 435-II midiendo una señal
generada por la placa.
