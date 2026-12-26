# Ensayos en el laboratorio del 19/11/2026: B4, la cuadrada, B13, B10 y el diagnóstico con la AFE

Registro de la visita que planificó la
[hoja del laboratorio](../testing/2026-11-13-hoja-laboratorio.md) (PR #19,
mergeado el 27/11). El análisis es del 28/11, sobre las salidas del smoke
test, las capturas de `acquire_signals.py`, las fotos y el informe del
osciloscopio que se armó en el laboratorio.

- **Las capturas, las fotos y el informe** quedan en `software/captures/laboratorio/`,
  que no se versiona.
- **Los scripts del análisis y sus salidas** están en
  [`docs/audits/evidence/2026-11-19/`](../audits/evidence/2026-11-19/).

## Resumen

| Ensayo | Resultado | Seguimiento |
|---|---|---|
| B4, cuatro casos | **Aprobado.** La pantalla y el visor coinciden dentro de la variación entre ventanas | PR #19 |
| Cierre de ventana con senoidal | **Aprobado.** De 11,68 a 11,75 ms con fundamental; el máximo de la sesión, 11,87 ms | PR #19, #40 |
| La cuadrada de 2 Vpp con el script | **Aprobado.** Sobre-rango en 0 de 150 ventanas; 2,165 Vpp en `CH0` | PR #19 |
| B13, página 3 | **Aprobado,** con el 4.º armónico en lugar del 5.º y sin la foto de la senoidal de 50 Hz | #31 |
| B10 | **Aprobado el 28/11** (§7.1), al repetirla con generador; el 19/11 había quedado parcial. `CLP` se encendió por el ruido en parte del nivel alto | PR #19 |
| §10, diagnóstico con la AFE | **Hecho en parte:** F, G y H sin la AFE, y C, D y A con ella | #41, #8, #15 |

**Del §10:**

- **La AFE suma ruido de alta frecuencia que el muestreo pliega dentro de la
  banda.** Es de 3 a 5 veces el del generador directo. Con una señal chica, la
  f y el THD quedan inutilizables.
- **Hay ráfagas al ritmo del refresco de la pantalla,** también sin la AFE.
- **La AFE tiene la ganancia un 25 % baja y el reposo en 1,84 V:** `R10` y `R8`
  siguen sin ajustar.

## 1. Condiciones

- **Firmware:** `main` en `db4e845`, Release, grabado en casa el 14/11. Hubo un
  solo arranque en toda la sesión: el `MSG_STATUS` de B4 caso 1 marca 2046,8 s
  desde el arranque, y la última captura, 9140 s.
- **PC y puerto:** `COM5`.
- **Generador:** Siglent SDG1032X, canal 2, en `HiZ`. Está en la foto de cada
  ensayo.
- **Osciloscopio:** OWON HDS1022M-I, de mano, con los canales aislados.
- **AFE:** R01, con la serigrafía «ISULATED AFE – R01» del 05/09/2026 y los
  presets `R8` y `R10`.
- **Sin registro:** el multímetro, el paso 2 de la hoja (3V3 y amplitud) y si
  `R8` y `R10` se movieron desde el 16/11.

## 2. Qué hay y qué falta, frente a la hoja

**Está:**

| Paso | Archivos y fotos |
|---|---|
| B4 | `b4-1`, `b4-2` y `b4-3`, en `.txt` y `.csv`. Fotos de las tres páginas en 30 y 100 Hz y con la cuadrada; del visor, en los cuatro casos |
| La cuadrada | `cuadrada-2vpp.txt` y `.csv`, `cuadrada-2vpp-acquire.txt` y dos capturas: a 100 Hz (18:53) y a 50 Hz (18:59) |
| B13 | Página 3 con la triangular, la senoidal de 120 Hz y los armónicos 4.º y 7.º, con la foto del generador. La cuadrada es la del caso 4 de B4 |
| B10 | `b10.txt` y `.csv`. Fotos con 3,1 y 3,2 Vpp |
| §10 | Capturas F (dos), G, H, C, D (dos) y A, todas con `Gaps: 0`. Fotos de F, G y H, cinco del osciloscopio y el informe del osciloscopio |
| Fuera de la hoja | La AFE con 20 Vpp en la bornera, y una cuadrada de 100 Hz en B4 |

**Falta:**

- **`b10-ajuste.txt`:** el ajuste fino del nivel alto de B10, en cuentas.
- **B4 a 50 Hz:** las fotos de las páginas 2 y 3.
- **B13:** la página 3 con la senoidal de 50 Hz (5.3).
- **B10:** qué mostró la pantalla en los pasos 2 y 3.
- **Registros:**
  - el del generador: los valores en el pin, por ensayo;
  - el paso 2: el 3V3 y la amplitud con el multímetro;
  - el del §10.3: la fuente de la AFE, `R8` y `R10`, el borne y el selector, y
    la notebook.
