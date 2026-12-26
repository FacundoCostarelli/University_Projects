/*! @file test_measurement_window.c
 *  @brief ESP: Pruebas de host de la continuidad de las ventanas de medición
 *         (issue #12), contra el procesador de señal real.
 *
 *  Criterio: ninguna ventana tiene muestras de los dos lados de un hueco, el
 *  timestamp de cada ventana es el de su primera muestra, y cada recorte se
 *  le asigna a la ventana que lo contiene. Con adquisición continua, sin
 *  huecos, las ventanas son bit a bit las del procesador usado directamente,
 *  como lo hacía main.c antes.
 * ENG: Host tests of the continuity of the measurement windows, against the real signal processor.
 * Criterion: no window has samples from both sides of a gap, the timestamp of each window is that
 * of its first sample, and each clipping is assigned to the window that contains it. With
 * continuous acquisition the windows are, bit by bit, those of the processor used directly.
 */
#include "measurement_window.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum
{
  BLOCK = 128,
  WINDOW = 2000,
  PRIMING = 62,
  MAX_WINDOWS = 64,
  MAX_BLOCKS = 600
};

#define SAMPLE_RATE_HZ   10000.0
#define SAMPLE_PERIOD_US 100U
#define BLOCK_PERIOD_US  (BLOCK * SAMPLE_PERIOD_US)
#define LINE_HZ          50.0
#define MID_CODE         2048.0
#define VOLTS_PER_CODE   (3.3 / 4095.0)
#define LOW_AMPLITUDE    500.0
#define HIGH_AMPLITUDE   1000.0
#define CLIP_CODE        4095U
#define NO_CLIP          0xFFFFFFFFU

/*! @brief ESP: Ventanas que salieron de una corrida. | ENG: Windows obtained in a run. */
typedef struct
{
  MeasurementWindowResult results[MAX_WINDOWS];
  uint32_t count;
} WindowLog;

static SignalProcessor processor;
static SignalProcessor reference;
static MeasurementWindow window;
static uint16_t block_samples[BLOCK * 2U];

/*! @brief ESP: Inicializa un procesador de dos canales como el de main.c, con el
 *         retardo activo (cero microsegundos, con su cebado) o en bypass.
 * ENG: Initializes a two-channel processor like that of main.c, with the delay active (zero
 * microseconds, with its priming) or in bypass. */
static void init_processor(SignalProcessor *target, bool delay)
{
  SignalChannelConfig configs[2];

  configs[0].sample_rate_hz = (float)SAMPLE_RATE_HZ;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = WINDOW;
  configs[0].calibration.gain = 1.0f;
  configs[0].calibration.offset = -1.65f;
  configs[1] = configs[0];
  assert(signal_processor_init(target, configs, 2U));
  assert(signal_processor_set_current_delay_us(target, 0.0f, delay));
}

/*! @brief ESP: Llena un bloque con una senoidal de 50 Hz desde la muestra first,
 *         y un recorte en la muestra absoluta clip_at del canal pedido.
 * ENG: Fills a block with a 50 Hz sine from sample first, and a clipping at absolute sample clip_at
 * of the requested channel. */
static void fill_block(uint32_t first, double amplitude, uint32_t clip_at,
                       uint32_t clip_channel)
{
  uint32_t index;

  for (index = 0U; index < BLOCK; index++)
  {
    double t = (double)(first + index) / SAMPLE_RATE_HZ;
    double code = MID_CODE + amplitude * sin(2.0 * 3.14159265358979 *
                                             LINE_HZ * t);
    block_samples[2U * index] = (uint16_t)lround(code);
    block_samples[(2U * index) + 1U] = (uint16_t)lround(0.5 * code + 1024.0);
    if ((first + index) == clip_at)
    {
      block_samples[(2U * index) + clip_channel] = CLIP_CODE;
    }
  }
}

/*! @brief ESP: Pasa un bloque por la ventana de medición y anota lo que cierre.
 * ENG: Passes a block through the measurement window and records what closes. */
static void feed(WindowLog *log, uint32_t timestamp_us, bool gap_before)
{
  MeasurementBlock block;
  MeasurementWindowResult result;

  block.samples = block_samples;
  block.samples_per_channel = BLOCK;
  block.timestamp_us = timestamp_us;
  block.gap_before = gap_before;
  if (measurement_window_process(&window, &processor, &block, &result))
  {
    assert(log->count < MAX_WINDOWS);
    log->results[log->count++] = result;
  }
}

/*! @brief ESP: Corre bloques continuos con un recorte, con o sin retardo.
 * ENG: Runs continuous blocks with one clipping, with or without delay. */
