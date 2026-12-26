#include "signal_tools.h"

#include "arm_math.h"

#include <math.h>
#include <stddef.h>

#define SIGNAL_TOOLS_EPSILON 1.0e-6f
#define SIGNAL_TOOLS_PI 3.14159265358979323846
#define SIGNAL_TOOLS_SQRT2 1.41421356237309504880f
/* ESP: Piso de RMS (V) para estimar frecuencia, histéresis y regularidad.
 * ENG: RMS floor (V) to estimate frequency, hysteresis and regularity. */
#define FREQUENCY_MIN_RMS 1.0e-3f
#define FREQUENCY_HYSTERESIS_RATIO 0.15f
/* ESP: Cruces ascendentes mínimos y dispersión máxima entre intervalos
 * consecutivos respecto del intervalo medio (issue #41).
 * ENG: Minimum rising crossings and maximum spread between consecutive intervals with respect to
 * the mean interval. */
#define FREQUENCY_MIN_CROSSINGS 3U
#define FREQUENCY_MAX_INTERVAL_SPREAD_RATIO 0.05f
/* ESP: Piso de RMS por canal (unidades de entrada) para calcular P, S, FP y N.
 * ENG: RMS floor per channel (input units) to calculate P, S, PF and N. */
#define POWER_MIN_CHANNEL_RMS 1.0e-3f
/* ESP: El mismo piso para el factor de cresta (issue #31): por debajo, lo que
 * queda al restar la continua es redondeo, y un canal plano daría 1,00.
 * ENG: The same floor for the crest factor: below it, what remains after subtracting the DC is
 * rounding, and a flat channel would give 1.00. */
#define CREST_FACTOR_MIN_RMS POWER_MIN_CHANNEL_RMS
/* ESP: Ciclos enteros mínimos para truncar la ventana a períodos completos.
 * ENG: Minimum number of whole cycles to trim the window to complete periods. */
#define COHERENT_MIN_CYCLES 2.0f

static float projection_energy(const float *signal, uint32_t sample_count,
                               float sample_rate_hz, float frequency_hz)
{
  uint32_t index;
  float cosine_sum = 0.0f;
  float sine_sum = 0.0f;
  float window_sum = 0.0f;
  float oscillator_cosine = 1.0f;
  float oscillator_sine = 0.0f;
  float oscillator_step = (float)(2.0 * SIGNAL_TOOLS_PI) * frequency_hz /
                          sample_rate_hz;
  float step_cosine = cosf(oscillator_step);
  float step_sine = sinf(oscillator_step);
  float window_cosine = 1.0f;
  float window_sine = 0.0f;
  float window_step = (float)(2.0 * SIGNAL_TOOLS_PI) /
                      (float)(sample_count - 1U);
  float window_step_cosine = cosf(window_step);
  float window_step_sine = sinf(window_step);

  for (index = 0U; index < sample_count; index++)
  {
    float window = 0.5f * (1.0f - window_cosine);
    float sample = signal[index] * window;
    float next_cosine;
    cosine_sum += sample * oscillator_cosine;
    sine_sum += sample * oscillator_sine;
    window_sum += window;
    next_cosine = (oscillator_cosine * step_cosine) -
                  (oscillator_sine * step_sine);
    oscillator_sine = (oscillator_sine * step_cosine) +
                      (oscillator_cosine * step_sine);
    oscillator_cosine = next_cosine;
    next_cosine = (window_cosine * window_step_cosine) -
                  (window_sine * window_step_sine);
    window_sine = (window_sine * window_step_cosine) +
                  (window_cosine * window_step_sine);
    window_cosine = next_cosine;
  }
  if (window_sum <= 0.0f)
  {
    return 0.0f;
  }
  return ((cosine_sum * cosine_sum) + (sine_sum * sine_sum)) /
         (window_sum * window_sum);
}

void calibration_init(SystemCalibration *calibration)
{
  if ((calibration != NULL) &&
      (calibration_load(calibration) != CALIBRATION_OK))
  {
    calibration->voltage.gain = 1.0f;
    calibration->voltage.offset = 0.0f;
    calibration->current.gain = 1.0f;
    calibration->current.offset = 0.0f;
  }
}

