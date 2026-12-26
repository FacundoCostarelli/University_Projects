/*! @file test_block_timing.c
 *  @brief Pruebas de host del timestamp y la detección de huecos de los
 *         bloques del ADC (issue #12).
 *
 *  Cada mitad de DMA llega con la lectura de un contador libre de 1 MHz
 *  (TIM5 en la placa). Sin hueco, el timestamp avanza exactamente un período
 *  de bloque, como antes; con hueco, salta lo medido y el bloque sale
 *  marcado.
 */
#include "block_timing.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define PERIOD_US     12800U
#define TOLERANCE_US  100U

/*! @brief Bloques contiguos: el timestamp avanza un período exacto, aunque
 *         la lectura del contador tenga unos microsegundos de latencia. */
static void check_contiguous_blocks(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 5000U;
  uint32_t index;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  assert(block_timing_on_half(&timing, capture, &gap) == 0U);
  assert(!gap);
  for (index = 1U; index < 100U; index++)
  {
    /* ±7 µs de latencia de la interrupción. */
    capture += PERIOD_US + (((index % 2U) == 0U) ? 7U : 0U) -
               (((index % 3U) == 0U) ? 7U : 0U);
    assert(block_timing_on_half(&timing, capture, &gap) ==
           index * PERIOD_US);
    assert(!gap);
  }
  assert(timing.time_gap_count == 0U);
}

/*! @brief TIM2 detenido 5,245 s, como en B8: el bloque siguiente sale
 *         marcado y el timestamp salta lo medido. */
static void check_stopped_trigger(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 0U;
  uint32_t timestamp;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  (void)block_timing_on_half(&timing, capture, &gap);
  capture += PERIOD_US;
  assert(block_timing_on_half(&timing, capture, &gap) == PERIOD_US);
  capture += PERIOD_US + 5245000U;
  timestamp = block_timing_on_half(&timing, capture, &gap);
  assert(gap);
  assert(timestamp == (2U * PERIOD_US) + 5245000U);
  assert(timing.time_gap_count == 1U);
  /* Y sigue contiguo desde ahí. */
  capture += PERIOD_US;
  assert(block_timing_on_half(&timing, capture, &gap) ==
         timestamp + PERIOD_US);
  assert(!gap);
}

/*! @brief Una demora de una muestra justo por encima de la tolerancia ya es
 *         hueco; una justo por debajo, no. */
static void check_tolerance_edges(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 0U;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  (void)block_timing_on_half(&timing, capture, &gap);
  capture += PERIOD_US + TOLERANCE_US;
  assert(block_timing_on_half(&timing, capture, &gap) == PERIOD_US);
  assert(!gap);
  capture += PERIOD_US + TOLERANCE_US + 1U;
  assert(block_timing_on_half(&timing, capture, &gap) ==
         PERIOD_US + (PERIOD_US + TOLERANCE_US + 1U));
  assert(gap);
  /* Dos mitades demasiado juntas también son un hueco: el contador no
     puede adelantarse a la adquisición si nada se perdió. */
  capture += PERIOD_US - TOLERANCE_US - 1U;
  (void)block_timing_on_half(&timing, capture, &gap);
  assert(gap);
  assert(timing.time_gap_count == 2U);
}

/*! @brief Descarte por cola llena: el bloque descartado consume su
 *         timestamp y el siguiente publicado sale marcado, aunque el
 *         contador no vea nada raro. */
static void check_queue_drop(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 0U;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  (void)block_timing_on_half(&timing, capture, &gap);
  capture += PERIOD_US;
  /* Esta mitad se descarta: la cola está llena. */
  assert(block_timing_on_half(&timing, capture, &gap) == PERIOD_US);
  block_timing_mark_gap(&timing);
  capture += PERIOD_US;
  assert(block_timing_on_half(&timing, capture, &gap) == 2U * PERIOD_US);
  assert(gap);
  capture += PERIOD_US;
  assert(block_timing_on_half(&timing, capture, &gap) == 3U * PERIOD_US);
  assert(!gap);
  assert(timing.time_gap_count == 0U);
}

/*! @brief Varios descartes seguidos: un solo bloque marcado, el primero que
 *         se publica, y los timestamps siguen la cuenta de mitades. */
static void check_consecutive_drops(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 0U;
  uint32_t drop;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  (void)block_timing_on_half(&timing, capture, &gap);
  for (drop = 0U; drop < 4U; drop++)
  {
    capture += PERIOD_US;
    (void)block_timing_on_half(&timing, capture, &gap);
    block_timing_mark_gap(&timing);
  }
  capture += PERIOD_US;
  assert(block_timing_on_half(&timing, capture, &gap) == 5U * PERIOD_US);
  assert(gap);
  capture += PERIOD_US;
  (void)block_timing_on_half(&timing, capture, &gap);
  assert(!gap);
}

/*! @brief Reinicio del ADC por error: el bloque siguiente sale marcado
 *         aunque el error haya caído justo después de una mitad y la demora
 *         quede dentro de la tolerancia; si la demora es mayor, el
 *         timestamp salta lo medido. */
static void check_adc_restart(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 0U;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  (void)block_timing_on_half(&timing, capture, &gap);
  block_timing_mark_gap(&timing);
  capture += PERIOD_US + 40U;
  assert(block_timing_on_half(&timing, capture, &gap) == PERIOD_US);
  assert(gap);
  block_timing_mark_gap(&timing);
  capture += PERIOD_US + 9000U;
  assert(block_timing_on_half(&timing, capture, &gap) ==
         (2U * PERIOD_US) + 9000U);
  assert(gap);
}

/*! @brief El contador de 32 bits desborda cada 71,6 min y el timestamp
 *         también: los dos se restan módulo 2^32. */
static void check_wraparound(void)
{
  BlockTiming timing;
  bool gap;
  uint32_t capture = 0xFFFFFFFFU - 3000U;
  uint32_t timestamp;
  uint32_t index;

  block_timing_init(&timing, PERIOD_US, TOLERANCE_US);
  timing.next_timestamp_us = 0xFFFFFFFFU - 20000U;
  timestamp = block_timing_on_half(&timing, capture, &gap);
  for (index = 0U; index < 4U; index++)
  {
    capture += PERIOD_US;
    assert(block_timing_on_half(&timing, capture, &gap) ==
           timestamp + ((index + 1U) * PERIOD_US));
    assert(!gap);
  }
  capture += PERIOD_US + 1000000U;
  assert(block_timing_on_half(&timing, capture, &gap) ==
         timestamp + (5U * PERIOD_US) + 1000000U);
  assert(gap);
}

int main(void)
{
  check_contiguous_blocks();
  check_stopped_trigger();
  check_tolerance_edges();
  check_queue_drop();
  check_consecutive_drops();
  check_adc_restart();
  check_wraparound();
  printf("test_block_timing: OK\n");
  return 0;
}
