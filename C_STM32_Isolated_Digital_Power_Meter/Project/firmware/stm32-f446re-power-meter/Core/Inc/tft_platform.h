/*! @file tft_platform.h
 *  @brief ESP: Inicializacion del SPI1, GPIO y DMA del display ILI9341.
 *
 *  Concentra en un archivo propio todo el hardware que necesita la pantalla,
 *  de modo que una regeneracion desde el .ioc no pueda borrarlo. El .ioc del
 *  proyecto no declara SPI1, GPIO del TFT ni DMA2_Stream3; este modulo cumple
 *  el mismo papel que adc_acquisition.c para la cadena de medicion.
 *
 *  Cableado sobre la NUCLEO-F446RE (ver docs/hardware/tft-ili9341-cableado.md):
 *
 *    PA5  (D13) SPI1_SCK   AF5
 *    PA6  (D12) SPI1_MISO  AF5
 *    PA7  (D11) SPI1_MOSI  AF5
 *    PB6  (D10) TFT_CS     salida push-pull
 *    PC7  (D9)  TFT_DC     salida push-pull
 *    PA9  (D8)  TFT_RST    salida push-pull con pull-up
 *    PB8  (D15) BOTON_NA   entrada con pull-up, contacto NA del pulsador
 *    PB9  (D14) BOTON_NC   entrada con pull-up, contacto NC del pulsador
 *
 *  PA5 esta asignado por CubeMX a LD2 (LED verde). Este modulo lo reconfigura
 *  como SPI1_SCK, por lo que el LED de la placa deja de ser utilizable.
 *
 *  El pulsador de cambio de pagina es externo, con contacto conmutado y el
 *  comun a GND (CN5 pin 7), desde el issue #33: la NUCLEO va dentro de una
 *  carcasa y B1 (PC13) quedo inaccesible y fuera de uso. Se lee por
 *  sondeo en el lazo principal, sin interrupciones (ver page_button.h).
 *  PB8 y PB9 son D15 y D14, los pines I2C del conector Arduino: si el .ioc
 *  llegara a habilitar el I2C, la compilacion se detiene en tft_platform.c.
 * ENG: Initialization of the SPI1, GPIO and DMA of the ILI9341 display.
 * It keeps all the hardware of the display in its own file, so that a regeneration from the .ioc
 * cannot delete it. The .ioc does not declare SPI1, the TFT GPIO or DMA2_Stream3.
 * Wiring on the NUCLEO-F446RE (see docs/hardware/tft-ili9341-cableado.md): table above. TFT_CS,
 * TFT_DC and TFT_RST are push-pull outputs (RST with pull-up); BOTON_NA and BOTON_NC are inputs
 * with pull-up for the NO and NC contacts of the button.
 * PA5 is assigned by CubeMX to LD2; this module uses it as SPI1_SCK, so the board LED cannot be
 * used.
 * The page button is external, with the common to GND (CN5 pin 7), because B1 (PC13) is not
 * accessible inside the enclosure. It is polled in the main loop (see page_button.h). PB8 and PB9
 * are the I2C pins of the Arduino connector: if the .ioc enables the I2C, the build stops in
 * tft_platform.c.
 */
#ifndef POWERMETER_CORE_INC_TFT_PLATFORM_H_
#define POWERMETER_CORE_INC_TFT_PLATFORM_H_

#include "stm32f4xx_hal.h"

#include <stdbool.h>

/*! @brief ESP: Reloj del SPI1 a APB2 / 2 = 42 MHz con SYSCLK de 84 MHz.
 * ENG: SPI1 clock at APB2 / 2 = 42 MHz with an 84 MHz SYSCLK. */
#define TFT_PLATFORM_SPI_PRESCALER   SPI_BAUDRATEPRESCALER_2

#define TFT_PLATFORM_SCK_PIN         GPIO_PIN_5
#define TFT_PLATFORM_SCK_PORT        GPIOA
#define TFT_PLATFORM_MISO_PIN        GPIO_PIN_6
#define TFT_PLATFORM_MISO_PORT       GPIOA
#define TFT_PLATFORM_MOSI_PIN        GPIO_PIN_7
#define TFT_PLATFORM_MOSI_PORT       GPIOA

#define TFT_PLATFORM_CS_PIN          GPIO_PIN_6
#define TFT_PLATFORM_CS_PORT         GPIOB
#define TFT_PLATFORM_DC_PIN          GPIO_PIN_7
#define TFT_PLATFORM_DC_PORT         GPIOC
#define TFT_PLATFORM_RST_PIN         GPIO_PIN_9
#define TFT_PLATFORM_RST_PORT        GPIOA

/*! @brief ESP: Contactos del pulsador de cambio de pagina (issue #33). Los dos
 *  en el mismo puerto, para leerlos con un solo acceso a IDR.
 * ENG: Contacts of the page button. Both on the same port, to read them with a single access to
 * IDR. */
#define TFT_PLATFORM_BUTTON_PORT     GPIOB
#define TFT_PLATFORM_BUTTON_NA_PIN   GPIO_PIN_8
#define TFT_PLATFORM_BUTTON_NC_PIN   GPIO_PIN_9

/*! @brief ESP: Prioridades de interrupcion bajo NVIC_PRIORITYGROUP_4.
 *
 *  La adquisicion (DMA2_Stream0) conserva la prioridad 0 y la telemetria
 *  (USART2 y DMA1_Stream6) la 1, ambas asignadas por el codigo de medicion.
 *  El display queda por debajo para no desplazar nunca una muestra.
 * ENG: Interrupt priorities under NVIC_PRIORITYGROUP_4.
 * The acquisition (DMA2_Stream0) keeps priority 0 and the telemetry (USART2 and DMA1_Stream6)
 * priority 1. The display is below, so that it never delays a sample.
 */
#define TFT_PLATFORM_SPI_IRQ_PRIORITY      2U
#define TFT_PLATFORM_DMA_IRQ_PRIORITY      2U

/*! @brief ESP: Configura relojes, GPIO, SPI1 y DMA2_Stream3 para el display.
 *  @return HAL_OK si toda la secuencia se completo correctamente.
 * ENG: Configures clocks, GPIO, SPI1 and DMA2_Stream3 for the display. Returns HAL_OK if the whole
 * sequence completed.
 */
HAL_StatusTypeDef tft_platform_init(void);

/*! @brief ESP: Devuelve el manejador del SPI1 que usa el display.
 *  @return Puntero al manejador, valido incluso antes de tft_platform_init().
 * ENG: Returns the handle of the SPI1 used by the display, valid even before tft_platform_init().
 */
SPI_HandleTypeDef *tft_platform_spi(void);

/*! @brief ESP: Devuelve el manejador del DMA de transmision del SPI1.
 *  @return Puntero al manejador, usado por DMA2_Stream3_IRQHandler().
 * ENG: Returns the handle of the SPI1 transmission DMA, used by DMA2_Stream3_IRQHandler().
 */
DMA_HandleTypeDef *tft_platform_spi_dma_tx(void);

/*! @brief ESP: Lee los dos contactos del pulsador en el mismo instante.
 *  @param na_high Recibe true si el contacto NA lee alto.
 *  @param nc_high Recibe true si el contacto NC lee alto.
 * ENG: Reads both button contacts at the same instant.
 * na_high, nc_high: true if the contact reads high.
 */
void tft_platform_read_button(bool *na_high, bool *nc_high);

#endif /* POWERMETER_CORE_INC_TFT_PLATFORM_H_ */