float calibration_apply(float value, const Calibration *calibration)
{
  if (calibration == NULL)
  {
    return value;
  }
  return (value * calibration->gain) + calibration->offset;
}

CalibrationStatus calibration_save(const SystemCalibration *calibration)
{
  (void)calibration;
  return CALIBRATION_ERROR;
}

CalibrationStatus calibration_load(SystemCalibration *calibration)
{
  (void)calibration;
  return CALIBRATION_ERROR;
}

float rms_calculate(const float *signal, uint32_t sample_count)
{
  float32_t result;

  if ((signal == NULL) || (sample_count == 0U))
  {
    return 0.0f;
  }

  arm_rms_f32(signal, sample_count, &result);
  return result;
}

float adc_rms_calculate_volts(const uint16_t *samples, uint32_t sample_count,
                              float reference_voltage, uint16_t maximum_code)
{
  uint32_t index;
  double sum_of_squares = 0.0;
  double volts_per_code;

  if ((samples == NULL) || (sample_count == 0U) ||
      (reference_voltage <= 0.0f) || (maximum_code == 0U))
  {
    return 0.0f;
  }

  for (index = 0U; index < sample_count; index++)
  {
    double sample = (double)samples[index];
    sum_of_squares += sample * sample;
  }

  volts_per_code = (double)reference_voltage / (double)maximum_code;
  return (float)(sqrt(sum_of_squares / (double)sample_count) *
                 volts_per_code);
}

float adc_ac_rms_calculate_volts(const uint16_t *samples,
                                 uint32_t sample_count,
                                 float reference_voltage,
                                 uint16_t maximum_code)
{
  uint32_t index;
  double sum = 0.0;
  double sum_of_squares = 0.0;
  double mean;
  double mean_square_ac;
  double volts_per_code;

  if ((samples == NULL) || (sample_count == 0U) ||
      (reference_voltage <= 0.0f) || (maximum_code == 0U))
  {
    return 0.0f;
  }

  for (index = 0U; index < sample_count; index++)
  {
    double sample = (double)samples[index];
    sum += sample;
    sum_of_squares += sample * sample;
  }

  mean = sum / (double)sample_count;
  mean_square_ac = (sum_of_squares / (double)sample_count) - (mean * mean);
  if (mean_square_ac < 0.0)
  {
    mean_square_ac = 0.0;
  }

  volts_per_code = (double)reference_voltage / (double)maximum_code;
  return (float)(sqrt(mean_square_ac) * volts_per_code);
}

void adc_rms_accumulator_init(AdcRmsAccumulator *accumulator,
                              uint32_t window_size)
{
  if (accumulator != NULL)
  {
    accumulator->sample_count = 0U;
    accumulator->window_size = window_size;
    accumulator->volts_per_code = 0.0f;
  }
}

/*! @brief ESP: Cierra una ventana completa: RMS total sobre toda la ventana y
 *  DC, RMS AC y frecuencia sobre el prefijo de períodos enteros. Si no hay
 *  frecuencia válida se conserva el cálculo histórico sobre la ventana.
 * ENG: Closes a complete window: total RMS over the whole window, and DC, AC RMS and frequency over
 * the prefix of whole periods. Without a valid frequency, everything is calculated over the window. */
static void adc_rms_finalize_window(AdcRmsAccumulator *accumulator,
                                    float sample_rate_hz,
                                    AdcRmsResult *result)
{
  float *signal = accumulator->signal;
  uint32_t window_size = accumulator->window_size;
  uint32_t coherent_count;
  float preliminary_mean;
  float residual_mean;

  result->rms_volts = rms_calculate(signal, window_size);
  preliminary_mean = signal_calculate_dc_offset(signal, window_size);
  signal_remove_dc_offset(signal, window_size, preliminary_mean);
  result->frequency_hz = frequency_estimate(signal, window_size,
                                            sample_rate_hz);
  coherent_count = signal_coherent_sample_count(window_size, sample_rate_hz,
                                                result->frequency_hz);
  residual_mean = signal_calculate_dc_offset(signal, coherent_count);
  result->dc_volts = preliminary_mean + residual_mean;
  signal_remove_dc_offset(signal, coherent_count, residual_mean);
  result->ac_rms_volts = rms_calculate(signal, coherent_count);
}

