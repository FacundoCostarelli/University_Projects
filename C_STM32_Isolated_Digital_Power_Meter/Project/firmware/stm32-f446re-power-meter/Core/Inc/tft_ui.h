/*
 * ESP: tft_ui.h
 *
 * Campos de texto con redibujado parcial (diff por caracter) para el ILI9341.
 *
 * Idea central: cada valor dinamico de la pantalla es un "campo" de ancho
 * FIJO en caracteres. El campo guarda dos strings: lo que hay en pantalla
 * (shown) y lo que deberia haber (wanted). Actualizar un valor solo escribe
 * RAM; el render compara caracter por caracter y transmite por SPI unicamente
 * las celdas que cambiaron.
 *
 * Por que no parpadea:
 *  - ili9341_draw_char() dibuja la celda COMPLETA (frente + fondo) de forma
 *    opaca: pisar un caracter con otro no requiere borrar antes, y por lo
 *    tanto nunca existe un estado intermedio visible.
 *  - El ancho fijo con relleno de espacios garantiza que los digitos
 *    sobrantes de un valor anterior mas largo se pisen con espacios
 *    (celda pintada del color de fondo). No pueden quedar "fantasmas".
 *
 * Reglas de uso:
 *  1) El layout debe garantizar que el campo entre COMPLETO en pantalla
 *     (el clipping de draw_char no es confiable para celdas parciales).
 *  2) Formatear siempre con ancho <= len. Si el texto no entra, el campo
 *     se llena de '#': un instrumento nunca muestra un numero recortado,
 *     porque un valor plausible pero falso es peor que un error evidente.
 *  3) Los formatos con enteros (%d, %ld) funcionan siempre. Para usar %f
 *     hay que tildar "Use float with printf from newlib-nano
 *     (-u _printf_float)" en Project -> Properties -> C/C++ Build ->
 *     Settings -> Tool Settings -> MCU/MPU Settings (cuesta ~8 KB de
 *     flash). El truco de punto fijo evita esa dependencia:
 *         ui_field_printf(&f, "%4ld.%ld", (long)(v/10), (long)(v%10));
 *
 * Flujo tipico:
 *     ui_field_init(&f, 120, 50, 6, &ili9341_font_16x26,
 *                   ILI9341_GREEN, ILI9341_BLACK);
 *     ...
 *     ui_field_printf(&f, "%6ld", (long)watts);   // solo RAM
 *     ui_field_render(lcd, &f);                   // solo celdas cambiadas
 * ENG: Text fields with partial redraw (difference by character) for the ILI9341.
 * Each dynamic value is a "field" of FIXED width in characters. It stores what is on the screen
 * (shown) and what should be (wanted). Updating a value only writes RAM; the render compares
 * character by character and sends only the cells that changed.
 * It does not flicker because ili9341_draw_char() draws the WHOLE cell (foreground + background),
 * so nothing is erased first, and the fixed width padded with spaces overwrites old digits.
 * Rules: 1) the field must fit COMPLETELY on the screen; 2) format with width <= len, because a
 * text that does not fit fills the field with '#'; 3) integer formats (%d, %ld) always work, while
 * %f needs "-u _printf_float" in the project settings (about 8 KB of flash).
 * Typical flow: ui_field_init(), then ui_field_printf() (RAM only) and ui_field_render() (changed
 * cells only).
 */

#ifndef _TFT_UI_H_
#define _TFT_UI_H_

#include <stdbool.h>
#include <stdint.h>

#include "ili9341.h"
#include "ili9341_gfx.h"
#include "ili9341_font.h"

/* ESP: Ancho maximo de un campo, en caracteres. 13 desde el issue #33: es lo
 * que mide el estado del pulsador en el pie, "Boton: pagina".
 * ENG: Maximum width of a field, in characters: 13, the length of the button state "Boton: pagina". */
#define UI_FIELD_MAX_LEN  13u

typedef struct {
  uint16_t x;                          /* ESP: esquina sup. izq. de la 1ra celda | ENG: top left corner of the 1st cell */
  uint16_t y;
  const ili9341_font_t *font;
  ili9341_color_t fg;
  ili9341_color_t bg;
  uint8_t  len;                        /* ESP: ancho FIJO del campo, en chars | ENG: FIXED width of the field, in chars */
  bool     force;                      /* ESP: proximo render repinta todo | ENG: the next render repaints everything */
  char shown[UI_FIELD_MAX_LEN + 1u];   /* ESP: lo que hay en pantalla | ENG: what is on the screen */
  char wanted[UI_FIELD_MAX_LEN + 1u];  /* ESP: lo que deberia haber | ENG: what should be */
} ui_field_t;

/*
 * ESP: Inicializa un campo en (x, y) de `len` caracteres. Deja wanted y shown
 * en espacios y marca force: el primer render pinta el area completa del
 * campo (rectangulo del color de fondo).
 * len se recorta a [1, UI_FIELD_MAX_LEN].
 * ENG: Initializes a field at (x, y) with `len` characters. It sets wanted and shown to spaces and
 * marks force: the first render paints the whole area. len is limited to [1, UI_FIELD_MAX_LEN].
 */
void ui_field_init(ui_field_t *f, uint16_t x, uint16_t y, uint8_t len,
                   const ili9341_font_t *font,
                   ili9341_color_t fg, ili9341_color_t bg);

/*
 * ESP: Formatea el contenido deseado del campo (solo escribe RAM, cero SPI).
 * Si el resultado es mas corto que len, se rellena con espacios a la
 * derecha (la alineacion se controla desde el formato: "%6ld" alinea a
 * la derecha). Si es mas largo que len, el campo se llena de '#'.
 * ENG: Formats the wanted content of the field (RAM only, no SPI). A shorter result is padded with
 * spaces on the right ("%6ld" aligns to the right); a longer one fills the field with '#'.
 */
void ui_field_printf(ui_field_t *f, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

/*
 * ESP: Fuerza el repintado completo del campo en el proximo render. Usarlo si
 * algo ajeno al campo pudo haber pisado su area (una imagen, un fill).
 * ENG: Forces the full repaint of the field in the next render. Use it if something else may have
 * drawn over its area.
 */
void ui_field_invalidate(ui_field_t *f);

/*
 * ESP: Transmite al display SOLO las celdas cuyo caracter cambio desde el
 * ultimo render (o todas, si force esta activo). Llamarlo desde el bucle
 * principal a cadencia fija; nunca desde una interrupcion.
 * ENG: Sends to the display ONLY the cells whose character changed since the last render (or all,
 * if force is active). Call it from the main loop at a fixed rate, never from an interrupt.
 */
void ui_field_render(ili9341_t *lcd, ui_field_t *f);

/*
 * ESP: Cambia los colores del campo. Si realmente cambian, marca force para
 * que el proximo render repinte todo el campo con los colores nuevos.
 * Pensado para alarmas en video inverso (ej: fg=NEGRO, bg=ROJO).
 * ENG: Changes the colors of the field. If they really change, it marks force. Meant for alarms in
 * inverse video (e.g. fg=BLACK, bg=RED).
 */
void ui_field_set_colors(ui_field_t *f, ili9341_color_t fg, ili9341_color_t bg);

#endif /* _TFT_UI_H_ */
