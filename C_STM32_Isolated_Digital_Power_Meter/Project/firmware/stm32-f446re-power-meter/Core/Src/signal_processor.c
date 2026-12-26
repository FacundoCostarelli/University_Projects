#include "signal_processor.h"

#include "arm_math.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define SIGNAL_FUNDAMENTAL_MIN_HZ 30.0f
#define SIGNAL_FUNDAMENTAL_MAX_HZ 100.0f
/* ESP: Tolerancia de estimación en las fronteras de 30 y 100 Hz (H09).
 * ENG: Estimation tolerance at the 30 and 100 Hz limits. */
#define SIGNAL_FUNDAMENTAL_TOLERANCE_HZ 0.05f
/* ESP: Radio de integración espectral por armónico (bins a cada lado del
 * centro). 2 bins: elegido por barrido (error THD máx. 9e-5 contra 9e-4 con
 * radio 1) y sin solapamiento, pues con f1 >= 30 Hz los centros distan >= 6
 * bins y cada ventana ocupa 5. Redefinible en compilación para el barrido.
 * ENG: Spectral integration radius per harmonic (bins on each side of the centre). 2 bins: chosen
 * by a sweep (maximum THD error 9e-5 against 9e-4 with radius 1) and without overlap, because with
 * f1 >= 30 Hz the centres are >= 6 bins apart. It can be redefined at compile time. */
#ifndef SIGNAL_HARMONIC_BIN_RADIUS
#define SIGNAL_HARMONIC_BIN_RADIUS 2U
#endif
/* ESP: Umbrales relativos al fondo de escala con histéresis (issue #41):
 * 2 % (2,5 % al reactivar) para f, FC, FP1, Q1 y D; 10 % (12,5 % al
 * reactivar) para THD y barras (~0,93 A / 0,75 A en escala 100A_1V sin RC).
 * ENG: Thresholds relative to full scale with hysteresis: 2 % (2.5 % to reactivate) for f, CF, PF1,
 * Q1 and D; 10 % (12.5 % to reactivate) for THD and bars. */
#define SIGNAL_FUNDAMENTAL_MIN_FS_RATIO 0.02f
#define SIGNAL_THD_MIN_FS_RATIO 0.10f
#define SIGNAL_THRESHOLD_HYSTERESIS_FACTOR 1.25f
#define SIGNAL_HALF_SCALE_RATIO 0.5f
#define SIGNAL_PROCESSOR_SQRT2 1.41421356237309504880f
#define SIGNAL_VOLTAGE_CHANNEL 0U
#define SIGNAL_CURRENT_CHANNEL 1U
#define SIGNAL_PROCESSOR_PI 3.14159265358979323846f
/* ESP: Pasabajos Butterworth de 2.º orden para cruces por cero de f (issue #41).
 * En la primera ventana tras init/reset se omiten los primeros 10 ms
 * (100 muestras a 10 kS/s) para evitar el transitorio inicial del filtro;
 * desde la segunda ventana corre continuo sobre las 2000 muestras.
 * ENG: 2nd order Butterworth low-pass filter for the zero crossings of f. In the first window after
 * init/reset the first 10 ms (100 samples) are skipped because of the filter transient; from the
 * second window it runs continuously over the 2000 samples. */
#define SIGNAL_FREQ_LPF_CUTOFF_HZ 150.0f
#define SIGNAL_FREQ_LPF_SETTLE_SAMPLES 100U
#define SIGNAL_FREQ_LPF_MIN_SKIP_WINDOW 400U
#define SIGNAL_FREQ_LPF_NYQUIST_FACTOR 2.0f
#define SIGNAL_PROCESSOR_FFT_SIZE 2048U
#define SIGNAL_PROCESSOR_FFT_HALF_SIZE (SIGNAL_PROCESSOR_FFT_SIZE / 2U)
#define SIGNAL_MICROSECONDS_PER_SECOND 1.0e6f

static arm_rfft_fast_instance_f32 harmonic_rfft;
static float harmonic_hann_window[ADC_RMS_MAX_WINDOW_SIZE];
static float harmonic_fft_input[SIGNAL_PROCESSOR_FFT_SIZE];
static float harmonic_fft_output[SIGNAL_PROCESSOR_FFT_SIZE];
static uint32_t harmonic_hann_size;

static void initialize_hann_window(uint32_t sample_count)
{
  uint32_t index;
  float window_cosine = 1.0f;
  float window_sine = 0.0f;
  float window_step;
  float step_cosine;
  float step_sine;

  harmonic_hann_size = 0U;
  if ((sample_count < 2U) || (sample_count > ADC_RMS_MAX_WINDOW_SIZE))
  {
    return;
  }
  window_step = (2.0f * SIGNAL_PROCESSOR_PI) /
                (float)(sample_count - 1U);
  step_cosine = cosf(window_step);
  step_sine = sinf(window_step);

  for (index = 0U; index < sample_count; index++)
  {
    float next_cosine;
    harmonic_hann_window[index] = 0.5f * (1.0f - window_cosine);
    next_cosine = (window_cosine * step_cosine) -
                  (window_sine * step_sine);
    window_sine = (window_sine * step_cosine) +
                  (window_cosine * step_sine);
    window_cosine = next_cosine;
  }
  harmonic_hann_size = sample_count;
}

