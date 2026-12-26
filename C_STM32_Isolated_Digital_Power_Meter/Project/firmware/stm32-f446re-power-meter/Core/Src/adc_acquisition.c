/*! @file adc_acquisition.c
 *  @brief ESP: Implementación de adquisición simultánea Dual ADC (ADC1 + ADC2) con DMA.
 *
 *  ADC1 convierte PA0 (ADC_CHANNEL_0, tensión) como maestro disparado por
 *  TIM2_TRGO a 10 kHz, y ADC2 convierte PA1 (ADC_CHANNEL_1, corriente) en modo
 *  Dual Regular Simultaneous (ADC_DUALMODE_REGSIMULT). DMA2_Stream0 transfiere
 *  palabras de 32 bits desde ADC123_COMMON->CDR (ADC_DMAACCESSMODE_2) hacia un
 *  doble buffer alineado a 4 bytes, preservando el orden little-endian
 *  intercalado [V0, I0, V1, I1, ...] de uint16_t para los bloques publicados.
 *
 *  TIM5, de 32 bits, cuenta libre a 1 MHz y da la base de tiempo de los
 *  bloques: cada mitad del DMA lo lee y block_timing decide si hubo un hueco
 *  (issue #12).
 * ENG: Implementation of the simultaneous Dual ADC acquisition (ADC1 + ADC2) with DMA.
 * ADC1 converts PA0 (voltage) as master, triggered by TIM2_TRGO at 10 kHz, and ADC2 converts PA1
 * (current) in Dual Regular Simultaneous mode. DMA2_Stream0 moves 32-bit words from
 * ADC123_COMMON->CDR to a double buffer aligned to 4 bytes, with the samples interleaved as [V0,
 * I0, V1, I1, ...] in uint16_t.
 * TIM5, 32 bits, runs freely at 1 MHz and gives the time base: each DMA half reads it and
 * block_timing decides whether there was a gap.
 */
#include "adc_acquisition.h"

#include "block_timing.h"

#include <stddef.h>
#include <string.h>

/* ESP: TIM2 (disparo del ADC) y TIM5 (base de tiempo) se configuran por
 * registros en este archivo y no figuran en el .ioc, así que una
 * regeneración de CubeMX no los toca. CubeMX define HAL_TIM_MODULE_ENABLED
 * en cuanto el .ioc habilita algún timer: si eso pasa, hay que revisar que
 * no sea TIM2 ni TIM5, que este archivo ya usa, y recién entonces ajustar
 * esta guarda.
 * ENG: TIM2 (ADC trigger) and TIM5 (time base) are configured by registers in this file and are not
 * in the .ioc, so CubeMX does not touch them. CubeMX defines HAL_TIM_MODULE_ENABLED when the .ioc
 * enables a timer: check that it is neither TIM2 nor TIM5 before changing this guard. */
#ifdef HAL_TIM_MODULE_ENABLED
#error "El .ioc habilito un timer: TIM2 y TIM5 los configura adc_acquisition.c y no deben habilitarse en CubeMX"
#endif

#define ADC_BLOCK_PERIOD_US \
  ((ADC_ACQUISITION_SAMPLES_PER_CHANNEL * 1000000UL) / \
   ADC_ACQUISITION_SAMPLE_RATE_HZ)
/* ESP: Desvío del período de bloque que todavía se acepta como continuo: una
 * muestra. La latencia de la interrupción del DMA, de prioridad 0, es de
 * microsegundos; una interrupción del disparo más corta que una muestra no
 * pierde ninguna.
 * ENG: Deviation of the block period still accepted as continuous: one sample. The latency of the
 * DMA interrupt, priority 0, is of microseconds. */
#define ADC_BLOCK_GAP_TOLERANCE_US \
  (1000000UL / ADC_ACQUISITION_SAMPLE_RATE_HZ)