bool adc_rms_accumulator_update(AdcRmsAccumulator *accumulator,
                                const uint16_t *samples,
                                uint32_t sample_count,
                                float sample_rate_hz,
                                float reference_voltage,
                                uint16_t maximum_code,
                                AdcRmsResult *result,
                                uint32_t *completion_offset)
{
  uint32_t index;
  bool completed = false;
  float volts_per_code;

  if ((accumulator == NULL) || (samples == NULL) || (result == NULL) ||
      (accumulator->window_size == 0U) ||
      (accumulator->window_size > ADC_RMS_MAX_WINDOW_SIZE) ||
      (sample_rate_hz <= 0.0f) || (reference_voltage <= 0.0f) ||
      (maximum_code == 0U))
  {
    return false;
  }

  if (accumulator->volts_per_code <= 0.0f)
  {
    accumulator->volts_per_code = reference_voltage / (float)maximum_code;
  }
  volts_per_code = accumulator->volts_per_code;
  for (index = 0U; index < sample_count; index++)
  {
    accumulator->signal[accumulator->sample_count] =
        (float)samples[index] * volts_per_code;
    accumulator->sample_count++;

    if (accumulator->sample_count == accumulator->window_size)
    {
      adc_rms_finalize_window(accumulator, sample_rate_hz, result);
      if (completion_offset != NULL)
      {
        *completion_offset = index + 1U;
      }
      completed = true;
      accumulator->sample_count = 0U;
    }
  }

  return completed;
}

float signal_calculate_dc_offset(const float *signal, uint32_t sample_count)
{
  float32_t result;

  if ((signal == NULL) || (sample_count == 0U))
  {
    return 0.0f;
  }

  arm_mean_f32(signal, sample_count, &result);
  return result;
}

void signal_remove_dc_offset(float *signal, uint32_t sample_count, float offset)
{
  if ((signal != NULL) && (sample_count != 0U))
  {
    arm_offset_f32(signal, -offset, signal, sample_count);
  }
}

/*! @brief ESP: Posición fraccionaria del cruce ascendente entre dos muestras.
 * ENG: Fractional position of the rising crossing between two samples. */
static float frequency_crossing_position(float previous, float current,
                                         uint32_t index)
{
  float fraction = -previous / (current - previous);

  return (float)(index - 1U) + fraction;
}

/*! @brief ESP: Resumen de los cruces ascendentes por cero de una ventana.
 * ENG: Summary of the rising zero crossings of a window. */
typedef struct
{
  uint32_t count;
  float first;
  float last;
  float min_interval;
  float max_interval;
} FrequencyCrossings;

/*! @brief ESP: Registra la posición de un cruce ascendente y actualiza los
 *  extremos de los intervalos consecutivos.
 * ENG: Registers the position of a rising crossing and updates the extremes of the consecutive
 * intervals. */
static void frequency_record_crossing(FrequencyCrossings *crossings,
                                      float position)
{
  float interval;

  if (crossings->count == 0U)
  {
    crossings->first = position;
  }
  else
  {
    interval = position - crossings->last;
    if (crossings->count == 1U)
    {
      crossings->min_interval = interval;
      crossings->max_interval = interval;
    }
    else if (interval < crossings->min_interval)
    {
      crossings->min_interval = interval;
    }
    else if (interval > crossings->max_interval)
    {
      crossings->max_interval = interval;
    }
  }
  crossings->last = position;
  crossings->count++;
}

/*! @brief ESP: Recorre la señal con detector armado por histéresis y registra los
 *  cruces ascendentes y los intervalos entre consecutivos.
 *  Arranca armado si la primera muestra no es positiva; tras cada cruce se
 *  rearma solo al alcanzar -hysteresis.
 * ENG: Goes through the signal with a detector armed by hysteresis and registers the rising
 * crossings and their intervals. It starts armed if the first sample is not positive; after each
 * crossing it is re-armed only on reaching -hysteresis. */
