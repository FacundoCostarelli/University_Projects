/*! @file process_timing.c
 *  @brief ESP: Tiempo de process_adc_block en ciclos de CPU (issue #12).
 * ENG: Time of process_adc_block in CPU cycles.
 */
#include "process_timing.h"

#include <stddef.h>

#define PROCESS_TIMING_MAX_COUNT 0xFFFFFFFFUL

/*! @brief ESP: Deja una estadística vacía. | ENG: Clears one set of statistics. */
static void clear_stats(ProcessTimingStats *stats)
{
  stats->last = 0U;
  stats->min = PROCESS_TIMING_NO_SAMPLE;
  stats->max = 0U;
  stats->count = 0U;
}

void process_timing_init(ProcessTiming *timing)
{
  if (timing == NULL)
  {
    return;
  }
  clear_stats(&timing->block);
  clear_stats(&timing->window);
}

void process_timing_record(ProcessTiming *timing, uint32_t cycles,
                           bool closes_window)
{
  ProcessTimingStats *stats;

  if (timing == NULL)
  {
    return;
  }
  stats = closes_window ? &timing->window : &timing->block;
  stats->last = cycles;
  if (cycles < stats->min)
  {
    stats->min = cycles;
  }
  if (cycles > stats->max)
  {
    stats->max = cycles;
  }
  if (stats->count < PROCESS_TIMING_MAX_COUNT)
  {
    stats->count++;
  }
}