static void run_continuous(WindowLog *log, bool delay, uint32_t blocks,
                           uint32_t clip_at, uint32_t clip_channel)
{
  uint32_t index;

  memset(log, 0, sizeof(*log));
  init_processor(&processor, delay);
  measurement_window_init(&window, &processor, SAMPLE_PERIOD_US);
  for (index = 0U; index < blocks; index++)
  {
    fill_block(index * BLOCK, LOW_AMPLITUDE, clip_at, clip_channel);
    feed(log, index * BLOCK_PERIOD_US, false);
  }
}

/*! @brief ESP: RMS de alterna de la tensión que da una amplitud, en volts.
 * ENG: AC RMS of the voltage given by an amplitude, in volts. */
static double expected_ac_rms(double amplitude)
{
  return amplitude * VOLTS_PER_CODE / sqrt(2.0);
}

/*! @brief ESP: Indica si una ventana es entera de una amplitud.
 * ENG: Tells whether a whole window has a single amplitude. */
static bool window_is_pure(const MeasurementWindowResult *result,
                           double amplitude)
{
  double expected = expected_ac_rms(amplitude);

  return fabs((double)result->rms[0].ac_rms_volts - expected) <
         (0.002 * expected);
}

/*! @brief ESP: Sin huecos, las ventanas son bit a bit las del procesador usado
 *         directamente, y cada una lleva el timestamp de su primera muestra:
 *         la que sigue a la última de la anterior, o la primera después del
 *         cebado del retardo.
 * ENG: Without gaps the windows are bit by bit those of the processor used directly, and each one
 * has the timestamp of its first sample. */
static void check_continuous_matches_direct_processing(void)
{
  static WindowLog log;
  SignalPowerQualityResult quality;
  AdcRmsResult rms[2];
  uint32_t offset;
  uint32_t index;
  uint32_t windows;
  uint32_t priming;
  int mode;

  for (mode = 0; mode < 2; mode++)
  {
    priming = (mode == 1) ? PRIMING : 0U;
    run_continuous(&log, mode == 1, 300U, NO_CLIP, 0U);
    init_processor(&reference, mode == 1);
    windows = 0U;
    for (index = 0U; index < 300U; index++)
    {
      fill_block(index * BLOCK, LOW_AMPLITUDE, NO_CLIP, 0U);
      if (signal_processor_process_interleaved(&reference, block_samples,
                                               BLOCK, &offset) &&
          signal_processor_take_results(&reference, rms, 2U))
      {
        assert(signal_processor_take_power_quality(&reference, &quality));
        assert(windows < log.count);
        assert(memcmp(&rms[0], &log.results[windows].rms[0],
                      sizeof(rms[0])) == 0);
        assert(memcmp(&rms[1], &log.results[windows].rms[1],
                      sizeof(rms[1])) == 0);
        assert(log.results[windows].power_quality_ready);
        assert(memcmp(&quality, &log.results[windows].power_quality,
                      sizeof(quality)) == 0);
        windows++;
      }
    }
    assert(windows == log.count);
    assert(windows == ((300U * BLOCK) - priming) / WINDOW);
    for (index = 0U; index < log.count; index++)
    {
      assert(log.results[index].timestamp_us ==
             (priming + (index * WINDOW)) * SAMPLE_PERIOD_US);
      assert(!log.results[index].discontinuity);
      assert(!log.results[index].clipped[0]);
      assert(!log.results[index].clipped[1]);
    }
  }
}

/*! @brief ESP: Ventanas con el recorte del canal pedido, como máscara de bits
 *         (bit k = ventana k).
 * ENG: Windows with clipping of the requested channel, as a bit mask (bit k = window k). */
static uint32_t clipped_windows(const WindowLog *log, uint32_t channel)
{
  uint32_t mask = 0U;
  uint32_t index;

  for (index = 0U; index < log->count; index++)
  {
    if (log->results[index].clipped[channel])
    {
      mask |= 1UL << index;
    }
  }
  return mask;
}

/*! @brief ESP: Recortes en la última muestra de una ventana, en la primera de la
 *         siguiente y en la segunda (H03). Sin retardo la frontera está en
 *         la muestra 2000, que cae a mitad del bloque 15 (en su muestra 80):
 *         antes, el recorte de la muestra 2001 se le asignaba a la ventana
 *         que cerraba en ese bloque y la siguiente lo perdía.
 * ENG: Clipping at the last sample of a window, and at the first and second of the next one.
 * Without delay the limit is at sample 2000, in the middle of block 15. */
static void check_clip_boundaries_without_delay(void)
{
  static WindowLog log;
  uint32_t channel;

  for (channel = 0U; channel < 2U; channel++)
  {
    run_continuous(&log, false, 50U, 1999U, channel);
    assert(clipped_windows(&log, channel) == 0x1U);
    assert(clipped_windows(&log, 1U - channel) == 0U);
    run_continuous(&log, false, 50U, 2000U, channel);
    assert(clipped_windows(&log, channel) == 0x2U);
    run_continuous(&log, false, 50U, 2001U, channel);
    assert(clipped_windows(&log, channel) == 0x2U);
    run_continuous(&log, false, 50U, 10U, channel);
    assert(clipped_windows(&log, channel) == 0x1U);
  }
}

