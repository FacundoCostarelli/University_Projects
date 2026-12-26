/*! @file tft_platform.c
 *  @brief Inicializacion del SPI1, GPIO y DMA del display ILI9341.
 */
#include "tft_platform.h"

#include "main.h"

/* PB8 y PB9 son del pulsador de cambio de pagina (issue #33). Son tambien
 * los pines I2C1 del conector Arduino (D15 y D14): CubeMX define
 * HAL_I2C_MODULE_ENABLED en cuanto el .ioc habilita un I2C. Si eso pasa,
 * hay que revisar que no use PB8 ni PB9 y recien entonces ajustar esta
 * guarda, como la de TIM2 y TIM5 en adc_acquisition.c. */
#ifdef HAL_I2C_MODULE_ENABLED
#error "El .ioc habilito un I2C: PB8 y PB9 (D15 y D14) son del pulsador de cambio de pagina"
#endif

/*! @brief Canal de DMA2_Stream3 asociado a SPI1_TX en el STM32F446RE. */
#define TFT_PLATFORM_DMA_CHANNEL   DMA_CHANNEL_3

/*! @brief Polinomio de CRC exigido por la API del HAL aunque el CRC este
 *         deshabilitado. Se conserva el valor del proyecto validado. */
#define TFT_PLATFORM_CRC_POLYNOMIAL  10U

static SPI_HandleTypeDef tft_spi;
static DMA_HandleTypeDef tft_spi_dma_tx;

static void tft_platform_gpio_init(void);

/*! @brief Configura las salidas de control del panel: CS, DC y RESET.
 *
 *  Las lineas SPI1 (PA5, PA6 y PA7) las configura HAL_SPI_MspInit() al
 *  inicializar el periferico, lo que sobrescribe la asignacion de PA5 a LD2
 *  que hizo MX_GPIO_Init(). Los relojes de los puertos A, B y C ya quedaron
 *  habilitados por MX_GPIO_Init(); se repiten aqui porque la macro es
 *  idempotente y el modulo debe poder inicializarse por si solo.
 */