#define ADC_REGULAR_CONVERSION_COUNT  1U
#define ADC_REGULAR_FIRST_RANK        1U
/* ESP: TIM2 y TIM5 cuelgan de APB1, con reloj de timers de 84 MHz.
 * ENG: TIM2 and TIM5 are on APB1, with an 84 MHz timer clock. */
#define TIMER_PRESCALER_1MHZ          83U
#define TIM2_PERIOD_10KHZ             99U
#define TIM5_PERIOD_FREE_RUNNING      0xFFFFFFFFUL
#define DMA2_STREAM0_IRQ_PRIORITY     0U
#define DMA2_STREAM0_IRQ_SUBPRIORITY  0U

ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
DMA_HandleTypeDef hdma_adc1;

static uint32_t dma_buffer_words[ADC_ACQUISITION_DMA_WORD_LENGTH];

_Static_assert(
    (ADC_ACQUISITION_DMA_WORD_LENGTH * 2U) == ADC_ACQUISITION_DMA_BUFFER_LENGTH,
    "DMA 32-bit word length must equal half of 16-bit buffer length");

typedef enum
{
  ADC_BLOCK_FREE = 0,
  ADC_BLOCK_COPYING,
  ADC_BLOCK_READY,
  ADC_BLOCK_IN_USE
} AdcBlockState;

typedef struct
{
  uint16_t samples[ADC_ACQUISITION_VALUES_PER_BLOCK];
  uint32_t timestamp_us;
  uint32_t ready_order;
  bool gap_before;
  volatile AdcBlockState state;
} AdcOwnedBlock;

static AdcOwnedBlock block_queue[ADC_ACQUISITION_BLOCK_QUEUE_DEPTH];
static uint32_t next_ready_order;
static BlockTiming block_timing;
static volatile uint32_t blocks_published;
static volatile uint32_t queue_overruns;
static volatile uint32_t adc_restarts;

/*! @brief ESP: Copia una mitad del buffer DMA hacia un bloque libre de la cola.
 *  @param samples Puntero al inicio de la mitad del buffer DMA como uint16_t.
 * ENG: Copies one half of the DMA buffer to a free block of the queue. samples: start of the half.
 */
static void publish_dma_half(const uint16_t *samples)
{
  AdcOwnedBlock *destination;
  uint32_t index;
  uint32_t timestamp_us;
  bool gap_before;

  /* ESP: Primero el contador: cuanto antes se lee, menos latencia le entra.
   * ENG: Counter first: the sooner it is read, the less latency it takes. */
  timestamp_us = block_timing_on_half(&block_timing, TIM5->CNT, &gap_before);
  destination = NULL;
  for (index = 0U; index < ADC_ACQUISITION_BLOCK_QUEUE_DEPTH; index++)
  {
    if (block_queue[index].state == ADC_BLOCK_FREE)
    {
      destination = &block_queue[index];
      destination->state = ADC_BLOCK_COPYING;
      break;
    }
  }

  if (destination == NULL)
  {
    /* ESP: El bloque descartado igual ocupó su lugar en el tiempo; el próximo
       que se publique sale marcado con el hueco.
       ENG: The discarded block still took its place in time; the next published one is marked with
       the gap. */
    queue_overruns++;
    block_timing_mark_gap(&block_timing);
    return;
  }

  /* ESP: El consumidor recibe esta copia, nunca memoria aún controlada por DMA.
   * ENG: The consumer receives this copy, never memory still controlled by the DMA. */
  memcpy(destination->samples, samples, sizeof(destination->samples));
  destination->timestamp_us = timestamp_us;
  destination->gap_before = gap_before;
  destination->ready_order = next_ready_order++;
  destination->state = ADC_BLOCK_READY;
  blocks_published++;
}

/*! @brief ESP: Configura ADC1 como maestro en PA0 (ADC_CHANNEL_0) disparado por TIM2.
 *  @return HAL_OK si la configuración fue exitosa, o error HAL.
 * ENG: Configures ADC1 as master on PA0 (ADC_CHANNEL_0) triggered by TIM2. Returns HAL_OK or an
 * error.
 */