static bool calculate_harmonics_rfft(const float *signal,
                                     uint32_t sample_count,
                                     float sample_rate_hz,
                                     float fundamental_hz,
                                     float minimum_fundamental,
                                     float *harmonics,
                                     uint32_t *harmonic_count)
{
  uint32_t harmonic;
  uint32_t index;
  float window_sum = 0.5f * (float)(sample_count - 1U);

  *harmonic_count = 0U;
  if ((sample_count < 2U) || (sample_count > SIGNAL_PROCESSOR_FFT_SIZE) ||
      (sample_count != harmonic_hann_size) ||
      !isfinite(fundamental_hz) || (fundamental_hz <= 0.0f))
  {
    return false;
  }
  arm_mult_f32(signal, harmonic_hann_window, harmonic_fft_input,
               sample_count);
  index = sample_count;
  for (; index < SIGNAL_PROCESSOR_FFT_SIZE; index++)
  {
    harmonic_fft_input[index] = 0.0f;
  }

  arm_rfft_fast_f32(&harmonic_rfft, harmonic_fft_input,
                    harmonic_fft_output, 0U);

  for (harmonic = 1U;
       (harmonic <= HARMONICS_MAX_COUNT) &&
       (((float)harmonic * fundamental_hz) < (sample_rate_hz * 0.5f));
       harmonic++)
  {
    float target_bin = ((float)harmonic * fundamental_hz) *
                       (float)SIGNAL_PROCESSOR_FFT_SIZE / sample_rate_hz;
    uint32_t center_bin = (uint32_t)(target_bin + 0.5f);
    uint32_t first_bin = (center_bin > (SIGNAL_HARMONIC_BIN_RADIUS + 1U))
                             ? center_bin - SIGNAL_HARMONIC_BIN_RADIUS
                             : 1U;
    uint32_t last_bin = center_bin + SIGNAL_HARMONIC_BIN_RADIUS;
    float spectral_energy = 0.0f;

    if (last_bin >= SIGNAL_PROCESSOR_FFT_HALF_SIZE)
    {
      last_bin = SIGNAL_PROCESSOR_FFT_HALF_SIZE - 1U;
    }
    for (index = first_bin; index <= last_bin; index++)
    {
      float real = harmonic_fft_output[2U * index];
      float imaginary = harmonic_fft_output[(2U * index) + 1U];
      spectral_energy += (real * real) + (imaginary * imaginary);
    }
    harmonics[harmonic - 1U] =
        (2.0f / window_sum) * sqrtf(spectral_energy);
    *harmonic_count = harmonic;
  }

  return (*harmonic_count >= 2U) &&
         isfinite(harmonics[0]) &&
         (fabsf(harmonics[0]) >= minimum_fundamental);
}

/*! @brief ESP: Amplitud pico del fondo de escala del canal en unidades físicas.
 * ENG: Peak amplitude of the channel full scale, in physical units. */
static float channel_full_scale_peak(const SignalChannel *channel)
{
  return fabsf(channel->config.calibration.gain) *
         (SIGNAL_HALF_SCALE_RATIO * channel->config.reference_voltage);
}

/*! @brief ESP: RMS sinusoidal equivalente del fondo de escala del canal.
 * ENG: Equivalent sine RMS of the channel full scale. */
static float channel_full_scale_rms(const SignalChannel *channel)
{
  return channel_full_scale_peak(channel) / SIGNAL_PROCESSOR_SQRT2;
}

/*! @brief ESP: Evalúa un umbral con histéresis de reactivación (1,25 · T).
 * ENG: Evaluates a threshold with reactivation hysteresis (1.25 · T). */
static bool threshold_hysteresis_update(bool active, float value,
                                        float threshold)
{
  float limit;

  if (!isfinite(value) || !isfinite(threshold) || (threshold <= 0.0f))
  {
    return false;
  }
  limit = active ? threshold
                 : (SIGNAL_THRESHOLD_HYSTERESIS_FACTOR * threshold);
  return value >= limit;
}

/*! @brief ESP: Reinicia el estado interno del pasabajos manteniendo sus coeficientes.
 * ENG: Resets the internal state of the low-pass filter and keeps its coefficients. */
static void freq_lpf_reset(FrequencyLowPassFilter *filter)
{
  filter->x1 = 0.0f;
  filter->x2 = 0.0f;
  filter->y1 = 0.0f;
  filter->y2 = 0.0f;
  filter->initialized = false;
}

/*! @brief ESP: Calcula los coeficientes bilineales del Butterworth 2.º orden a 150 Hz.
 * ENG: Computes the bilinear coefficients of the 2nd order Butterworth at 150 Hz. */
