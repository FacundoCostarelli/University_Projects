# Armónicos, cos φ1 y factor de cresta en la página 3 (issue #31) — 5 de noviembre de 2026

- **Rama:** `feat/armonicos-pagina-3`. [PR #32](https://github.com/ebelmonteutn/power-meter/pull/32)
  con base `main` y **listo para revisión desde el 12/11/2026**. El #29 entró
  a `main` el 11/11 (`88365ea`); el 12/11 se cambió la base del PR y se
  mergeó `main` en la rama, sin rebase (`cafbdd1`), con lo que suma el #27 y
  el #28. El build y las pruebas dieron verde con `main` adentro (§3). **B13
  queda para el laboratorio, como B4 y B10.**
- *Supersedido:* hasta el 12/11 el PR estuvo en borrador con base
  `fix/continuidad-temporal` (PR #29), que la rama tenía mergeada.
- **Aprobación:** Enzo escribió «Aprobado» en el
  [issue #31](https://github.com/ebelmonteutn/power-meter/issues/31) el 05/11 a
  las 14:55. Ésta es la primera etapa, como la recomendaba el issue.
- **Fuera de esta etapa:**
  - los armónicos en el visor, que es la segunda etapa y quedó anotada en el
    #31;
  - alternar V e I con una pulsación larga de `B1`.

Documentación relacionada:
[plan de la pantalla, §10](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md#10-la-página-3-armónicos-cos-φ1-y-factor-de-cresta-issue-31) ·
[definiciones, §8](../references/definiciones_potencias_IEEE1459.md#8-magnitudes-de-la-página-3-de-la-pantalla-05112026-issue-31) ·
guías de los ensayos [en casa](../testing/2026-11-05-guia-armonicos-en-casa.md)
y [en el laboratorio](../testing/2026-11-05-guia-armonicos-laboratorio.md)

---

## 1. Qué cambia

| Capa | Antes | Ahora |
|---|---|---|
| Página 3 | THDu, THDi, la f de la página 1 y un rectángulo `reservado: armonicos` | THDu y THDi; cos φ1 con su ind/cap; el factor de cresta de V y de I; las barras de los armónicos 2 a 15 de la corriente, con el mayor en números y la escala |
| Procesador | 40 armónicos por canal en cada ventana, descartados después del THD | además publica los armónicos 2 a 15 de la corriente, en fracción de la fundamental, y el factor de cresta de cada canal |
| `signal_tools` | Q1 y D a partir de los fasores de la fundamental | además FP1 = Re(V1·I1*)/(\|V1\|·\|I1\|), y `signal_crest_factor()` |
| Pantalla | sólo `TelemetryPowerMeasurement` | además `DisplayPowerQuality`, aparte en el snapshot |
| Telemetría y visor | — | sin cambios: `MSG_POWER_MEASUREMENTS` sigue en la versión 2 |

## 2. Decisiones

- **Sólo la corriente.** Las cargas distorsionan la corriente. La tensión
  sigue teniendo su THDu y, en la segunda etapa, irá al visor.
- **Guiones, no zona vacía.** Sin THD válido de la corriente, un guion gris en
  lugar de cada barra, y guiones en el armónico mayor y en la escala. Una
  barra vacía se lee como 0 %, y la regla de la pantalla es que lo que no se
  puede afirmar va con guiones.
- **Escala por pasos con histéresis** (`tft_barras`):
  - pasos de 5, 10, 20, 50 y 100 %;
  - sube en el acto, para que ninguna barra se salga de la zona;
  - baja cuando el armónico mayor entra con un 20 % de holgura en un paso más
    chico durante cinco refrescos seguidos (1,25 s);
  - un mayor que oscila alrededor del 20 % sube la escala al 50 % y la deja
    ahí: para volver al 20 % tendría que quedarse por debajo del 16 %;
  - un refresco sin THD válido no cambia la escala, para que las barras no
    salten al volver, pero corta la cuenta para bajar;
  - un armónico de más del 100 % se recorta y su barra va en rojo.
- **Una barra por vuelta del lazo.**
  - Las catorce de una vez son 8960 píxeles, que sumados al resto de la
    página 3 pasan de los 14 000 de un tick.
  - Por eso el tick sólo fija lo que tiene que mostrar cada barra, y
    `pantallas_avanzar_barras()` repinta una por vuelta, sólo la diferencia:
    a lo sumo 640 píxeles más un guion, menos de un cuarto de los 3000 de una
    etapa.
  - Nunca en la misma vuelta que una etapa del cambio de página, nunca
    durante un cambio de página y nunca fuera de la página 3.
- **cos φ1 en lugar de la f.**
  - La f de la página 3 repetía la de la página 1.
  - Junto al THDi, cos φ1 muestra si un FP bajo viene del desfase o de la
    distorsión.
  - Vale lo mismo que Q1: guiones sin fundamental o con un canal recortado.
  - Su ind/cap es el del FP, con la misma regla de la fase sin calibrar.
- **Factor de cresta por canal.**
  - El mayor apartamiento de los códigos crudos de la ventana respecto de la
    continua, dividido por el RMS de alterna del canal: la continua y el RMS
    que muestra la pantalla.
  - Los extremos se llevan muestra a muestra, antes del retardo fraccionario.
  - *Supersedido* (revisión, 05/11): la primera versión medía el pico en la
    ventana de potencia, después del retardo. Con la cuadrada y +50 µs, el
    rizado de la interpolación subía el factor de cresta de la corriente a
    1,27 contra 1,00 de la tensión. Hoy no se nota, porque el registro de
    calibración está vacío y el retardo apagado.
  - Va a guiones con `CLP` en su canal, como el RMS de ese canal.
  - También va a guiones con menos de 1 mV o 1 mA de RMS, el piso de P y S.
    La primera prueba lo mostró: un canal plano daba 1,00, porque restar una
    media calculada en `float` deja un residuo constante.
- **Sólo para la pantalla.**
  - Los valores nuevos van en `DisplayPowerQuality`, aparte en el snapshot de
    `display_adapter`.
  - `TelemetryPowerMeasurement`, el `MSG_POWER_MEASUREMENTS` v2 y el visor
    quedan como estaban.
  - Sin la calidad de la ventana, `display_adapter_publish()` con `NULL`,
    cos φ1, los factores de cresta y los armónicos van como NaN, y el
    adaptador los pasa a guiones: nunca un 0,000 ni barras en 0 % con
    número.
- **Resultado determinista.**
  - `signal_processor_take_power_quality()` limpia el resultado antes de
    llenarlo.
  - `test_measurement_window` lo compara con `memcmp`, y con el campo nuevo
    el relleno de la estructura quedaba con basura de la pila y la prueba
    fallaba según cómo cayera.

## 3. Verificación

- **Host:** 15 suites C aprobadas.
  - `test_tft_barras`, nueva: la escala sube en el acto, baja con holgura y
    paciencia, reinicia la cuenta, también con un refresco sin armónicos,
    baja varios pasos y no desborda. Tres mutantes de la histéresis quedan
    detectados.
  - `test_tft_layout`, la página 3:
    - las barras en su zona y sin pisar rótulos;
    - el repintado de sólo la diferencia;
    - los guiones sin THD válido: los dos borrados y los catorce guiones, y
      a la vuelta, los catorce borrados de guion y las dos barras;
    - la barra recortada en rojo, y justo el 100 %, entera y en cian;
    - la escala sin saltos;
    - nada de barras fuera de la página 3 ni durante un cambio de página;
    - B2 simulado sobre la página 3: 30 pulsaciones cada 300 vueltas, con
      las medidas alternadas en cada tick, la etapa y el tick de cada vuelta
      dentro de los 14 000 píxeles de un tick, y las barras repintadas en
      cada una de las diez visitas;
    - **la zona de barras, píxel por píxel:** el sustituto del panel pinta un
      framebuffer de 240×320, y una secuencia al azar pero repetible de 6000
      pasos compara 39 veces la zona con lo que tiene que mostrar. Los pasos
      son ticks con medidas variadas, cambios de página y vueltas sueltas,
      también a mitad de un redibujado. Aparte, una barra que pasa de roja
      a cian y vuelve.
  - `test_tft_layout`, los presupuestos: la etapa más cara (2970 píxeles) y
    el tick más caro (11 722) son los mismos de antes.
  - `test_medidas_adaptador`: escalas y validez de cos φ1, del factor de
    cresta y de los armónicos, también con pérdida de muestras, con recorte
    de cada canal y sin fundamental.
  - `test_display_adapter`, nueva: el snapshot con la calidad de la ventana
    y sin ella.
  - `test_signal_tools`: cos φ1 con fasores conocidos y con armónicos en la
    corriente; el factor de cresta de una senoidal, una cuadrada y una
    triangular, y su piso; con el retardo fraccionario en +50 µs, la
    cuadrada da 1,00 en los dos canales; los campos nuevos del procesador.
  - `test_harmonic_accuracy`, ahora en `--test`: los cocientes publicados
    son bit a bit los de la función de armónicos del firmware. El error de
    los impares es de 0,064 pp o menos entre 49,5 y 50,5 Hz.
  - `test_measurement_window`: las ventanas siguen saliendo bit a bit iguales
    a las del procesador directo.
- **Mutantes:** 16 errores plausibles del dibujo de las barras, de la
  escala y del adaptador, varios de los cuales pasaban las pruebas antes de
  la revisión (§5), quedan todos detectados.
- **Pruebas de PC:** 130 del visor y 82 del smoke test y las herramientas,
  las mismas de antes.
- **ARM:** build limpio (`-cleanBuild`), Debug y Release, 0 errores y
  0 warnings cada una. Release ocupa 74 732 B de flash (+2604) y 69 112 B
  de bss (+608), contra el #29.
- **`main.c`:** todo dentro de USER CODE y en CRLF.
- **Con `main` mergeado, el 12/11** (`cafbdd1`; el merge entró sin
  conflictos): las 15 suites C de host aprobadas, 130 pruebas del visor y
  83 del smoke test y las herramientas (una más, del #27), y build limpio
  con 0 errores y 0 warnings en Debug y en Release. Release sigue en
  74 732 B de flash y 69 112 B de bss. El firmware de la rama lleva ahora la
  prioridad muy alta del DMA del ADC (#28); B11 y B12 se habían ensayado con
  la prioridad alta.
- **En placa, el 10/11:** B11 y B12 aprobados, en casa y sin generador
  (§4). B13 queda para el laboratorio.

## 4. Ensayos en placa

- **En casa, sin generador, aprobados el 10/11/2026** por Francisco, con
  `ee31eb0` en Release ([guía](../testing/2026-11-05-guia-armonicos-en-casa.md);
  [registro del día](2026-11-10-ensayos-en-casa-pr28-pr29-pr32.md), §2.5,
  §2.6 y §7.6):
  - **B11, entradas abiertas en la página 3:** THDu, THDi y FP1 en guiones,
    FC `V` 3,09 y FC `I` 2,54 con número, `I H-- -----%` y `esc ----`, un
    guion en cada uno de los catorce lugares, el eje `3 5 7 9 11 13 15` y
    `Rango: 10V`, sin textos encimados; sin `D5`, todo en guiones, el factor
    de cresta incluido, y `Rango: ----`. Como la tabla de la guía.
  - **B12, B2 con la página 3,** 60 s: 0 tramas inválidas, 0 saltos, 0
    faltantes, 0 ventanas con `ADC_DISCONTINUITY`, 60 `MSG_STATUS`, 0
    saltos de timestamp, fs 9999,91 ± 0,10 Hz en 1 tramo, todos los
    contadores del estado en 0 y `PM` apagado.
  - **Tiempo de `process_adc_block`, contra el #29 en Release:** intermedios
    1,563 / 1,563 / 1,572 ms (último, mínimo, máximo) contra 1,496 / 1,495 /
    1,504: **+0,067 ms**, lo que estimaba la guía; cierre de ventana 5,756 /
    5,699 / 5,957 ms contra 5,767 / 5,667 / 5,833: de −0,01 a +0,12 ms, la
    dispersión de un bloque. Muy por debajo de los 12,8 ms. Las dos corridas
    fueron con ruido, sin fundamental: el cierre con las RFFT se mide en el
    laboratorio (registro del día, §4.3).
- **Pendiente en el laboratorio, con el generador**
  ([guía](../testing/2026-11-05-guia-armonicos-laboratorio.md)), en la misma
  visita que B4 y B10 (B13):
  - cuadrada, triangular, senoidal y 120 Hz;
  - el armónico mayor, con ±0,1 en el último dígito, y los demás como alto
    de barra, con ±1 píxel;
  - los pares de la cuadrada, de hasta un 0,8 %, son normales.

## 5. Revisión por subagente

Sobre `9cfe3e7`, con el worktree sin tocar. Además de correr las suites, el
revisor simuló la zona de barras sobre un framebuffer con el código real,
unas 8,6 millones de vueltas del lazo, sin un píxel viejo; probó mutantes;
desensambló el factor de cresta, y corrió el procesador con el retardo
fraccionario encendido.

| Hallazgo | Arreglo |
|---|---|
| **Latente:** el factor de cresta de la corriente se medía después del retardo fraccionario. Con la misma cuadrada en los dos canales y +50 µs, 1,27 en la corriente contra 1,00 en la tensión. Hoy no se ve, porque con el registro vacío el retardo está apagado | Los extremos se llevan con los códigos crudos, antes del retardo (`f36a277`). Con 0, +50 y −30 µs, 1,0005 en los dos canales |
| Las pruebas dejaban pasar errores plausibles del dibujo: el guion sin borrar la barra, la barra sin borrar el guion, el cambio de rojo a cian, la escala con un tick de atraso, las barras sin repintar al volver a la página 3. El B2 simulado no medía ningún tick con barras nuevas | El framebuffer y la prueba píxel por píxel, y las demás del §3 (`e563110`) |
| La validez del factor de cresta sin la pérdida de muestras pasaba las pruebas del adaptador | Los campos nuevos, verificados con pérdida de muestras, recorte y sin fundamental (`e563110`) |
| Un refresco sin armónicos válidos no cortaba la cuenta para bajar la escala, que pide refrescos seguidos | `barras_escala_sin_datos()` (`90d5cb4`) |
| `display_adapter_publish()` sin la calidad dejaba cos φ1 en 0,000 y las barras en 0 %, con número, si las banderas daban la fundamental y el THDi por válidos. Ningún llamador lo hace hoy | NaN en todo lo de la página 3 y `test_display_adapter` (`f683934`) |
| `tft_barras` no seguía las convenciones del proyecto | Guarda, Doxygen y llaves (`5d90a49`) |
| Guías y plan: el H5 al 20 % cae justo en el borde de la escala de 20 %; B13 pedía ±0,1 en armónicos que la pantalla no muestra con número; el factor de cresta, sin tolerancia; el enlace a la guía de B4 y B10, que está en el #19; FC `I` cerca de su piso con las entradas abiertas | H5 al 15 %; B13 con ±0,1 sólo en el armónico mayor y ±1 píxel en las barras; las tolerancias; el enlace a la rama del #19; la nota en B11 (`57af1f6` y `a40f38e`) |

Lo que el revisor verificó sin encontrar nada:

- la máquina de estados de las barras;
- que la escala y las barras sean siempre coherentes;
- los formatos del encabezado;
- el procesador: THD, P, S, Q1, D y las ventanas, sin cambios;
- la telemetría;
- `main.c`, dentro de USER CODE y en CRLF;
- la pila.

Al pasar los extremos a muestra por muestra cambió el costo: ya no hay
0,5 ms de más al cerrar la ventana, sino unos 0,05 ms en cada bloque, en
Release. La guía de casa compara ese número con el del #29.

## 6. Segunda etapa, para después

Los armónicos en el visor, anotados en el #31:

- un mensaje nuevo, `MSG_QUALITY` (`0x07`), con h2 a h40 de V y de I,
  cos φ1 y los factores de cresta;
- como el `MSG_STATUS`, sólo con la UART libre;
- el visor, el smoke test y `acquire_signals.py` lo aceptan antes de que el
  firmware lo emita;
- con eso, la página 3 se compara con el visor como en B3 y B4.
