/*! @file display_tft.h
 *  @brief ESP: Unión entre la cadena de medición y el display TFT ILI9341.
 *
 *  Implementa los enganches `__weak` que `display_adapter.c` deja abiertos
 *  (`display_platform_init()` y `display_platform_present()`) y agrega la
 *  tarea periódica que el lazo principal necesita llamar en cada iteración.
 *
 *  Reparto de responsabilidades:
 *
 *  - `display_platform_present()` sólo convierte el resultado y lo deja
 *    publicado en el adaptador: no toca el SPI, así que nunca bloquea.
 *  - `display_tft_poll()` hace todo el trabajo que requiere tiempo real
 *    acotado: lee el pulsador externo de cambio de página (por sondeo, ver
 *    `page_button.h`), avanza una etapa del redibujado de
 *    página por iteración y refresca los números a cadencia fija. Ese
 *    refresco es además lo que permite reflejar en pantalla que dejaron de
 *    llegar resultados, algo que `display_adapter_poll()` no puede hacer
 *    porque sólo llama a `display_platform_present()` cuando hay un dato
 *    nuevo. El refresco no se suspende durante un redibujado de página: con
 *    la página a medio dibujar, `pantallas_tick()` refresca sólo la barra de
 *    estado, que vive fuera del área de contenido.
 *
 *  Nada de esto dibuja desde una interrupción, y el pulsador no usa
 *  ninguna: desde el issue #33 se lee por sondeo.
 * ENG: Link between the measurement chain and the ILI9341 TFT display.
 * It implements the `__weak` hooks left open by `display_adapter.c` and adds the periodic task that
 * the main loop calls in every iteration.
 * - `display_platform_present()` only converts the result and publishes it: it does not use the
 * SPI, so it never blocks.
 * - `display_tft_poll()` does the work with bounded time: reads the external page button by polling
 * (see `page_button.h`), advances one stage of the page redraw per iteration and refreshes the
 * numbers at a fixed rate. That refresh also shows on screen when results stop arriving. During a
 * page redraw only the status bar is refreshed.
 * Nothing draws from an interrupt, and the button does not use one.
 */
#ifndef POWERMETER_CORE_INC_DISPLAY_TFT_H_
#define POWERMETER_CORE_INC_DISPLAY_TFT_H_

#include <stdbool.h>
#include <stdint.h>

/*! @brief ESP: Período de refresco de los números, en milisegundos.
 *
 *  La medición cierra una ventana de 2000 muestras cada 200 ms, así que
 *  4 Hz alcanza para seguirla y queda dentro de la cadencia de 2 a 5 Hz
 *  que recomienda la documentación del display.
 * ENG: Refresh period of the numbers, in milliseconds.
 * A window of 2000 samples closes every 200 ms, so 4 Hz is enough and stays within the recommended
 * 2 to 5 Hz. */
#define DISPLAY_TFT_TICK_MS       250U

/* ESP: El antirrebote de 200 ms que tenía B1 (DISPLAY_TFT_DEBOUNCE_MS) es ahora
 * PAGE_BUTTON_MIN_INTERVAL_MS, en page_button.h (issue #33).
 * ENG: The 200 ms debounce that B1 had (DISPLAY_TFT_DEBOUNCE_MS) is now
 * PAGE_BUTTON_MIN_INTERVAL_MS, in page_button.h. */

/*! @brief ESP: Tarea periódica del display, para el lazo principal.
 *
 *  Atiende el pulsador, avanza una etapa del redibujado de página y
 *  refresca los números cuando corresponde.
 *
 *  Peor caso de SPI bloqueante en una iteración: la etapa de redibujado más
 *  cara (2970 píxeles, 1,13 ms) más un refresco completo de la barra de
 *  estado y el pie (36 celdas de 7x10, 2520 píxeles, 0,96 ms), es decir
 *  2,09 ms. Las 13 celdas del estado del pulsador se repintan sólo cuando
 *  entra o sale de una falla. Muy
 *  por debajo de los 12,8 ms que dura un bloque del ADC, y es lo que
 *  mantiene la telemetría sin descartes: ver el presupuesto de etapa en
 *  `tft_pantallas.h`. Llamar en cada iteración del lazo; nunca desde una
 *  interrupción.
 * ENG: Periodic display task, for the main loop: button, one stage of the page redraw and refresh
 * of the numbers.
 * Worst case of blocking SPI in one iteration: the most expensive redraw stage (2970 pixels, 1.13
 * ms) plus a full refresh of the status bar and footer (2520 pixels, 0.96 ms), that is 2.09 ms, far
 * below the 12.8 ms of an ADC block. That keeps the telemetry without drops. Call it in every
 * iteration, never from an interrupt.
 */
void display_tft_poll(void);

/*! @brief ESP: Indica si el display quedó inicializado correctamente.
 *  @return true si `display_platform_init()` completó su secuencia.
 * ENG: Tells whether the display was initialized correctly.
 */
bool display_tft_ready(void);

#endif /* POWERMETER_CORE_INC_DISPLAY_TFT_H_ */
