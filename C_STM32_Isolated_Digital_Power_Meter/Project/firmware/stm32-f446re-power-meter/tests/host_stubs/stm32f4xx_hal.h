/*! @file stm32f4xx_hal.h
 *  @brief ESP: Sustituto mínimo del HAL para compilar la capa de pantalla en host.
 *
 *  `ili9341.h` incluye el HAL de la familia para obtener tres tipos y una
 *  constante. Este archivo los define sin arrastrar el HAL real, de modo que
 *  `tft_ui.c` y `tft_pantallas.c` se puedan compilar y probar en la PC.
 *
 *  Se incluye sólo desde las pruebas de host, pasando
 *  `-Itests/host_stubs` antes que los directorios del HAL verdadero. El
 *  firmware nunca lo ve.
 * ENG: Minimal replacement of the HAL to build the display layer on the host.
 * `ili9341.h` needs three types and one constant of the HAL; this file defines them, so `tft_ui.c`
 * and `tft_pantallas.c` can be built and tested on the PC. It is used only by the host tests, with
 * `-Itests/host_stubs` before the real HAL folders.
 */
#ifndef POWERMETER_TESTS_HOST_STUBS_STM32F4XX_HAL_H_
#define POWERMETER_TESTS_HOST_STUBS_STM32F4XX_HAL_H_

#include <stddef.h>
#include <stdint.h>

#define HAL_MAX_DELAY  0xFFFFFFFFU

/*! @brief ESP: Estado de retorno de las funciones del HAL.
 * ENG: Return status of the HAL functions. */
typedef enum
{
  HAL_OK = 0x00,
  HAL_ERROR = 0x01,
  HAL_BUSY = 0x02,
  HAL_TIMEOUT = 0x03
} HAL_StatusTypeDef;

/*! @brief ESP: Puerto GPIO. En host sólo se usa como identidad opaca.
 * ENG: GPIO port. On the host it is only an opaque identity. */
typedef struct
{
  uint32_t dummy;
} GPIO_TypeDef;

/*! @brief ESP: Manejador de SPI. En host sólo se usa como identidad opaca.
 * ENG: SPI handle. On the host it is only an opaque identity. */
typedef struct
{
  uint32_t dummy;
} SPI_HandleTypeDef;

/*! @brief ESP: Manejador de UART. En host sólo se usa como identidad opaca.
 *
 *  Lo necesita `telemetry.h` para que `test_telemetry_buffer_drop.c` pueda
 *  enlazar `telemetry.c` en la PC con un doble de la transmisión por DMA.
 * ENG: UART handle, an opaque identity on the host. `telemetry.h` needs it so that
 * `test_telemetry_buffer_drop.c` can link `telemetry.c` on the PC.
 */
typedef struct
{
  uint32_t dummy;
} UART_HandleTypeDef;

/*! @brief ESP: Transmisión por DMA. La prueba de host provee su propio doble.
 * ENG: DMA transmission. The host test provides its own double. */
HAL_StatusTypeDef HAL_UART_Transmit_DMA(UART_HandleTypeDef *uart,
                                        const uint8_t *data, uint16_t size);

/*! @brief ESP: Intrínsecos de CMSIS que usa telemetry.c para su sección crítica.
 *
 *  En host no hay interrupciones que deshabilitar: la sección crítica
 *  protege el reparto de buffers contra el propio ISR de la UART, y en la
 *  prueba todo corre en un solo hilo.
 * ENG: CMSIS intrinsics used by the critical section of telemetry.c. On the host there are no
 * interrupts to disable.
 */
static inline uint32_t __get_PRIMASK(void)
{
  return 1U;
}

static inline void __disable_irq(void)
{
}

static inline void __enable_irq(void)
{
}

/*! @brief ESP: Lo que usa display_adapter.c: los enganches débiles de la
 *         plataforma y el reloj de milisegundos, que define cada prueba.
 * ENG: What display_adapter.c uses: the weak hooks of the platform and the millisecond clock,
 * defined by each test. */
#define __weak __attribute__((weak))
uint32_t HAL_GetTick(void);

#endif /* POWERMETER_TESTS_HOST_STUBS_STM32F4XX_HAL_H_ */