static void freq_lpf_init(FrequencyLowPassFilter *filter, float sample_rate_hz)
{
  float k;
  float k_sq;
  float norm;

  freq_lpf_reset(filter);
  filter->enabled = false;
  if (!isfinite(sample_rate_hz) ||
      (sample_rate_hz <=
       (SIGNAL_FREQ_LPF_NYQUIST_FACTOR * SIGNAL_FREQ_LPF_CUTOFF_HZ)))
  {
    return;
  }
  k = tanf(SIGNAL_PROCESSOR_PI * SIGNAL_FREQ_LPF_CUTOFF_HZ / sample_rate_hz);
  k_sq = k * k;
  norm = 1.0f / (1.0f + (SIGNAL_PROCESSOR_SQRT2 * k) + k_sq);
  filter->b0 = k_sq * norm;
  filter->b1 = 2.0f * filter->b0;
  filter->b2 = filter->b0;
  filter->a1 = 2.0f * (k_sq - 1.0f) * norm;
  filter->a2 = (1.0f - (SIGNAL_PROCESSOR_SQRT2 * k) + k_sq) * norm;
  filter->enabled = true;
}

/*! @brief ESP: Filtra una muestra de tensión de manera continua entre ventanas.
 * ENG: Filters a voltage sample, continuously between windows. */
static float freq_lpf_process(FrequencyLowPassFilter *filter, float sample)
{
  float output;

  if (!filter->initialized)
  {
    filter->x1 = sample;
    filter->x2 = sample;
    filter->y1 = sample;
    filter->y2 = sample;
    filter->initialized = true;
    return sample;
  }
  output = (filter->b0 * sample) + (filter->b1 * filter->x1) +
           (filter->b2 * filter->x2) - (filter->a1 * filter->y1) -
           (filter->a2 * filter->y2);
  filter->x2 = filter->x1;
  filter->x1 = sample;
  filter->y2 = filter->y1;
  filter->y1 = output;
  return output;
}

/*! @brief ESP: Estima la frecuencia de tensión sobre la ventana filtrada a 150 Hz.
 * ENG: Estimates the voltage frequency over the window filtered at 150 Hz. */
static float voltage_filtered_frequency(SignalProcessor *processor)
{
  const SignalChannel *voltage = &processor->channels[SIGNAL_VOLTAGE_CHANNEL];
  uint32_t window_size = voltage->config.rms_window_samples;
  uint32_t skip = (!processor->voltage_freq_settled &&
                   (window_size >= SIGNAL_FREQ_LPF_MIN_SKIP_WINDOW))
                      ? SIGNAL_FREQ_LPF_SETTLE_SAMPLES
                      : 0U;
  uint32_t count = window_size - skip;
  float *segment = &processor->voltage_freq_filtered[skip];
  float mean;

  processor->voltage_freq_settled = true;
  mean = signal_calculate_dc_offset(segment, count);
  signal_remove_dc_offset(segment, count, mean);
  return frequency_estimate(segment, count, voltage->config.sample_rate_hz);
}

/*! @brief ESP: Reinicia los estados de histéresis de los umbrales relativos.
 * ENG: Resets the hysteresis states of the relative thresholds. */
static void reset_threshold_hysteresis(SignalProcessor *processor)
{
  uint8_t channel;

  for (channel = 0U; channel < SIGNAL_PROCESSOR_MAX_CHANNELS; channel++)
  {
    processor->channels[channel].ac_active = false;
  }
  processor->voltage_fundamental_active = false;
  processor->current_fundamental_active = false;
  processor->voltage_thd_active = false;
  processor->current_thd_active = false;
}

/*! @brief ESP: Completa Q1 y D de processor->power si la fundamental es válida:
 *  f1 dentro de SIGNAL_FUNDAMENTAL_MIN_HZ..MAX_HZ ± SIGNAL_FUNDAMENTAL_
 *  TOLERANCE_HZ (0,05 Hz; ver validated_fundamental_hz; fundamental_hz > 0) y
 *  amplitud de V1 e I1 por encima del umbral relativo (2 % / 2,5 % FS).
 *  En caso contrario Q1 = D = 0 y fundamental_valid queda en false.
 * ENG: Completes Q1 and D of processor->power if the fundamental is valid: f1 inside the accepted
 * range ± SIGNAL_FUNDAMENTAL_TOLERANCE_HZ (0.05 Hz) and V1 and I1 above the relative threshold (2 %
 * / 2.5 % FS). Otherwise Q1 = D = 0 and fundamental_valid stays false. */