/*! @brief ESP: Con el retardo activo la primera ventana arranca después del
 *         cebado, en la muestra 62, y la frontera queda en la 2062. La
 *         ventana de potencia usa las 62 muestras crudas anteriores a su
 *         comienzo: un recorte en las últimas 62 muestras de una ventana
 *         entra también en la siguiente, y uno en el cebado, en la
 *         primera.
 * ENG: With the delay active the first window starts after the priming, at sample 62, and the limit
 * is at 2062. Clipping in the last 62 samples of a window also enters the next one, and clipping in
 * the priming enters the first one. */
static void check_clip_boundaries_with_delay(void)
{
  static WindowLog log;
  uint32_t boundary = PRIMING + WINDOW;

  run_continuous(&log, true, 50U, 10U, 0U);
  assert(clipped_windows(&log, 0U) == 0x1U);
  run_continuous(&log, true, 50U, boundary - PRIMING - 1U, 0U);
  assert(clipped_windows(&log, 0U) == 0x1U);
  run_continuous(&log, true, 50U, boundary - PRIMING, 0U);
  assert(clipped_windows(&log, 0U) == 0x3U);
  run_continuous(&log, true, 50U, boundary - 1U, 1U);
  assert(clipped_windows(&log, 1U) == 0x3U);
  run_continuous(&log, true, 50U, boundary, 1U);
  assert(clipped_windows(&log, 1U) == 0x2U);
  run_continuous(&log, true, 50U, boundary + 1U, 0U);
  assert(clipped_windows(&log, 0U) == 0x2U);
}

/*! @brief ESP: Un hueco con bloques en cola: los bloques encolados antes del
 *         descarte son de antes del hueco y se procesan con la ventana en
 *         curso; el bloque marcado no entra en ninguna; la ventana en curso
 *         se descarta y la siguiente arranca en el bloque que sigue al
 *         marcado, con ADC_DISCONTINUITY y el timestamp de su primera
 *         muestra. Antes la amplitud cambia, así que una ventana mezclada
 *         no daría ninguna de las dos.
 * ENG: A gap with queued blocks: the blocks queued before the discard are processed with the
 * current window; the marked block enters none; the current window is discarded and the next one
 * starts at the following block, with ADC_DISCONTINUITY and the timestamp of its first sample. The
 * amplitude changes, so a mixed window would give neither value. */
static void run_gap(WindowLog *log, bool delay, uint32_t gap_block,
                    uint32_t gap_blocks, uint32_t timestamp_base)
{
  uint32_t index;
  uint32_t timestamp = timestamp_base;
  double amplitude;

  memset(log, 0, sizeof(*log));
  init_processor(&processor, delay);
  measurement_window_init(&window, &processor, SAMPLE_PERIOD_US);
  for (index = 0U; index < 200U; index++)
  {
    amplitude = (index < gap_block) ? LOW_AMPLITUDE : HIGH_AMPLITUDE;
    fill_block(index * BLOCK, amplitude, NO_CLIP, 0U);
    if ((index >= gap_block) && (index < (gap_block + gap_blocks)))
    {
      /* ESP: Un bloque descartado: el marcado llega un período más tarde.
       * ENG: One discarded block: the marked one arrives one period later. */
      timestamp += BLOCK_PERIOD_US;
      feed(log, timestamp, true);
    }
    else
    {
      feed(log, timestamp, false);
    }
    timestamp += BLOCK_PERIOD_US;
  }
}

/*! @brief ESP: Revisa una corrida con hueco: ventanas puras, una sola con
 *         ADC_DISCONTINUITY y su timestamp.
 * ENG: Checks a run with a gap: pure windows, only one with ADC_DISCONTINUITY, and its timestamp. */
static void check_gap_run(const WindowLog *log, bool delay,
                          uint32_t gap_block, uint32_t gap_blocks,
                          uint32_t timestamp_base)
{
  uint32_t priming = delay ? PRIMING : 0U;
  uint32_t before = ((gap_block * BLOCK) - priming) / WINDOW;
  uint32_t first_after_block = gap_block + gap_blocks;
  uint32_t index;

  for (index = 0U; index < log->count; index++)
  {
    if (index < before)
    {
      assert(window_is_pure(&log->results[index], LOW_AMPLITUDE));
      assert(!log->results[index].discontinuity);
    }
    else
    {
      assert(window_is_pure(&log->results[index], HIGH_AMPLITUDE));
      assert(log->results[index].discontinuity == (index == before));
    }
  }
  assert(log->count ==
         before + ((((200U - first_after_block) * BLOCK) - priming) /
                   WINDOW));
  /* ESP: Primera muestra de la primera ventana después del hueco: el bloque
     que sigue a los marcados, cada uno un período más tarde por el
     descartado, más el cebado.
     ENG: First sample of the first window after the gap: the block after the marked ones, each one
     period later because of the discarded one, plus the priming. */
  assert(log->results[before].timestamp_us ==
         timestamp_base + ((first_after_block + gap_blocks) *
                           BLOCK_PERIOD_US) +
             (priming * SAMPLE_PERIOD_US));
}