- **§10.5:** los casos B, B' y E no se hicieron. Faltan también las fotos de
  las páginas en C, D y A.
- **§10.4:** los pasos 4 (`A1`) y 6 (la correlación con el SPI).

## 3. B4: pantalla y visor

Generador directo en `PA0` y `PA1`, 2 Vpp sobre 1,65 V, rango de 10 V. Cada
celda dice pantalla / visor. «—»: no hay foto.

| Magnitud | Caso 1, 50 Hz | Caso 2, 30 Hz | Caso 3, 100 Hz | Caso 4, cuadrada |
|---|---|---|---|---|
| V (V, RMS de alterna) | 4,258 / 4,255 | 4,256 / 4,258 | 4,254 / 4,254 | 6,030 / 6,031 |
| I (A) | 0,703 / 0,702 | 0,702 / 0,703 | 0,702 / 0,702 | 0,995 / 0,995 |
| P (W) | 2,992 / 2,99 | 2,990 / 2,99 | 2,986 / 2,99 | 6,000 / 6,00 |
| S (VA) | — / 2,99 | 2,991 / 2,99 | 2,986 / 2,99 | 5,998 / 6,00 |
| Q (var) | — / 0,00 | 0,000 / 0,00 | 0,000 / 0,00 | 0,000 / 0,00 |
| D (var) | — / 0,00 | 0,003 / 0,01 | 0,000 / 0,00 | 0,000 / 0,00 |
| FP | 1,000 / 1,000 | 1,000 / 1,000 | 1,000 / 1,000 | 1,000 / 1,000 |
| f (Hz) | 50,00 / 50,00 | 30,00 / 29,98 | 100,00 / 100,00 | 50,00 / 50,00 |
| THDu y THDi (%) | — / 0,86 y 0,86 | 0,5 y 0,5 / 0,61 y 0,62 | 0,2 y 0,2 / 1,01 y 1,04 | 47,2 y 47,2 / 47,14 y 47,14 |

**Criterio de la hoja:** las magnitudes coinciden en el último dígito de la
pantalla. **Aprobado, con una salvedad:** las fotos de la pantalla y del visor
no son de la misma ventana.

- **Las diferencias son las de una ventana a otra.** Con el mismo montaje (la
  captura F), entre ventanas V varía 9 mV, f de 49,987 a 50,010 Hz y el THDu de
  0,22 a 1,08 %. Las diferencias de la tabla son menores: hasta 3 mV en V,
  0,02 Hz en f y 0,8 puntos de THD.
- **Contra lo nominal,** V da 0,64 % menos en las senoidales (4,2855 V) y 0,5 %
  menos con la cuadrada (6,061 V), como el −0,6 % del 26/10. Sin el paso 2 no se
  puede separar el generador de `VDDA`. El código medio con 1,650 V de offset
  (2097,5 cuentas) sugiere un `VDDA` de unos 3,22 V.
- **El THD de 0,2 a 1,3 % con un generador limpio** es el ruido del camino
  directo (§7.3). El ajuste de las capturas F da un THD propio del generador de
  0,10 %.

**Smoke test:**

| Corrida | Duración | Tramas inválidas, saltos y faltantes | `ADC_DISCONTINUITY` | f de muestreo efectiva | Contadores del firmware | Cierre: último / máximo (ms) | `FUNDAMENTAL_INVALID` |
|---|---|---|---|---|---|---|---|
| `b4-1`, 50 Hz | 60,05 s | 0, 0, 0 | 0 de 300 | 9999,92 ± 0,14 Hz | 0 | 11,693 / 11,753 | 0 de 300 |
| `b4-2`, 30 Hz | 30,08 s | 0, 0, 0 | 0 de 150 | 9999,89 ± 0,42 Hz | 0 | 11,684 / 11,753 | 1 de 150 |
| `b4-3`, 100 Hz | 30,06 s | 1, 0, 0 | 0 de 150 | 9999,68 ± 0,40 Hz | 0 | 11,697 / 11,753 | 0 de 150 |
| `cuadrada-2vpp` | 30,03 s | 0, 0, 0 | 0 de 150 | 9999,94 ± 0,41 Hz | 0 | 11,436 / 11,753 | 0 de 150 |
| `b10` | 120,01 s | 0, 0, 0 | 0 de 600 | 9999,84 ± 0,05 Hz | 0 | 11,684 / 11,753 | 0 de 600 |

- **Los contadores del firmware** (cola llena, reinicios del ADC, huecos y
  descartes de la UART) dieron 0 en todas las corridas.
