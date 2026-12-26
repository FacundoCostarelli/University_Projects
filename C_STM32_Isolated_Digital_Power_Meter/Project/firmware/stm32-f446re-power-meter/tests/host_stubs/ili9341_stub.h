/*! @file ili9341_stub.h
 *  @brief Registro de lo que dibujaría el display, para las pruebas de host.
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

/*! @brief Capacidad del registro de celdas dibujadas. */
#define STUB_MAX_CELLS      512U

/*! @brief Capacidad del registro de rectángulos rellenados. */
#define STUB_MAX_RECTS       64U

/*! @brief Bits por píxel que el panel recibe por SPI (RGB565). */
#define STUB_BITS_PER_PIXEL  16U

/*! @brief Reloj del SPI1 del display, en hertz. Lo fija
 *         TFT_PLATFORM_SPI_PRESCALER sobre los 84 MHz del APB2. */
#define STUB_SPI_HZ          42000000U

/*! @brief Una celda de carácter dibujada en el panel. */
typedef struct
{
  uint16_t x;
  uint16_t y;
  uint8_t width;
  uint8_t height;
  char character;
  ili9341_color_t fg;   /*!< Color del trazo con que se pintó la celda. */
  ili9341_color_t bg;   /*!< Color del fondo: delata el video inverso.  */
} StubCell;

/*! @brief Un rectángulo rellenado. */
typedef struct
{
  int16_t x;
  int16_t y;
  uint16_t w;
  uint16_t h;
  ili9341_color_t color;  /*!< Distingue una barra de su borrado. */
} StubRect;

/*! @brief Vacía el registro antes de cada comprobación. */
void stub_reset(void);

/*! @brief Cantidad de celdas dibujadas desde el último stub_reset(). */
size_t stub_cell_count(void);

/*! @brief Celda registrada en una posición del registro, o NULL. */
const StubCell *stub_cell(size_t index);

/*! @brief Cantidad de rellenos de rectángulo, incluido fill_screen. */
size_t stub_fill_rect_count(void);

/*! @brief Rectángulo rellenado en una posición del registro, o uno nulo. */
StubRect stub_fill_rect(size_t index);

/*! @brief Último rectángulo rellenado. */
StubRect stub_last_fill_rect(void);

/*! @brief Píxeles transmitidos al panel desde el último stub_reset().
 *
 *  Es la medida del costo real de una etapa de dibujado: el driver manda
 *  16 bits por píxel por SPI y espera a que el DMA termine, de modo que el
 *  tiempo que bloquea el lazo principal es proporcional a esta cuenta.
 *  Suma las celdas de carácter, los rellenos de rectángulo, las líneas y
 *  los perímetros de los marcos, cada uno con los píxeles que el driver
 *  verdadero transmitiría.
 */
size_t stub_pixel_count(void);

/*! @brief Microsegundos de SPI que corresponden a una cuenta de píxeles. */
double stub_pixels_to_us(size_t pixels);

/*! @brief Color de un píxel del panel simulado.
 *
 *  El sustituto pinta además un framebuffer de 240x320, que sobrevive a
 *  stub_reset() como el panel verdadero: los rellenos y las líneas con su
 *  color, y cada celda de texto entera, con el color de frente si el
 *  carácter no es un espacio y con el de fondo si lo es. Alcanza para
 *  comparar píxel por píxel lo que no es texto, como las barras de la
 *  página 3.
 */
ili9341_color_t stub_pixel(uint16_t x, uint16_t y);

/*! @brief Líneas oblicuas dibujadas desde el último stub_reset().
 *
 *  El driver dibuja una línea horizontal o vertical con un solo
 *  `fill_rect`, pero una oblicua la dibuja píxel por píxel, y cada píxel
 *  cuesta una ventana de direccionamiento y una transferencia por sondeo:
 *  dos órdenes de magnitud más por píxel. Ninguna página usa oblicuas, y
 *  las pruebas verifican que siga siendo así.
 */
size_t stub_diagonal_line_count(void);

#endif /* POWERMETER_TESTS_HOST_STUBS_ILI9341_STUB_H_ */