static void frequency_scan_crossings(const float *signal,
                                     uint32_t sample_count,
                                     float hysteresis,
                                     FrequencyCrossings *crossings)
{
  uint32_t index;
  bool armed = (signal[0] <= 0.0f);

  crossings->count = 0U;
  crossings->first = 0.0f;
  crossings->last = 0.0f;
  crossings->min_interval = 0.0f;
  crossings->max_interval = 0.0f;

  for (index = 1U; index < sample_count; index++)
  {
    if (armed && (signal[index - 1U] <= 0.0f) && (signal[index] > 0.0f))
    {
      frequency_record_crossing(
          crossings,
          frequency_crossing_position(signal[index - 1U], signal[index],
                                      index));
      armed = false;
    }
    else if (!armed && (signal[index] <= -hysteresis))
    {
      armed = true;
    }
  }
}

/*! @brief ESP: Convierte los cruces ascendentes en frecuencia si hay al menos tres
 *  cruces, los intervalos son regulares dentro del 5 % del medio y el
 *  resultado es finito, positivo y no supera Nyquist; si no, devuelve 0 Hz.
 * ENG: Converts the rising crossings into frequency if there are at least three, the intervals are
 * regular within 5 % of the mean and the result is finite, positive and not above Nyquist;
 * otherwise it returns 0 Hz. */
static float frequency_from_crossings(const FrequencyCrossings *crossings,
                                      float sample_rate_hz)
{
  float mean_interval;
  float frequency;

  if ((crossings->count < FREQUENCY_MIN_CROSSINGS) ||
      !(crossings->last > crossings->first))
  {
    return 0.0f;
  }
  mean_interval = (crossings->last - crossings->first) /
                  (float)(crossings->count - 1U);
  if (!isfinite(mean_interval) || (mean_interval <= 0.0f) ||
      ((crossings->max_interval - crossings->min_interval) >
       (FREQUENCY_MAX_INTERVAL_SPREAD_RATIO * mean_interval)))
  {
    return 0.0f;
  }
  frequency = sample_rate_hz / mean_interval;
  if (!isfinite(frequency) || (frequency <= 0.0f) ||
      (frequency > (sample_rate_hz * 0.5f)))
  {
    return 0.0f;
  }
  return frequency;
}

float frequency_estimate(const float *signal, uint32_t sample_count,
                         float sample_rate_hz)
{
  FrequencyCrossings crossings;
  float signal_rms;

  if ((signal == NULL) || (sample_count < 2U) ||
      !isfinite(sample_rate_hz) || (sample_rate_hz <= 0.0f))
  {
    return 0.0f;
  }

  signal_rms = rms_calculate(signal, sample_count);
  if (!isfinite(signal_rms) || (signal_rms < FREQUENCY_MIN_RMS))
  {
    return 0.0f;
  }

  frequency_scan_crossings(
      signal, sample_count, FREQUENCY_HYSTERESIS_RATIO * signal_rms,
      &crossings);
  return frequency_from_crossings(&crossings, sample_rate_hz);
}

uint32_t signal_coherent_sample_count(uint32_t sample_count,
                                      float sample_rate_hz,
                                      float frequency_hz)
{
  float cycles;
  uint32_t coherent_count;

  if ((sample_count < 2U) || !isfinite(sample_rate_hz) ||
      (sample_rate_hz <= 0.0f) || !isfinite(frequency_hz) ||
      (frequency_hz <= 0.0f) || (frequency_hz >= (sample_rate_hz * 0.5f)))
  {
    return sample_count;
  }

  cycles = floorf(((float)sample_count * frequency_hz) / sample_rate_hz);
  if (cycles < COHERENT_MIN_CYCLES)
  {
    return sample_count;
  }

  coherent_count =
      (uint32_t)lroundf((cycles * sample_rate_hz) / frequency_hz);
  if (coherent_count > sample_count)
  {
    coherent_count = sample_count;
  }
  if (coherent_count < 2U)
  {
    coherent_count = 2U;
  }
  return coherent_count;
}

