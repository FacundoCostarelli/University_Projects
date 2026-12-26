/*
 * tft_pantallas.h
 *
 * Capa de pantallas del vatimetro: tres paginas tematicas navegadas con
 * el pulsador externo (issue #33; antes, B1 de la NUCLEO), mas una barra
 * de estado y un pie que persisten en todas. El pie muestra ademas el
 * estado del pulsador: "Boton: pagina" en servicio, y "BOTON: CABLE" o
 * "BOTON: CORTO" en video inverso rojo si el cable esta cortado o en
 * corto, que es cuando el pulsador no cambia de pagina.
 *
 *   Pagina 1 (Principal):  V, I, P grande, FP, f
 *   Pagina 2 (Potencias):  P, Q, S, D, FP
 *   Pagina 3 (Calidad):    THDu, THDi, FP1 (cos phi1), factor de cresta
 *                          de V e I y barras de los armonicos 2 a 15 de
 *                          I (issue #31; hasta entonces mostraba la f,
 *                          que repetia la de la pagina 1)
 *
 * Principios de diseño:
 *  - El estado (ADQ/CAL) y las alarmas (SAT/CLP/PM) se ven SIEMPRE,
 *    en toda pagina: nunca se lee un numero sin saber si es valido.
 *  - Las alarmas viven apagadas en gris tenue; al activarse pasan a
 *    video inverso rojo. La atencion se gana con la excepcion.
 *  - Un valor que no se puede afirmar se muestra con guiones, nunca
 *    como numero. Un valor plausible pero falso es peor que un hueco.
 *  - Cambiar de pagina es el unico redibujado grande, y se hace por
 *    etapas: limpiar el area de contenido y dibujar la pagina entrante
 *    son unos 34 ms de SPI, y bloquear el lazo principal tanto tiempo le
 *    haria perder muestras a la adquisicion y tramas a la telemetria.
 *    pantallas_siguiente() solo marca el cambio; el lazo lo completa
 *    llamando a pantallas_avanzar_dibujo() una etapa por iteracion.
 *  - La barra de estado y el pie se refrescan TAMBIEN durante un
 *    redibujado de pagina. Viven fuera del area de contenido, asi que el
 *    redibujado no los pisa, y una alarma que se enciende tiene que
 *    verse en el acto. El indicador de rango vive en el pie por eso
 *    mismo: el sobre-rango es una alarma y no puede esperar a que
 *    termine un cambio de pagina.
 *
 * Presupuesto de una etapa (la propiedad que hace que esto funcione):
 *
 *   El SPI1 corre a 42 MHz y cada pixel son 16 bits, es decir 0,381 us
 *   por pixel. Ninguna etapa dibuja mas de PANTALLAS_ETAPA_PIXELES_MAX
 *   pixeles, de modo que ninguna bloquea el lazo mas de ~1,15 ms. Las
 *   referencias contra las que se eligio ese numero:
 *
 *     - 12,8 ms: periodo de un bloque del ADC (128 muestras a 10 kHz).
 *     - 38,4 ms: los tres bloques de la cola del ADC, el limite duro.
 *     - 5,8 ms:  lo que tarda en salir una trama de muestras por la UART
 *                a 921600 baud. Son 534 bytes cada 12,8 ms, o sea 45 %
 *                del enlace ocupado de forma permanente.
 *
 *   El ultimo punto es el que manda, y es menos obvio que los otros dos:
 *   telemetry.c solo arranca la transmision siguiente cuando el lazo
 *   principal llama a telemetry_poll(), asi que cada iteracion que
 *   bloquea T milisegundos deja la UART inactiva hasta T milisegundos
 *   despues de terminar una trama. Con etapas de 3,3 ms el enlace pasaba
 *   del 45 % al 71 % de ocupacion durante un cambio de pagina, y cuando
 *   el cambio coincidia con el cierre de una ventana de medicion (dos
 *   tramas encoladas de una vez, cada 200 ms) los dos buffers de
 *   transmision de telemetry.c no alcanzaban y se descartaba una trama,
 *   consumiendo un numero de secuencia. Eso es lo que el ensayo B2 vio
 *   como saltos de secuencia. Con 1,15 ms por etapa como tope (1,13 ms
 *   medidos), mas los 0,96 ms que puede costar un refresco completo de
 *   la barra de estado y el pie en la misma iteracion — 36 celdas de
 *   7x10, 2520 pixeles, las 19 de la barra y el indicador de pagina, las
 *   4 del indicador de rango y las 13 del estado del pulsador —, el peor
 *   bloqueo pasa a 2,09 ms: la ocupacion maxima queda en 62 % y el
 *   cierre de ventana necesita 10,8 de los 12,8 ms disponibles. Las 13
 *   celdas del pulsador sumaron 0,35 ms al peor caso (issue #33; antes,
 *   1,74 ms, 59 % y 10,1 ms), pero se repintan solo cuando el pulsador
 *   entra o sale de una falla.
 *   El analisis completo esta en
 *   docs/status/2026-10-19-diagnostico-saltos-de-secuencia-b2.md.
 *
 * Uso desde main:
 *    pantallas_init(lcd);                 // una vez, tras ili9341_new
 *    ...
 *    pantallas_siguiente();               // al aceptar una pulsacion
 *    if (pantallas_dibujo_pendiente())    // en cada vuelta del lazo, una
 *      pantallas_avanzar_dibujo();        // etapa del cambio de pagina o,
 *    else if (pantallas_barras_pendientes())  // si no hay, una barra de
 *      pantallas_avanzar_barras();        // armonicos
 *    pantallas_tick(&medidas);            // a cadencia fija (ej: 4 Hz)
 *
 * El modelo de datos vive en medidas.h, su propio modulo, desde que
 * existe la cadena de medicion real.
 */