static void calculate_fundamental_power(SignalProcessor *processor,
                                        uint32_t window_size,
                                        float fundamental_hz)
{
  Phasor voltage_phasor;
  Phasor current_phasor;
  float v_threshold;
  float i_threshold;

  if ((fundamental_hz <= 0.0f) ||
      !fundamental_phasors_estimate(
          processor->physical_windows[SIGNAL_VOLTAGE_CHANNEL],
          processor->physical_windows[SIGNAL_CURRENT_CHANNEL], window_size,
          processor->channels[SIGNAL_VOLTAGE_CHANNEL].config.sample_rate_hz,
          fundamental_hz, &voltage_phasor, &current_phasor))
  {
    processor->voltage_fundamental_active = false;
    processor->current_fundamental_active = false;
    return;
  }
  v_threshold = channel_full_scale_rms(
                    &processor->channels[SIGNAL_VOLTAGE_CHANNEL]) *
                SIGNAL_FUNDAMENTAL_MIN_FS_RATIO;
  i_threshold = channel_full_scale_rms(
                    &processor->channels[SIGNAL_CURRENT_CHANNEL]) *
                SIGNAL_FUNDAMENTAL_MIN_FS_RATIO;
  processor->voltage_fundamental_active = threshold_hysteresis_update(
      processor->voltage_fundamental_active, phasor_rms(&voltage_phasor),
      v_threshold);
  processor->current_fundamental_active = threshold_hysteresis_update(
      processor->current_fundamental_active, phasor_rms(&current_phasor),
      i_threshold);
  if (!processor->voltage_fundamental_active ||
      !processor->current_fundamental_active)
  {
    return;
  }
  power_calculate_fundamental(&processor->power, &voltage_phasor,
                              &current_phasor);
}

static float raw_to_physical(uint16_t code, const SignalChannel *channel)
{
  return ((float)code * channel->physical_units_per_code) +
         channel->physical_offset;
}

/*! @brief ESP: Devuelve la fundamental estimada si cae en el rango válido
 *  ampliado por SIGNAL_FUNDAMENTAL_TOLERANCE_HZ (H09: frontera exacta de 30 y
 *  100 Hz con error de estimación) o 0 Hz si no es utilizable.
 * ENG: Returns the estimated fundamental if it is inside the valid range widened by
 * SIGNAL_FUNDAMENTAL_TOLERANCE_HZ, or 0 Hz if it cannot be used. */
static float validated_fundamental_hz(const SignalProcessor *processor)
{
  float fundamental_hz = processor->channels[SIGNAL_VOLTAGE_CHANNEL]
                             .result.frequency_hz;

  if (!isfinite(fundamental_hz) ||
      (fundamental_hz < (SIGNAL_FUNDAMENTAL_MIN_HZ -
                         SIGNAL_FUNDAMENTAL_TOLERANCE_HZ)) ||
      (fundamental_hz > (SIGNAL_FUNDAMENTAL_MAX_HZ +
                         SIGNAL_FUNDAMENTAL_TOLERANCE_HZ)))
  {
    return 0.0f;
  }
  return fundamental_hz;
}

/*! @brief ESP: Calcula P, S, FP y N sobre el prefijo coherente de coherent_count
 *  muestras. La media de cada canal se obtiene del prefijo y se resta de la
 *  ventana completa, que queda centrada para los consumidores espectrales.
 * ENG: Calculates P, S, PF and N over the coherent prefix of coherent_count samples. The mean of
 * each channel comes from the prefix and is subtracted from the whole window. */
static void calculate_active_power(SignalProcessor *processor,
                                   uint32_t window_size,
                                   uint32_t coherent_count)
{
  float *voltage = processor->physical_windows[SIGNAL_VOLTAGE_CHANNEL];
  float *current = processor->physical_windows[SIGNAL_CURRENT_CHANNEL];
  float voltage_mean = signal_calculate_mean(voltage, coherent_count);
  float current_mean = signal_calculate_mean(current, coherent_count);

  signal_remove_dc_offset(voltage, window_size, voltage_mean);
  signal_remove_dc_offset(current, window_size, current_mean);
  power_calculate(&processor->power, voltage, current, coherent_count);
}

/*! @brief ESP: Factor de cresta de un canal: el mayor apartamiento de sus
 *  extremos crudos respecto de la continua, sobre su RMS de alterna.
 *
 *  Los extremos son de los códigos crudos de la ventana, de antes del
 *  retardo fraccionario: con la cuadrada y +50 µs, la interpolación subía el
 *  pico de la corriente un 27 % (revisión del PR #32). La continua y el RMS
 *  son los del acumulador crudo del canal, los mismos que muestra la
 *  pantalla; la ganancia de calibración se cancela en el cociente.
 * ENG: Crest factor of a channel: the largest deviation of its raw extremes from the DC value, over
 * its AC RMS.
 * The extremes are raw codes from before the fractional delay: with a square wave, the
 * interpolation raised the current peak by 27 %. The calibration gain cancels out in the ratio. */
static float channel_crest_factor(const SignalChannel *channel,
                                  uint16_t minimum_code,
                                  uint16_t maximum_code)
{
  float high;
  float low;

  if (!channel->ac_active)
  {
    return 0.0f;
  }
  high = raw_to_physical(maximum_code, channel) - channel->result.dc_volts;
  low = raw_to_physical(minimum_code, channel) - channel->result.dc_volts;

  return signal_crest_factor(fmaxf(fabsf(high), fabsf(low)),
                             channel->result.ac_rms_volts);
}

/*! @brief ESP: Factor de cresta de los dos canales al cerrar la ventana.
 * ENG: Crest factor of both channels when the window closes. */