float signal_crest_factor(float peak, float rms)
{
  if (!isfinite(peak) || !(rms >= CREST_FACTOR_MIN_RMS))
  {
    return 0.0f;
  }
  return peak / rms;
}

float thd_calculate(const float *harmonics, uint32_t harmonic_count)
{
  float32_t harmonic_power;
  float32_t fundamental;

  if ((harmonics == NULL) || (harmonic_count < 2U) ||
      (fabsf(harmonics[0]) < SIGNAL_TOOLS_EPSILON))
  {
    return 0.0f;
  }

  fundamental = fabsf(harmonics[0]);
  arm_dot_prod_f32(&harmonics[1], &harmonics[1], harmonic_count - 1U,
                   &harmonic_power);
  return sqrtf(harmonic_power) / fundamental;
}

float frequency_estimate_fundamental(const float *signal,
                                     uint32_t sample_count,
                                     float sample_rate_hz,
                                     float minimum_hz,
                                     float maximum_hz)
{
  float frequency;
  float best_frequency = 0.0f;
  float best_energy = -1.0f;
  const float step_hz = 0.1f;

  if ((signal == NULL) || (sample_count < 2U) ||
      (sample_rate_hz <= 0.0f) || (minimum_hz <= 0.0f) ||
      (maximum_hz < minimum_hz) ||
      (maximum_hz >= (sample_rate_hz * 0.5f)))
  {
    return 0.0f;
  }

  for (frequency = minimum_hz; frequency <= maximum_hz;
       frequency += step_hz)
  {
    float energy = projection_energy(signal, sample_count, sample_rate_hz,
                                     frequency);
    if (energy > best_energy)
    {
      best_energy = energy;
      best_frequency = frequency;
    }
  }

  if ((best_frequency > minimum_hz) && (best_frequency < maximum_hz))
  {
    float left = projection_energy(signal, sample_count, sample_rate_hz,
                                   best_frequency - step_hz);
    float center = projection_energy(signal, sample_count, sample_rate_hz,
                                     best_frequency);
    float right = projection_energy(signal, sample_count, sample_rate_hz,
                                    best_frequency + step_hz);
    float denominator = left - (2.0f * center) + right;
    if (fabsf(denominator) > 1.0e-12f)
    {
      float correction = 0.5f * (left - right) / denominator;
      if ((correction >= -1.0f) && (correction <= 1.0f))
      {
        best_frequency += (float)(correction * step_hz);
      }
    }
  }
  return best_frequency;
}