#ifndef _TFT_PANTALLAS_H_
#define _TFT_PANTALLAS_H_

#include <stdbool.h>
#include <stdint.h>

#include "ili9341.h"
#include "medidas.h"
#include "page_button.h"

/* ------------------------------------------------------------------ */
/* API                                                                 */
/* ------------------------------------------------------------------ */

#define PANTALLAS_CANTIDAD  3u

/* Area de contenido: lo unico que se redibuja al cambiar de pagina. La
 * barra de estado (y 0..17) y el pie (y 308..317) sobreviven al cambio. */
#define PANTALLAS_CONTENIDO_X     0u
#define PANTALLAS_CONTENIDO_Y    20u
#define PANTALLAS_CONTENIDO_W   240u
#define PANTALLAS_CONTENIDO_H   286u

/* Tope de pixeles que una etapa puede dibujar. A 42 MHz y 16 bits por
 * pixel son 1,15 ms de SPI bloqueante. Lo verifica test_tft_layout.c
 * etapa por etapa; ver el presupuesto en el encabezado del archivo. */
#define PANTALLAS_ETAPA_PIXELES_MAX  3000u

/* Alto de cada franja de limpieza, en filas. 240 x 10 son 2400 pixeles,
 * dentro del tope. La ultima franja se recorta para no pasarse del area
 * de contenido. */
#define PANTALLAS_FRANJA_H   10u
#define PANTALLAS_FRANJAS                                            \
  ((PANTALLAS_CONTENIDO_H + PANTALLAS_FRANJA_H - 1u) / PANTALLAS_FRANJA_H)

/* Etapas de rotulos y de campos de la pagina mas cara, para acotar el
 * total. Cada etapa de rotulos dibuja uno o dos rotulos y cada etapa de
 * campos repinta un solo campo, de modo que ninguna pase del tope. */
#define PANTALLAS_PASOS_ROTULOS_MAX  5u
#define PANTALLAS_CAMPOS_MAX         8u

/* Cota del total de etapas de un cambio de pagina: las franjas, los
 * rotulos, una etapa sin SPI que inicializa los campos, y un campo por
 * etapa. Cada pagina usa las suyas y puede necesitar menos. */