- **Los bloques intermedios** tardaron de 1,558 a 1,574 ms.
- **La trama inválida de `b4-3`** es una trama COBS truncada al conectar. No hay
  saltos ni tramas faltantes.
- **La ventana inválida de 30 Hz** es una estimación que bajó de 29,95 Hz, en el
  borde del rango (H09).

## 4. El cierre de ventana con senoidal

**Aprobado.**

- **Con fundamental,** el último cierre da de 11,684 a 11,697 ms y el máximo
  desde el arranque, 11,753 ms. Coincide con el §0.5 (11,71 a 11,76 ms).
- **No hubo `RESET` antes del caso 1:** el `MSG_STATUS` marca 2046,8 s desde el
  arranque. Pero el máximo cubre toda la sesión y queda por debajo de
  12,8 ms.
- **El máximo de la sesión fue 11,870 ms.** Lo reportan las capturas con la AFE
  (`window_cycles_max` = 997 078 ciclos a 84 MHz), así que pasó entre las 19:24
  y las 20:40. El margen contra 12,8 ms baja a **0,93 ms**, el número a usar
  en el #40.

## 5. La cuadrada de 2 Vpp con el script

**Aprobado.**

- **El smoke test** dio `VOLTAGE_OVER_RANGE` en 0 de 150 ventanas, V 6,029 V y
  THD de 47,19 %.
- **`acquire_signals.py`** midió en `CH0` 2687 cuentas pico a pico, que son
  2,165 V con la conversión nominal. A 100 Hz (fuera de la hoja) dio 2655
  cuentas, 2,140 V. Las dos quedan por debajo de los 2,217 V del aviso, y
  ninguna captura tiene ventanas con sobre-rango.
- **El rojo del 26/10 no se repite** con 2 Vpp reales: el firmware no marca
  sobre-rango con esa amplitud.

## 6. B13: armónicos de la página 3

**Aprobado.** El registro de B13 seguía abierto en el #31, ya cerrado.

| Caso | Esperado | Pantalla |
|---|---|---|
| 5.1, cuadrada (foto del caso 4 de B4) | H3 33,3 %, escala de 50 %, THDi 47,1 o 47,2, FC de 1,00 a 1,05 | H3 33,3 %, escala de 50 %, THDi 47,2, FC 1,02; impares decrecientes |
| 5.2, triangular | H3 11,1 %, escala de 20 %, THDi 12,1, FC de 1,71 a 1,75 | H3 11,1 %, escala de 20 %, THDi 12,1, FC 1,75 |
| 5.3, senoidal de 50 Hz | unas décimas de %, escala de 5 %, FC 1,41 o 1,42 | sin foto. A 30 y 100 Hz (B4): H2 0,4 y 0,1 %, escala de 5 %, THDi 0,5 y 0,2, FC 1,43 y 1,42 |
| 5.4, senoidal de 120 Hz | `H-- -----%`, `esc ----`, guiones en THD y FP1, FC 1,41 o 1,42 | todo eso en guiones; **FC 1,48** |
| 5.5, armónico al 15 % | 5.º: H5 15,0 % ± 0,1, escala de 20 % | **4.º** (el SDG1032X con `Harm Type: Even`, 300 mVpp): H4 15,0 %, escala de 20 %, THD 15,0 % |
| 5.5, 7.º al 14,3 % | H7 14,3 % ± 0,1, escala de 20 % | H7 14,3 %, escala de 20 %, THD 14,3 % |

- **Contra la teoría:**
  - con 40 armónicos, el THD de una cuadrada es 47,0 %, y midió de 47,1 a 47,2 %;
  - el de la triangular es 12,1 %, igual a lo medido.

  Los 0,1 a 0,2 puntos de más en la cuadrada salen del ruido y de los
  armónicos por encima de 5 kHz que se pliegan sobre los grupos.
- **El FC de 1,48 a 120 Hz** y el de 1,43 a 30 Hz salen de los picos del ruido
  (§7.3): el FC toma el máximo de la ventana.

## 7. B10: sobre-rango, retención y descarte

**Parcial el 19/11: faltaban los pasos 2 y 3.** Se repitió y se aprobó el 28/11 (§7.1).

| Nivel en la pantalla del generador | Página 1 |
|---|---|
| 3,1 Vpp sobre 1,65 V | V 6,608, I 1,090, P 7,206, f 50,00. `Rango: 10V` normal y `CLP` apagado |
| 3,2 Vpp sobre 1,65 V | V, I y P en guiones; `CLP` en rojo y `Rango: 10V` en rojo |

