/*
 * ESP: tft_ui.c
 *
 * Implementacion de los campos con redibujado parcial.
 * Ver tft_ui.h para el diseño y las reglas de uso.
 * ENG: Implementation of the fields with partial redraw. See tft_ui.h for the design and the rules
 * of use.
 */

#include "tft_ui.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void ui_field_init(ui_field_t *f, uint16_t x, uint16_t y, uint8_t len,
                   const ili9341_font_t *font,
                   ili9341_color_t fg, ili9341_color_t bg)
{
  if (NULL == f)
    return;

  if (len > UI_FIELD_MAX_LEN)
    len = UI_FIELD_MAX_LEN;
  if (0u == len)
    len = 1u;

  f->x    = x;
  f->y    = y;
  f->font = font;
  f->fg   = fg;
  f->bg   = bg;
  f->len  = len;

  memset(f->shown,  ' ', len);
  memset(f->wanted, ' ', len);
  f->shown[len]  = '\0';
  f->wanted[len] = '\0';

  /* ESP: El primer render pinta las len celdas: deja el area del campo
   * establecida (rectangulo del color de fondo).
   * ENG: The first render paints all len cells: it sets the area of the field. */
  f->force = true;
}

void ui_field_printf(ui_field_t *f, const char *fmt, ...)
{
  char tmp[UI_FIELD_MAX_LEN + 1u];
  int  n;

  if ((NULL == f) || (NULL == fmt))
    return;

  va_list ap;
  va_start(ap, fmt);
  n = vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);

  if ((n < 0) || ((unsigned)n > (unsigned)f->len)) {
    /* ESP: Error de formato o texto que no entra: nunca mostrar un numero
     * recortado. Campo lleno de '#' = error evidente.
     * ENG: Format error or text that does not fit: never show a truncated number. A field full of
     * '#' is an evident error. */
    memset(f->wanted, '#', f->len);
  } else {
    memcpy(f->wanted, tmp, (size_t)n);
    /* ESP: Relleno con espacios a la derecha hasta el ancho fijo: pisa
     * cualquier resto de un valor anterior mas largo.
     * ENG: Padding with spaces on the right up to the fixed width: it overwrites the rest of a
     * longer previous value. */
    memset(&f->wanted[n], ' ', (size_t)(f->len - (uint8_t)n));
  }
  f->wanted[f->len] = '\0';
}

void ui_field_invalidate(ui_field_t *f)
{
  if (NULL == f)
    return;
  f->force = true;
}

void ui_field_render(ili9341_t *lcd, ui_field_t *f)
{
  if ((NULL == lcd) || (NULL == f) || (NULL == f->font))
    return;

  ili9341_text_attr_t attr = {
    .font     = f->font,
    .fg_color = f->fg,
    .bg_color = f->bg,
    .origin_y = f->y
  };

  for (uint8_t i = 0u; i < f->len; ++i) {
    if (f->force || (f->wanted[i] != f->shown[i])) {
      attr.origin_x = (uint16_t)(f->x + (uint16_t)i * f->font->width);
      ili9341_draw_char(lcd, attr, f->wanted[i]);
      f->shown[i] = f->wanted[i];
    }
  }
  f->force = false;
}

void ui_field_set_colors(ui_field_t *f, ili9341_color_t fg, ili9341_color_t bg)
{
  if (NULL == f)
    return;
  if ((f->fg != fg) || (f->bg != bg)) {
    f->fg    = fg;
    f->bg    = bg;
    f->force = true;
  }
}