static void calculate_crest_factors(SignalProcessor *processor)
{
  processor->voltage_crest_factor = channel_crest_factor(
      &processor->channels[SIGNAL_VOLTAGE_CHANNEL],
      processor->window_code_min[SIGNAL_VOLTAGE_CHANNEL],
      processor->window_code_max[SIGNAL_VOLTAGE_CHANNEL]);
  processor->current_crest_factor = channel_crest_factor(
      &processor->channels[SIGNAL_CURRENT_CHANNEL],
      processor->window_code_min[SIGNAL_CURRENT_CHANNEL],
      processor->window_code_max[SIGNAL_CURRENT_CHANNEL]);
}

/*! @brief ESP: Guarda los armónicos 2 a 15 de la corriente en fracción de la
 *  fundamental, o ceros si no valen (issue #31). Con f1 dentro de 30 a
 *  100 Hz siempre hay 40, pero un armónico que falte queda en 0.
 * ENG: Stores current harmonics 2 to 15 as a fraction of the fundamental, or zeros if not valid.
 * With f1 between 30 and 100 Hz there are always 40, but a missing harmonic stays at 0. */
static void store_current_harmonic_ratios(SignalProcessor *processor,
                                          const float *harmonics,
                                          uint32_t harmonic_count)
{
  uint32_t index;
  uint32_t harmonic;

  for (index = 0U; index < SIGNAL_HARMONIC_RATIO_COUNT; index++)
  {
    harmonic = index + SIGNAL_HARMONIC_RATIO_FIRST;
    processor->current_harmonic_ratio[index] =
        (processor->current_thd_valid && (harmonic <= harmonic_count))
            ? (harmonics[harmonic - 1U] / harmonics[0])
            : 0.0f;
  }
}

/*! @brief ESP: THD de los dos canales sobre la ventana completa sin continua, y
 *  los armónicos de la corriente que muestra la página 3.
 * ENG: THD of both channels over the whole window without DC, and the current harmonics shown on
 * page 3. */
static void calculate_harmonic_quality(SignalProcessor *processor,
                                       uint32_t window_size,
                                       float fundamental_hz)
{
  float voltage_harmonics[HARMONICS_MAX_COUNT];
  float current_harmonics[HARMONICS_MAX_COUNT];
  uint32_t voltage_harmonic_count;
  uint32_t current_harmonic_count;
  float voltage_min;
  float current_min;

  voltage_min = channel_full_scale_peak(
                    &processor->channels[SIGNAL_VOLTAGE_CHANNEL]) *
                SIGNAL_THD_MIN_FS_RATIO;
  if (!processor->voltage_thd_active)
  {
    voltage_min *= SIGNAL_THRESHOLD_HYSTERESIS_FACTOR;
  }
  current_min = channel_full_scale_peak(
                    &processor->channels[SIGNAL_CURRENT_CHANNEL]) *
                SIGNAL_THD_MIN_FS_RATIO;
  if (!processor->current_thd_active)
  {
    current_min *= SIGNAL_THRESHOLD_HYSTERESIS_FACTOR;
  }

  processor->voltage_thd_valid = calculate_harmonics_rfft(
      processor->physical_windows[SIGNAL_VOLTAGE_CHANNEL], window_size,
      processor->channels[0].config.sample_rate_hz, fundamental_hz,
      voltage_min, voltage_harmonics, &voltage_harmonic_count);
  processor->current_thd_valid = calculate_harmonics_rfft(
      processor->physical_windows[SIGNAL_CURRENT_CHANNEL], window_size,
      processor->channels[1].config.sample_rate_hz, fundamental_hz,
      current_min, current_harmonics, &current_harmonic_count);
  processor->voltage_thd_active = processor->voltage_thd_valid;
  processor->current_thd_active = processor->current_thd_valid;
  processor->voltage_thd = processor->voltage_thd_valid
                               ? thd_calculate(voltage_harmonics,
                                               voltage_harmonic_count)
                               : 0.0f;
  processor->current_thd = processor->current_thd_valid
                               ? thd_calculate(current_harmonics,
                                               current_harmonic_count)
                               : 0.0f;
  store_current_harmonic_ratios(processor, current_harmonics,
                                current_harmonic_count);
}

static void calculate_power_quality(SignalProcessor *processor)
{
  float fundamental_hz;
  uint32_t coherent_count;
  uint32_t window_size = processor->channels[0].config.rms_window_samples;

  fundamental_hz = validated_fundamental_hz(processor);
  coherent_count = signal_coherent_sample_count(
      window_size, processor->channels[0].config.sample_rate_hz,
      fundamental_hz);
  calculate_active_power(processor, window_size, coherent_count);
  calculate_crest_factors(processor);
  calculate_harmonic_quality(processor, window_size, fundamental_hz);
  calculate_fundamental_power(processor, coherent_count, fundamental_hz);
  processor->power_quality_ready = true;
}

