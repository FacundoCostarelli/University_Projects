/*! @file measurement_window.c
 *  @brief ESP: Continuidad de las ventanas de medición (issue #12).
 * ENG: Continuity of the measurement windows.
 */
#include "measurement_window.h"

#include <stddef.h>

/*! @brief ESP: Muestras crudas anteriores al comienzo de una ventana que entran
 *         en su ventana de potencia: las del cebado, con el retardo activo,
 *         y ninguna sin él.
 * ENG: Raw samples before the start of a window that enter its power window: the priming ones with
 * the delay active, none without it. */
static uint32_t lookback_samples(const SignalProcessor *processor)
{
  return processor->delay_enabled ? FRACTIONAL_DELAY_PRIMING_SAMPLES : 0U;
}

/*! @brief ESP: Descarta lo acumulado para la ventana en curso: la próxima
 *         arranca en el próximo bloque que se procese.
 * ENG: Discards what was accumulated for the current window: the next one starts at the next
 * processed block. */
static void restart_window(MeasurementWindow *window,
                           const SignalProcessor *processor)
{
  uint32_t channel;

  window->seen_reset_count = processor->reset_count;
  window->started = false;
  for (channel = 0U; channel < SIGNAL_PROCESSOR_MAX_CHANNELS; channel++)
  {
    window->pending_clip[channel] = false;
    window->samples_since_clip[channel] = lookback_samples(processor);
  }
}

void measurement_window_init(MeasurementWindow *window,
                             const SignalProcessor *processor,
                             uint32_t sample_period_us)
{
  if ((window == NULL) || (processor == NULL))
  {
    return;
  }
  window->sample_period_us = sample_period_us;
  window->discontinuity_pending = false;
  window->start_timestamp_us = 0U;
  restart_window(window, processor);
}

/*! @brief ESP: Anota los recortes de un par de muestras en la ventana en curso
 *         y cuenta las muestras desde el último recorte de cada canal.
 * ENG: Records the clipping of a pair of samples in the current window and counts the samples since
 * the last clipping of each channel. */
static void track_sample(MeasurementWindow *window,
                         const SignalProcessor *processor,
                         const uint16_t *pair)
{
  uint32_t channel;
  uint32_t lookback = lookback_samples(processor);

  for (channel = 0U; channel < processor->channel_count; channel++)
  {
    if ((pair[channel] <= MEASUREMENT_WINDOW_CLIP_LOW_CODE) ||
        (pair[channel] >= MEASUREMENT_WINDOW_CLIP_HIGH_CODE))
    {
      window->pending_clip[channel] = true;
      window->samples_since_clip[channel] = 0U;
    }
    else if (window->samples_since_clip[channel] < lookback)
    {
      window->samples_since_clip[channel]++;
    }
  }
}

/*! @brief ESP: Cierra la ventana en curso en la muestra actual: le pasa sus
 *         recortes al resultado y arrastra a la siguiente los que caen
 *         dentro de su ventana de potencia.
 * ENG: Closes the current window at the present sample: passes its clipping to the result and
 * carries to the next one what falls inside its power window. */
static void close_clips(MeasurementWindow *window,
                        const SignalProcessor *processor,
                        MeasurementWindowResult *result)
{
  uint32_t channel;
  uint32_t lookback = lookback_samples(processor);

  for (channel = 0U; channel < SIGNAL_PROCESSOR_MAX_CHANNELS; channel++)
  {
    result->clipped[channel] = window->pending_clip[channel];
    window->pending_clip[channel] =
        window->samples_since_clip[channel] < lookback;
  }
}

/*! @brief ESP: Recorre las muestras del bloque asignando cada recorte a su
 *         ventana. completion_offset es la primera muestra de la ventana
 *         siguiente, o 0 si ninguna cerró.
 * ENG: Goes through the samples of the block assigning each clipping to its window.
 * completion_offset is the first sample of the next window, or 0 if none closed. */
static void assign_clips(MeasurementWindow *window,
                         const SignalProcessor *processor,
                         const MeasurementBlock *block,
                         uint32_t completion_offset,
                         MeasurementWindowResult *result)
{
  uint32_t index;

  for (index = 0U; index < block->samples_per_channel; index++)
  {
    if ((completion_offset != 0U) && (index == completion_offset))
    {
      close_clips(window, processor, result);
    }
    track_sample(window, processor,
                 &block->samples[index * processor->channel_count]);
  }
  if ((completion_offset != 0U) &&
      (completion_offset == block->samples_per_channel))
  {
    close_clips(window, processor, result);
  }
}

/*! @brief ESP: Reinicia el procesador en un bloque marcado con un hueco. El
 *         bloque no entra en ninguna ventana.
 * ENG: Resets the processor at a block marked with a gap. The block enters no window. */
static void handle_gap(MeasurementWindow *window, SignalProcessor *processor)
{
  signal_processor_reset(processor);
  restart_window(window, processor);
  window->discontinuity_pending = true;
}

/*! @brief ESP: Llena el resultado de una ventana cerrada y fecha la siguiente.
 * ENG: Fills the result of a closed window and dates the next one. */
static void finish_window(MeasurementWindow *window,
                          SignalProcessor *processor,
                          const MeasurementBlock *block,
                          uint32_t completion_offset,
                          MeasurementWindowResult *result)
{
  (void)signal_processor_take_results(processor, result->rms,
                                      SIGNAL_PROCESSOR_MAX_CHANNELS);
  result->timestamp_us = window->start_timestamp_us;
  result->discontinuity = window->discontinuity_pending;
  window->discontinuity_pending = false;
  window->start_timestamp_us =
      block->timestamp_us + (completion_offset * window->sample_period_us);
}

bool measurement_window_process(MeasurementWindow *window,
                                SignalProcessor *processor,
                                const MeasurementBlock *block,
                                MeasurementWindowResult *result)
{
  uint32_t completion_offset = 0U;
  bool completed;
  bool power_quality_ready;

  if ((window == NULL) || (processor == NULL) || (block == NULL) ||
      (block->samples == NULL) || (result == NULL))
  {
    return false;
  }
  if (block->gap_before)
  {
    handle_gap(window, processor);
    return false;
  }
  if (processor->reset_count != window->seen_reset_count)
  {
    restart_window(window, processor);
  }
  if (!window->started)
  {
    window->started = true;
    window->start_timestamp_us =
        block->timestamp_us +
        (lookback_samples(processor) * window->sample_period_us);
  }
  completed = signal_processor_process_interleaved(
      processor, block->samples, block->samples_per_channel,
      &completion_offset);
  power_quality_ready =
      signal_processor_take_power_quality(processor, &result->power_quality);
  assign_clips(window, processor, block, completed ? completion_offset : 0U,
               result);
  if (completed)
  {
    result->power_quality_ready = power_quality_ready;
    finish_window(window, processor, block, completion_offset, result);
  }
  return completed;
}
