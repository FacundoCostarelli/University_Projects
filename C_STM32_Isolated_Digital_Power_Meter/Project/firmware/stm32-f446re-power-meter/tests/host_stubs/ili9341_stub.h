/*! @file ili9341_stub.h
 *  @brief ESP: Registro de lo que dibujaría el display, para las pruebas de host.
 * ENG: Record of what the display would draw, for the host tests.
 */
#ifndef POWERMETER_TESTS_HOST_STUBS_ILI9341_STUB_H_
#define POWERMETER_TESTS_HOST_STUBS_ILI9341_STUB_H_

#include "ili9341.h"
#include "ili9341_font.h"
#include "ili9341_gfx.h"

#include <stddef.h>
#include <stdint.h>

#define STUB_SCREEN_WIDTH   240U
#define STUB_SCREEN_HEIGHT  320U

/*! @brief ESP: Capacidad del registro de celdas dibujadas.
 * ENG: Capacity of the record of drawn cells. */
#define STUB_MAX_CELLS      512U

/*! @brief ESP: Capacidad del registro de rectángulos rellenados.
 * ENG: Capacity of the record of filled rectangles. */
#define STUB_MAX_RECTS       64U

/*! @brief ESP: Bits por píxel que el panel recibe por SPI (RGB565).
 * ENG: Bits per pixel sent to the panel by SPI (RGB565). */
#define STUB_BITS_PER_PIXEL  16U

/*! @brief ESP: Reloj del SPI1 del display, en hertz. Lo fija
 *         TFT_PLATFORM_SPI_PRESCALER sobre los 84 MHz del APB2.
 * ENG: SPI1 clock of the display, in hertz, set by TFT_PLATFORM_SPI_PRESCALER from the 84 MHz of
 * APB2. */
#define STUB_SPI_HZ          42000000U

/*! @brief ESP: Una celda de carácter dibujada en el panel.
 * ENG: A character cell drawn on the panel. */
typedef struct
{
  uint16_t x;
  uint16_t y;
  uint8_t width;
  uint8_t height;
  char character;
  ili9341_color_t fg;   /*!< ESP: Color del trazo con que se pintó la celda. | ENG: Foreground color of the cell. */
  ili9341_color_t bg;   /*!< ESP: Color del fondo: delata el video inverso. | ENG: Background color: it reveals inverse video. */
} StubCell;

/*! @brief ESP: Un rectángulo rellenado. | ENG: A filled rectangle. */
typedef struct
{
  int16_t x;
  int16_t y;
  uint16_t w;
  uint16_t h;
  ili9341_color_t color;  /*!< ESP: Distingue una barra de su borrado. | ENG: It tells a bar from its erasing. */
} StubRect;

/*! @brief ESP: Vacía el registro antes de cada comprobación.
 * ENG: Clears the record before each check. */
void stub_reset(void);

/*! @brief ESP: Cantidad de celdas dibujadas desde el último stub_reset().
 * ENG: Number of cells drawn since the last stub_reset(). */
size_t stub_cell_count(void);

/*! @brief ESP: Celda registrada en una posición del registro, o NULL.
 * ENG: Recorded cell at a position, or NULL. */
const StubCell *stub_cell(size_t index);

/*! @brief ESP: Cantidad de rellenos de rectángulo, incluido fill_screen.
 * ENG: Number of rectangle fills, including fill_screen. */
size_t stub_fill_rect_count(void);

/*! @brief ESP: Rectángulo rellenado en una posición del registro, o uno nulo.
 * ENG: Filled rectangle at a position of the record, or a null one. */
StubRect stub_fill_rect(size_t index);

/*! @brief ESP: Último rectángulo rellenado. | ENG: Last filled rectangle. */
StubRect stub_last_fill_rect(void);

/*! @brief ESP: Píxeles transmitidos al panel desde el último stub_reset().
 *
 *  Es la medida del costo real de una etapa de dibujado: el driver manda
 *  16 bits por píxel por SPI y espera a que el DMA termine, de modo que el
 *  tiempo que bloquea el lazo principal es proporcional a esta cuenta.
 *  Suma las celdas de carácter, los rellenos de rectángulo, las líneas y
 *  los perímetros de los marcos, cada uno con los píxeles que el driver
 *  verdadero transmitiría.
 * ENG: Pixels sent to the panel since the last stub_reset().
 * It measures the real cost of a drawing stage: the driver sends 16 bits per pixel and waits for
 * the DMA, so the time that blocks the main loop is proportional to this count.
 */
size_t stub_pixel_count(void);

/*! @brief ESP: Microsegundos de SPI que corresponden a una cuenta de píxeles.
 * ENG: Microseconds of SPI for a number of pixels. */
double stub_pixels_to_us(size_t pixels);

/*! @brief ESP: Color de un píxel del panel simulado.
 *
 *  El sustituto pinta además un framebuffer de 240x320, que sobrevive a
 *  stub_reset() como el panel verdadero: los rellenos y las líneas con su
 *  color, y cada celda de texto entera, con el color de frente si el
 *  carácter no es un espacio y con el de fondo si lo es. Alcanza para
 *  comparar píxel por píxel lo que no es texto, como las barras de la
 *  página 3.
 * ENG: Color of a pixel of the simulated panel.
 * The 240x320 framebuffer survives stub_reset(). Each text cell has a single color: foreground if
 * the character is not a space, background if it is. It allows comparing the bars of page 3 pixel
 * by pixel.
 */
ili9341_color_t stub_pixel(uint16_t x, uint16_t y);

/*! @brief ESP: Líneas oblicuas dibujadas desde el último stub_reset().
 *
 *  El driver dibuja una línea horizontal o vertical con un solo
 *  `fill_rect`, pero una oblicua la dibuja píxel por píxel, y cada píxel
 *  cuesta una ventana de direccionamiento y una transferencia por sondeo:
 *  dos órdenes de magnitud más por píxel. Ninguna página usa oblicuas, y
 *  las pruebas verifican que siga siendo así.
 * ENG: Oblique lines drawn since the last stub_reset().
 * The driver draws them pixel by pixel, two orders of magnitude slower than horizontal or vertical
 * ones. No page uses them, and the tests check it.
 */
size_t stub_diagonal_line_count(void);

#endif /* POWERMETER_TESTS_HOST_STUBS_ILI9341_STUB_H_ */
