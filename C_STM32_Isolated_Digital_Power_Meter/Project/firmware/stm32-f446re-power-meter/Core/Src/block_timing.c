/*! @file block_timing.c
 *  @brief ESP: Timestamp y detección de huecos de los bloques del ADC (issue #12).
 * ENG: Timestamp and gap detection of the ADC blocks.
 */
#include "block_timing.h"

#include <stddef.h>

void block_timing_init(BlockTiming *timing, uint32_t block_period_us,
                       uint32_t tolerance_us)
{
  if (timing == NULL)
  {
    return;
  }
  timing->block_period_us = block_period_us;
  timing->tolerance_us = tolerance_us;
  timing->next_timestamp_us = 0U;
  timing->last_capture_us = 0U;
  timing->started = false;
  timing->gap_pending = false;
  timing->time_gap_count = 0U;
}

/*! @brief ESP: Indica si el tiempo entre dos mitades se aparta del período en
 *         más de la tolerancia.
 * ENG: Tells whether the time between two halves deviates from the period more than the tolerance. */
static bool is_time_gap(const BlockTiming *timing, uint32_t elapsed_us)
{
  uint32_t deviation_us;

  deviation_us = (elapsed_us > timing->block_period_us)
                     ? (elapsed_us - timing->block_period_us)
                     : (timing->block_period_us - elapsed_us);
  return deviation_us > timing->tolerance_us;
}

uint32_t block_timing_on_half(BlockTiming *timing, uint32_t capture_us,
                              bool *gap_before)
{
  uint32_t elapsed_us;
  uint32_t timestamp_us;
  bool time_gap = false;

  if ((timing == NULL) || (gap_before == NULL))
  {
    return 0U;
  }
  timestamp_us = timing->next_timestamp_us;
  if (timing->started)
  {
    /* ESP: Resta módulo 2^32: vale a través del desborde del contador.
     * ENG: Subtraction modulo 2^32: valid through the counter overflow. */
    elapsed_us = capture_us - timing->last_capture_us;
    time_gap = is_time_gap(timing, elapsed_us);
    if (time_gap)
    {
      /* ESP: Desde la primera muestra del bloque anterior, que es la del
         timestamp previsto menos un período.
         ENG: From the first sample of the previous block, which is the expected timestamp minus one
         period. */
      timestamp_us = (timing->next_timestamp_us - timing->block_period_us) +
                     elapsed_us;
      timing->time_gap_count++;
    }
  }
  *gap_before = time_gap || timing->gap_pending;
  timing->gap_pending = false;
  timing->started = true;
  timing->last_capture_us = capture_us;
  timing->next_timestamp_us = timestamp_us + timing->block_period_us;
  return timestamp_us;
}

void block_timing_mark_gap(BlockTiming *timing)
{
  if (timing != NULL)
  {
    timing->gap_pending = true;
  }
}