- **El smoke test de 120 s** marcó, en 600 ventanas:
  - `VOLTAGE_CLIPPED` en 268;
  - `VOLTAGE_OVER_RANGE` en 247;
  - `RANGE_UNSTABLE` en 19.

  El máximo de `V/CH0` fue 4095. Terminó en `D6` (el `range_id` 4) con 2 Vpp, y
  no perdió tramas.
- **Paso 1:** el umbral (6,72 V) queda entre 3,1 Vpp, que dio 6,608 V sin rojo,
  y 3,2 Vpp, que lo puso en rojo. Pero a 3,2 Vpp `CLP` estaba encendido, y la
  hoja pedía el rojo «con `CLP` apagado».
  - El nivel alto se puso por la pantalla del generador, sin el ajuste en
    cuentas: con un `VDDA` de unos 3,22 V, el máximo de 3,25 V lo supera.
  - Aun con la señal centrada, el margen es chico frente al ruido. Con la media
    de la corrida (2110 cuentas), entre el pico de una senoidal en el umbral
    (1946 cuentas sobre la media) y `CLP` (4091) quedaban 35 cuentas. Con la
    media en 2048, como pide el ajuste de la hoja, quedan unas 97 por lado.
    Los picos del ruido del camino directo, de 50 a 130 cuentas, pueden
    pasarlas.
- **Pasos 2 y 3:** no quedó registrado qué mostró la pantalla. El smoke test
  confirma los cambios de rango, pero no la retención de 2 s ni el descarte.