HarmonicsStatus harmonics_extract(const float *signal,
                                  uint32_t sample_count,
                                  float sample_rate_hz,
                                  float fundamental_hz,
                                  float minimum_fundamental,
                                  float *harmonics,
                                  uint32_t harmonic_capacity,
                                  uint32_t *harmonic_count)
{
  uint32_t harmonic;
  uint32_t index;
  float window_sum;

  if (harmonic_count != NULL)
  {
    *harmonic_count = 0U;
  }
  if ((signal == NULL) || (harmonics == NULL) || (harmonic_count == NULL) ||
      (sample_count < 2U) || (sample_rate_hz <= 0.0f) ||
      (harmonic_capacity < 2U) || !isfinite(fundamental_hz) ||
      !isfinite(minimum_fundamental) || (minimum_fundamental < 0.0f))
  {
    return HARMONICS_INVALID_ARGUMENT;
  }
  if ((fundamental_hz <= 0.0f) ||
      (fundamental_hz >= (sample_rate_hz * 0.5f)))
  {
    return HARMONICS_FUNDAMENTAL_OUT_OF_RANGE;
  }

  window_sum = 0.5f * (float)(sample_count - 1U);
  for (harmonic = 1U;
       (harmonic <= harmonic_capacity) &&
       (((float)harmonic * fundamental_hz) < (sample_rate_hz * 0.5f));
       harmonic++)
  {
    float cosine_sum = 0.0f;
    float sine_sum = 0.0f;
    float harmonic_hz = (float)harmonic * fundamental_hz;
    float oscillator_cosine = 1.0f;
    float oscillator_sine = 0.0f;
    float oscillator_step = (float)(2.0 * SIGNAL_TOOLS_PI) * harmonic_hz /
                            sample_rate_hz;
    float step_cosine = cosf(oscillator_step);
    float step_sine = sinf(oscillator_step);
    float window_cosine = 1.0f;
    float window_sine = 0.0f;
    float window_step = (float)(2.0 * SIGNAL_TOOLS_PI) /
                        (float)(sample_count - 1U);
    float window_step_cosine = cosf(window_step);
    float window_step_sine = sinf(window_step);

    for (index = 0U; index < sample_count; index++)
    {
      float window = 0.5f * (1.0f - window_cosine);
      float sample = signal[index] * window;
      float next_cosine;
      cosine_sum += sample * oscillator_cosine;
      sine_sum += sample * oscillator_sine;
      next_cosine = (oscillator_cosine * step_cosine) -
                    (oscillator_sine * step_sine);
      oscillator_sine = (oscillator_sine * step_cosine) +
                        (oscillator_cosine * step_sine);
      oscillator_cosine = next_cosine;
      next_cosine = (window_cosine * window_step_cosine) -
                    (window_sine * window_step_sine);
      window_sine = (window_sine * window_step_cosine) +
                    (window_cosine * window_step_sine);
      window_cosine = next_cosine;
    }
    harmonics[harmonic - 1U] =
        (2.0f / window_sum) *
        sqrtf((cosine_sum * cosine_sum) + (sine_sum * sine_sum));
  }
  *harmonic_count = harmonic - 1U;
  if ((*harmonic_count < 2U) ||
      (harmonics[0] < minimum_fundamental))
  {
    *harmonic_count = 0U;
    return HARMONICS_FUNDAMENTAL_TOO_SMALL;
  }
  return HARMONICS_OK;
}

float power_calculate_active(const float *voltage, const float *current,
                             uint32_t sample_count)
{
  float32_t dot_product;

  if ((voltage == NULL) || (current == NULL) || (sample_count == 0U))
  {
    return 0.0f;
  }

  arm_dot_prod_f32(voltage, current, sample_count, &dot_product);
  return dot_product / (float32_t)sample_count;
}

float power_calculate_apparent(float voltage_rms, float current_rms)
{
  return voltage_rms * current_rms;
}

float power_calculate_factor(float active_power, float apparent_power)
{
  float factor;

  if (fabsf(apparent_power) < SIGNAL_TOOLS_EPSILON)
  {
    return 0.0f;
  }

  factor = active_power / apparent_power;
  if (factor > 1.0f)
  {
    return 1.0f;
  }
  if (factor < -1.0f)
  {
    return -1.0f;
  }
  return factor;
}

float power_calculate_nonactive(float active_power, float apparent_power)
{
  float squared = (apparent_power * apparent_power) -
                  (active_power * active_power);
  return (squared > 0.0f) ? sqrtf(squared) : 0.0f;
}

/*! @brief ESP: Avanza un oscilador en cuadratura y corrige su módulo a 1 para
 *  que el error de redondeo float32 no se acumule en la ventana.
 * ENG: Advances a quadrature oscillator and corrects its magnitude to 1, so that the float32
 * rounding error does not accumulate. */
static void oscillator_advance(float *cosine, float *sine, float step_cosine,
                               float step_sine)
{
  float next_cosine;
  float next_sine;
  float correction;

  next_cosine = (*cosine * step_cosine) - (*sine * step_sine);
  next_sine = (*sine * step_cosine) + (*cosine * step_sine);
  correction = 0.5f * (3.0f - ((next_cosine * next_cosine) +
                               (next_sine * next_sine)));
  *cosine = next_cosine * correction;
  *sine = next_sine * correction;
}