static HAL_StatusTypeDef configure_adc_master(void)
{
  ADC_ChannelConfTypeDef channel;

  memset(&channel, 0, sizeof(channel));
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = ADC_REGULAR_CONVERSION_COUNT;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    return HAL_ERROR;
  }

  channel.Channel = ADC_CHANNEL_0;
  channel.Rank = ADC_REGULAR_FIRST_RANK;
  channel.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  return HAL_ADC_ConfigChannel(&hadc1, &channel);
}

/*! @brief ESP: Configura ADC2 como esclavo en PA1 (ADC_CHANNEL_1) para modo Dual.
 *  @return HAL_OK si la configuración fue exitosa, o error HAL.
 * ENG: Configures ADC2 as slave on PA1 (ADC_CHANNEL_1) for Dual mode. Returns HAL_OK or an error.
 */
static HAL_StatusTypeDef configure_adc_slave(void)
{
  ADC_ChannelConfTypeDef channel;

  memset(&channel, 0, sizeof(channel));
  hadc2.Instance = ADC2;
  hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc2.Init.Resolution = ADC_RESOLUTION_12B;
  hadc2.Init.ScanConvMode = DISABLE;
  hadc2.Init.ContinuousConvMode = DISABLE;
  hadc2.Init.DiscontinuousConvMode = DISABLE;
  hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc2.Init.NbrOfConversion = ADC_REGULAR_CONVERSION_COUNT;
  hadc2.Init.DMAContinuousRequests = DISABLE;
  hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    return HAL_ERROR;
  }

  channel.Channel = ADC_CHANNEL_1;
  channel.Rank = ADC_REGULAR_FIRST_RANK;
  channel.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  return HAL_ADC_ConfigChannel(&hadc2, &channel);
}

/*! @brief ESP: Configura el registro común CCR en modo Dual Regular Simultaneous.
 *  @return HAL_OK si la configuración multimodo fue exitosa, o error HAL.
 * ENG: Configures the common CCR register in Dual Regular Simultaneous mode. Returns HAL_OK or an
 * error.
 */
static HAL_StatusTypeDef configure_dual_multimode(void)
{
  ADC_MultiModeTypeDef multimode;

  memset(&multimode, 0, sizeof(multimode));
  multimode.Mode = ADC_DUALMODE_REGSIMULT;
  multimode.DMAAccessMode = ADC_DMAACCESSMODE_2;
  multimode.TwoSamplingDelay = ADC_TWOSAMPLINGDELAY_5CYCLES;
  return HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode);
}

/*! @brief ESP: Configura TIM2 para generar pulsos TRGO a 10 kHz sin arrancarlo.
 * ENG: Configures TIM2 to generate TRGO pulses at 10 kHz, without starting it. */
static void configure_trigger_timer(void)
{
  __HAL_RCC_TIM2_CLK_ENABLE();
  TIM2->CR1 = 0U;
  TIM2->PSC = TIMER_PRESCALER_1MHZ;
  TIM2->ARR = TIM2_PERIOD_10KHZ;
  TIM2->CR2 = TIM_CR2_MMS_1;
  TIM2->EGR = TIM_EGR_UG;
  TIM2->SR = 0U;
}

/*! @brief ESP: Configura TIM5 como contador libre de 32 bits a 1 MHz y lo arranca.
 *
 *  No genera interrupciones ni salidas: sólo se lee su cuenta en cada mitad
 *  del DMA. Desborda cada 2^32 µs (71,6 min); block_timing resta módulo
 *  2^32. Sigue contando con el núcleo detenido por el depurador, así que
 *  una pausa también se mide como hueco.
 * ENG: Configures TIM5 as a free-running 32-bit counter at 1 MHz and starts it.
 * It generates no interrupts or outputs. It overflows every 2^32 µs (71.6 min); block_timing
 * subtracts modulo 2^32. It keeps counting with the core halted by the debugger, so a pause is also
 * measured as a gap.
 */