**Cómo repetirlo:** sin generador, con un escalón hecho a mano entre 0,30 y
3,0 V, según el
[§1 de la hoja de pruebas pendientes](../testing/2026-11-28-hoja-pruebas-pendientes.md#1-b10)
(28/11).

- **Por qué alcanza:** el sobre-rango compara el RMS de alterna de cada
  ventana con el umbral, sin mirar la forma de onda.
- **Qué cubre:** la retención, el descarte y el «si y sólo si» del paso 1,
  con `CLP` apagado.
- **Qué no cubre:** el umbral en Vpp de una senoidal, que queda acotado entre
  3,1 y 3,2 Vpp.

*Corrección del 28/11:* la versión anterior de este apartado decía que, al
volver a 2 Vpp, `CLP` se apagaba enseguida. No es así: `CLP` también se
retiene 2 s desde la última ventana recortada (`alarma_retenida()` en
`medidas_adaptador.c`), y el cambio de rango no lo descarta. El
procedimiento con generador de esa versión queda en la historia del archivo
(`44053b4`).

### 7.1 Repetición del 28/11, con generador: aprobada

Con el
[§1.1 de la hoja de pruebas pendientes](../testing/2026-11-28-hoja-pruebas-pendientes.md#11-con-generador-high-z),
en la casa de un compañero.

- **Montaje:** otra NUCLEO-F446RE, en `COM7`, con el generador en High-Z
  directo en `A0` y `A1`, sin la AFE y sin osciloscopio.
- **Firmware:** el de `8cbf17d`. En `firmware/stm32-f446re-power-meter`
  difiere de `db4e845` sólo en un comentario de `tft_pantallas.h` y en el
  README: es el mismo código.
- **3V3:** 3,284 V (k = 0,9952). En la pantalla del generador, con 1,642 V de
  offset: bajo, 1,990 Vpp; debajo del umbral, 2,986 Vpp; alto, 3,185 Vpp.
- **El ajuste fino en cuentas no se hizo:** `b10-ajuste.txt` falló porque el
  comando apuntó a `COM5`. El nivel alto quedó por la pantalla del generador.
- **La corrida de 70 s** (`capture_sine_b10_gen_20261128_180834`): 349
  ventanas, `Gaps: 0`, sin tramas perdidas y con los contadores del firmware en
  0.

| Tramo | Nivel | Ventanas | V | Sobre-rango | `CLP` |
|---|---|---|---|---|---|
| 0 a 10 s | bajo | 50 | 4,27 a 4,30 V | 0 | 0 |
| 10 a 20 s | debajo del umbral | 51 | unos 6,42 V | 0 | 4 |
| 20 a 25 s | alto | 27 | hasta 6,851 V | 26; la otra es la del cambio de nivel, con 6,686 V | 12 |
| 25 a 36 s | bajo | 52 | unos 4,28 V | 0 | 0 |
| 36 a 40 s | alto | 23 | 6,827 a 6,848 V | 23 | 9 |
| 40,6 a 41,2 s | bajo | 4 | — | 0 | 0 |
| 41,5 a 50 s | bajo, en `D6` | 44 | 42,69 a 42,90 V | 0 | 0 |
| 50 a 70 s | bajo, de vuelta en `D5` | 98 | 4,27 a 4,29 V | 0 | 0 |

- **Paso 1, el cruce del umbral: aprobado.** La bandera coincide con «V llega
  a 6,7175 V» en las 349 ventanas (`verificar_sobre_rango.py`, salida en
  [`audits/evidence/2026-11-28/`](../audits/evidence/2026-11-28/)). Hay
  sobre-rango en 49 ventanas, todas del nivel alto, 2 % sobre el umbral, y en
  ninguna del nivel de 2,986 Vpp, 4,4 % debajo.
- **`CLP` se encendió por el ruido,** no por la amplitud:
  - en 21 de las 50 ventanas del nivel alto, que queda a unas 58 cuentas de
    `CLP`;
  - en 4 del nivel debajo del umbral, que queda a unas 180. En esta placa los
    picos del ruido llegaron a eso;
  - de las 49 ventanas con sobre-rango, 29 no tenían recorte: la bandera no
    depende de `CLP`;
  - en la pantalla, con la retención de 2 s, `CLP` pudo verse encendido casi
    todo el nivel alto. El «con `CLP` apagado» de la hoja no se cumple en la
    pantalla, como se esperaba (§7).
- **Paso 2, la retención: aprobado.** Según el video, que describió
  Francisco, al volver al nivel bajo a los 25 s el rojo siguió unos 2 s y se
  apagó.
- **Paso 3, el descarte: aprobado.** La última ventana alta es de los 40,4 s
  y la primera en `D6`, de los 41,5 s: el cable se movió dentro de los 2 s.
  Según el video, el rojo se apagó al apoyarlo. Las 44 ventanas en `D6`
  (`range_id` 4) no tienen bandera.

**B10 queda aprobada, con una nota:** `CLP` se encendió por el ruido en parte
del nivel alto; la bandera de sobre-rango no depende de él.

## 8. §10: diagnóstico con la AFE

Se hicieron los casos sin la AFE (F, G y H), tres de los seis con la AFE (C, D
y A) y, con el osciloscopio, los pasos 1, 2, 5 y 7. El paso 3 se salteó porque
no había agujas. Las cifras salen de los scripts de
[`docs/audits/evidence/2026-11-19/`](../audits/evidence/2026-11-19/). La
réplica del estimador del firmware reproduce lo que mandó la placa en
`_power.csv`: en G, la f mediana es 50,04 Hz contra 50,02 y el THDu, 3,2 %
contra 2,9 %.

### 8.1 Resultados por caso

En cuentas del ADC. Una cuenta son 0,81 mV con la conversión nominal.

- **σ robusta:** la desviación del residuo después de ajustar la fundamental y
  40 armónicos, sin contar los picos.
- **Picos:** las muestras a más de 6 σ robustas, en unas 100 000 por captura.

| Caso | Montaje | Fundamental en `A0`, de pico | σ robusta | σ total | Picos | f en 49,9–50,1 Hz | f mediana de la placa | THDu con la f correcta | THDu de la placa | FC de V | `FUNDAMENTAL_INVALID` |
|---|---|---|---|---|---|---|---|---|---|---|---|
| F | directo, 2 Vpp, p. 1 | 1231 (2,0 Vpp) | 4,1 y 7,5 | 9,1 y 10,9 | 2349 y 797 | 100 y 98 % | 50,00 | 0,46 % | 0,48 % | 1,44 | 0 de 50 |
| G | directo, 0,33 Vpp, p. 1 | 204 (0,33 Vpp) | 2,7 | 9,3 | 4503 | 56 % | 50,02 | 3,0 % | 2,9 % | 1,92 | 1 de 50 |
| H | directo, 0,33 Vpp, p. 3 | 204 | 3,2 | 12,5 | 5170 | 14 % | 61,12 | 3,5 % | 6,3 % | 1,93 | 10 de 50 |
| C | AFE, 10 Vpp, p. 3 | 797 (1,28 Vpp) | 14,0 | 33,4 | 2322 | 62 % | 50,02 | 2,4 % | 2,6 % | 1,80 | 21 de 50 |
| D | AFE, 2 Vpp, p. 1 | 153 (0,25 Vpp) | 12,8 y 13,4 | 29,4 y 24,0 | 1986 y 1139 | 0 % | 113,7 y 116,5 | 8,8 y 9,0 % | 477 y 588 % | 3,4 | 47 y 45 de 50 |
| A | AFE, sin señal, p. 1 | — | 8,2 en V; 6,9 en I | 20,4 y 20,8 | 2567 y 2976 | — | 1933 | — | — | 12,4 | 50 de 50 |

En C, `FUNDAMENTAL_INVALID` también se enciende porque falta la corriente, con
el sensor sin cable.

### 8.2 G contra D

La hoja comparaba la misma amplitud en el pin, con la AFE y sin ella. Con la
ganancia baja de la AFE, D llegó a 0,25 Vpp en lugar de 0,33.

| | G, directo | D, con la AFE |
|---|---|---|
| Fundamental en `A0` | 204 cuentas de pico | 153 (×0,75) |
| Ruido de fondo, σ robusta | 2,7 cuentas | 12,8 a 13,4 (×4,7) |
| Relación entre la fundamental y el ruido de fondo | 75 | 12 |
| f dentro de ±0,1 Hz | 56 % de las ventanas | 0 % (la placa da 114 a 116 Hz de mediana) |
| THDu, con la f correcta | 3,0 % | 8,8 a 9,0 % |
| THDu de la placa | 2,9 % | 477 a 588 % |
| `FUNDAMENTAL_INVALID` | 1 de 50 | 45 a 47 de 50 |

Con la AFE, la relación entre la señal y el ruido es unas seis veces peor:
4,7 veces por el ruido y 1,3 por la ganancia. G ya tiene ruido, por el camino
directo y la pantalla (§8.3).

### 8.3 De dónde viene el ruido

1. **La AFE suma ruido:** la σ robusta pasa de 2,7–4,1 cuentas a 7–14.
2. **Se suma en el pin, no en la referencia del ADC.**
   - Con 10 Vpp (C), la σ robusta es de 13,5 a 14,6 cuentas en todo el
     recorrido, de los códigos 1478 a 3033.
   - Si viniera de `VDDA`, sería proporcional al código y crecería al doble
     entre esos dos extremos.
3. **Es común a `A0` y `A1`:** la correlación es de 0,89 con la AFE, aunque
   `A1` no tenía señal. Entra por la masa o la alimentación compartidas.
4. **Es blanco dentro de 0 a 5 kHz:**
   - la correlación entre muestras vecinas es de 0,2 a 0,3, sin los picos;
   - la planitud espectral es de 0,73 a 0,88, con una joroba ancha entre 270 y
     300 Hz.
5. **Hay ráfagas al ritmo de la pantalla.**
   - Son muestras a 6 a 50 σ robustas, varias seguidas. Se repiten a 4 Hz y sus
     armónicos (8, 12 y 16 Hz) en C, D y H.
   - 4 Hz es el refresco de la pantalla: `DISPLAY_TFT_TICK_MS` = 250 ms.
   - Aparecen también con el generador directo, y más en la página 3: H tiene
     5170 picos y la f válida en el 14 % de las ventanas; G, 4503 y 56 %.
   - Hay además una periodicidad de unos 17,5 Hz, sin identificar.

### 8.4 ¿Se confirma el plegado (*aliasing*) del ruido de alta frecuencia?

**Sí, en lo que se puede medir sin cambiar el hardware.**

- **El ruido que suma la AFE está casi todo a alta frecuencia:**
  - el osciloscopio midió en `A0` de 60 a 120 mVpp, igual con señal y sin
    ella;
  - es de banda ancha y crece hacia 0,5–1 MHz;
  - entre 0 y 25 kHz no tiene tonos.
- **El ADC ve un ruido del mismo orden:** de 6 a 11 mV de σ robusta y de 16 a
  27 mV de σ total. Es blanco y aditivo.
- **No hay filtro que lo corte antes del ADC.**
  - El ADC toma muestras de 4 µs (84 ciclos a 21 MHz) cada 100 µs, con un
    ancho de banda de varios MHz.
  - Entre la AFE y el ADC no hay filtro pasivo.
  - El Sallen-Key de 4,95 kHz de la AFE, con un MCP6002 de 1 MHz de producto
    ganancia-ancho de banda, deja pasar componentes de 100 kHz a 1 MHz por
    encima de su banda de rechazo: es la fuga conocida de ese circuito.
- **Ruido de 0,1 a 1 MHz sólo puede aparecer en muestras a 10 kS/s plegado.**
  Si el ADC viera nada más la parte del ruido entre 0 y 5 kHz, sería una
  fracción mínima del que mide el osciloscopio.

**Salvedad:** no quedó anotado si la punta del osciloscopio estaba en `A0`
durante las capturas. Su cable de masa puede captar ruido radiado, así que una
parte del ruido podría venir de la medición. La repetición tiene que hacerse
sin la punta.

**La prueba directa** es el filtro RC del #41 en `A0` y `A1`, repitiendo A y
D. Con plegado, la σ robusta tiene que bajar a la mitad o menos, y quedar
cerca del piso del camino directo (2,7 cuentas en G). Si no baja, el ruido
está en la banda y el RC no lo resuelve. El caso A no necesita generador:
cómo hacerlo y cómo leerlo está en el
[§2 de la hoja de pruebas pendientes](../testing/2026-11-28-hoja-pruebas-pendientes.md#2-el-filtro-rc-en-a0-y-a1).
Queda como propuesta: el firmware y el hardware siguen sin cambios hasta
después de la entrega.

*Corrección del 28/11:* la versión anterior decía que la σ robusta tenía que
bajar «a 1 o 2» cuentas. Es menos que el piso medido con el generador
directo, así que la expectativa queda como cociente contra el caso sin el RC.

**Las ráfagas de la pantalla** son otro mecanismo y están también sin la AFE.
El RC las atenúa si entran por los cables, pero no si entran por la masa o la
referencia.

### 8.5 La AFE: ganancia y reposo (para el #8)

- **Ganancia en el rango de 10 V, a 50 Hz,** contra la nominal (1,65 V de pico
  en el pin por 10 V de pico en la bornera), con la conversión nominal de
  3,3 V:
  - **0,75 con 2 Vpp** (D) y con 20 Vpp: la pantalla marcó 5,321 V por
    7,071 V;
  - **0,78 con 10 Vpp** (C).

  El osciloscopio dio 1,44 Vpp en `A0` con 9,52 Vpp en la entrada, unos 0,9 de
  la nominal, con la banda de ruido incluida. Es lo mismo que el 16/11 (−26 %):
  **`R10` sigue sin ajustar.**
- **Reposo de `A0`:** 1,836 V con el osciloscopio y 2218 cuentas sin señal
  (1,79 V con 3,3 V de referencia), contra 1,650 ± 0,010 V del protocolo:
  **`R8` sin ajustar.**
- **Reposo de `A1`** (corriente, sin la pinza): 1927 cuentas, 1,55 V.
- **Consecuencia para el #8:** el registro de calibración rechaza ganancias a
  más de ±10 % de la nominal (`GAIN_TOLERANCE`). Antes de calibrar hay que
  ajustar `R10` y `R8` y anotar sus posiciones. El procedimiento sigue el
  paso 2 del protocolo de tensión, y mide la ganancia en continua con una
  pila, sin generador: está en el
  [§3 de la hoja de pruebas pendientes](../testing/2026-11-28-hoja-pruebas-pendientes.md#3-ajuste-de-r10-y-r8).
- **Puede que el ajuste no alcance** (28/11).
  - Enzo dijo el 24/10 que `R8` y `R10` seguían como el 17/10, en el tope que
    baja `PA0`. Pero el reposo medido (1,79 a 1,84 V, como el 19/10) no
    coincide con lo que predice ese tope, 1,52 o 1,70 V.
  - Según la fórmula del protocolo, ese tope es el de más resistencia,
    aunque el diagnóstico del 17/10 lo describe como el de 0 Ω. La ganancia
    va con `R9 + R10`: **si `R10` sigue en el de más resistencia, la ganancia
    ya es la máxima,** y hace falta cambiar `R9`.
  - La hoja lo averigua antes de ajustar.

### 8.6 Lo que se descartó

- **La AFE no invierte.** La inversión que se vio era del disparo alternado del
  osciloscopio; con disparo de flanco en CH1, la salida va en fase con la
  entrada.
- **No hay tonos en 9,3 kHz ni en 124 kHz.** Las dos lecturas automáticas eran
  espurias.
- **No hay lazo de masa por el osciloscopio:** el OWON HDS1022M-I tiene los
  canales aislados. El cable de masa de la punta sí puede captar ruido
  radiado. La advertencia del §10.4 de la hoja quedó corregida.
- **No son picos aislados del 30 al 50 % de la amplitud,** la sospecha del
  18/11. El osciloscopio no los ve, y el ADC muestra ruido de fondo y ráfagas.

## 9. Para el #41, sin implementar: el firmware queda congelado hasta después de la entrega

| Propuesta | Con los datos del 19/11 |
|---|---|
| f inválida si los intervalos entre cruces difieren más de 5 % | **Sí.** En D, la placa hoy da 114 a 116 Hz; con el criterio, todas las ventanas pasan a guiones. Con la señal limpia (F) quedan válidas del 98 al 100 % |
| Pasabajos de 150 Hz continuo antes de contar cruces | **Sí, con el ruido de hoy.** Con él y el criterio quedan válidas el 92 a 98 % de las ventanas en D (error máximo 0,15 Hz) y el 100 % en H (0,10 Hz). Con el criterio solo, el 0 % y el 14 % |
| Umbral de corriente relativo al fondo de escala | **k = 2 %** (sale debajo de 2 %, entra con 2,5 %) para FP1, Q1, D y el FC de I. El ruido solo llegó a 1,15 % en 198 ventanas: con 1 % pasaría una, y con 2 %, ninguna. Para el THDi y las barras, **20 %** hasta bajar el ruido: con 2 %, el ruido solo suma un THDi de 34 % de mediana |
| Filtro RC en hardware, igual en `A0` y `A1` | **Sí:** 1 kΩ y 10 nF (unos 16 kHz), del lado de la NUCLEO. Los detalles y la prueba, en el #41 |

Con el RC instalado hay que repetir el caso A y recalcular k: se espera un solo
k, de unos 2 %, para todo.

## 10. Para el #15: la respuesta en frecuencia de la AFE

**Ningún ensayo del 19/11 sirve como dato de respuesta en frecuencia de la
AFE.**

- **Con la AFE** sólo hubo senoidales de 50 Hz: C, D, A y los 20 Vpp.
- **La cuadrada y la triangular** pasaron por la AFE sólo en el osciloscopio,
  y en forma cualitativa: la forma se conserva y la salida va en fase.
- **Los 30 y 100 Hz y los armónicos** de B4 y B13 fueron con el generador
  directo en el pin, así que caracterizan el ADC y el firmware, no la AFE.
- **Fuera de este ensayo,** el repositorio tiene fotos del osciloscopio con el
  canal de **corriente** inyectado por la bornera a 50 Hz, 800 Hz, 1, 2, 9 y
  26 kHz ([`docs/testing/evidencia-banco/`](../testing/evidencia-banco/README.md),
  incorporadas el 23/11). Muestran la entrada y la salida en la retícula, sin
  lecturas de amplitud ni de fase, así que sirven como indicio, no como dato.

**Ensayo propuesto, con `R10` y `R8` ya ajustados:**

- Generador en `HiZ` en `J18`, rango de 10 V, 10 Vpp.
- Senoidales de 50, 100, 250, 500, 750 y 1000 Hz.
- Para cada frecuencia:
  - `acquire_signals.py` durante 10 s, para la ganancia;
  - el osciloscopio aislado en la entrada y en `A0`, con disparo de flanco en
    CH1, para la fase.

Para el Sallen-Key nominal (fc = 4,95 kHz, Q = 0,73) se espera a 750 Hz una
ganancia plana (+0,01 dB) y unos −12° de fase, contra −0,8° a 50 Hz.

## 11. Pendientes

Todas, con el material, el procedimiento y la prioridad, están en la
[hoja de pruebas pendientes](../testing/2026-11-28-hoja-pruebas-pendientes.md)
(28/11).

1. **B10:** hecha el 28/11, con generador (§7.1).
2. **El paso 2 de la hoja del laboratorio:** el 3V3 con el multímetro, que
   separa el −0,6 % del generador. El 28/11 se midió en otra NUCLEO (3,284 V),
   así que falta en la del 19/11.
3. **`R10` y `R8`,** antes del #8 (§8.5; hoja, §3).
4. **Después de la entrega:**
   - el RC en `A0` y `A1`, con el caso A en casa (hoja, §2) y el D con
     generador;
   - la calibración, en el orden de la hoja (§4);
   - el #41 y el #30.
5. **Opcionales del §10** (hoja, §5):
   - B' y E;
   - los pasos 4 y 6 del osciloscopio, para la correlación de las ráfagas con
     el SPI.

## 12. Datos y reproducción

- **Capturas,** en `software/captures/laboratorio/`, que no se versiona:
  - `capture_*_diag_*` y `capture_square_cuadrada_2vpp_d5_*`, con sus muestras,
    `_power.csv` y `_summary.json`;
  - las salidas del smoke test, `b4-*.txt`, `cuadrada-2vpp.txt` y `b10.txt`.
- **Fotos e informe del osciloscopio,** en
  `software/captures/laboratorio/Pruebas 19-11-2026/`.
- **Scripts,** en [`docs/audits/evidence/2026-11-19/`](../audits/evidence/2026-11-19/),
  con Python 3, numpy y scipy:
  - `analisis_s10.py`: el ruido, la réplica del estimador y el caso A;
  - `analisis_s10b.py`: la forma de los picos, el THD con la f correcta y la
    corriente sintética para k;
  - `analisis_nivel.py`: el ruido contra el nivel de la señal.

  Cada uno guarda su salida en `salida-*.txt`. Se corren desde esa carpeta; la
  carpeta de las capturas se cambia con la variable `CAPTURAS_LABORATORIO`.
- **Scripts para las pruebas pendientes** (28/11), en la misma carpeta. Reciben
  las capturas como argumentos:
  - `comparar_ruido.py`: el ruido de varias capturas, con las definiciones del
    §8.1, y el cociente contra la primera. Con el caso A del 19/11 da 8,15 y
    6,87 cuentas de σ robusta, como la tabla;
  - `verificar_sobre_rango.py`: la bandera de sobre-rango contra el umbral,
    ventana por ventana, desde el `_power.csv`.
