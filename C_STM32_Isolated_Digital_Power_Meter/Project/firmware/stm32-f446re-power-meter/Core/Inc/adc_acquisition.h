/*! @file adc_acquisition.h
 *  @brief Adquisición simultánea de dos canales mediante ADC1 + ADC2 y DMA.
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

/*! @brief Canales lógicos intercalados dentro de cada bloque de muestras. */
typedef enum
{
  ADC_CHANNEL_VOLTAGE = 0,
  ADC_CHANNEL_CURRENT = 1
} AdcLogicalChannel;

/*! @brief Bloque de muestras intercaladas entregado al consumidor.
 *
 *  `gap_before` es true si entre este bloque y el anterior se perdieron
 *  muestras: un bloque descartado por cola llena, un reinicio del ADC o una
 *  interrupción del disparo que TIM5 midió. Con TIM2 detenido el corte cae
 *  dentro del propio bloque, en un lugar que no se conoce, así que el
 *  consumidor no tiene que mezclarlo con ninguno de los dos lados.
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

/*! @brief Contadores de la adquisición desde el arranque. */
typedef struct
{
  uint32_t blocks_published; /*!< bloques entregados a la cola */
  uint32_t queue_overruns;   /*!< bloques descartados por cola llena */
  uint32_t adc_restarts;     /*!< reinicios del ADC por error */
  uint32_t time_gaps;        /*!< huecos vistos por TIM5 */
} AdcAcquisitionCounters;

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern DMA_HandleTypeDef hdma_adc1;

/*! @brief Inicializa DMA2, ADC1 maestro, ADC2 esclavo, modo Dual y TIM2.
 *  @return HAL_OK si la configuración se completó correctamente, o HAL_ERROR.
 */
HAL_StatusTypeDef adc_acquisition_init(void);

/*! @brief Inicia ADC2 esclavo, el DMA multimodo en ADC1 y el disparo TIM2.
 *  @return Estado HAL resultante de la secuencia de arranque.
 */
HAL_StatusTypeDef adc_acquisition_start(void);

/*! @brief Obtiene el bloque más antiguo listo para procesar en la cola.
 *  @param block Estructura de salida donde se publican los metadatos y puntero.
 *  @return true si había un bloque disponible, false en caso contrario.
 */
bool adc_acquisition_take_block(AdcAcquisitionBlock *block);

/*! @brief Libera un bloque previamente tomado para su reutilización por DMA.
 *  @param block Bloque procesado a devolver a la cola.
 */
void adc_acquisition_release_block(const AdcAcquisitionBlock *block);

/*! @brief Copia los contadores de la adquisición.
 *  @param counters Estructura de salida.
 */
void adc_acquisition_get_counters(AdcAcquisitionCounters *counters);

#endif /* POWERMETER_CORE_INC_ADC_ACQUISITION_H_ */