static void configure_timestamp_timer(void)
{
  __HAL_RCC_TIM5_CLK_ENABLE();
  TIM5->CR1 = 0U;
  TIM5->PSC = TIMER_PRESCALER_1MHZ;
  TIM5->ARR = TIM5_PERIOD_FREE_RUNNING;
  TIM5->EGR = TIM_EGR_UG;
  TIM5->SR = 0U;
  TIM5->CR1 = TIM_CR1_CEN;
}

/*! @brief ESP: Inicializa DMA2, ADC1 maestro, ADC2 esclavo, modo Dual y TIM2.
 *  @return HAL_OK si la configuración se completó correctamente, o HAL_ERROR.
 * ENG: Initializes DMA2, master ADC1, slave ADC2, Dual mode and TIM2. Returns HAL_OK or HAL_ERROR.
 */
HAL_StatusTypeDef adc_acquisition_init(void)
{
  __HAL_RCC_DMA2_CLK_ENABLE();
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, DMA2_STREAM0_IRQ_PRIORITY,
                       DMA2_STREAM0_IRQ_SUBPRIORITY);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

  if (configure_adc_master() != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (configure_adc_slave() != HAL_OK)
  {
    return HAL_ERROR;
  }
  if (configure_dual_multimode() != HAL_OK)
  {
    return HAL_ERROR;
  }

  block_timing_init(&block_timing, ADC_BLOCK_PERIOD_US,
                    ADC_BLOCK_GAP_TOLERANCE_US);
  configure_timestamp_timer();
  configure_trigger_timer();
  return HAL_OK;
}

/*! @brief ESP: Inicia ADC2 esclavo, el DMA multimodo en ADC1 y el disparo TIM2.
 *  @return Estado HAL resultante de la secuencia de arranque.
 * ENG: Starts slave ADC2, the multimode DMA on ADC1 and the TIM2 trigger. Returns the HAL status.
 */
HAL_StatusTypeDef adc_acquisition_start(void)
{
  HAL_StatusTypeDef status;

  status = HAL_ADC_Start(&hadc2);
  if (status != HAL_OK)
  {
    return status;
  }

  status = HAL_ADCEx_MultiModeStart_DMA(&hadc1, dma_buffer_words,
                                        ADC_ACQUISITION_DMA_WORD_LENGTH);
  if (status != HAL_OK)
  {
    (void)HAL_ADCEx_MultiModeStop_DMA(&hadc1);
    (void)HAL_ADC_Stop(&hadc2);
    return status;
  }

  TIM2->CR1 |= TIM_CR1_CEN;
  return HAL_OK;
}

/*! @brief ESP: Obtiene el bloque más antiguo listo para procesar en la cola.
 *  @param block Estructura de salida donde se publican los metadatos y puntero.
 *  @return true si había un bloque disponible, false en caso contrario.
 * ENG: Gets the oldest block of the queue that is ready to process. Returns true if there was one.
 */
bool adc_acquisition_take_block(AdcAcquisitionBlock *block)
{
  AdcOwnedBlock *oldest_ready;
  uint32_t index;
  uint32_t primask;

  if (block == NULL)
  {
    return false;
  }

  oldest_ready = NULL;
  primask = __get_PRIMASK();
  __disable_irq();
  for (index = 0U; index < ADC_ACQUISITION_BLOCK_QUEUE_DEPTH; index++)
  {
    if ((block_queue[index].state == ADC_BLOCK_READY) &&
        ((oldest_ready == NULL) ||
         ((int32_t)(block_queue[index].ready_order -
                    oldest_ready->ready_order) < 0)))
    {
      oldest_ready = &block_queue[index];
    }
  }
  if (oldest_ready != NULL)
  {
    oldest_ready->state = ADC_BLOCK_IN_USE;
    block->samples = oldest_ready->samples;
    block->samples_per_channel = ADC_ACQUISITION_SAMPLES_PER_CHANNEL;
    block->channel_count = ADC_ACQUISITION_CHANNEL_COUNT;
    block->sample_rate_hz = ADC_ACQUISITION_SAMPLE_RATE_HZ;
    block->timestamp_us = oldest_ready->timestamp_us;
    block->gap_before = oldest_ready->gap_before;
  }
  if (primask == 0U)
  {
    __enable_irq();
  }
  return oldest_ready != NULL;
}

