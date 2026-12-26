# Cableado del display TFT ILI9341 — NUCLEO-F446RE

- **Fecha:** 18 de octubre de 2026
- **Rama:** `feat/pantalla-tft`
- **Módulo de firmware:** [`Core/Src/tft_platform.c`](../../firmware/stm32-f446re-power-meter/Core/Src/tft_platform.c)
- **Panel:** ILI9341 240×320, SPI, sin táctil

## Tabla de conexiones

| Señal del panel | Pin STM32 | Rótulo Arduino | Función | Modo |
|---|---|---|---|---|
| `SCK` | `PA5` | `D13` | `SPI1_SCK` | AF5, push-pull, very high |
| `SDO` / `MISO` | `PA6` | `D12` | `SPI1_MISO` | AF5, push-pull, very high |
| `SDI` / `MOSI` | `PA7` | `D11` | `SPI1_MOSI` | AF5, push-pull, very high |
| `CS` | `PB6` | `D10` | selección del panel | salida push-pull, very high |
| `DC` / `RS` | **`PC7`** | **`D9`** | dato o comando | salida push-pull, very high |
| `RESET` | `PA9` | `D8` | reset del panel | salida push-pull con pull-up, low |
| `VCC` | `3V3` | — | alimentación | — |
| `GND` | `GND` | — | masa | — |
| `LED` | `3V3` | — | retroiluminación | — |