#define PANTALLAS_ETAPAS_MAX                                         \
  (PANTALLAS_FRANJAS + PANTALLAS_PASOS_ROTULOS_MAX + 1u +             \
   PANTALLAS_CAMPOS_MAX)

/* Barras de los armonicos 2 a 15 de la corriente, en la zona de la
 * pagina 3 (issue #31). La barra del armonico h ocupa las columnas
 * X0 + (h - 2) * PASO a X0 + (h - 2) * PASO + ANCHO - 1, y crece hacia
 * arriba desde la fila anterior a BASE_Y, la del eje, hasta ALTO filas.
 * Una barra completa son ANCHO x ALTO = 640 pixeles, un quinto del tope
 * de una etapa. */
#define PANTALLAS_BARRAS          14u
#define PANTALLAS_BARRAS_X0       11u
#define PANTALLAS_BARRAS_PASO     16u
#define PANTALLAS_BARRAS_ANCHO    10u
#define PANTALLAS_BARRAS_BASE_Y  282u
#define PANTALLAS_BARRAS_ALTO     64u

/* Guion que reemplaza a una barra sin THD valido: gris, centrado en la
 * barra y a media altura, para que no se lea como una barra en cero. */
#define PANTALLAS_GUION_ANCHO      6u
#define PANTALLAS_GUION_ALTO       2u
#define PANTALLAS_GUION_Y                                            \
  (PANTALLAS_BARRAS_BASE_Y - (PANTALLAS_BARRAS_ALTO / 2u) - 1u)

/* Dibuja la barra de estado, el pie y la pagina 1. Llamar una vez. */
void pantallas_init(ili9341_t *lcd);

/* Marca el paso a la proxima pagina (1 -> 2 -> 3 -> 1). NO dibuja: deja
 * el redibujado pendiente para que el lazo principal lo haga por etapas.
 * Llamar desde el bucle principal, NUNCA desde la interrupcion del
 * boton. */
void pantallas_siguiente(void);

/* true mientras quede trabajo de redibujado de pagina por hacer. */
bool pantallas_dibujo_pendiente(void);

/* Ejecuta UNA etapa del redibujado de pagina y vuelve. Ninguna etapa
 * dibuja mas de PANTALLAS_ETAPA_PIXELES_MAX pixeles, unos 1,15 ms de
 * SPI, de modo que entre una y otra el lazo principal puede drenar los
 * bloques del ADC y mantener la UART transmitiendo. Llamar en cada
 * iteracion del lazo mientras pantallas_dibujo_pendiente() sea true. */
void pantallas_avanzar_dibujo(void);

/* true si en la pagina 3 queda alguna barra de armonicos por repintar.
 * Nunca durante un redibujado de pagina: la zona esta a medio limpiar. */
bool pantallas_barras_pendientes(void);

/* Repinta UNA barra de armonicos: solo la diferencia entre lo que muestra
 * y lo que tiene que mostrar, el tramo que crece o el que se achica, y a
 * lo sumo una barra entera mas un guion. Llamar en cada iteracion del lazo
 * en que no haya redibujado de pagina pendiente, mientras
 * pantallas_barras_pendientes() sea true. Las barras no se pintan en el
 * tick: las catorce de una vez, sumadas al resto de la pagina, pasarian
 * del presupuesto de un refresco. */
void pantallas_avanzar_barras(void);

/* Vuelca las medidas a los campos (solo RAM) y transmite unicamente
 * las celdas que cambiaron. Con un redibujado de pagina en curso
 * refresca solo la barra de estado y el pie, que viven fuera del area
 * de contenido; los campos de la pagina los pinta el redibujado. */
void pantallas_tick(const medidas_t *m);

/* Estado del pulsador de cambio de pagina, para el pie. Solo guarda el
 * estado: lo pinta el proximo pantallas_tick(), tambien durante un
 * redibujado de pagina. */
void pantallas_set_pulsador(PageButtonStatus estado);

/* Pagina activa, 1..PANTALLAS_CANTIDAD (por si main la necesita). */
uint8_t pantallas_actual(void);

#endif /* _TFT_PANTALLAS_H_ */
