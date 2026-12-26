/*! @file adc_acquisition.h
 *  @brief ESP: Adquisición simultánea de dos canales mediante ADC1 + ADC2 y DMA.
 *
 *  Configura ADC1 (maestro, tensión en PA0) y ADC2 (esclavo, corriente en PA1)
 *  en modo Dual Regular Simultaneous disparados por TIM2_TRGO a 10 kHz, con
 *  transferencia circular de 32 bits por DMA2_Stream0 hacia una cola de
 *  bloques desacoplada del consumidor.
 *
 *  Cada bloque lleva el timestamp de su primera muestra y una marca de hueco
 *  (issue #12): la base de tiempo es TIM5, de 32 bits y libre a 1 MHz, que
 *  se lee en cada mitad del DMA (ver block_timing.h).
 *
 *  TIM2 y TIM5 se configuran por registros en adc_acquisition.c, fuera del
 *  .ioc, igual que el DMA del ADC. Así una regeneración de CubeMX no los
 *  pisa ni los duplica. No hay que habilitarlos en CubeMX: si el .ioc
 *  habilita cualquier timer, la compilación se detiene en
 *  adc_acquisition.c para que se revise que no sea uno de estos dos.
 * ENG: Simultaneous acquisition of two channels with ADC1 + ADC2 and DMA.
 * ADC1 (master, voltage on PA0) and ADC2 (slave, current on PA1) run in Dual Regular Simultaneous
 * mode, triggered by TIM2_TRGO at 10 kHz. DMA2_Stream0 moves 32-bit words in circular mode to a
 * queue of blocks decoupled from the consumer.
 * Each block carries the timestamp of its first sample and a gap mark; the time base is TIM5, 32
 * bits, free running at 1 MHz (see block_timing.h).
 * TIM2 and TIM5 are configured by registers in adc_acquisition.c, outside the .ioc, so CubeMX does
 * not overwrite them. Do not enable them in CubeMX: the build stops if the .ioc enables any timer.
 */
#ifndef POWERMETER_CORE_INC_ADC_ACQUISITION_H_
#define POWERMETER_CORE_INC_ADC_ACQUISITION_H_

#include "stm32f4xx_hal.h"

#include <stdbool.h>
#include <stdint.h>

#define ADC_ACQUISITION_SAMPLE_RATE_HZ       10000UL
#define ADC_ACQUISITION_CHANNEL_COUNT         2U
#define ADC_ACQUISITION_SAMPLES_PER_CHANNEL   128U
#define ADC_ACQUISITION_VALUES_PER_BLOCK      \
  (ADC_ACQUISITION_CHANNEL_COUNT * ADC_ACQUISITION_SAMPLES_PER_CHANNEL)
#define ADC_ACQUISITION_DMA_BUFFER_LENGTH    \
  (ADC_ACQUISITION_VALUES_PER_BLOCK * 2U)
#define ADC_ACQUISITION_DMA_WORD_LENGTH       \
  (ADC_ACQUISITION_SAMPLES_PER_CHANNEL * 2U)
#define ADC_ACQUISITION_BLOCK_QUEUE_DEPTH     3U

/*! @brief ESP: Canales lógicos intercalados dentro de cada bloque de muestras.
 * ENG: Logical channels interleaved inside each block of samples. */
typedef enum
{
  ADC_CHANNEL_VOLTAGE = 0,
  ADC_CHANNEL_CURRENT = 1
} AdcLogicalChannel;

/*! @brief ESP: Bloque de muestras intercaladas entregado al consumidor.
 *
 *  `gap_before` es true si entre este bloque y el anterior se perdieron
 *  muestras: un bloque descartado por cola llena, un reinicio del ADC o una
 *  interrupción del disparo que TIM5 midió. Con TIM2 detenido el corte cae
 *  dentro del propio bloque, en un lugar que no se conoce, así que el
 *  consumidor no tiene que mezclarlo con ninguno de los dos lados.
 * ENG: Block of interleaved samples delivered to the consumer.
 * `gap_before` is true if samples were lost between this block and the previous one (full queue,
 * ADC restart or trigger interruption measured by TIM5). If TIM2 stopped, the cut falls inside the
 * block itself, so the consumer must not mix it with either side.
 */
typedef struct
{
  const uint16_t *samples;
  uint16_t samples_per_channel;
  uint8_t channel_count;
  uint32_t sample_rate_hz;
  uint32_t timestamp_us;
  bool gap_before;
} AdcAcquisitionBlock;

/*! @brief ESP: Contadores de la adquisición desde el arranque.
 * ENG: Acquisition counters since start-up. */
typedef struct
{
  uint32_t blocks_published; /*!< ESP: bloques entregados a la cola | ENG: blocks delivered to the queue */
  uint32_t queue_overruns;   /*!< ESP: bloques descartados por cola llena | ENG: blocks discarded because the queue was full */
  uint32_t adc_restarts;     /*!< ESP: reinicios del ADC por error | ENG: ADC restarts caused by an error */
  uint32_t time_gaps;        /*!< ESP: huecos vistos por TIM5 | ENG: gaps seen by TIM5 */
} AdcAcquisitionCounters;

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern DMA_HandleTypeDef hdma_adc1;

/*! @brief ESP: Inicializa DMA2, ADC1 maestro, ADC2 esclavo, modo Dual y TIM2.
 *  @return HAL_OK si la configuración se completó correctamente, o HAL_ERROR.
 * ENG: Initializes DMA2, master ADC1, slave ADC2, Dual mode and TIM2. Returns HAL_OK or HAL_ERROR.
 */
HAL_StatusTypeDef adc_acquisition_init(void);

/*! @brief ESP: Inicia ADC2 esclavo, el DMA multimodo en ADC1 y el disparo TIM2.
 *  @return Estado HAL resultante de la secuencia de arranque.
 * ENG: Starts slave ADC2, the multimode DMA on ADC1 and the TIM2 trigger. Returns the HAL status.
 */
HAL_StatusTypeDef adc_acquisition_start(void);

/*! @brief ESP: Obtiene el bloque más antiguo listo para procesar en la cola.
 *  @param block Estructura de salida donde se publican los metadatos y puntero.
 *  @return true si había un bloque disponible, false en caso contrario.
 * ENG: Gets the oldest block of the queue that is ready to process.
 * block: output structure with metadata and pointer. Returns true if a block was available.
 */
bool adc_acquisition_take_block(AdcAcquisitionBlock *block);

/*! @brief ESP: Libera un bloque previamente tomado para su reutilización por DMA.
 *  @param block Bloque procesado a devolver a la cola.
 * ENG: Releases a block taken before, so that the DMA can reuse it.
 */
void adc_acquisition_release_block(const AdcAcquisitionBlock *block);

/*! @brief ESP: Copia los contadores de la adquisición.
 *  @param counters Estructura de salida.
 * ENG: Copies the acquisition counters.
 */
void adc_acquisition_get_counters(AdcAcquisitionCounters *counters);

#endif /* POWERMETER_CORE_INC_ADC_ACQUISITION_H_ */
