/*! @file block_timing.h
 *  @brief Timestamp y detección de huecos de los bloques del ADC (issue #12).
 *
 *  Cada mitad del DMA del ADC llega con la lectura de un contador libre de
 *  1 MHz (TIM5 en la placa, ver adc_acquisition.c). Si la adquisición fue
 *  continua, el tiempo entre dos mitades es un período de bloque, 12,8 ms, y
 *  el timestamp avanza exactamente eso, como siempre: así no le entra al
 *  timestamp la latencia de la interrupción. Si se aparta del período en más
 *  de la tolerancia, la adquisición se interrumpió (`TIM2` detenido, una
 *  pausa del depurador o cualquier cosa que deje de disparar el ADC): el
 *  bloque sale marcado con un hueco antes y el timestamp salta lo medido.
 *
 *  Los huecos que el contador no puede ver —un bloque descartado por cola
 *  llena, que igual consume su lugar en el tiempo, o un reinicio del ADC que
 *  cae justo después de una mitad— se anuncian con block_timing_mark_gap(),
 *  y marcan el próximo bloque publicado.
 *
 *  El timestamp es el de la primera muestra del bloque, en microsegundos
 *  desde el primer bloque, módulo 2^32: la diferencia entre dos mitades es
 *  la diferencia entre sus primeras muestras, porque la interrupción llega
 *  siempre con la última.
 *
 *  No depende del HAL: se prueba en el host (tests/test_block_timing.c).
 */
#ifndef POWERMETER_CORE_INC_BLOCK_TIMING_H_
#define POWERMETER_CORE_INC_BLOCK_TIMING_H_

#include <stdbool.h>
#include <stdint.h>

/*! @brief Estado del timestamp de bloques. */
typedef struct
{
  uint32_t block_period_us;   /*!< período de un bloque continuo */
  uint32_t tolerance_us;      /*!< desvío máximo sin declarar un hueco */
  uint32_t next_timestamp_us; /*!< timestamp del próximo bloque continuo */
  uint32_t last_capture_us;   /*!< lectura del contador en la mitad anterior */
  bool started;               /*!< ya llegó la primera mitad */
  bool gap_pending;           /*!< hueco anunciado para el próximo bloque */
  uint32_t time_gap_count;    /*!< huecos vistos por el contador */
} BlockTiming;

/*! @brief Inicializa el estado: el primer bloque tendrá timestamp 0.
 *  @param timing Estado a inicializar.
 *  @param block_period_us Período de un bloque continuo, en µs.
 *  @param tolerance_us Desvío del período que todavía se acepta como
 *         continuo, en µs.
 */
void block_timing_init(BlockTiming *timing, uint32_t block_period_us,
                       uint32_t tolerance_us);

/*! @brief Registra una mitad del DMA y devuelve el timestamp de su bloque.
 *
 *  Se llama con cada mitad, se publique o se descarte el bloque: un bloque
 *  descartado igual ocupa su lugar en el tiempo.
 *  @param timing Estado del timestamp.
 *  @param capture_us Lectura del contador libre de 1 MHz en la interrupción.
 *  @param gap_before Recibe true si hay un hueco entre este bloque y el
 *         anterior, medido o anunciado.
 *  @return Timestamp de la primera muestra del bloque, en µs, módulo 2^32.
 */
uint32_t block_timing_on_half(BlockTiming *timing, uint32_t capture_us,
                              bool *gap_before);

/*! @brief Anuncia un hueco que el contador no puede medir: el próximo
 *         bloque se marca aunque llegue a tiempo.
 *  @param timing Estado del timestamp.
 */
void block_timing_mark_gap(BlockTiming *timing);

#endif /* POWERMETER_CORE_INC_BLOCK_TIMING_H_ */
