/*! @file ili9341_stub.c
 *  @brief ESP: Sustituto del driver ILI9341 que registra lo que se dibuja.
 *
 *  Reemplaza las primitivas gráficas por contadores, un registro de celdas
 *  y un framebuffer de 240x320, de modo que las pruebas de host puedan
 *  verificar la geometría de las páginas sin hardware: que todo entre en el
 *  panel, que ningún campo pise a otro ni a un rótulo, que el redibujado
 *  parcial no transmita celdas que no cambiaron, y que las barras de la
 *  página 3 queden píxel por píxel como tienen que quedar.
 * ENG: Replacement of the ILI9341 driver that records what is drawn.
 * It replaces the graphic primitives with counters, a record of cells and a 240x320 framebuffer, so
 * the host tests can check the page geometry without hardware: everything fits in the panel, no
 * field overlaps another, the partial redraw sends no unchanged cells, and the bars of page 3 are
 * right pixel by pixel.
 */
#include "ili9341_stub.h"

#include <string.h>

/*! @brief ESP: Fuentes reales del proyecto, con sus dimensiones verdaderas.
 *
 *  Sólo interesan `width` y `height`; el arreglo flexible de glifos queda
 *  vacío, porque el sustituto no dibuja nada.
 * ENG: Real fonts of the project with their true dimensions. The glyph array is empty because the
 * stub draws nothing.
 */
ili9341_font_t const ili9341_font_7x10 = {7U, 10U};
ili9341_font_t const ili9341_font_11x18 = {11U, 18U};
ili9341_font_t const ili9341_font_16x26 = {16U, 26U};

ili9341_color_t const ILI9341_BLACK = 0x0000U;
ili9341_color_t const ILI9341_NAVY = 0x0F00U;
ili9341_color_t const ILI9341_DARKGREEN = 0xE003U;
ili9341_color_t const ILI9341_DARKCYAN = 0xEF03U;
ili9341_color_t const ILI9341_MAROON = 0x0078U;
ili9341_color_t const ILI9341_PURPLE = 0x0F78U;
ili9341_color_t const ILI9341_OLIVE = 0xE07BU;
ili9341_color_t const ILI9341_LIGHTGREY = 0x18C6U;
ili9341_color_t const ILI9341_DARKGREY = 0xEF7BU;
ili9341_color_t const ILI9341_BLUE = 0x1F00U;
ili9341_color_t const ILI9341_GREEN = 0xE007U;
ili9341_color_t const ILI9341_CYAN = 0xFF07U;
ili9341_color_t const ILI9341_RED = 0x00F8U;
ili9341_color_t const ILI9341_MAGENTA = 0x1FF8U;
ili9341_color_t const ILI9341_YELLOW = 0xE0FFU;
ili9341_color_t const ILI9341_WHITE = 0xFFFFU;
ili9341_color_t const ILI9341_ORANGE = 0x20FDU;
ili9341_color_t const ILI9341_GREENYELLOW = 0xE5AFU;
ili9341_color_t const ILI9341_PINK = 0x1FF8U;

static StubCell cells[STUB_MAX_CELLS];
static size_t cell_count;
static size_t fill_rect_count;
static StubRect rects[STUB_MAX_RECTS];
static StubRect last_fill_rect;
static size_t pixel_count;
static size_t diagonal_line_count;

/*! @brief ESP: El panel simulado. Sobrevive a stub_reset(), como el verdadero.
 * ENG: The simulated panel. It survives stub_reset(), like the real one. */
static ili9341_color_t panel[STUB_SCREEN_HEIGHT][STUB_SCREEN_WIDTH];

/*! @brief ESP: Pinta un rectángulo en el panel simulado, recortado al panel.
 * ENG: Paints a rectangle on the simulated panel, clipped to it. */
static void pintar(int32_t x, int32_t y, int32_t w, int32_t h,
                   ili9341_color_t color)
{
  int32_t i;
  int32_t j;

  for (j = y; j < (y + h); j++)
  {
    if ((j < 0) || (j >= (int32_t)STUB_SCREEN_HEIGHT))
    {
      continue;
    }
    for (i = x; i < (x + w); i++)
    {
      if ((i >= 0) && (i < (int32_t)STUB_SCREEN_WIDTH))
      {
        panel[j][i] = color;
      }
    }
  }
}

ili9341_color_t stub_pixel(uint16_t x, uint16_t y)
{
  return ((x < STUB_SCREEN_WIDTH) && (y < STUB_SCREEN_HEIGHT)) ? panel[y][x]
                                                               : 0U;
}

void stub_reset(void)
{
  memset(cells, 0, sizeof(cells));
  cell_count = 0U;
  fill_rect_count = 0U;
  memset(rects, 0, sizeof(rects));
  memset(&last_fill_rect, 0, sizeof(last_fill_rect));
  pixel_count = 0U;
  diagonal_line_count = 0U;
}

size_t stub_pixel_count(void)
{
  return pixel_count;
}

double stub_pixels_to_us(size_t pixels)
{
  return ((double)pixels * (double)STUB_BITS_PER_PIXEL * 1e6) /
         (double)STUB_SPI_HZ;
}

size_t stub_diagonal_line_count(void)
{
  return diagonal_line_count;
}

size_t stub_cell_count(void)
{
  return cell_count;
}

const StubCell *stub_cell(size_t index)
{
  return (index < cell_count) ? &cells[index] : NULL;
}