static void tft_platform_gpio_init(void)
{
  GPIO_InitTypeDef gpio_init_struct;

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* Estado inactivo antes de configurar los pines como salida: CS y DC en
     alto dejan el panel deseleccionado y el RESET liberado. */
  HAL_GPIO_WritePin(TFT_PLATFORM_CS_PORT, TFT_PLATFORM_CS_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(TFT_PLATFORM_DC_PORT, TFT_PLATFORM_DC_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(TFT_PLATFORM_RST_PORT, TFT_PLATFORM_RST_PIN, GPIO_PIN_SET);

  gpio_init_struct.Pin = TFT_PLATFORM_CS_PIN;
  gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_init_struct.Pull = GPIO_NOPULL;
  gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(TFT_PLATFORM_CS_PORT, &gpio_init_struct);

  gpio_init_struct.Pin = TFT_PLATFORM_DC_PIN;
  HAL_GPIO_Init(TFT_PLATFORM_DC_PORT, &gpio_init_struct);

  gpio_init_struct.Pin = TFT_PLATFORM_RST_PIN;
  gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_init_struct.Pull = GPIO_PULLUP;
  gpio_init_struct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(TFT_PLATFORM_RST_PORT, &gpio_init_struct);

  /* Pulsador de cambio de pagina: los dos contactos con pull-up interno,
     el comun a GND. Entradas sin interrupcion: se leen por sondeo. */
  gpio_init_struct.Pin = TFT_PLATFORM_BUTTON_NA_PIN |
                         TFT_PLATFORM_BUTTON_NC_PIN;
  gpio_init_struct.Mode = GPIO_MODE_INPUT;
  gpio_init_struct.Pull = GPIO_PULLUP;
  gpio_init_struct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(TFT_PLATFORM_BUTTON_PORT, &gpio_init_struct);
}

/*! @brief Configura GPIO, reloj y DMA del SPI1 al inicializar el periferico.
 *  @param hspi Manejador del SPI que el HAL esta inicializando.
 *
 *  El HAL declara esta funcion como __weak y el archivo generado
 *  stm32f4xx_hal_msp.c no la implementa, por lo que definirla aqui no
 *  interfiere con el codigo que regenera CubeMX.
 */
void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi)
{
  GPIO_InitTypeDef gpio_init_struct;

  if (hspi->Instance == SPI1)
  {
    __HAL_RCC_SPI1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();

    /* PA5 deja de ser LD2 y pasa a SPI1_SCK; PA6 y PA7 son MISO y MOSI. */
    gpio_init_struct.Pin = TFT_PLATFORM_SCK_PIN | TFT_PLATFORM_MISO_PIN |
                           TFT_PLATFORM_MOSI_PIN;
    gpio_init_struct.Mode = GPIO_MODE_AF_PP;
    gpio_init_struct.Pull = GPIO_NOPULL;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio_init_struct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(TFT_PLATFORM_SCK_PORT, &gpio_init_struct);

    tft_spi_dma_tx.Instance = DMA2_Stream3;
    tft_spi_dma_tx.Init.Channel = TFT_PLATFORM_DMA_CHANNEL;
    tft_spi_dma_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    tft_spi_dma_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    tft_spi_dma_tx.Init.MemInc = DMA_MINC_ENABLE;
    tft_spi_dma_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    tft_spi_dma_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    tft_spi_dma_tx.Init.Mode = DMA_NORMAL;
    tft_spi_dma_tx.Init.Priority = DMA_PRIORITY_LOW;
    tft_spi_dma_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&tft_spi_dma_tx) != HAL_OK)
    {
      Error_Handler();
    }
    __HAL_LINKDMA(hspi, hdmatx, tft_spi_dma_tx);

    /* ili9341_transmit_wait() espera sobre el estado del DMA, por lo que esta
       interrupcion es imprescindible: sin ella el estado nunca sale de BUSY. */
    HAL_NVIC_SetPriority(DMA2_Stream3_IRQn, TFT_PLATFORM_DMA_IRQ_PRIORITY, 0U);
    HAL_NVIC_EnableIRQ(DMA2_Stream3_IRQn);

    HAL_NVIC_SetPriority(SPI1_IRQn, TFT_PLATFORM_SPI_IRQ_PRIORITY, 0U);
    HAL_NVIC_EnableIRQ(SPI1_IRQn);
  }
}

HAL_StatusTypeDef tft_platform_init(void)
{
  tft_platform_gpio_init();

  tft_spi.Instance = SPI1;
  tft_spi.Init.Mode = SPI_MODE_MASTER;
  tft_spi.Init.Direction = SPI_DIRECTION_2LINES;
  tft_spi.Init.DataSize = SPI_DATASIZE_8BIT;
  tft_spi.Init.CLKPolarity = SPI_POLARITY_LOW;
  tft_spi.Init.CLKPhase = SPI_PHASE_1EDGE;
  tft_spi.Init.NSS = SPI_NSS_SOFT;
  tft_spi.Init.BaudRatePrescaler = TFT_PLATFORM_SPI_PRESCALER;
  tft_spi.Init.FirstBit = SPI_FIRSTBIT_MSB;
  tft_spi.Init.TIMode = SPI_TIMODE_DISABLE;
  tft_spi.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  tft_spi.Init.CRCPolynomial = TFT_PLATFORM_CRC_POLYNOMIAL;
  if (HAL_SPI_Init(&tft_spi) != HAL_OK)
  {
    return HAL_ERROR;
  }

  return HAL_OK;
}

SPI_HandleTypeDef *tft_platform_spi(void)
{
  return &tft_spi;
}

DMA_HandleTypeDef *tft_platform_spi_dma_tx(void)
{
  return &tft_spi_dma_tx;
}

void tft_platform_read_button(bool *na_high, bool *nc_high)
{
  uint32_t input;

  /* Un solo acceso al registro: las dos lecturas son del mismo instante, y
     un cambio de contacto entre una y otra no puede aparecer como los dos
     en bajo, que es la combinacion del corto. */
  input = TFT_PLATFORM_BUTTON_PORT->IDR;
  *na_high = (input & TFT_PLATFORM_BUTTON_NA_PIN) != 0U;
  *nc_high = (input & TFT_PLATFORM_BUTTON_NC_PIN) != 0U;
}