Las páginas se cambian con un **pulsador externo** (sección siguiente). Hasta
el 11/11/2026 se cambiaban con **`B1` (`PC13`)** de la propia placa, configurado
por CubeMX como EXTI por flanco descendente. *Supersedido* por el
[issue #33](https://github.com/ebelmonteutn/power-meter/issues/33): la NUCLEO
va dentro de una carcasa y `B1` queda inaccesible. `PC13` quedó libre y sin
uso.

## Pulsador de cambio de página (issue #33)

Pulsador con contacto conmutado: común (C), normal abierto (NA) y normal
cerrado (NC). Se usan los dos contactos, cada uno en un GPIO con pull-up, y el
común a masa. Las señales van al conector **CN5**, el conector Arduino de
diez pines del lado derecho de la placa, el que va de `D8` a `D15`:

| Terminal del pulsador | Pin STM32 | Rótulo Arduino | CN5 | Modo |
|---|---|---|---|---|
| NA | `PB8` | `D15` | pin 10, el último | entrada con pull-up interno |
| NC | `PB9` | `D14` | pin 9 | entrada con pull-up interno |
| C (común) | `GND` | `GND` | pin 7 | masa |

```text
  NUCLEO-F446RE, CN5

  pin 10  D15  PB8   <-- NA
  pin  9  D14  PB9   <-- NC
  pin  8  AREF       NO usar: referencia del ADC
  pin  7  GND        <-- común (C)
  pin  6  D13  PA5   SCK de la pantalla
  ...
  pin  1  D8   PA9   RESET de la pantalla
```

- **Por qué esos pines:** `PB8` y `PB9` son tolerantes a 5 V (`FT` en la
  tabla 10 de la hoja de datos DS10693) y estaban libres: no los usa la
  pantalla, `A0`/`A1`, la llave de rango (`D2`, `D4` a `D7`), la USART2, el
  SWD (`PA13`, `PA14` y `PB3`, que es `D3` y sale como SWO) ni `LD2`. Tampoco
  los usa el AFE, ni la R01 ni la R02: la R02 la confirmó Enzo el 13/11, y
  en su esquema, que llega a la NUCLEO por `J15` y `J12`, ninguna etiqueta
  nombra `D14`, `D15`, `PB8` ni `PB9`. Quedan a dos pines del `GND` de CN5.
  `D14` y `D15` van directo a `PB9` y `PB8`; los puentes SB46 y SB52, que
  los llevarían además a `A4` y `A5`, vienen abiertos de fábrica (UM1724,
  tabla 10).
- **No usar `AREF` (pin 8):** está entre `GND` y `D14`, pero es la referencia
  del ADC. Ninguna alimentación ni resistencia va ahí.
- **Lógica:** en reposo NA lee alto y NC bajo; apretado, al revés. La
  pulsación cuenta cuando NA baja con NC en alto, y se rearma recién en
  reposo, así que los rebotes de un contacto no dan dos pulsaciones. Los dos
  en alto o los dos en bajo más de 250 ms son falla, y el pie de la pantalla
  lo dice en rojo: `BOTON: CABLE` o `BOTON: CORTO`. Ver
  [`page_button.h`](../../firmware/stm32-f446re-power-meter/Core/Inc/page_button.h).
- **Sin interrupciones:** el firmware lee los dos contactos por sondeo, una
  vez por vuelta del lazo y con un solo acceso a `GPIOB->IDR`. No hay EXTI.
- **CubeMX:** los pines se configuran en `tft_platform.c`, fuera del `.ioc`.
  Si el `.ioc` llegara a habilitar un I2C (los pines I2C del conector
  Arduino son justamente `D14` y `D15`), la compilación se detiene con un
  `#error`.
- **Pull-up internos siempre habilitados:** el firmware los deja activos
  (30 a 50 kΩ, `RPU`, tabla 56 de DS10693). **El montaje del proyecto usa
  sólo éstos.** Si alguna vez se suman los externos, quedan en paralelo y no
  molestan: el firmware funciona con ellos y sin ellos.

### El pulsador y el montaje del proyecto

- **Modelo:** pulsador metálico de 16 mm para atornillar,
  **SYC PUL-MET-BLUZ-16**, con contactos de 8 A y un anillo luminoso de
  12/24 V.
- **Montaje:** atornillado en la tapa del gabinete, y **directo a la NUCLEO
  con tres cables de unos 20 cm**, con holgura para abrir la tapa.
- **Sin componentes externos ni plaquita** (decisión de Francisco del
  12/11/2026): el montaje del proyecto usa sólo los pull-up internos. Es un
  proyecto de materia, que se muestra al profesor y no se vuelve a usar. Los
  componentes externos quedan como recomendación para una versión de
  producto, en la sección siguiente.
- **Terminales:** el pulsador trae marcados C, NA y NC; los otros dos son
  los del anillo luminoso. En el ensayo del 13/11/2026 se cablearon por las
  marcas y los ensayos BT confirmaron la conexión
  ([estado, §7](../status/2026-11-11-pulsador-externo-issue-33.md#7-ensayos-en-placa-13-de-noviembre-de-2026)).
  El cuerpo metálico no tiene continuidad con ninguno de los terminales
  (verificado con el multímetro el 13/11/2026). Para verificar los
  terminales con el multímetro:
  [guía de los ensayos en casa, paso 2](../testing/2026-11-11-guia-pulsador-externo.md#2-identificar-los-terminales-del-pulsador).

```text
  TAPA DEL GABINETE                              NUCLEO-F446RE, CN5
  pulsador SYC PUL-MET-BLUZ-16
                         3 cables, ~20 cm
     NA  o-------------------------------------  pin 10  D15  (PB8)
     NC  o-------------------------------------  pin  9  D14  (PB9)
                                                 pin  8  AREF  NO usar
     C   o-------------------------------------  pin  7  GND

     anillo luminoso (sus dos terminales): SIN CONECTAR
```

**El anillo luminoso queda sin conectar.** Es de 12/24 V y la placa no tiene
12 V. Sus dos terminales no van a ningún lado: **nunca a `PB8`, `PB9`, `3V3`
ni `GND`**. Conviene aislarlos o marcarlos en el pulsador para que nadie los
confunda con los contactos.

*Supersedido* (12/11): la versión del 11/11 preveía una plaquita fija a la
tapa con los componentes externos y un cable de 4 hilos, con el 3V3 de CN6
pin 4 para los pull-up. No se construye.

### Componentes externos: recomendación para una versión de producto

**No se montan en el proyecto.** Quedan documentados para una versión que
tenga que funcionar de forma confiable fuera del banco. Irían junto al
pulsador, **por cada contacto** (NA y NC), con un cuarto cable para el 3V3:

```text
  3V3 (CN6 pin 4) ---[ 4,7 kΩ ]---+--- contacto NA o NC del pulsador
                                  |
                                  +---[ 1 kΩ ]---+--- cable al pin
                                                 |    (NA: D15/PB8, NC: D14/PB9)
                                             [ 100 nF ]
                                                 |
  GND (CN5 pin 7) -------------------------------+--- común (C) del pulsador
```

| Componente | Valor | Motivo | Qué resigna el proyecto al no ponerlo |
|---|---|---|---|
| pull-up | 4,7 kΩ a 3V3, del lado del contacto | Los contactos de 8 A son de potencia, normalmente de plata, y con los ~0,08 mA del pull-up interno pueden fallar de forma intermitente: necesitan más corriente para conducir de forma confiable. Con 4,7 kΩ pasan 0,7 mA; si aun así se perdieran pulsaciones, 2,2 kΩ (1,5 mA) o 1 kΩ (3,3 mA) | Si el NA no conduce al apretar, la pulsación no se registra y se repite; mantenida más de 0,25 s, el pie dice `BOTON: CABLE` mientras dura. Si el que no conduce es el NC en reposo, el pie dice `BOTON: CABLE` con el botón suelto y no se cambia de página hasta que vuelva a conducir. Nunca hay un cambio de página de más. En BT1 se anota como dato |
| serie | 1 kΩ, entre el contacto y el cable al pin | El cuerpo metálico del pulsador es lo que se toca. Si una descarga electrostática pasa a los contactos, el 1 kΩ limita la corriente que llega al pin | El pin queda sólo con sus diodos de protección internos |
| capacitor | 100 nF cerámico, del lado del pin a `GND` | Filtra lo que entre por un cable largo o que salga del gabinete: 0,1 ms al cerrar el contacto | Nada apreciable: el cable es corto y queda adentro, y los rebotes ya los descarta la lógica de los dos contactos |

- **Del lado del contacto va el pull-up, y del lado del pin, el 1 kΩ y el
  capacitor.** Con el contacto cerrado no circula corriente por el 1 kΩ más
  que la del pull-up interno, y el pin queda en unos 0,1 V.
- **El NC conduce siempre en reposo:** con 4,7 kΩ serían 0,7 mA permanentes
  de los 3,3 V de la NUCLEO; con los pull-up internos son unos 0,08 mA.
- **El 3,3 V se tomaría de CN6 pin 4** (`+3.3V`, conector Arduino de la
  izquierda), **nunca de `AREF`**.

## Cambio respecto del proyecto original de la pantalla

> **`DC` se movió de `PA8` (`D7`) a `PC7` (`D9`).**

En el proyecto `TFT_ILI9341_F446`, donde la interfaz se validó en hardware,
`DC` estaba en `PA8`. Ese pin está reservado para la posición de **220 Vrms**
del selector físico de rango de tensión, según
[`2026-10-17-physical-range-selector-design.md`](../superpowers/specs/2026-10-17-physical-range-selector-design.md).
La especificación del selector no se modificó: se movió el display, que es el
que todavía se puede recablear.

Al migrar el cableado hay que **mover un solo cable**, de `D7` a `D9`.

`PC7` estaba libre y así lo declaraba la documentación del proyecto de la
pantalla. No lo usa ninguna otra parte del firmware.

## Pines que el display sí ocupa y que dejan de estar disponibles

| Pin | Qué se pierde |
|---|---|
| `PA5` | El **LED verde `LD2`** de la NUCLEO. CubeMX lo asigna a `LD2` y `tft_platform.c` lo reconfigura como `SPI1_SCK`. El LED queda conectado al reloj del SPI y parpadeará al ritmo de las transferencias; es inocuo, y el proyecto de la pantalla ya funcionaba así. El firmware no usaba `LD2` para nada: sólo recibía un `HAL_GPIO_WritePin(..., RESET)` en el arranque. |
| `PA6`, `PA7`, `PB6`, `PC7`, `PA9` | Estaban libres. |
| `PB8` (`D15`), `PB9` (`D14`) | Estaban libres. Son del pulsador de cambio de página desde el issue #33, y con ellos los pines I2C del conector Arduino. |

Pines que el display **no** toca, y que siguen intactos:

| Pin | Uso | Estado |
|---|---|---|
| `PA0` | `ADC1_IN0`, tensión | sin cambios |
| `PA1` | `ADC2_IN1`, corriente | sin cambios |
| `PA2`, `PA3` | `USART2`, telemetría por el VCP del ST-LINK | sin cambios |
| `PA8` (`D7`) | selector de rango, 220 Vrms | reservado, libre |
| `PA10` (`D2`), `PB5` (`D4`), `PB4` (`D5`), `PB10` (`D6`) | selector de rango | reservados, libres |
| `PA13`, `PA14`, `PB3` | SWD y SWO | sin cambios |

## Enlace SPI

| Parámetro | Valor |
|---|---|
| Periférico | `SPI1`, maestro, full duplex |
| Reloj | `APB2` / 2 = **42 MHz** (`APB2` = 84 MHz) |
| Palabra | 8 bits, MSB primero |
| Modo | 0 (`CPOL` baja, `CPHA` primer flanco) |
| `NSS` | por software, sobre `PB6` |
| DMA de transmisión | `DMA2_Stream3`, canal 3, memoria→periférico, byte a byte, modo normal |

El proyecto original corría el enlace a **45 MHz**, con `APB2` a 90 MHz. El
firmware de medición usa un árbol de relojes distinto (`SYSCLK` 84 MHz) y no se
modificó, de modo que el enlace queda en 42 MHz: un 7 % más lento que lo ya
ensayado, y por debajo del límite de 45 Mbit/s del `SPI1` del STM32F446RE. Más
lento es más seguro; no hace falta tocar el reloj.

## Interrupciones

| Interrupción | Prioridad | Para qué |
|---|---|---|
| `DMA2_Stream0` (ADC) | 0 | adquisición: la más alta, nunca se la desplaza |
| `USART2` y `DMA1_Stream6` | 1 | telemetría al visor |
| `SPI1` y `DMA2_Stream3` | 2 | display |

El pulsador de cambio de página no usa interrupciones: se lee por sondeo. Hasta
el issue #33, `B1` usaba `EXTI15_10` con prioridad 5 (*supersedido*).

Todas bajo `NVIC_PRIORITYGROUP_4`. Ver la nota sobre el grupo de prioridades en
[`2026-10-18-pendientes-enzo-integracion-tft.md`](../status/2026-10-18-pendientes-enzo-integracion-tft.md).

`DMA2_Stream3_IRQHandler` es **imprescindible**: el driver espera el fin de cada
transferencia girando sobre `HAL_DMA_GetState()`, y sin esa interrupción el
estado nunca abandona `HAL_DMA_STATE_BUSY` y el firmware queda colgado en la
primera escritura al panel.

## Verificación rápida en la placa

1. Alimentar la placa. La plantilla del instrumento debe aparecer completa en
   menos de un segundo, con `ADQ:INIT` y luego `ADQ:RUN`.
2. Si la pantalla queda en blanco: revisar `RESET` (`PA9`/`D8`) y `CS`
   (`PB6`/`D10`).
3. Si aparecen caracteres o colores corridos: revisar `DC` (`PC7`/`D9`), que es
   el cable que cambió de lugar.
4. Si el firmware no arranca: revisar que `DMA2_Stream3_IRQHandler` esté
   presente en `Core/Src/stm32f4xx_it.c`.
5. Con el pulsador externo conectado, el pie dice `Boton: pagina` en gris, y
   cada pulsación avanza una página. Si dice `BOTON: CABLE` o `BOTON: CORTO`
   en rojo, revisar el cableado de la sección del pulsador.