static void check_gap_with_queued_blocks(void)
{
  static WindowLog log;
  int mode;

  for (mode = 0; mode < 2; mode++)
  {
    /* ESP: El hueco cae a mitad de la tercera ventana (bloque 40).
     * ENG: The gap falls in the middle of the third window (block 40). */
    run_gap(&log, mode == 1, 40U, 1U, 0U);
    check_gap_run(&log, mode == 1, 40U, 1U, 0U);
  }
}

/*! @brief ESP: Varios descartes seguidos: una sola ventana con la bandera.
 * ENG: Several discards in a row: only one window with the flag. */
static void check_consecutive_gaps(void)
{
  static WindowLog log;
  int mode;

  for (mode = 0; mode < 2; mode++)
  {
    run_gap(&log, mode == 1, 40U, 3U, 0U);
    check_gap_run(&log, mode == 1, 40U, 3U, 0U);
  }
}

/*! @brief ESP: El timestamp desborda a mitad de la corrida, con un hueco
 *         después: las ventanas siguen fechadas módulo 2^32.
 * ENG: The timestamp overflows in the middle of the run, with a gap later: the windows are still
 * dated modulo 2^32. */
static void check_timestamp_wraparound(void)
{
  static WindowLog log;
  uint32_t base = 0xFFFFFFFFU - (30U * BLOCK_PERIOD_US);
  uint32_t index;

  run_gap(&log, true, 60U, 1U, base);
  check_gap_run(&log, true, 60U, 1U, base);
  for (index = 1U; index < 3U; index++)
  {
    assert((uint32_t)(log.results[index].timestamp_us -
                      log.results[index - 1U].timestamp_us) ==
           WINDOW * SAMPLE_PERIOD_US);
  }
}

/*! @brief ESP: Cambio de rango a mitad de ventana: main.c recarga la calibración
 *         entre dos bloques, lo que reinicia el procesador. La ventana nueva
 *         arranca en el bloque siguiente, sin ADC_DISCONTINUITY y sin el
 *         recorte de la ventana abortada.
 * ENG: Range change in the middle of a window: main.c reloads the calibration between two blocks,
 * which resets the processor. The new window starts at the next block, without ADC_DISCONTINUITY
 * and without the clipping of the aborted one. */
static void check_range_change(void)
{
  static WindowLog log;
  Calibration calibration = {2.0f, -3.3f};
  uint32_t index;
  int mode;

  for (mode = 0; mode < 2; mode++)
  {
    memset(&log, 0, sizeof(log));
    init_processor(&processor, mode == 1);
    measurement_window_init(&window, &processor, SAMPLE_PERIOD_US);
    for (index = 0U; index < 100U; index++)
    {
      if (index == 40U)
      {
        assert(signal_processor_set_channel_calibration(&processor, 0U,
                                                        &calibration));
      }
      fill_block(index * BLOCK, LOW_AMPLITUDE, 38U * BLOCK, 0U);
      feed(&log, index * BLOCK_PERIOD_US, false);
    }
    /* ESP: Dos ventanas antes (hasta la muestra 4000 o 4062); la del recorte,
       en la muestra 4864, se aborta.
       ENG: Two windows before (up to sample 4000 or 4062); the one with the clipping, at sample
       4864, is aborted. */
    assert(log.count == 2U + ((60U * BLOCK) - (mode == 1 ? PRIMING : 0U)) /
                                 WINDOW);
    assert(log.results[2].timestamp_us ==
           (40U * BLOCK_PERIOD_US) +
               ((mode == 1 ? PRIMING : 0U) * SAMPLE_PERIOD_US));
    for (index = 0U; index < log.count; index++)
    {
      assert(!log.results[index].discontinuity);
      assert(!log.results[index].clipped[0]);
    }
  }
}

int main(void)
{
  check_continuous_matches_direct_processing();
  check_clip_boundaries_without_delay();
  check_clip_boundaries_with_delay();
  check_gap_with_queued_blocks();
  check_consecutive_gaps();
  check_timestamp_wraparound();
  check_range_change();
  printf("test_measurement_window: OK\n");
  return 0;
}
