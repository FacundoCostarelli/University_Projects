# Pulsador externo de cambio de página (issue #33) — 11 de noviembre de 2026

- **Rama:** `feat/pulsador-externo`, desde `main` (`5802f8c`), en el worktree
  `power-meter-pulsador`. Tiene `main` mergeado desde el 12/11 (`955dc25`),
  con el #29. [PR #35](https://github.com/ebelmonteutn/power-meter/pull/35),
  listo para revisión desde el 13/11, con los ensayos BT aprobados en placa
  ([§7](#7-ensayos-en-placa-13-de-noviembre-de-2026)).
- *Supersedido* (13/11): el PR estaba en borrador hasta los ensayos BT.
- **En `main` desde el 13/11** (`19f21dd`); el issue #33 se cerró con el
  merge. Lo que vino después, en el
  [§8](#8-después-del-merge-13-de-noviembre-de-2026).
- **Decisión de Francisco (11/11):** la NUCLEO va dentro de una carcasa y `B1`
  (`PC13`) queda inaccesible. Las páginas se cambian con un pulsador externo
  con contacto conmutado (común, NA y NC), usando los dos contactos, y `B1`
  deja de usarse. Francisco confirmó los pines, el cableado y los textos del
  pie el mismo día, y que el ensayo en casa se hace con los pull-up internos.
- **Pulsador (Francisco, 11/11):** SYC PUL-MET-BLUZ-16, metálico de 16 mm
  para atornillar, con contactos de 8 A y un anillo luminoso de 12/24 V, que
  queda sin conectar porque la placa no tiene 12 V.
- **Montaje (decisión de Francisco del 12/11):** atornillado en la tapa del
  gabinete y **directo a la NUCLEO con tres cables de unos 20 cm**, con
  holgura para abrir la tapa: NA a `D15` (`PB8`), NC a `D14` (`PB9`) y común
  a `GND` (CN5 pin 7). **Sin componentes externos ni plaquita:** el montaje
  del proyecto usa sólo los pull-up internos, porque es un proyecto de
  materia, que se muestra al profesor y no se vuelve a usar. El anillo
  luminoso sigue sin conectar. En el ensayo del 13/11 los terminales se
  identificaron por las marcas del pulsador, sin el multímetro, y BT1 y BT3
  confirmaron la conexión ([§7](#7-ensayos-en-placa-13-de-noviembre-de-2026)).
- *Supersedido* (12/11): el 11/11 el montaje preveía una plaquita fija a la
  tapa con los componentes externos y un cable de 4 hilos, con el 3V3 de CN6
  pin 4. No se construye.

Documentación relacionada:
[issue #33](https://github.com/ebelmonteutn/power-meter/issues/33) ·
[cableado y diagrama](../hardware/tft-ili9341-cableado.md#pulsador-de-cambio-de-página-issue-33) ·
[guía de los ensayos en casa](../testing/2026-11-11-guia-pulsador-externo.md) ·
[plan de la pantalla, §3](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md#3-decisiones-tomadas)

---

## 1. Qué cambia

| | Antes | Ahora |
|---|---|---|
| Pulsador | `B1` (`PC13`) de la NUCLEO | externo, NA en `PB8` (`D15`, CN5 pin 10), NC en `PB9` (`D14`, CN5 pin 9), común a `GND` (CN5 pin 7) |
| Lectura | EXTI por flanco descendente, prioridad 5; la interrupción levantaba una bandera | sondeo en `display_tft_poll()`, una vez por vuelta del lazo, con un solo acceso a `GPIOB->IDR`; sin interrupciones |
| Antirrebote | 200 ms entre pulsaciones aceptadas | la pulsación cuenta cuando NA baja con NC en alto y se rearma en reposo; se conservan los 200 ms entre pulsaciones aceptadas |
| Fallas | — | los dos contactos en alto (cable cortado) o en bajo (corto) más de 250 ms: no cambia de página |
| Pie | `B1: siguiente`, rótulo fijo | campo de 13 caracteres: `Boton: pagina` en gris; `BOTON: CABLE` o `BOTON: CORTO` en rojo invertido en falla |
| `PC13` y `EXTI15_10` | `B1` en el `.ioc`, `EXTI15_10_IRQHandler`, su habilitación y `HAL_GPIO_EXTI_Callback` | `PC13` fuera del `.ioc` y del código que genera; los tres quitados. `PC13` queda libre |

Lo que hacía `B1` se conserva: una pulsación avanza una página. `B1` no tenía
pulsación larga ni otra función.

## 2. Decisiones

- **Pines `PB8` y `PB9`.** Tolerantes a 5 V (`FT`, DS10693 tabla 10), libres
  en `main` y en el AFE, R01 y R02, y a dos pines del `GND` de CN5. No
  chocan con la pantalla, `A0`/`A1`, la llave de rango, la USART2, el SWD ni `LD2`. `D3`
  (`PB3`) se descartó porque sale como SWO. `D14` y `D15` son los pines I2C
  del conector Arduino, y en la NUCLEO-F446RE van directo a `PB9` y `PB8`
  (SB46 y SB52 abiertos de fábrica, UM1724 tabla 10).
  *Agregado* (13/11): el 11/11 se verificó sólo contra la R01. Enzo
  confirmó que la R02 tampoco usa `D14` ni `D15`, y en su esquema, que
  llega a la NUCLEO por `J15` y `J12`, ninguna etiqueta nombra `D14`,
  `D15`, `PB8` ni `PB9`.
- **Los dos en el mismo puerto.** Se leen con un solo acceso a `IDR`: un
  cambio de contacto entre dos lecturas separadas podría aparecer como los dos
  en bajo, que es la combinación del corto.
- **Sondeo y no EXTI.** No agrega interrupciones y no toca las prioridades del
  ADC ni del DMA. La falla del cable es un estado, que no tiene flanco: con
  EXTI igual habría que mirarla periódicamente. Una pulsación humana dura más
  de 50 ms, y la vuelta más larga del lazo, unos 11 ms en Release.
- **Rearme en reposo, no sólo con NC en bajo.** El pedido fue «se rearma
  recién cuando NC vuelve a bajo». Se exige además NA en alto, es decir el
  reposo completo. Con un contacto conmutado son lo mismo: NC en bajo con NA
  también en bajo es el corto, que los rebotes no producen.
- **Umbral de falla: 250 ms.** Un tránsito normal, con los dos contactos
  abiertos, dura milisegundos; 250 ms es además el período de refresco de la
  pantalla. La falla se ve a lo sumo medio segundo después de producirse.
- **Salida de la falla: 250 ms seguidos de reposo,** que dejan el pulsador
  armado. Un cable flojo que hace contacto por momentos mantiene la falla, y
  una pulsación que empezó en falla no cuenta.
- **Sin modo degradado con un solo contacto.** Con un contacto se vuelve al
  antirrebote por tiempo, un NA cortado no se distingue de no apretar, y suma
  estados para un caso que se arregla reparando el cable. En falla la
  medición y la telemetría siguen; sólo queda fija la página.
- **El NA cortado se ve recién al mantener el botón.** Con el botón suelto los
  contactos quedan como en reposo. Una pulsación corta no avanza la página ni
  declara falla; una de más de 250 ms declara `BOTON: CABLE` mientras dura.
- **El aviso, en el pie.** Reemplaza a la ayuda `B1: siguiente`, en el lugar
  donde se explica cómo cambiar de página, y con el video inverso rojo de las
  alarmas. Se refresca también durante un cambio de página, como el
  indicador de rango.
- **Sin bit en `MSG_STATUS`.** El pulsador no afecta las mediciones. El
  `MSG_STATUS` está en `main` desde el #29 (11/11), pero sumarle un campo es
  cambiar su versión y los tres programas que lo leen (el visor, el smoke
  test y `acquire_signals.py`), para un dato que ya se ve en la pantalla.
  `PageButton` lleva igual la cuenta de fallas, `fault_count`, por si más
  adelante se quiere transmitir. Cuando se decidió, el 11/11, el `MSG_STATUS`
  todavía no estaba en `main`.
- **CubeMX.** `PC13` sale del `.ioc` a mano, con el código que genera para él
  (`MX_GPIO_Init()` y `main.h`): es lo que daría regenerar sin `B1`. `PB8` y
  `PB9` se configuran en `tft_platform.c`, fuera del `.ioc`, como el resto
  del hardware del display; si el `.ioc` habilitara un I2C, la compilación se
  detiene con un `#error`, como la guarda de TIM2 y TIM5. El vector de
  `EXTI15_10` queda en el `Default_Handler` del arranque; la interrupción no
  se habilita.
- **`UI_FIELD_MAX_LEN` de 12 a 13.** `Boton: pagina` mide 13. Son dos bytes
  más por campo.
- **Componentes externos: no se montan** (decisión de Francisco del 12/11).
  El montaje del proyecto usa sólo los pull-up internos, que el firmware deja
  siempre habilitados. Los externos quedan documentados como recomendación
  para una versión de producto, con el motivo de cada uno
  ([cableado](../hardware/tft-ili9341-cableado.md#componentes-externos-recomendación-para-una-versión-de-producto)):
  - **pull-up de 4,7 kΩ a 3V3:** los contactos de 8 A son de potencia,
    normalmente de plata, y con los ~0,08 mA del pull-up interno pueden
    fallar de forma intermitente; con 4,7 kΩ pasan 0,7 mA;
  - **1 kΩ en serie hacia el pin:** el cuerpo metálico del pulsador es lo que
    se toca, y el resistor limita la corriente de una descarga
    electrostática;
  - **100 nF del lado del pin a `GND`:** filtra lo que entre por un cable
    largo o que salga del gabinete.

  Lo que el proyecto resigna: con tan poca corriente un contacto puede no
  conducir de forma intermitente. Si es el NA, la pulsación se pierde y se
  repite. Si es el NC en reposo, el firmware lo ve como cable cortado: el pie
  dice `BOTON: CABLE` y no se cambia de página hasta que vuelva a conducir.
  Nunca hay un cambio de página de más. En BT1 una pulsación perdida se
  anota como dato, sin cambiar el criterio de aprobación.
- *Supersedido* (12/11): el 11/11, con los datos del pulsador, el pull-up de
  4,7 kΩ figuraba como necesario en el montaje final, el 1 kΩ como
  recomendado y el 100 nF como opcional, los tres en una plaquita en la
  tapa.
- *Supersedido* (11/11, con los datos del pulsador): la primera versión
  ponía los tres componentes como recomendación general, con el cable
  saliendo de la carcasa.

## 3. Verificación

- **`test_page_button`, nueva:** pulsación limpia y mantenida, botón apretado
  durante el arranque, rebotes de NA al apretar y al soltar y de NC al
  soltar, intervalo mínimo con pulsaciones cada 100 y cada 300 ms, tránsito
  lento, falla abierta y en corto con sus fronteras de 250 ms, salida de la
  falla con reposo continuo, un cable flojo durante la falla, cada cable
  cortado por separado, falla que cambia de tipo, desborde de
  `HAL_GetTick()` y lecturas irregulares. **Mutantes:** de los once
  probados, diez quedan detectados (sin desarmar, umbral `<=`, sin
  intervalo, reposo no continuo, pulsación en falla, armado al inicio,
  rearme en tránsito, salida sin armar, falla abierta como corto, intervalo
  contado desde la rechazada). El once, no desarmar al entrar en falla, era
  equivalente y se quitó el código.
- **`test_tft_layout`:** el pie dice `Boton: pagina` desde el arranque; cada
  falla pinta las 13 celdas en rojo invertido y la vuelta, en gris; un tick
  sin cambios no pinta nada; la falla se ve durante un cambio de página sin
  tocar el área de contenido. El tick más caro, con el pulsador entrando en
  falla en el mismo tick, pasa de 11 722 a **12 632 píxeles** (tope
  14 000, 4,8 ms). La etapa más cara sigue en 2970.
- **`--test`:** las nueve suites C de host aprobadas; 43 pruebas de
  `tools/tests`.
- **ARM:** build limpio (`-cleanBuild`), Debug y Release, 0 errores y
  0 warnings cada una. El ELF de Release tiene `page_button_*` y
  `tft_platform_read_button`, y ya no tiene un `EXTI15_10_IRQHandler` propio.
- **`main.c`:** el único cambio es el bloque de `B1` en `MX_GPIO_Init()`,
  fuera de USER CODE, que es el que CubeMX deja de generar sin `PC13`.
- **Con `main` mergeado, el 12/11** (`955dc25`): 13 suites C de host
  aprobadas, las nueve de antes y las cuatro que llegaron con el #29; 130
  pruebas del visor y 83 del smoke test y las herramientas; y build limpio
  con 0 errores y 0 warnings en Debug y en Release. Release ocupa 72 500 B
  de flash y 68 664 B de bss. El firmware de la rama emite ahora el
  `MSG_STATUS`, y la guía lo espera en BT4.
- **En placa:** ensayos BT aprobados el 13/11, con el montaje del proyecto
  ([§7](#7-ensayos-en-placa-13-de-noviembre-de-2026)).

## 4. Documentos que nombran a `B1`

«B1» nombra dos cosas: el botón y el ensayo B1 de la pantalla. Sólo cuentan
las del botón.

| Documento | Qué se hizo |
|---|---|
| `README.md` raíz | tabla de pines, diagrama, fila del display y lista de suites, actualizados |
| `firmware/.../README.md` | pines, interrupciones, archivos, tiempo real y suites, actualizados |
| `docs/hardware/tft-ili9341-cableado.md` | sección nueva con el pinout, el diagrama y los componentes externos; `B1` como supersedido |
| plan de la pantalla (`2026-10-18-integracion-tft-ili9341.md`) | nota de decisión en §3 que supersede a `B1`, incluidas las pruebas de §8 que dicen «pulsando `B1`»; las filas de §8 no se tocan, porque son ensayos hechos con `B1` |
| estados del 18/10 al 21/10, auditorías de ClickUp | históricos: registran ensayos hechos con `B1`; no se tocan |
| guía del #28 (`main`) | ensayo hecho el 10/11; histórica |
| guía del #29 y guía de casa del #32 (en sus ramas) | ensayos hechos el 10/11; históricas |
| guía de laboratorio del #32 (B13) y guía de B4/B10 del #19, en sus ramas | se ejecutan con el firmware del #32 y el de `main`, que todavía tienen `B1`. Si el #33 llega a `main` antes de la visita al laboratorio, cambiar «pulsar `B1`» por el pulsador externo, en cada rama, al mergear `main`. **Hecho el 13/11** en la rama del #19, con las dos guías y la hoja del laboratorio: ver el §8 |
| plan de la pantalla en el #32 (B11 a B13) | B12 dice «`B1` cada ~300 ms»; se resuelve igual que la guía de laboratorio. *Corrección* (13/11): B12 se hizo el 10/11 con `B1`, así que la fila queda como está, igual que las demás de §8 del plan; B13 no nombra el botón y enlaza a la guía |

## 5. Choques con los PR abiertos

Verificados el 12/11 con merges de prueba (`git merge-tree`), no sólo
mirando qué archivos toca cada rama:

| PR | Choque | Estado |
|---|---|---|
| #29, ya en `main` | `tools/build_firmware.py`: las dos ramas agregaban suites al final de la misma tupla de `--test` | **resuelto el 12/11** al mergear `main` (`955dc25`): se conservan las dos, primero las tres del #29 y después `test_page_button`. `main.c` y el README del firmware se mergearon solos |
| #32 | el README del firmware, un bloque: las dos ramas cambian el párrafo de `test_tft_layout` | **resuelto el 13/11** en `9bdcf73` (§8), con un párrafo repetido que se corrigió después; se conservan los dos textos. El resto se mergea solo: `display_tft.c`, `tft_pantallas.c` y `.h`, `test_tft_layout.c`, `main.c` y `tools/build_firmware.py`. En un merge de prueba, descartado, las 16 suites C de host pasan sobre la combinación, con el presupuesto del tick incluido. El build ARM de la combinación dio 0 errores y 0 warnings en Debug y en Release, en `db4e845` (§8) |
| #19 | `README.md` raíz, la fila del display | **resuelto el 13/11** al mergear `main` en la rama del #19 (`4c0a490`): la descripción de `main`, con el pulsador externo, y la última columna del #19 |

*Corrección* (12/11): la primera versión de esta tabla decía que con el #29
no había ningún archivo en común. Ese análisis había mirado sólo los
archivos del firmware y no `tools/build_firmware.py`.

Cuando el #32 entre a `main`, se mergea `main` en `feat/pulsador-externo`
(con merge, nunca rebase).

## 6. Ensayos en placa

Con la [guía de los ensayos en casa](../testing/2026-11-11-guia-pulsador-externo.md),
con los pull-up internos y sin componentes externos. Hechos el 13/11; los
resultados, en el §7.

- [x] sin pulsador, el pie avisa `BOTON: CABLE` (paso 1);
- [x] terminales del pulsador identificados (paso 2): por las marcas C, NA y
  NC del pulsador, sin el multímetro; los dos restantes son los del anillo
  luminoso. BT1 y BT3 confirman la conexión;
- [x] BT1: pulsaciones normales, mantenidas y a medias; `B1` ya no hace nada.
  Una pulsación perdida se anota como dato, sin cambiar el criterio de
  aprobación. La pulsación a medias no se puede hacer: el pulsador conmuta
  de golpe;
- [x] BT2: rebotes, con pulsaciones rápidas;
- [x] BT3: cada cable desconectado y los dos cortos;
- [x] BT4: B2 con el pulsador nuevo y el smoke test, 120 s, con el
  `MSG_STATUS`;
- [x] BT5: arranque con el botón apretado y con un cable suelto.

## 7. Ensayos en placa, 13 de noviembre de 2026

Hechos por Francisco en casa con la
[guía](../testing/2026-11-11-guia-pulsador-externo.md), con el firmware de
`baeb424` en Release y el montaje del proyecto: tres cables Dupont de 20 cm
directo a CN5, sólo los pull-up internos y el anillo luminoso sin conectar.
NUCLEO-F446RE con el panel, `D5` a `GND` (rango de 10 V), sin señal ni AFE.

- **ELF de Release:** SHA-256
  `3C9782678EE21B03EF553CC31803B52E42A5F69BED6D319BF867048EDF61C71E`.
- **Capturas:** el ELF, el `.map`, `b2-pulsador.txt` y `b2-pulsador.csv`, en
  `software\captures\pulsador\` de la copia principal, que no se versiona.

| Ensayo | Resultado |
|---|---|
| Paso 1, sin pulsador | ✅ `BOTON: CABLE`; al conectar el pulsador, `Boton: pagina` en gris |
| Paso 2, terminales | sin el multímetro: el pulsador trae marcados C, NA y NC, y los otros dos son los del anillo luminoso. La conexión la confirman BT1 y BT3, abajo. ✅ Cuerpo metálico (paso 2.6, hecho después de los BT): sin continuidad contra ninguno de los terminales |
| BT1 | ✅ casos 1, 2 y 4 como en la tabla; `B1` no hace nada. El caso 3, la pulsación a medias, no se puede hacer: el pulsador conmuta de golpe |
| BT2 | ✅ casos 1 y 3 como en la tabla: 12 pulsaciones en 6 s, y vuelve a la página del principio. Caso 2: se salteó una pulsación y nunca avanzó dos páginas por una, que es lo esperado con 200 ms entre pulsaciones aceptadas |
| BT3 | ✅ los ocho casos como en la tabla, detalle abajo |
| BT4 | ✅ tabla abajo |
| BT5 | ✅ caso 1: arranca en `Pag 1/3`, no avanza al soltar y la pulsación siguiente sí avanza. Caso 2: con NC desconectado, `BOTON: CABLE` en rojo medio segundo después de dibujarse la pantalla |

**BT3, caso por caso:**

1. NC desconectado: `BOTON: CABLE`; al reconectar, `Boton: pagina`.
2. C desconectado: igual que el 1.
3. NA desconectado, en reposo: el pie no cambia.
4. NA desconectado, pulsación rápida: no cambia de página y el pie sigue en
   gris.
5. NA desconectado, mantenido 1 s: `BOTON: CABLE` mientras dura; al soltar,
   `Boton: pagina`.
6. `D15` a `GND`: `BOTON: CORTO`, y no cambia de página.
7. `D14` a `GND`: en reposo, nada; apretado 1 s, `BOTON: CORTO`, y no cambia
   de página.
8. NC conectado y desconectado rápido: el pie alterna entre `Boton: pagina` y
   `BOTON: CABLE`, y la página nunca cambia.

**Por qué BT1 y BT3 confirman los terminales.** Con NA y NC invertidos, el
reposo se leería como botón apretado: la página avanzaría al soltar, y no al
apretar como en BT1 caso 2, y desconectar `D15` con el botón suelto daría
`BOTON: CABLE`, cuando en BT3 caso 3 no cambió nada. Con un terminal de la
luz en lugar del común, ninguna pulsación habría avanzado.

**Los contactos con los pull-up internos.** Con los cables puestos, ninguna
pulsación a ritmo normal se perdió (9 en BT1 caso 1, 1 en el caso 2 y 12 en
BT2 caso 1, más las del caso 3) y el pie no pasó a `BOTON: CABLE` fuera de
los casos de BT3. La única pulsación salteada, en BT2 caso 2, la explica el
intervalo de 200 ms. En este ensayo no se vio la conducción intermitente con
~0,08 mA que preveía el §2; un ensayo de 40 minutos no dice cómo se comporta
el contacto a largo plazo, que es lo que resolvería el pull-up de 4,7 kΩ de
una versión de producto.

**BT4**, 120 s, con pulsaciones cada ~300 ms de 30 a 60 s:

| Línea de la salida | Resultado | Esperado |
|---|---|---|
| `Tramas inválidas` | 0; saltos de secuencia: 0; tramas faltantes: 0 | igual |
| `Ventanas con ADC_DISCONTINUITY` | 0 de 600 | 0 de unas 600 |
| `MSG_STATUS válidas` | 120 | unas 120 |
| `Saltos de timestamp en MSG_SAMPLES sin tramas perdidas` | 0 | 0 |
| `Frecuencia de muestreo efectiva` | 9999,88 ± 0,04 Hz (k = 2), −11,6 ppm, dentro de la tolerancia de ±100 ppm de los relojes; 9372 bloques en 1 tramo sin huecos | 10 kHz, 1 tramo |
| `hueco(s) en las llegadas` | no aparece | no aparece |
| `Estado del firmware` | 74 958 bloques; cola llena: 0; reinicios del ADC: 0; huecos de adquisición: 0; tramas descartadas por la UART: 0 | contadores en 0 |
| `process_adc_block`, intermedios | último 1,497 ms; mínimo 1,495; máximo 1,504 | 1,50 ms, como el #29 en Release |
| `process_adc_block`, cierre de ventana | último 5,684 ms; mínimo 5,644; máximo 5,825 | el #29 en Release dio 5,667 a 5,833 ms |
| `DIAGNÓSTICO` | ninguno | ninguno |
| Pantalla | `PM` no se encendió | `PM` apagado |

Los tiempos de `process_adc_block` son los del #29 dentro de unas centésimas
de milisegundo: el pulsador se lee fuera de esa función. Las banderas por
ventana son las de una corrida sin señal ni calibración: `INVALID`,
`CALIBRATION_IDENTITY`, `PHASE_UNCALIBRATED` y las de THD y fundamental en
las 600; las de recorte, rango inestable, sobre-rango y HSI, en 0.

*Hecho* (13/11): la revisión y el merge del #35, antes del laboratorio
como decía el plan del 12/11, y el cambio de «pulsar `B1`» en las guías
del laboratorio (§4 y §8).

*Hecho* (13/11): la prueba del cuerpo metálico contra los terminales (paso
2.6 de la guía), que figuraba como pendiente antes de atornillar el
pulsador en la tapa. Francisco la hizo con el multímetro en continuidad:
el cuerpo no tiene continuidad con ninguno de los terminales, ni los de los
contactos ni los del anillo luminoso.

## 8. Después del merge, 13 de noviembre de 2026

Enzo mergeó el #32, el #36 y el #35, en ese orden (`62e8804`, `c8095b2` y
`19f21dd`). Antes del #35 mergeó `main` en `feat/pulsador-externo`
(`9bdcf73`, con Copilot), y ahí resolvió el choque del README del
firmware previsto en el §5.

- **El choque del README:** conservó los dos textos, pero dejó el párrafo
  del #31 repetido y un fragmento suelto («Sólo a él, …»). Se corrigió en
  el PR de seguimiento, que deja una sola frase con las dos cosas.
- **Lo de `B1`:** el merge no trajo nada de vuelta. En el código de `main`
  nada usa `PC13` ni `B1_Pin` y no hay un `EXTI15_10_IRQHandler` propio:
  sólo queda en la tabla de vectores del arranque, como entrada por
  defecto. Las
  menciones a `B1` que quedan son históricas o explican el reemplazo, salvo
  un comentario de uso en `tft_pantallas.h` («al detectar B1»), que ya
  estaba en la rama y se corrigió en el mismo PR. La que trajo el #32 en
  `test_tft_layout.c` describe B12, que se hizo con `B1`.
- **`main` en `db4e845`** (el #34, sólo CI, sobre el #35): 130 pruebas del
  visor y 96 del smoke test y las herramientas aprobadas; las 16 suites C
  de host aprobadas; build limpio con 0 errores y 0 warnings en Debug y en
  Release. Release ocupa 75 104 B de texto, 96 B de datos y 69 288 B de
  bss.
- **Guías del laboratorio:** en la rama del [#19](https://github.com/ebelmonteutn/power-meter/pull/19), después de
  mergear `main` (`4c0a490`): la de B4 y B10 recorre las páginas con el
  pulsador; la de B13, que llegó a `main` con el #32, lleva una nota de que
  hay un solo firmware y sus §0 y §1, los de los dos firmwares, quedan
  supersedidos, con `B1` porque es lo que tiene el firmware del #32 solo;
  la hoja del laboratorio dice qué llevar si la combinación falla en casa
  (`7190efb`).
- **AFE R02:** no usa `D14` ni `D15` (Enzo, 13/11); ver el agregado del §2
  y el [cableado](../hardware/tft-ili9341-cableado.md#pulsador-de-cambio-de-página-issue-33).

**Pendiente:** el §0 de la hoja del laboratorio, en casa: grabar `main`,
verificar la página 3 y el pulsador, y un B2 de 60 s con el smoke test.
