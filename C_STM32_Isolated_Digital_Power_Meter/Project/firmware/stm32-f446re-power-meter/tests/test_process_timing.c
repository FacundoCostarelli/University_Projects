/*! @file test_process_timing.c
 *  @brief ESP: Pruebas de host de la estadística del tiempo de process_adc_block
 *         (issue #12, tiempo de la P3).
 * ENG: Host tests of the statistics of the process_adc_block time.
 */
#include "process_timing.h"

#include <assert.h>
#include <stdio.h>

/*! @brief ESP: Sin bloques no hay mínimo: queda en PROCESS_TIMING_NO_SAMPLE.
 * ENG: Without blocks there is no minimum: it stays at PROCESS_TIMING_NO_SAMPLE. */
static void check_empty(void)
{
  ProcessTiming timing;

  process_timing_init(&timing);
  assert(timing.block.count == 0U);
  assert(timing.block.min == PROCESS_TIMING_NO_SAMPLE);
  assert(timing.block.max == 0U);
  assert(timing.block.last == 0U);
  assert(timing.window.count == 0U);
  assert(timing.window.min == PROCESS_TIMING_NO_SAMPLE);
}

/*! @brief ESP: Los bloques que cierran ventana van aparte de los demás: son los
 *         que hacen las dos RFFT y publican la medición.
 * ENG: The window-closing blocks are kept apart: they do both RFFTs and publish the measurement. */
static void check_window_blocks_apart(void)
{
  ProcessTiming timing;

  process_timing_init(&timing);
  process_timing_record(&timing, 116719U, false);
  process_timing_record(&timing, 120000U, false);
  process_timing_record(&timing, 260960U, true);
  process_timing_record(&timing, 118000U, false);
  process_timing_record(&timing, 250000U, true);

  assert(timing.block.count == 3U);
  assert(timing.block.min == 116719U);
  assert(timing.block.max == 120000U);
  assert(timing.block.last == 118000U);
  assert(timing.window.count == 2U);
  assert(timing.window.min == 250000U);
  assert(timing.window.max == 260960U);
  assert(timing.window.last == 250000U);
}

/*! @brief ESP: La cuenta satura en lugar de dar la vuelta.
 * ENG: The count saturates instead of wrapping. */
static void check_count_saturates(void)
{
  ProcessTiming timing;

  process_timing_init(&timing);
  timing.block.count = 0xFFFFFFFFU;
  process_timing_record(&timing, 10U, false);
  assert(timing.block.count == 0xFFFFFFFFU);
  assert(timing.block.last == 10U);
}

int main(void)
{
  check_empty();
  check_window_blocks_apart();
  check_count_saturates();
  printf("test_process_timing: OK\n");
  return 0;
}