/*! @brief ESP: Convierte las sumas de proyección con Hann en un fasor RMS.
 *  Para x[n] = sqrt(2)*X*cos(w*n + theta): sum(w*x*cos) = X*cos(theta)*sw/sqrt(2)
 *  y sum(w*x*sin) = -X*sin(theta)*sw/sqrt(2), con sw = suma de la ventana.
 * ENG: Converts the Hann projection sums into an RMS phasor. For x[n] = sqrt(2)*X*cos(w*n + theta):
 * sum(w*x*cos) = X*cos(theta)*sw/sqrt(2) and sum(w*x*sin) = -X*sin(theta)*sw/sqrt(2), with sw = sum
 * of the window. */
static void projection_to_phasor(float cosine_sum, float sine_sum,
                                 float window_sum, Phasor *phasor)
{
  float scale = SIGNAL_TOOLS_SQRT2 / window_sum;

  phasor->real = cosine_sum * scale;
  phasor->imaginary = -sine_sum * scale;
}

/*! @brief ESP: Acumula sum(w*v*cos), sum(w*v*sin), sum(w*i*cos) y sum(w*i*sin)
 *  con ventana de Hann simétrica y un único oscilador para ambos canales.
 * ENG: Accumulates sum(w*v*cos), sum(w*v*sin), sum(w*i*cos) and sum(w*i*sin) with a symmetric Hann
 * window and a single oscillator for both channels. */
static void hann_projection_sums(const float *voltage, const float *current,
                                 uint32_t sample_count, float step_radians,
                                 float *sums)
{
  uint32_t index;
  float oscillator_cosine = 1.0f;
  float oscillator_sine = 0.0f;
  float window_cosine = 1.0f;
  float window_sine = 0.0f;
  float step_cosine = cosf(step_radians);
  float step_sine = sinf(step_radians);
  float window_step = (float)(2.0 * SIGNAL_TOOLS_PI) /
                      (float)(sample_count - 1U);
  float window_step_cosine = cosf(window_step);
  float window_step_sine = sinf(window_step);

  for (index = 0U; index < sample_count; index++)
  {
    float window = 0.5f * (1.0f - window_cosine);
    float weighted_cosine = window * oscillator_cosine;
    float weighted_sine = window * oscillator_sine;
    sums[0] += voltage[index] * weighted_cosine;
    sums[1] += voltage[index] * weighted_sine;
    sums[2] += current[index] * weighted_cosine;
    sums[3] += current[index] * weighted_sine;
    oscillator_advance(&oscillator_cosine, &oscillator_sine, step_cosine,
                       step_sine);
    oscillator_advance(&window_cosine, &window_sine, window_step_cosine,
                       window_step_sine);
  }
}

