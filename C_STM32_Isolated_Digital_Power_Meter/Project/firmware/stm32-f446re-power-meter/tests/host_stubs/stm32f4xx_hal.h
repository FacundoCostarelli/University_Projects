/*! @file stm32f4xx_hal.h
 *  @brief Sustituto mínimo del HAL para compilar la capa de pantalla en host.
 *
 *  `ili9341.h` incluye el HAL de la familia para obtener tres tipos y una
 *  constante. Este archivo los define sin arrastrar el HAL real, de modo que
 *  `tft_ui.c` y `tft_pantallas.c` se puedan compilar y probar en la PC.
 *
 *  Se incluye sólo desde las pruebas de host, pasando
 *  `-Itests/host_stubs` antes que los directorios del HAL verdadero. El
 *  firmware nunca lo ve.
 */
#ifndef POWERMETER_TESTS_HOST_STUBS_STM32F4XX_HAL_H_
#define POWERMETER_TESTS_HOST_STUBS_STM32F4XX_HAL_H_

#include <stddef.h>
#include <stdint.h>

#define HAL_MAX_DELAY  0xFFFFFFFFU

/*! @brief Estado de retorno de las funciones del HAL. */
typedef enum
{
  HAL_OK = 0x00,
  HAL_ERROR = 0x01,
  HAL_BUSY = 0x02,
  HAL_TIMEOUT = 0x03
} HAL_StatusTypeDef;

/*! @brief Puerto GPIO. En host sólo se usa como identidad opaca. */
typedef struct
{
  uint32_t dummy;
} GPIO_TypeDef;

/*! @brief Manejador de SPI. En host sólo se usa como identidad opaca. */
typedef struct
{
  uint32_t dummy;
} SPI_HandleTypeDef;

/*! @brief Manejador de UART. En host sólo se usa como identidad opaca.
 *
 *  Lo necesita `telemetry.h` para que `test_telemetry_buffer_drop.c` pueda
 *  enlazar `telemetry.c` en la PC con un doble de la transmisión por DMA.
 */
typedef struct
{
  uint32_t dummy;
} UART_HandleTypeDef;

/*! @brief Transmisión por DMA. La prueba de host provee su propio doble. */
HAL_StatusTypeDef HAL_UART_Transmit_DMA(UART_HandleTypeDef *uart,
                                        const uint8_t *data, uint16_t size);

/*! @brief Intrínsecos de CMSIS que usa telemetry.c para su sección crítica.
 *
 *  En host no hay interrupciones que deshabilitar: la sección crítica
 *  protege el reparto de buffers contra el propio ISR de la UART, y en la
 *  prueba todo corre en un solo hilo.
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

/*! @brief Lo que usa display_adapter.c: los enganches débiles de la
 *         plataforma y el reloj de milisegundos, que define cada prueba. */
#define __weak __attribute__((weak))
uint32_t HAL_GetTick(void);

#endif /* POWERMETER_TESTS_HOST_STUBS_STM32F4XX_HAL_H_ */