/*! @brief ESP: Aplica la calibración al resultado de un canal. Nota: rms_volts se
 *  recalcula con la ventana completa, mientras que dc_volts y ac_rms_volts
 *  provienen del prefijo coherente (adc_rms_finalize_window); la discrepancia
 *  en el rms recalculado es de segundo orden.
 * ENG: Applies the calibration to the result of a channel. rms_volts is recalculated with the whole
 * window, while dc_volts and ac_rms_volts come from the coherent prefix; the difference is of
 * second order. */
static void apply_result_calibration(AdcRmsResult *result,
                                     const Calibration *calibration)
{
  float gain = calibration->gain;
  float offset = calibration->offset;
  float rms_squared = (gain * gain * result->rms_volts * result->rms_volts) +
                      (2.0f * gain * offset * result->dc_volts) +
                      (offset * offset);

  result->rms_volts = (rms_squared > 0.0f) ? sqrtf(rms_squared) : 0.0f;
  result->ac_rms_volts *= fabsf(gain);
  result->dc_volts = calibration_apply(result->dc_volts, calibration);
}

bool signal_processor_init(SignalProcessor *processor,
                           const SignalChannelConfig *configs,
                           uint8_t channel_count)
{
  uint8_t channel;

  if ((processor == NULL) || (configs == NULL) || (channel_count == 0U) ||
      (channel_count > SIGNAL_PROCESSOR_MAX_CHANNELS))
  {
    return false;
  }
  if (arm_rfft_fast_init_2048_f32(&harmonic_rfft) != ARM_MATH_SUCCESS)
  {
    return false;
  }

  processor->channel_count = channel_count;
  for (channel = 0U; channel < channel_count; channel++)
  {
    if ((configs[channel].sample_rate_hz <= 0.0f) ||
        (configs[channel].reference_voltage <= 0.0f) ||
        (configs[channel].maximum_code == 0U) ||
        (configs[channel].rms_window_samples == 0U) ||
        (configs[channel].rms_window_samples > ADC_RMS_MAX_WINDOW_SIZE) ||
        !isfinite(configs[channel].calibration.gain) ||
        !isfinite(configs[channel].calibration.offset) ||
        (fabsf(configs[channel].calibration.gain) < 1.0e-6f))
    {
      return false;
    }
    processor->channels[channel].config = configs[channel];
    processor->channels[channel].physical_units_per_code =
        (configs[channel].reference_voltage /
         (float)configs[channel].maximum_code) *
        configs[channel].calibration.gain;
    processor->channels[channel].physical_offset =
        configs[channel].calibration.offset;
    processor->channels[channel].result_ready = false;
    adc_rms_accumulator_init(&processor->channels[channel].accumulator,
                             configs[channel].rms_window_samples);
  }
  if ((channel_count == SIGNAL_PROCESSOR_MAX_CHANNELS) &&
      (configs[0].rms_window_samples != configs[1].rms_window_samples))
  {
    return false;
  }
  initialize_hann_window(configs[0].rms_window_samples);
  freq_lpf_init(&processor->voltage_freq_filter,
                configs[SIGNAL_VOLTAGE_CHANNEL].sample_rate_hz);
  processor->voltage_freq_settled = false;
  processor->delay_enabled = false;
  fractional_delay_reset(&processor->voltage_delay);
  fractional_delay_reset(&processor->current_delay);
  processor->pair_count = 0U;
  processor->power_quality_ready = false;
  processor->voltage_thd_valid = false;
  processor->current_thd_valid = false;
  reset_threshold_hysteresis(processor);
  processor->reset_count = 0U;
  return true;
}

/*! @brief ESP: Pasa un par de muestras a unidades físicas y, con el retardo
 *         activo, por las dos líneas de retardo.
 *  @return false mientras las líneas se ceban: ese par no debe entrar ni a
 *          la ventana de potencia ni a los acumuladores RMS.
 * ENG: Converts a pair of samples to physical units and, with the delay active, passes it through
 * both delay lines. Returns false while the lines are priming: that pair enters neither the power
 * window nor the RMS accumulators. */
static bool physical_pair(SignalProcessor *processor, const uint16_t *pair,
                          float *voltage, float *current)
{
  bool voltage_ready;
  bool current_ready;

  *voltage = raw_to_physical(pair[SIGNAL_VOLTAGE_CHANNEL],
                             &processor->channels[SIGNAL_VOLTAGE_CHANNEL]);
  *current = raw_to_physical(pair[SIGNAL_CURRENT_CHANNEL],
                             &processor->channels[SIGNAL_CURRENT_CHANNEL]);
  if (!processor->delay_enabled)
  {
    return true;
  }
  voltage_ready =
      fractional_delay_process(&processor->voltage_delay, *voltage, voltage);
  current_ready =
      fractional_delay_process(&processor->current_delay, *current, current);
  return voltage_ready && current_ready;
}

/*! @brief ESP: Suma una muestra de cada canal a su acumulador RMS.
 * ENG: Adds one sample of each channel to its RMS accumulator. */