size_t stub_fill_rect_count(void)
{
  return fill_rect_count;
}

StubRect stub_fill_rect(size_t index)
{
  StubRect nulo = {0, 0, 0U, 0U, 0U};

  return (index < fill_rect_count) && (index < STUB_MAX_RECTS)
             ? rects[index]
             : nulo;
}

StubRect stub_last_fill_rect(void)
{
  return last_fill_rect;
}

/*! @brief ESP: Registra una celda dibujada, con su rectángulo y su carácter.
 * ENG: Records a drawn cell, with its rectangle and character. */
void ili9341_draw_char(ili9341_t *lcd, ili9341_text_attr_t attr, char ch)
{
  (void)lcd;

  if ((cell_count < STUB_MAX_CELLS) && (attr.font != NULL))
  {
    cells[cell_count].x = attr.origin_x;
    cells[cell_count].y = attr.origin_y;
    cells[cell_count].width = attr.font->width;
    cells[cell_count].height = attr.font->height;
    cells[cell_count].character = ch;
    cells[cell_count].fg = attr.fg_color;
    cells[cell_count].bg = attr.bg_color;
    cell_count++;
  }
  if (attr.font != NULL)
  {
    /* ESP: draw_char pinta la celda completa, frente y fondo. En el panel
       simulado, entera de un color: sin glifos, alcanza para saber qué
       celda tapó qué.
       ENG: draw_char paints the whole cell. On the simulated panel it has a single color: enough to
       know which cell covered which. */
    pixel_count += (size_t)attr.font->width * attr.font->height;
    pintar(attr.origin_x, attr.origin_y, attr.font->width, attr.font->height,
           (' ' == ch) ? attr.bg_color : attr.fg_color);
  }
}

void ili9341_draw_string(ili9341_t *lcd, ili9341_text_attr_t attr, char str[])
{
  size_t i;

  for (i = 0U; str[i] != '\0'; i++)
  {
    ili9341_draw_char(lcd, attr, str[i]);
    attr.origin_x = (uint16_t)(attr.origin_x + attr.font->width);
  }
}

void ili9341_fill_rect(ili9341_t *lcd, ili9341_color_t color, int16_t x,
                       int16_t y, uint16_t w, uint16_t h)
{
  (void)lcd;
  last_fill_rect.x = x;
  last_fill_rect.y = y;
  last_fill_rect.w = w;
  last_fill_rect.h = h;
  last_fill_rect.color = color;
  if (fill_rect_count < STUB_MAX_RECTS)
  {
    rects[fill_rect_count] = last_fill_rect;
  }
  fill_rect_count++;
  pixel_count += (size_t)w * h;
  pintar(x, y, w, h, color);
}

void ili9341_fill_screen(ili9341_t *lcd, ili9341_color_t color)
{
  ili9341_fill_rect(lcd, color, 0, 0, STUB_SCREEN_WIDTH, STUB_SCREEN_HEIGHT);
}

/*! @brief ESP: Suma los píxeles de una línea, como los contaría el driver.
 *
 *  Las líneas y los marcos sólo suman píxeles: a propósito no entran en el
 *  registro de rectángulos, que las pruebas usan para verificar las franjas
 *  de limpieza del área de contenido.
 * ENG: Adds the pixels of a line, as the driver would count them. Lines and frames are not recorded
 * as rectangles, which the tests use to check the clearing strips.
 */
void ili9341_draw_line(ili9341_t *lcd, ili9341_color_t color, int16_t x0,
                       int16_t y0, int16_t x1, int16_t y1)
{
  int16_t dx = (int16_t)(x1 - x0);
  int16_t dy = (int16_t)(y1 - y0);

  (void)lcd;

  if (0 == dx)
  {
    /* ESP: Vertical: el driver la dibuja con un solo fill_rect de 1 x |dy|.
     * ENG: Vertical: the driver draws it with a single fill_rect of 1 x |dy|. */
    pixel_count += (size_t)((dy < 0) ? -dy : dy);
    pintar(x0, (dy < 0) ? y1 : y0, 1, (dy < 0) ? -dy : dy, color);
  }
  else if (0 == dy)
  {
    pixel_count += (size_t)((dx < 0) ? -dx : dx);
    pintar((dx < 0) ? x1 : x0, y0, (dx < 0) ? -dx : dx, 1, color);
  }
  else
  {
    size_t largo_x = (size_t)((dx < 0) ? -dx : dx);
    size_t largo_y = (size_t)((dy < 0) ? -dy : dy);

    diagonal_line_count++;
    pixel_count += ((largo_x > largo_y) ? largo_x : largo_y) + 1U;
  }
}

void ili9341_draw_rect(ili9341_t *lcd, ili9341_color_t color, int16_t x,
                       int16_t y, uint16_t w, uint16_t h)
{
  /* ESP: El driver lo dibuja con cuatro líneas: dos de ancho w y dos de alto h.
   * ENG: The driver draws it with four lines: two of width w and two of height h. */
  ili9341_draw_line(lcd, color, x, y, (int16_t)(x + w), y);
  ili9341_draw_line(lcd, color, x, (int16_t)(y + h - 1), (int16_t)(x + w),
                    (int16_t)(y + h - 1));
  ili9341_draw_line(lcd, color, x, y, x, (int16_t)(y + h));
  ili9341_draw_line(lcd, color, (int16_t)(x + w - 1), y,
                    (int16_t)(x + w - 1), (int16_t)(y + h));
}