/*! @brief ESP: Libera un bloque previamente tomado para su reutilización por DMA.
 *  @param block Bloque procesado a devolver a la cola.
 * ENG: Releases a block taken before, so that the DMA can reuse it.
 */
void adc_acquisition_release_block(const AdcAcquisitionBlock *block)
{
  uint32_t index;
  uint32_t primask;

  if ((block == NULL) || (block->samples == NULL))
  {
    return;
  }

  primask = __get_PRIMASK();
  __disable_irq();
  for (index = 0U; index < ADC_ACQUISITION_BLOCK_QUEUE_DEPTH; index++)
  {
    if ((block_queue[index].state == ADC_BLOCK_IN_USE) &&
        (block_queue[index].samples == block->samples))
    {
      block_queue[index].state = ADC_BLOCK_FREE;
      break;
    }
  }
  if (primask == 0U)
  {
    __enable_irq();
  }
}

/*! @brief ESP: Copia los contadores de la adquisición.
 *  @param counters Estructura de salida.
 * ENG: Copies the acquisition counters.
 */
void adc_acquisition_get_counters(AdcAcquisitionCounters *counters)
{
  uint32_t primask;

  if (counters == NULL)
  {
    return;
  }
  primask = __get_PRIMASK();
  __disable_irq();
  counters->blocks_published = blocks_published;
  counters->queue_overruns = queue_overruns;
  counters->adc_restarts = adc_restarts;
  counters->time_gaps = block_timing.time_gap_count;
  if (primask == 0U)
  {
    __enable_irq();
  }
}

/*! @brief ESP: Callback de media transferencia DMA del maestro ADC1.
 *  @param hadc Manejador ADC que originó la interrupción.
 * ENG: DMA half-transfer callback of master ADC1.
 */
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc == &hadc1)
  {
    publish_dma_half((const uint16_t *)&dma_buffer_words[0]);
  }
}

/*! @brief ESP: Callback de transferencia completa DMA del maestro ADC1.
 *  @param hadc Manejador ADC que originó la interrupción.
 * ENG: DMA transfer-complete callback of master ADC1.
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc == &hadc1)
  {
    publish_dma_half(
        (const uint16_t *)&dma_buffer_words[ADC_ACQUISITION_SAMPLES_PER_CHANNEL]);
  }
}

/*! @brief ESP: Callback de error ADC/DMA en modo Dual; registra discontinuidad y rearranca.
 *  @param hadc Manejador ADC que reportó el error.
 * ENG: ADC/DMA error callback in Dual mode; it registers the discontinuity and restarts.
 */
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
  if ((hadc == &hadc1) || (hadc == &hadc2))
  {
    adc_restarts++;
    /* ESP: El DMA vuelve a empezar por la primera mitad: lo convertido desde la
       última mitad publicada se pierde, y el próximo bloque sale marcado.
       ENG: The DMA starts again at the first half: the data converted since the last published half
       is lost, and the next block is marked. */
    block_timing_mark_gap(&block_timing);
    TIM2->CR1 &= ~TIM_CR1_CEN;
    (void)HAL_ADCEx_MultiModeStop_DMA(&hadc1);
    (void)HAL_ADC_Stop(&hadc2);
    __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_OVR);
    __HAL_ADC_CLEAR_FLAG(&hadc2, ADC_FLAG_OVR);
    (void)adc_acquisition_start();
  }
}