static void accumulate_rms(SignalProcessor *processor, const uint16_t *pair)
{
  uint8_t channel;
  uint32_t unused_offset;

  for (channel = 0U; channel < processor->channel_count; channel++)
  {
    SignalChannel *state = &processor->channels[channel];
    float v_pin;

    if ((channel == SIGNAL_VOLTAGE_CHANNEL) &&
        processor->voltage_freq_filter.enabled &&
        (state->accumulator.sample_count < state->config.rms_window_samples))
    {
      v_pin = (float)pair[channel] *
              (state->config.reference_voltage /
               (float)state->config.maximum_code);
      processor->voltage_freq_filtered[state->accumulator.sample_count] =
          freq_lpf_process(&processor->voltage_freq_filter, v_pin);
    }
    if (adc_rms_accumulator_update(&state->accumulator, &pair[channel], 1U,
                                   state->config.sample_rate_hz,
                                   state->config.reference_voltage,
                                   state->config.maximum_code,
                                   &state->result, &unused_offset))
    {
      apply_result_calibration(&state->result, &state->config.calibration);
      if ((channel == SIGNAL_VOLTAGE_CHANNEL) &&
          processor->voltage_freq_filter.enabled)
      {
        state->result.frequency_hz = voltage_filtered_frequency(processor);
      }
      state->ac_active = threshold_hysteresis_update(
          state->ac_active, state->result.ac_rms_volts,
          channel_full_scale_rms(state) * SIGNAL_FUNDAMENTAL_MIN_FS_RATIO);
      if (!state->ac_active)
      {
        state->result.frequency_hz = 0.0f;
      }
      state->result_ready = true;
    }
  }
}

/*! @brief ESP: Lleva los extremos crudos de cada canal en la ventana en curso,
 *         para el factor de cresta; el primer par de la ventana los
 *         reinicia. Son códigos de antes del retardo fraccionario.
 * ENG: Tracks the raw extremes of each channel in the current window, for the crest factor; the
 * first pair of the window resets them. */
static void track_window_extremes(SignalProcessor *processor,
                                  const uint16_t *pair)
{
  uint8_t channel;

  for (channel = 0U; channel < SIGNAL_PROCESSOR_MAX_CHANNELS; channel++)
  {
    if ((processor->pair_count == 0U) ||
        (pair[channel] < processor->window_code_min[channel]))
    {
      processor->window_code_min[channel] = pair[channel];
    }
    if ((processor->pair_count == 0U) ||
        (pair[channel] > processor->window_code_max[channel]))
    {
      processor->window_code_max[channel] = pair[channel];
    }
  }
}

/*! @brief ESP: Escribe un par en la ventana física y, si se completa, calcula la
 *         calidad de potencia.
 *  @param pair Códigos crudos del par, para los extremos de la ventana.
 *  @param voltage Tensión física del par, ya retardada si corresponde.
 *  @param current Corriente física del par, ya retardada si corresponde.
 * ENG: Writes a pair in the physical window and, if it is complete, calculates the power quality.
 * pair: raw codes, for the window extremes. voltage, current: physical values, already delayed if
 * applicable. */
static void store_physical_pair(SignalProcessor *processor,
                                const uint16_t *pair, float voltage,
                                float current)
{
  track_window_extremes(processor, pair);
  processor->physical_windows[SIGNAL_VOLTAGE_CHANNEL][processor->pair_count] =
      voltage;
  processor->physical_windows[SIGNAL_CURRENT_CHANNEL][processor->pair_count] =
      current;
  processor->pair_count++;
  if (processor->pair_count == processor->channels[0].config.rms_window_samples)
  {
    calculate_power_quality(processor);
    processor->pair_count = 0U;
  }
}

/*! @brief ESP: Indica si todos los canales tienen un resultado RMS listo.
 * ENG: Tells whether all channels have an RMS result ready. */
static bool all_results_ready(const SignalProcessor *processor)
{
  uint8_t channel;

  for (channel = 0U; channel < processor->channel_count; channel++)
  {
    if (!processor->channels[channel].result_ready)
    {
      return false;
    }
  }
  return true;
}

bool signal_processor_process_interleaved(SignalProcessor *processor,
                                           const uint16_t *samples,
                                           uint32_t samples_per_channel,
                                           uint32_t *completion_offset)
{
  uint32_t sample_index;
  uint32_t ready_offset = 0U;
  const uint16_t *pair;
  bool two_channels;
  float voltage;
  float current;

  if ((processor == NULL) || (samples == NULL) ||
      (processor->channel_count == 0U))
  {
    return false;
  }
  two_channels = processor->channel_count == SIGNAL_PROCESSOR_MAX_CHANNELS;
  for (sample_index = 0U; sample_index < samples_per_channel; sample_index++)
  {
    pair = &samples[sample_index * processor->channel_count];
    /* ESP: El cebado frena las dos ventanas a la vez: si sólo frenara la de
       potencia, quedarían corridas 62 muestras para siempre (D4).
       ENG: Priming holds both windows at once: if it held only the power one, they would stay 62
       samples apart forever. */
    if (two_channels && !physical_pair(processor, pair, &voltage, &current))
    {
      continue;
    }
    accumulate_rms(processor, pair);
    if (two_channels)
    {
      store_physical_pair(processor, pair, voltage, current);
    }
    if ((ready_offset == 0U) && all_results_ready(processor))
    {
      ready_offset = sample_index + 1U;
    }
  }

  if ((ready_offset != 0U) && (completion_offset != NULL))
  {
    *completion_offset = ready_offset;
  }
  return ready_offset != 0U;
}