bool fundamental_phasors_estimate(const float *voltage, const float *current,
                                  uint32_t sample_count, float sample_rate_hz,
                                  float fundamental_hz, Phasor *voltage_phasor,
                                  Phasor *current_phasor)
{
  float sums[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float window_sum;

  if ((voltage == NULL) || (current == NULL) || (voltage_phasor == NULL) ||
      (current_phasor == NULL) || (sample_count < 2U) ||
      (sample_rate_hz <= 0.0f) || !isfinite(fundamental_hz) ||
      (fundamental_hz <= 0.0f) || (fundamental_hz >= (sample_rate_hz * 0.5f)))
  {
    return false;
  }
  hann_projection_sums(voltage, current, sample_count,
                       (float)(2.0 * SIGNAL_TOOLS_PI) * fundamental_hz /
                           sample_rate_hz,
                       sums);
  /* ESP: Suma exacta de la Hann simétrica de sample_count puntos.
   * ENG: Exact sum of the symmetric Hann window of sample_count points. */
  window_sum = 0.5f * (float)(sample_count - 1U);
  projection_to_phasor(sums[0], sums[1], window_sum, voltage_phasor);
  projection_to_phasor(sums[2], sums[3], window_sum, current_phasor);
  return true;
}

float phasor_rms(const Phasor *phasor)
{
  if (phasor == NULL)
  {
    return 0.0f;
  }
  return sqrtf((phasor->real * phasor->real) +
               (phasor->imaginary * phasor->imaginary));
}

float power_calculate_fundamental_reactive(const Phasor *voltage,
                                           const Phasor *current)
{
  if ((voltage == NULL) || (current == NULL))
  {
    return 0.0f;
  }
  return (voltage->imaginary * current->real) -
         (voltage->real * current->imaginary);
}

float power_calculate_distortion(float nonactive_power,
                                 float fundamental_reactive_power)
{
  float squared = (nonactive_power * nonactive_power) -
                  (fundamental_reactive_power * fundamental_reactive_power);
  return (squared > 0.0f) ? sqrtf(squared) : 0.0f;
}

float power_calculate_fundamental_factor(const Phasor *voltage,
                                         const Phasor *current)
{
  float magnitudes;
  float factor;

  if ((voltage == NULL) || (current == NULL))
  {
    return 0.0f;
  }
  /* ESP: Sin SIGNAL_TOOLS_EPSILON: el procesador llega acá con V1 e I1 por
     encima de sus mínimos de 1 mV y 1 mA, y el producto de esos dos RMS
     (5e-7) ya queda por debajo del épsilon.
     ENG: Without SIGNAL_TOOLS_EPSILON: V1 and I1 arrive above their minimums of 1 mV and 1 mA, and
     the product of those RMS values (5e-7) is already below the epsilon. */
  magnitudes = phasor_rms(voltage) * phasor_rms(current);
  if (magnitudes <= 0.0f)
  {
    return 0.0f;
  }

  /* ESP: Cauchy-Schwarz lo acota a [-1, 1]: el recorte sólo absorbe el
     redondeo.
     ENG: Cauchy-Schwarz limits it to [-1, 1]: the clamp only absorbs the rounding. */
  factor = ((voltage->real * current->real) +
            (voltage->imaginary * current->imaginary)) /
           magnitudes;
  if (factor > 1.0f)
  {
    return 1.0f;
  }
  if (factor < -1.0f)
  {
    return -1.0f;
  }
  return factor;
}

void power_calculate_fundamental(PowerMeasurement *measurement,
                                 const Phasor *voltage,
                                 const Phasor *current)
{
  if ((measurement == NULL) || (voltage == NULL) || (current == NULL))
  {
    return;
  }
  measurement->fundamental_reactive_power =
      power_calculate_fundamental_reactive(voltage, current);
  measurement->distortion_power =
      power_calculate_distortion(measurement->nonactive_power,
                                 measurement->fundamental_reactive_power);
  measurement->fundamental_power_factor =
      power_calculate_fundamental_factor(voltage, current);
  measurement->fundamental_valid = true;
}

void power_calculate(PowerMeasurement *measurement, const float *voltage,
                     const float *current, uint32_t sample_count)
{
  float voltage_rms;
  float current_rms;

  if ((measurement == NULL) || (voltage == NULL) || (current == NULL) ||
      (sample_count == 0U))
  {
    return;
  }

  measurement->active_power =
      power_calculate_active(voltage, current, sample_count);
  voltage_rms = rms_calculate(voltage, sample_count);
  current_rms = rms_calculate(current, sample_count);
  measurement->apparent_power =
      power_calculate_apparent(voltage_rms, current_rms);
  measurement->power_factor =
      power_calculate_factor(measurement->active_power,
                             measurement->apparent_power);
  measurement->nonactive_power =
      power_calculate_nonactive(measurement->active_power,
                                measurement->apparent_power);
  if ((voltage_rms < POWER_MIN_CHANNEL_RMS) ||
      (current_rms < POWER_MIN_CHANNEL_RMS))
  {
    measurement->active_power = 0.0f;
    measurement->apparent_power = 0.0f;
    measurement->power_factor = 0.0f;
    measurement->nonactive_power = 0.0f;
  }
  measurement->fundamental_reactive_power = 0.0f;
  measurement->distortion_power = 0.0f;
  measurement->fundamental_power_factor = 0.0f;
  measurement->fundamental_valid = false;
}
