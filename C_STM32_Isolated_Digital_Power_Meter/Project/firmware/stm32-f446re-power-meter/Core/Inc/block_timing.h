/*! @file block_timing.h
 *  @brief ESP: Timestamp y detección de huecos de los bloques del ADC (issue #12).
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
 * ENG: Timestamp and gap detection of the ADC blocks.
 * Each DMA half arrives with the reading of a free-running 1 MHz counter (TIM5). If the acquisition
 * was continuous, the time between two halves is one block period, 12.8 ms, and the timestamp
 * advances exactly that, without the interrupt latency. If it deviates more than the tolerance, the
 * acquisition was interrupted: the block is marked with a gap and the timestamp jumps by the
 * measured time.
 * Gaps that the counter cannot see (block discarded by a full queue, ADC restart just after a half)
 * are announced with block_timing_mark_gap() and mark the next published block.
 * The timestamp is that of the first sample of the block, in microseconds from the first block,
 * modulo 2^32.
 * It does not depend on the HAL: it is tested on the host (tests/test_block_timing.c).
 */
#ifndef POWERMETER_CORE_INC_BLOCK_TIMING_H_
#define POWERMETER_CORE_INC_BLOCK_TIMING_H_

#include <stdbool.h>
#include <stdint.h>

/*! @brief ESP: Estado del timestamp de bloques. | ENG: State of the block timestamp. */
typedef struct
{
  uint32_t block_period_us;   /*!< ESP: período de un bloque continuo | ENG: period of a continuous block */
  uint32_t tolerance_us;      /*!< ESP: desvío máximo sin declarar un hueco | ENG: maximum deviation without declaring a gap */
  uint32_t next_timestamp_us; /*!< ESP: timestamp del próximo bloque continuo | ENG: timestamp of the next continuous block */
  uint32_t last_capture_us;   /*!< ESP: lectura del contador en la mitad anterior | ENG: counter reading at the previous half */
  bool started;               /*!< ESP: ya llegó la primera mitad | ENG: the first half has already arrived */
  bool gap_pending;           /*!< ESP: hueco anunciado para el próximo bloque | ENG: gap announced for the next block */
  uint32_t time_gap_count;    /*!< ESP: huecos vistos por el contador | ENG: gaps seen by the counter */
} BlockTiming;

/*! @brief ESP: Inicializa el estado: el primer bloque tendrá timestamp 0.
 *  @param timing Estado a inicializar.
 *  @param block_period_us Período de un bloque continuo, en µs.
 *  @param tolerance_us Desvío del período que todavía se acepta como
 *         continuo, en µs.
 * ENG: Initializes the state: the first block will have timestamp 0.
 * block_period_us: period of a continuous block, in µs. tolerance_us: deviation still accepted as
 * continuous, in µs.
 */
void block_timing_init(BlockTiming *timing, uint32_t block_period_us,
                       uint32_t tolerance_us);

/*! @brief ESP: Registra una mitad del DMA y devuelve el timestamp de su bloque.
 *
 *  Se llama con cada mitad, se publique o se descarte el bloque: un bloque
 *  descartado igual ocupa su lugar en el tiempo.
 *  @param timing Estado del timestamp.
 *  @param capture_us Lectura del contador libre de 1 MHz en la interrupción.
 *  @param gap_before Recibe true si hay un hueco entre este bloque y el
 *         anterior, medido o anunciado.
 *  @return Timestamp de la primera muestra del bloque, en µs, módulo 2^32.
 * ENG: Registers a DMA half and returns the timestamp of its block (first sample, µs, modulo 2^32).
 * Call it with every half, even if the block is discarded: it still takes its place in time.
 * capture_us: reading of the 1 MHz counter in the interrupt. gap_before: true if there is a gap,
 * measured or announced, before this block.
 */
uint32_t block_timing_on_half(BlockTiming *timing, uint32_t capture_us,
                              bool *gap_before);

/*! @brief ESP: Anuncia un hueco que el contador no puede medir: el próximo
 *         bloque se marca aunque llegue a tiempo.
 *  @param timing Estado del timestamp.
 * ENG: Announces a gap that the counter cannot measure: the next block is marked even if it arrives
 * on time.
 */
void block_timing_mark_gap(BlockTiming *timing);

#endif /* POWERMETER_CORE_INC_BLOCK_TIMING_H_ */