bool signal_processor_take_power_quality(
    SignalProcessor *processor,
    SignalPowerQualityResult *result)
{
  if ((processor == NULL) || (result == NULL) ||
      !processor->power_quality_ready)
  {
    return false;
  }
  /* ESP: El resultado entero, relleno incluido: dos resultados iguales quedan
     iguales byte a byte, que es como los compara test_measurement_window.
     ENG: The whole result, padding included: two equal results are equal byte by byte, which is how
     test_measurement_window compares them. */
  memset(result, 0, sizeof(*result));
  result->power = processor->power;
  result->voltage_thd = processor->voltage_thd;
  result->current_thd = processor->current_thd;
  memcpy(result->current_harmonic_ratio, processor->current_harmonic_ratio,
         sizeof(result->current_harmonic_ratio));
  result->voltage_crest_factor = processor->voltage_crest_factor;
  result->current_crest_factor = processor->current_crest_factor;
  result->voltage_thd_valid = processor->voltage_thd_valid;
  result->current_thd_valid = processor->current_thd_valid;
  processor->power_quality_ready = false;
  return true;
}

void signal_processor_reset(SignalProcessor *processor)
{
  uint8_t channel;

  if (processor == NULL)
  {
    return;
  }
  processor->pair_count = 0U;
  processor->power_quality_ready = false;
  reset_threshold_hysteresis(processor);
  freq_lpf_reset(&processor->voltage_freq_filter);
  processor->voltage_freq_settled = false;
  processor->reset_count++;
  for (channel = 0U; channel < processor->channel_count; channel++)
  {
    processor->channels[channel].result_ready = false;
    adc_rms_accumulator_init(&processor->channels[channel].accumulator,
                             processor->channels[channel].config
                                 .rms_window_samples);
  }
  /* ESP: Ninguna salida del FIR puede mezclar muestras de antes y de después de
     una discontinuidad (#12): las dos líneas se vacían y se vuelven a cebar.
     ENG: No FIR output can mix samples from before and after a discontinuity: both lines are
     cleared and primed again. */
  fractional_delay_reset(&processor->voltage_delay);
  fractional_delay_reset(&processor->current_delay);
}

bool signal_processor_set_current_delay_us(SignalProcessor *processor,
                                           float delay_us, bool enabled)
{
  float shift_samples;
  bool accepted;

  if (processor == NULL)
  {
    return false;
  }
  processor->delay_enabled = false;
  accepted = !enabled;
  if (enabled && (processor->channel_count == SIGNAL_PROCESSOR_MAX_CHANNELS) &&
      isfinite(delay_us) && (fabsf(delay_us) <= FRACTIONAL_DELAY_MAX_US))
  {
    shift_samples = delay_us *
                    processor->channels[SIGNAL_CURRENT_CHANNEL]
                        .config.sample_rate_hz /
                    SIGNAL_MICROSECONDS_PER_SECOND;
    accepted = fractional_delay_init_integer(&processor->voltage_delay) &&
               fractional_delay_init(&processor->current_delay,
                                     (float)FRACTIONAL_DELAY_CENTER -
                                         shift_samples);
    processor->delay_enabled = accepted;
  }
  signal_processor_reset(processor);
  return accepted;
}

bool signal_processor_take_results(SignalProcessor *processor,
                                   AdcRmsResult *results,
                                   uint8_t result_capacity)
{
  uint8_t channel;

  if ((processor == NULL) || (results == NULL) ||
      (result_capacity < processor->channel_count))
  {
    return false;
  }

  for (channel = 0U; channel < processor->channel_count; channel++)
  {
    if (!processor->channels[channel].result_ready)
    {
      return false;
    }
  }
  for (channel = 0U; channel < processor->channel_count; channel++)
  {
    results[channel] = processor->channels[channel].result;
    processor->channels[channel].result_ready = false;
  }
  return true;
}

/*! @brief ESP: Actualiza la calibración de un canal y descarta la ventana parcial.
 * ENG: Updates the calibration of a channel and discards the partial window. */
bool signal_processor_set_channel_calibration(
    SignalProcessor *processor,
    uint8_t channel,
    const Calibration *calibration)
{
  SignalChannel *ch;

  if ((processor == NULL) || (calibration == NULL) ||
      (channel >= processor->channel_count) ||
      !isfinite(calibration->gain) ||
      !isfinite(calibration->offset) ||
      (fabsf(calibration->gain) < 1.0e-6f))
  {
    return false;
  }

  ch = &processor->channels[channel];
  ch->config.calibration = *calibration;
  ch->physical_units_per_code =
      (ch->config.reference_voltage / (float)ch->config.maximum_code) *
      calibration->gain;
  ch->physical_offset = calibration->offset;

  signal_processor_reset(processor);
  return true;
}
