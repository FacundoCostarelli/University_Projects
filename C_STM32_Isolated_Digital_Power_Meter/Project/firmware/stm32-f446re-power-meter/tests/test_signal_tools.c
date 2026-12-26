#include "signal_tools.h"
#include "signal_processor.h"
#include "range_selector.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

static int nearly_equal(float actual, float expected, float tolerance)
{
  return fabsf(actual - expected) <= tolerance;
}

enum
{
  POWER_TEST_COUNT = 2000
};

/*! @brief ESP: Genera v = sqrt(2)*V1*cos(wt) e
 *  i = sqrt(2)*(I1*cos(wt - phi1) + I3*cos(3wt) + I5*cos(5wt)).
 * ENG: Generates v = sqrt(2)*V1*cos(wt) and i = sqrt(2)*(I1*cos(wt - phi1) + I3*cos(3wt) +
 * I5*cos(5wt)). */
static void fill_power_case(float *voltage, float *current, float frequency_hz,
                            float voltage_rms, float current_rms,
                            float phase_radians, float third_rms,
                            float fifth_rms)
{
  const double pi = 3.14159265358979323846;
  const double root_two = 1.41421356237309504880;
  uint32_t index;

  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    double angle = 2.0 * pi * (double)frequency_hz * (double)index / 10000.0;
    voltage[index] = (float)(root_two * voltage_rms * cos(angle));
    current[index] = (float)(root_two *
                             ((current_rms * cos(angle - phase_radians)) +
                              (third_rms * cos(3.0 * angle)) +
                              (fifth_rms * cos(5.0 * angle))));
  }
}

/*! @brief ESP: Calcula P, S, N, Q1 y D de un caso sintético y verifica Q1 y D
 *  contra sus valores analíticos (IEEE 1459, definiciones del proyecto).
 * ENG: Calculates P, S, N, Q1 and D of a synthetic case and checks Q1 and D against their
 * analytical values (IEEE 1459). */
static void check_power_case(float frequency_hz, float phase_radians,
                             float third_rms, float fifth_rms)
{
  static float voltage[POWER_TEST_COUNT];
  static float current[POWER_TEST_COUNT];
  const float voltage_rms = 230.0f;
  const float current_rms = 5.0f;
  PowerMeasurement power;
  Phasor voltage_phasor;
  Phasor current_phasor;
  float expected_q1;
  float expected_d;

  fill_power_case(voltage, current, frequency_hz, voltage_rms, current_rms,
                  phase_radians, third_rms, fifth_rms);
  power_calculate(&power, voltage, current, POWER_TEST_COUNT);
  assert(!power.fundamental_valid);
  assert(power.fundamental_power_factor == 0.0f);
  assert(fundamental_phasors_estimate(voltage, current, POWER_TEST_COUNT,
                                      10000.0f, frequency_hz,
                                      &voltage_phasor, &current_phasor));
  assert(nearly_equal(phasor_rms(&voltage_phasor), voltage_rms,
                      1.0e-3f * voltage_rms));
  assert(nearly_equal(phasor_rms(&current_phasor), current_rms,
                      1.0e-3f * current_rms));
  power_calculate_fundamental(&power, &voltage_phasor, &current_phasor);
  expected_q1 = voltage_rms * current_rms * sinf(phase_radians);
  expected_d = voltage_rms * sqrtf((third_rms * third_rms) +
                                   (fifth_rms * fifth_rms));
  assert(power.fundamental_valid);
  assert(nearly_equal(power.fundamental_reactive_power, expected_q1,
                      2.0e-3f * voltage_rms * current_rms));
  /* ESP: D hereda el error de P y S con ventana de ciclos no enteros y es mal
   * condicionada cerca de 0 (ver docs/audits/evidence/2026-09-30).
   * ENG: D takes the error of P and S with non-integer cycles and is ill-conditioned near 0. */
  assert(nearly_equal(power.distortion_power, expected_d,
                      1.0e-2f * voltage_rms * current_rms));
  /* ESP: cos phi1 sale sólo de la fundamental: los armónicos de la corriente
   * bajan el FP total, no el de desplazamiento (issue #31).
   * ENG: cos phi1 comes only from the fundamental: the current harmonics lower the total PF, not
   * the displacement one. */
  assert(nearly_equal(power.fundamental_power_factor, cosf(phase_radians),
                      2.0e-3f));
}

/*! @brief ESP: cos phi1 = Re(V1·I1*) / (|V1|·|I1|) con fasores conocidos, y 0
 *  cuando no está definido (issue #31).
 * ENG: cos phi1 = Re(V1·I1*) / (|V1|·|I1|) with known phasors, and 0 when it is not defined. */
static void check_fundamental_power_factor(void)
{
  const Phasor voltage = {230.0f, 0.0f};
  /* ESP: 5 A atrasados 30°: carga inductiva, Q1 > 0.
   * ENG: 5 A lagging 30°: inductive load, Q1 > 0. */
  const Phasor lagging = {4.3301270f, -2.5f};
  /* ESP: 5 A adelantados 30°: capacitiva. cos phi1 no tiene signo de carga.
   * ENG: 5 A leading 30°: capacitive. cos phi1 has no load sign. */
  const Phasor leading = {4.3301270f, 2.5f};
  /* ESP: Corriente en contrafase: el instrumento ve potencia entregada.
   * ENG: Current in opposite phase: the instrument sees delivered power. */
  const Phasor reversed = {-5.0f, 0.0f};
  const Phasor zero = {0.0f, 0.0f};

  assert(nearly_equal(power_calculate_fundamental_factor(&voltage, &lagging),
                      0.8660254f, 1.0e-6f));
  assert(nearly_equal(power_calculate_fundamental_factor(&voltage, &leading),
                      0.8660254f, 1.0e-6f));
  assert(nearly_equal(power_calculate_fundamental_factor(&voltage, &reversed),
                      -1.0f, 1.0e-6f));
  assert(power_calculate_fundamental_factor(&voltage, &zero) == 0.0f);
  assert(power_calculate_fundamental_factor(&zero, &lagging) == 0.0f);
  assert(power_calculate_fundamental_factor(NULL, &lagging) == 0.0f);
  assert(power_calculate_fundamental_factor(&voltage, NULL) == 0.0f);
}

/*! @brief ESP: Factor de cresta, pico sobre RMS de alterna, y 0 cuando no está
 *  definido (issue #31). Las formas de onda se prueban con el procesador,
 *  en check_processor_quality_fields() y check_crest_factor_before_delay().
 * ENG: Crest factor, peak over AC RMS, and 0 when it is not defined. The waveforms are tested with
 * the processor. */
static void check_crest_factor(void)
{
  assert(nearly_equal(signal_crest_factor(1.4142136f, 1.0f), 1.4142136f,
                      1.0e-6f));
  /* ESP: Por debajo del piso de RMS de P y S, 1 mV o 1 mA, lo que queda es el
     residuo de restar la continua: un canal plano daría 1,00. La frontera
     es la de power_calculate(): el piso mismo todavía vale.
     ENG: Below the RMS floor of P and S, 1 mV or 1 mA, only the residue of subtracting the DC
     remains: a flat channel would give 1.00. The floor itself is still valid. */
  assert(signal_crest_factor(2.0f, 0.999e-3f) == 0.0f);
  assert(nearly_equal(signal_crest_factor(2.0f, 1.0e-3f), 2000.0f, 1.0e-1f));
  assert(signal_crest_factor(1.0f, 0.0f) == 0.0f);
  assert(signal_crest_factor(1.0f, -1.0f) == 0.0f);
  assert(signal_crest_factor(1.0f, NAN) == 0.0f);
  assert(signal_crest_factor(NAN, 1.0f) == 0.0f);
  assert(signal_crest_factor(INFINITY, 1.0f) == 0.0f);
}

/*! @brief ESP: Dos canales a 10 kHz, ventana de 2000 muestras y calibración
 *         identidad: las magnitudes salen en volts en el pin.
 * ENG: Two channels at 10 kHz, window of 2000 samples and identity calibration: the quantities are
 * in volts at the pin. */
static void quality_configs(SignalChannelConfig *configs)
{
  configs[0].sample_rate_hz = 10000.0f;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = POWER_TEST_COUNT;
  configs[0].calibration.gain = 1.0f;
  configs[0].calibration.offset = 0.0f;
  configs[1] = configs[0];
}

/*! @brief ESP: Llena una ventana del procesador: senoidal de 1 V de pico en la
 *         tensión y, en la corriente, cuadrada de 0,5 V en fase o, con
 *         `current_flat`, el reposo sin señal.
 * ENG: Fills a window of the processor: 1 V peak sine in the voltage and, in the current, a 0.5 V
 * square wave in phase or, with `current_flat`, the rest level without signal. */
static void fill_quality_window(uint16_t *samples, bool current_flat)
{
  const double pi = 3.14159265358979323846;
  const double codes_per_volt = 4095.0 / 3.3;
  uint32_t index;
  double angle;
  double current;

  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    angle = 2.0 * pi * 50.0 * (double)index / 10000.0;
    /* ESP: Por índice y no por el signo del seno: sin(pi) no da 0 exacto, y la
       mitad alta se quedaría con una muestra de más.
       ENG: By index and not by the sign of the sine: sin(pi) is not exactly 0, and the high half
       would get one extra sample. */
    current = ((index % 200U) < 100U) ? 0.5 : -0.5;
    if (current_flat)
    {
      current = 0.0;
    }
    samples[2U * index] =
        (uint16_t)lround((1.65 + sin(angle)) * codes_per_volt);
    samples[(2U * index) + 1U] =
        (uint16_t)lround((1.65 + current) * codes_per_volt);
  }
}

/*! @brief ESP: El procesador publica los armónicos de la corriente, del 2 al 15,
 *         en fracción de la fundamental, y el factor de cresta de cada canal
 *         (issue #31). Sin corriente, los armónicos quedan en 0 y su THD
 *         inválido.
 * ENG: The processor publishes current harmonics 2 to 15 as a fraction of the fundamental, and the
 * crest factor of each channel. Without current the harmonics are 0 and their THD is not valid. */
static void check_processor_quality_fields(void)
{
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  uint32_t completion_offset = 0U;
  uint32_t index;
  int flat;

  quality_configs(configs);
  for (flat = 0; flat < 2; flat++)
  {
    fill_quality_window(samples, flat == 1);
    assert(signal_processor_init(&processor, configs, 2U));
    assert(signal_processor_process_interleaved(&processor, samples,
                                                 POWER_TEST_COUNT,
                                                 &completion_offset));
    assert(signal_processor_take_power_quality(&processor, &quality));
    assert(nearly_equal(quality.voltage_crest_factor, 1.4142136f, 3.0e-3f));
    if (flat == 0)
    {
      assert(quality.current_thd_valid);
      assert(nearly_equal(quality.current_crest_factor, 1.0f, 1.0e-3f));
      /* ESP: h3 de la cuadrada, y nada en los pares.
       * ENG: h3 of the square wave, and nothing in the even ones. */
      assert(nearly_equal(quality.current_harmonic_ratio[1], 1.0f / 3.0f,
                          1.0e-3f));
      assert(quality.current_harmonic_ratio[0] < 0.01f);
      /* ESP: La cuadrada está en fase con la tensión.
       * ENG: The square wave is in phase with the voltage. */
      assert(nearly_equal(quality.power.fundamental_power_factor, 1.0f,
                          2.0e-3f));
    }
    else
    {
      assert(!quality.current_thd_valid);
      assert(quality.current_crest_factor == 0.0f);
      for (index = 0U; index < SIGNAL_HARMONIC_RATIO_COUNT; index++)
      {
        assert(quality.current_harmonic_ratio[index] == 0.0f);
      }
    }
  }
}

/*! @brief ESP: El factor de cresta se mide antes del retardo fraccionario.
 *
 *  La interpolación del retardo agrega rizado en los flancos: con la misma
 *  cuadrada en los dos canales y +50 µs en la corriente, el pico de la
 *  corriente salía un 27 % más alto que el de la tensión (revisión del
 *  PR #32). El retardo se activa en 100 V y 220 V con la fase validada.
 * ENG: The crest factor is measured before the fractional delay.
 * The interpolation adds ripple at the edges: with the same square wave on both channels and +50 µs
 * in the current, its peak was 27 % higher than that of the voltage.
 */
static void check_crest_factor_before_delay(void)
{
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  const double codes_per_volt = 4095.0 / 3.3;
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  uint32_t completion_offset = 0U;
  uint32_t index;
  uint16_t code;
  int window;

  quality_configs(configs);
  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    code = (uint16_t)lround(
        (1.65 + (((index % 200U) < 100U) ? 0.5 : -0.5)) * codes_per_volt);
    samples[2U * index] = code;
    samples[(2U * index) + 1U] = code;
  }

  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_set_current_delay_us(&processor, 50.0f, true));
  /* ESP: Dos ventanas de entrada: la primera se lleva el cebado del retardo.
   * ENG: Two input windows: the first one takes the priming of the delay. */
  for (window = 0; window < 2; window++)
  {
    (void)signal_processor_process_interleaved(&processor, samples,
                                               POWER_TEST_COUNT,
                                               &completion_offset);
  }
  assert(signal_processor_take_power_quality(&processor, &quality));
  assert(nearly_equal(quality.voltage_crest_factor, 1.0f, 1.0e-2f));
  assert(nearly_equal(quality.current_crest_factor, 1.0f, 1.0e-2f));
}

/*! @brief ESP: La triangular da raíz de 3 en los dos canales: el pico de los
 *         códigos crudos y el RMS de alterna del acumulador salen de la misma
 *         ventana. Los picos caen en muestras.
 * ENG: The triangular wave gives the square root of 3 on both channels. The peaks fall on samples. */
static void check_crest_factor_triangle(void)
{
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  const double codes_per_volt = 4095.0 / 3.3;
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  uint32_t completion_offset = 0U;
  uint32_t index;
  uint16_t code;
  double triangle;

  quality_configs(configs);
  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    triangle = (4.0 * fabs(((double)(index % 200U) / 200.0) - 0.5)) - 1.0;
    code = (uint16_t)lround((1.65 + (0.8 * triangle)) * codes_per_volt);
    samples[2U * index] = code;
    samples[(2U * index) + 1U] = code;
  }
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_process_interleaved(&processor, samples,
                                               POWER_TEST_COUNT,
                                               &completion_offset));
  assert(signal_processor_take_power_quality(&processor, &quality));
  assert(nearly_equal(quality.voltage_crest_factor, 1.7320508f, 3.0e-3f));
  assert(nearly_equal(quality.current_crest_factor, 1.7320508f, 3.0e-3f));
}

/*! @brief ESP: Verifica la histéresis adaptativa: rebote cerca de cero, fases
 *  iniciales a ambos lados del cruce y vector de Nyquist sin hold-off.
 * ENG: Checks the adaptive hysteresis: bounce near zero, initial phases on both sides of the
 * crossing and Nyquist vector without hold-off. */
static void check_frequency_stability(void)
{
  const double pi = 3.14159265358979323846;
  const float nyquist_negative[] = {
      -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f};
  const float nyquist_positive[] = {
      1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f};
  const float phases[] = {-2.5f, -1.0f, -0.2f, 0.0f, 0.2f, 1.0f, 2.5f};
  static float signal[POWER_TEST_COUNT];
  uint32_t index;
  uint32_t phase_index;

  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    signal[index] = (float)(0.5 * sin(2.0 * pi * 50.0 * (double)index /
                                      10000.0));
  }
  signal[200] = -0.002f;
  signal[201] = 0.003f;
  signal[202] = -0.001f;
  signal[203] = 0.015f;
  assert(nearly_equal(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
                      50.0f, 0.05f));

  for (phase_index = 0U;
       phase_index < (sizeof(phases) / sizeof(phases[0]));
       phase_index++)
  {
    for (index = 0U; index < POWER_TEST_COUNT; index++)
    {
      signal[index] = (float)(0.5 * sin((2.0 * pi * 50.0 * (double)index /
                                         10000.0) +
                                        (double)phases[phase_index]));
    }
    assert(nearly_equal(
        frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f), 50.0f,
        0.05f));
  }
  assert(nearly_equal(frequency_estimate(nyquist_negative, 7U, 1000.0f),
                      500.0f, 1.0e-3f));
  assert(nearly_equal(frequency_estimate(nyquist_positive, 8U, 1000.0f),
                      500.0f, 1.0e-3f));
}

/*! @brief ESP: Genera ondas periódicas sintéticas (seno, cuadrada, triangular y con
 *  armónicos 5.º o 7.º) para verificar que la regularidad del 5 % no las
 *  rechace (issue #41).
 * ENG: Generates synthetic periodic waves (sine, square, triangular and with 5th or 7th harmonic)
 * to check that the 5 % regularity does not reject them. */
static void check_regular_waveforms_valid(void)
{
  const double pi = 3.14159265358979323846;
  const float freqs[] = {30.0f, 50.0f, 100.0f};
  const float phases[] = {0.0f, 0.8f, 2.3f};
  static float signal[POWER_TEST_COUNT];
  uint32_t f_idx;
  uint32_t ph_idx;
  uint32_t i;

  for (f_idx = 0U; f_idx < 3U; f_idx++)
  {
    for (ph_idx = 0U; ph_idx < 3U; ph_idx++)
    {
      for (i = 0U; i < POWER_TEST_COUNT; i++)
      {
        double angle = (2.0 * pi * (double)freqs[f_idx] * (double)i / 10000.0) +
                       (double)phases[ph_idx];
        signal[i] = (float)sin(angle);
      }
      assert(nearly_equal(
          frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
          freqs[f_idx], 0.05f));
    }
  }

  /* ESP: Cuadrada 50 Hz, triangular 50 Hz, y 50 Hz con 5.º (15 %) y 7.º (14,3 %).
   * ENG: 50 Hz square, 50 Hz triangular, and 50 Hz with 5th (15 %) and 7th (14.3 %). */
  for (i = 0U; i < POWER_TEST_COUNT; i++)
  {
    signal[i] = ((i % 200U) < 100U) ? 1.0f : -1.0f;
  }
  assert(nearly_equal(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
                      50.0f, 0.05f));
  for (i = 0U; i < POWER_TEST_COUNT; i++)
  {
    double angle = 2.0 * pi * 50.0 * (double)i / 10000.0;
    signal[i] = (float)((2.0 / pi) * asin(sin(angle)));
  }
  assert(nearly_equal(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
                      50.0f, 0.05f));
  for (ph_idx = 0U; ph_idx < 3U; ph_idx++)
  {
    for (i = 0U; i < POWER_TEST_COUNT; i++)
    {
      double angle = (2.0 * pi * 50.0 * (double)i / 10000.0) +
                     (double)phases[ph_idx];
      signal[i] = (float)(sin(angle) + (0.15 * sin(5.0 * angle + 0.4)));
    }
    assert(nearly_equal(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
                        50.0f, 0.05f));
    for (i = 0U; i < POWER_TEST_COUNT; i++)
    {
      double angle = (2.0 * pi * 50.0 * (double)i / 10000.0) +
                     (double)phases[ph_idx];
      signal[i] = (float)(sin(angle) + (0.143 * sin(7.0 * angle + 0.9)));
    }
    assert(nearly_equal(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
                        50.0f, 0.05f));
  }
}

/*! @brief ESP: Llena una señal cuadrada periódica con períodos alternos p1 y p2.
 * ENG: Fills a periodic square signal with alternating periods p1 and p2. */
static void fill_alternating_square(float *signal, uint32_t count,
                                    uint32_t period_a, uint32_t period_b)
{
  uint32_t index = 0U;
  uint32_t toggle = 0U;

  while (index < count)
  {
    uint32_t period = ((toggle % 2U) == 0U) ? period_a : period_b;
    uint32_t half = period / 2U;
    uint32_t step;

    for (step = 0U; (step < period) && (index < count); step++)
    {
      signal[index] = (step < half) ? 1.0f : -1.0f;
      index++;
    }
    toggle++;
  }
}

/*! @brief ESP: Verifica dispersión admitida (3 %), rechazada (6 %), menos de 3
 *  cruces, picos falsos y ruido solo en frequency_estimate() (issue #41).
 * ENG: Checks accepted (3 %) and rejected (6 %) spread, fewer than 3 crossings, false peaks and
 * noise alone in frequency_estimate(). */
static void check_frequency_regularity(void)
{
  const double pi = 3.14159265358979323846;
  const float two_crossings[] = {-1.0f, 1.0f, -1.0f, 1.0f, -1.0f};
  static float signal[POWER_TEST_COUNT];
  uint32_t state = 0x12345678UL;
  uint32_t win;
  uint32_t i;
  float mean;

  check_regular_waveforms_valid();

  /* ESP: Solo 2 cruces ascendentes: debe devolver 0 Hz.
   * ENG: Only 2 rising crossings: it must return 0 Hz. */
  assert(frequency_estimate(two_crossings, 5U, 1000.0f) == 0.0f);

  /* ESP: Períodos alternos 197 y 203 (dispersión 3,0 % <= 5 %): válida ~50 Hz.
   * ENG: Alternating periods 197 and 203 (spread 3.0 % <= 5 %): valid, ~50 Hz. */
  fill_alternating_square(signal, POWER_TEST_COUNT, 197U, 203U);
  mean = signal_calculate_dc_offset(signal, POWER_TEST_COUNT);
  signal_remove_dc_offset(signal, POWER_TEST_COUNT, mean);
  assert(nearly_equal(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f),
                      50.0f, 0.25f));

  /* ESP: Períodos alternos 194 y 206 (dispersión 6,0 % > 5 %): inválida -> 0 Hz.
   * ENG: Alternating periods 194 and 206 (spread 6.0 % > 5 %): not valid -> 0 Hz. */
  fill_alternating_square(signal, POWER_TEST_COUNT, 194U, 206U);
  mean = signal_calculate_dc_offset(signal, POWER_TEST_COUNT);
  signal_remove_dc_offset(signal, POWER_TEST_COUNT, mean);
  assert(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f) == 0.0f);

  /* ESP: Senoidal de 50 Hz con pico falso que parte un período en dos -> 0 Hz.
   * ENG: 50 Hz sine with a false peak that splits a period in two -> 0 Hz. */
  for (i = 0U; i < POWER_TEST_COUNT; i++)
  {
    signal[i] = (float)sin(2.0 * pi * 50.0 * (double)i / 10000.0);
  }
  signal[549] = -0.35f;
  signal[550] = 0.25f;
  signal[551] = -0.35f;
  assert(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f) == 0.0f);

  /* ESP: Ruido pseudoaleatorio solo (varias ventanas): debe devolver 0 Hz.
   * ENG: Pseudorandom noise alone (several windows): it must return 0 Hz. */
  for (win = 0U; win < 5U; win++)
  {
    for (i = 0U; i < POWER_TEST_COUNT; i++)
    {
      state = (1664525UL * state) + 1013904223UL;
      signal[i] = ((float)(state >> 16) / 32768.0f) - 1.0f;
    }
    mean = signal_calculate_dc_offset(signal, POWER_TEST_COUNT);
    signal_remove_dc_offset(signal, POWER_TEST_COUNT, mean);
    assert(frequency_estimate(signal, POWER_TEST_COUNT, 10000.0f) == 0.0f);
  }
}

/*! @brief ESP: Llena una ventana de 2 canales con senoidales de 50 Hz dadas como
 *  fracción de pico respecto del fondo de escala, más 3.er armónico del 10 %
 *  en cada canal, y procesa la ventana.
 * ENG: Fills a 2-channel window with 50 Hz sines given as a peak fraction of full scale, plus a 10
 * % 3rd harmonic on each channel, and processes it. */
static void run_fs_window(SignalProcessor *processor, float v_fs_frac,
                          float i_fs_frac, AdcRmsResult results[2],
                          SignalPowerQualityResult *quality)
{
  const double pi = 3.14159265358979323846;
  const double rest = 2047.5;
  const double half_span = 2047.5;
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  uint32_t offset = 0U;
  uint32_t i;

  for (i = 0U; i < POWER_TEST_COUNT; i++)
  {
    double angle = 2.0 * pi * 50.0 * (double)i / 10000.0;
    double wave = sin(angle) + (0.10 * sin(3.0 * angle));
    double v_code = rest + ((double)v_fs_frac * half_span * wave);
    double i_code = rest + ((double)i_fs_frac * half_span * wave);

    samples[2U * i] = (uint16_t)lround(v_code);
    samples[(2U * i) + 1U] = (uint16_t)lround(i_code);
  }
  assert(signal_processor_process_interleaved(processor, samples,
                                              POWER_TEST_COUNT, &offset));
  assert(signal_processor_take_results(processor, results, 2U));
  assert(signal_processor_take_power_quality(processor, quality));
}

/*! @brief ESP: Comprueba que todas las barras de armónicos de I estén en cero.
 * ENG: Checks that all the harmonic bars of I are zero. */
static void assert_bars_zero(const SignalPowerQualityResult *quality)
{
  uint32_t i;

  for (i = 0U; i < SIGNAL_HARMONIC_RATIO_COUNT; i++)
  {
    assert(quality->current_harmonic_ratio[i] == 0.0f);
  }
}

/*! @brief ESP: Histéresis de corriente (2 %/2,5 % fundamental y FC; 20 %/25 % THD).
 * ENG: Current hysteresis (2 %/2.5 % fundamental and CF; 20 %/25 % THD). */
static void check_current_threshold_hysteresis(SignalProcessor *processor)
{
  AdcRmsResult res[2];
  SignalPowerQualityResult q;

  /* ESP: Tensión en 60 % FS; corriente sube 1,5 % -> 2,2 % -> 2,8 % -> baja 2,2 % -> 1,8 % -> 2,2 %.
   * ENG: Voltage at 60 % FS; current goes 1.5 % -> 2.2 % -> 2.8 % -> 2.2 % -> 1.8 % -> 2.2 %. */
  run_fs_window(processor, 0.60f, 0.015f, res, &q);
  assert(!q.power.fundamental_valid);
  assert(q.current_crest_factor == 0.0f);
  assert(!q.current_thd_valid);
  assert_bars_zero(&q);

  run_fs_window(processor, 0.60f, 0.022f, res, &q);
  assert(!q.power.fundamental_valid);
  assert(q.current_crest_factor == 0.0f);

  run_fs_window(processor, 0.60f, 0.028f, res, &q);
  assert(q.power.fundamental_valid);
  assert(q.current_crest_factor > 1.2f);
  assert(!q.current_thd_valid);

  run_fs_window(processor, 0.60f, 0.022f, res, &q);
  assert(q.power.fundamental_valid);
  assert(q.current_crest_factor > 1.2f);

  run_fs_window(processor, 0.60f, 0.018f, res, &q);
  assert(!q.power.fundamental_valid);
  assert(q.current_crest_factor == 0.0f);

  run_fs_window(processor, 0.60f, 0.022f, res, &q);
  assert(!q.power.fundamental_valid);
  assert(q.current_crest_factor == 0.0f);

  /* ESP: THDi y barras (harmonics[0] ≈ sqrt(1,5)*pico FS): 7 % (~8,6 %) ->
   * 9 % (~11,0 %) -> 11 % (~13,5 %) -> 9 % (~11,0 %) -> 7 % (~8,6 %).
   * ENG: THDi and bars (harmonics[0] ≈ sqrt(1.5)*peak FS): 7 % (~8.6 %) -> 9 % (~11.0 %) -> 11 %
   * (~13.5 %) -> 9 % (~11.0 %) -> 7 % (~8.6 %). */
  run_fs_window(processor, 0.60f, 0.07f, res, &q);
  assert(q.power.fundamental_valid);
  assert(!q.current_thd_valid);
  assert_bars_zero(&q);

  run_fs_window(processor, 0.60f, 0.09f, res, &q);
  assert(!q.current_thd_valid);
  assert_bars_zero(&q);

  run_fs_window(processor, 0.60f, 0.11f, res, &q);
  assert(q.current_thd_valid);
  assert(nearly_equal(q.current_harmonic_ratio[1], 0.10f, 0.005f));

  run_fs_window(processor, 0.60f, 0.09f, res, &q);
  assert(q.current_thd_valid);
  assert(nearly_equal(q.current_harmonic_ratio[1], 0.10f, 0.005f));

  run_fs_window(processor, 0.60f, 0.07f, res, &q);
  assert(!q.current_thd_valid);
  assert_bars_zero(&q);
}

/*! @brief ESP: Histéresis de tensión, reset y cambio de calibración (issue #41).
 * ENG: Voltage hysteresis, reset and calibration change. */
static void check_relative_thresholds_hysteresis(void)
{
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  Calibration new_cal = {100.0f, -165.0f};
  AdcRmsResult res[2];
  SignalPowerQualityResult q;

  configs[0].sample_rate_hz = 10000.0f;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = POWER_TEST_COUNT;
  configs[0].calibration.gain = 80.0f;
  configs[0].calibration.offset = -80.0f * 1.65f;
  configs[1] = configs[0];
  configs[1].calibration.gain = 10.0f;
  configs[1].calibration.offset = -10.0f * 1.65f;

  assert(signal_processor_init(&processor, configs, 2U));
  check_current_threshold_hysteresis(&processor);

  /* ESP: Tensión: 1,5 % -> 2,2 % -> 7 % -> 11 % -> 9 % -> 7 % -> 2,2 % -> 1,8 %.
   * ENG: Voltage: 1.5 % -> 2.2 % -> 7 % -> 11 % -> 9 % -> 7 % -> 2.2 % -> 1.8 %. */
  assert(signal_processor_init(&processor, configs, 2U));
  run_fs_window(&processor, 0.015f, 0.50f, res, &q);
  assert(res[0].frequency_hz == 0.0f);
  assert(q.voltage_crest_factor == 0.0f);
  assert(!q.voltage_thd_valid);
  assert(!q.current_thd_valid);
  assert(!q.power.fundamental_valid);

  run_fs_window(&processor, 0.022f, 0.50f, res, &q);
  assert(res[0].frequency_hz == 0.0f);
  assert(q.voltage_crest_factor == 0.0f);

  run_fs_window(&processor, 0.07f, 0.50f, res, &q);
  assert(nearly_equal(res[0].frequency_hz, 50.0f, 0.25f));
  assert(q.voltage_crest_factor > 1.2f);
  assert(q.power.fundamental_valid);
  assert(!q.voltage_thd_valid);
  assert(q.current_thd_valid);

  run_fs_window(&processor, 0.11f, 0.50f, res, &q);
  assert(q.voltage_thd_valid);
  run_fs_window(&processor, 0.09f, 0.50f, res, &q);
  assert(q.voltage_thd_valid);
  run_fs_window(&processor, 0.07f, 0.50f, res, &q);
  assert(!q.voltage_thd_valid);
  run_fs_window(&processor, 0.022f, 0.50f, res, &q);
  assert(nearly_equal(res[0].frequency_hz, 50.0f, 0.25f));
  assert(q.voltage_crest_factor > 1.2f);
  run_fs_window(&processor, 0.018f, 0.50f, res, &q);
  assert(res[0].frequency_hz == 0.0f);
  assert(q.voltage_crest_factor == 0.0f);

  /* ESP: Reset reinicia la histéresis: activo en 11 % FS -> reset -> 9 % FS queda inactivo.
   * ENG: Reset clears the hysteresis: active at 11 % FS -> reset -> inactive at 9 % FS. */
  run_fs_window(&processor, 0.60f, 0.11f, res, &q);
  assert(q.current_thd_valid);
  signal_processor_reset(&processor);
  run_fs_window(&processor, 0.60f, 0.09f, res, &q);
  assert(!q.current_thd_valid);

  /* ESP: Cambio de calibración reinicia histéresis y recalcula el umbral por el nuevo FS.
   * ENG: A calibration change clears the hysteresis and recalculates the threshold with the new FS. */
  run_fs_window(&processor, 0.60f, 0.11f, res, &q);
  assert(q.current_thd_valid);
  assert(signal_processor_set_channel_calibration(&processor, 1U, &new_cal));
  run_fs_window(&processor, 0.60f, 0.09f, res, &q);
  assert(!q.current_thd_valid);
  run_fs_window(&processor, 0.60f, 0.11f, res, &q);
  assert(q.current_thd_valid);
}

/*! @brief ESP: Llena una ventana con senoidal continua y picos aislados opcionales
 *  cerca de cruces por cero, como en la AFE sin filtro RC (issue #41).
 * ENG: Fills a window with a continuous sine and optional isolated peaks near the zero crossings,
 * as in the AFE without RC filter. */
static void run_lpf_window(SignalProcessor *processor, uint32_t first_sample,
                           double freq_hz, double v_fs_frac, double i_fs_frac,
                           double spike_counts, AdcRmsResult results[2],
                           SignalPowerQualityResult *quality)
{
  const double pi = 3.14159265358979323846;
  const double rest = 2047.5;
  const double half_span = 2047.5;
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  uint32_t offset = 0U;
  uint32_t i;

  for (i = 0U; i < POWER_TEST_COUNT; i++)
  {
    double angle = 2.0 * pi * freq_hz * (double)(first_sample + i) / 10000.0;
    double v_code = rest + (v_fs_frac * half_span * sin(angle));
    double i_code = rest + (i_fs_frac * half_span * sin(angle));

    if ((spike_counts > 0.0) && ((i % 400U) == 202U))
    {
      v_code -= spike_counts;
    }
    else if ((spike_counts > 0.0) && ((i % 400U) == 100U))
    {
      v_code += spike_counts;
    }
    samples[2U * i] = (uint16_t)lround(v_code);
    samples[(2U * i) + 1U] = (uint16_t)lround(i_code);
  }
  assert(signal_processor_process_interleaved(processor, samples,
                                              POWER_TEST_COUNT, &offset));
  assert(signal_processor_take_results(processor, results, 2U));
  assert(signal_processor_take_power_quality(processor, quality));
}

/*! @brief ESP: Pasabajos de 150 Hz continuo para cruces por cero de f (issue #41).
 * ENG: Continuous 150 Hz low-pass filter for the zero crossings of f. */
static void check_frequency_lpf_noisy_signal(void)
{
  static uint16_t noise_samples[POWER_TEST_COUNT * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  AdcRmsResult res[2];
  SignalPowerQualityResult q;
  uint32_t state = 0xCAFEBABEUL;
  uint32_t offset = 0U;
  uint32_t win;
  uint32_t i;

  configs[0].sample_rate_hz = 10000.0f;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = POWER_TEST_COUNT;
  configs[0].calibration.gain = 80.0f;
  configs[0].calibration.offset = -80.0f * 1.65f;
  configs[1] = configs[0];
  configs[1].calibration.gain = 10.0f;
  configs[1].calibration.offset = -10.0f * 1.65f;
  assert(signal_processor_init(&processor, configs, 2U));

  /* ESP: 9,5 % FS en tensión (194 cuentas pico) con picos de 80 cuentas: 3 ventanas.
   * ENG: 9.5 % FS in voltage (194 counts peak) with peaks of 80 counts: 3 windows. */
  for (win = 0U; win < 3U; win++)
  {
    run_lpf_window(&processor, win * POWER_TEST_COUNT, 50.0, 0.095, 0.16,
                   80.0, res, &q);
    assert(nearly_equal(res[0].frequency_hz, 50.0f, 0.15f));
    assert(q.power.fundamental_valid);
  }

  /* ESP: Continuidad a 100 Hz (2 ventanas seguidas) sin arrastre de transitorio.
   * ENG: Continuity at 100 Hz (2 windows in a row) without carrying a transient. */
  assert(signal_processor_init(&processor, configs, 2U));
  for (win = 0U; win < 2U; win++)
  {
    run_lpf_window(&processor, win * POWER_TEST_COUNT, 100.0, 0.50, 0.25,
                   0.0, res, &q);
    assert(nearly_equal(res[0].frequency_hz, 100.0f, 0.05f));
  }

  /* ESP: Ruido solo (~0,8 % FS): debe seguir devolviendo 0 Hz e invalidar FP1.
   * ENG: Noise alone (~0.8 % FS): it must still return 0 Hz and invalidate PF1. */
  for (win = 0U; win < 2U; win++)
  {
    for (i = 0U; i < POWER_TEST_COUNT; i++)
    {
      int32_t delta;

      state = (1664525UL * state) + 1013904223UL;
      delta = (int32_t)(state >> 27) - 16;
      noise_samples[2U * i] = (uint16_t)(2048 + delta);
      noise_samples[(2U * i) + 1U] = 2048U;
    }
    assert(signal_processor_process_interleaved(
        &processor, noise_samples, POWER_TEST_COUNT, &offset));
    assert(signal_processor_take_results(&processor, res, 2U));
    assert(signal_processor_take_power_quality(&processor, &q));
    assert(res[0].frequency_hz == 0.0f);
    assert(!q.power.fundamental_valid);
  }

  /* ESP: Reset reinicia el estado y omite el transitorio inicial en la 1.ª ventana.
   * ENG: Reset clears the state and skips the initial transient in the 1st window. */
  signal_processor_reset(&processor);
  run_lpf_window(&processor, 0U, 50.0, 0.095, 0.16, 80.0, res, &q);
  assert(nearly_equal(res[0].frequency_hz, 50.0f, 0.15f));
}

/*! @brief ESP: Verifica el truncamiento a períodos enteros y sus casos límite.
 * ENG: Checks the trimming to whole periods and its limit cases. */
static void check_coherent_sample_count(void)
{
  assert(signal_coherent_sample_count(2000U, 10000.0f, 50.25f) == 1990U);
  assert(signal_coherent_sample_count(2000U, 10000.0f, 50.0f) == 2000U);
  assert(signal_coherent_sample_count(2000U, 10000.0f, 0.0f) == 2000U);
  assert(signal_coherent_sample_count(2000U, 10000.0f, NAN) == 2000U);
  assert(signal_coherent_sample_count(2000U, 10000.0f, 5000.0f) == 2000U);
  assert(signal_coherent_sample_count(2000U, 0.0f, 50.0f) == 2000U);
  assert(signal_coherent_sample_count(1U, 10000.0f, 50.0f) == 1U);
  /* ESP: Menos de 2 ciclos enteros (K < 2): se conserva la ventana completa.
   * ENG: Fewer than 2 whole cycles (K < 2): the whole window is kept. */
  assert(signal_coherent_sample_count(2000U, 10000.0f, 5.0f) == 2000U);
  assert(signal_coherent_sample_count(2000U, 10000.0f, 9.5f) == 2000U);
}

/*! @brief ESP: Verifica que un canal con RMS bajo el piso anula P, S, FP y N.
 * ENG: Checks that a channel with RMS below the floor sets P, S, PF and N to zero. */
static void check_power_rms_floor(void)
{
  const float quiet_voltage[] = {0.5f, -0.5f, 0.5f, -0.5f};
  const float noisy_idle_current[] = {0.0004f, -0.0004f, 0.0004f, -0.0004f};
  const float low_current[] = {0.0011f, -0.0011f, 0.0011f, -0.0011f};
  const float zero_current[] = {0.0f, 0.0f, 0.0f, 0.0f};
  PowerMeasurement power;

  power_calculate(&power, quiet_voltage, noisy_idle_current, 4U);
  assert(power.active_power == 0.0f);
  assert(power.apparent_power == 0.0f);
  assert(power.power_factor == 0.0f);
  assert(power.nonactive_power == 0.0f);
  power_calculate(&power, quiet_voltage, zero_current, 4U);
  assert(power.active_power == 0.0f);
  assert(power.apparent_power == 0.0f);
  assert(power.power_factor == 0.0f);
  assert(power.nonactive_power == 0.0f);
  power_calculate(&power, noisy_idle_current, quiet_voltage, 4U);
  assert(power.apparent_power == 0.0f);
  power_calculate(&power, quiet_voltage, low_current, 4U);
  assert(isfinite(power.active_power) && isfinite(power.apparent_power));
  assert(isfinite(power.power_factor) && isfinite(power.nonactive_power));
  assert(nearly_equal(power.apparent_power, 0.5f * 0.0011f, 1.0e-6f));
  assert(nearly_equal(power.power_factor, 1.0f, 1.0e-4f));
}

enum
{
  PROCESSOR_CASE_OFFSET_CODE = 2048,
  PROCESSOR_CASE_VOLTAGE_CODES = 1000,
  PROCESSOR_CASE_CURRENT_CODES = 500,
  PROCESSOR_CASE_PHASE_COUNT = 12
};

/* ESP: Tolerancia absoluta de THD con ventana completa y frecuencia no coherente
 * (50,25 Hz). Distingue el radio 2 (error 3e-5 a 50,25 Hz en el barrido) del radio 1
 * (2,7e-4); ver informe de la tarea 2. La frontera H09 usa 0,005.
 * ENG: Absolute THD tolerance with the whole window and a non-coherent frequency (50.25 Hz). It
 * tells radius 2 (error 3e-5) from radius 1 (2.7e-4). The frequency limits use 0.005. */
#define HARMONIC_THD_TOLERANCE 1.5e-4f

/*! @brief ESP: Cuantiza un caso sintético a códigos ADC, lo procesa con
 *  signal_processor (una ventana de 2000 pares) y devuelve calidad de
 *  potencia. v = V1*sin(wt+psi) + V3*sin(3(wt+psi)) e
 *  i = I1*sin(wt+psi-phi) + I3*sin(3(wt+psi)); amplitudes en fracción de
 *  PROCESSOR_CASE_*_CODES.
 * ENG: Quantizes a synthetic case to ADC codes, processes it with signal_processor (a window of
 * 2000 pairs) and returns the power quality. v = V1*sin(wt+psi) + V3*sin(3(wt+psi)) and i =
 * I1*sin(wt+psi-phi) + I3*sin(3(wt+psi)); amplitudes as a fraction of PROCESSOR_CASE_*_CODES. */
static void run_processor_case(float frequency_hz, float initial_phase,
                               float phi_radians, float voltage_third,
                               float current_third,
                               SignalPowerQualityResult *quality)
{
  const double pi = 3.14159265358979323846;
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2] = {
      {10000.0f, 3.3f, 4095U, POWER_TEST_COUNT, {1.0f, 0.0f}},
      {10000.0f, 3.3f, 4095U, POWER_TEST_COUNT, {1.0f, 0.0f}}};
  uint32_t completion_offset = 0U;
  uint32_t index;

  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    double angle = (2.0 * pi * (double)frequency_hz * (double)index /
                    10000.0) + (double)initial_phase;
    double voltage = (double)PROCESSOR_CASE_VOLTAGE_CODES *
                     (sin(angle) + ((double)voltage_third * sin(3.0 * angle)));
    double current = (double)PROCESSOR_CASE_CURRENT_CODES *
                     (sin(angle - (double)phi_radians) +
                      ((double)current_third * sin(3.0 * angle)));
    samples[2U * index] =
        (uint16_t)lround((double)PROCESSOR_CASE_OFFSET_CODE + voltage);
    samples[(2U * index) + 1U] =
        (uint16_t)lround((double)PROCESSOR_CASE_OFFSET_CODE + current);
  }
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_process_interleaved(&processor, samples,
                                               POWER_TEST_COUNT,
                                               &completion_offset));
  assert(signal_processor_take_power_quality(&processor, quality));
}

/*! @brief ESP: H09: 30,0 Hz y 100,0 Hz con 3.er armónico al 10 % deben dar THD
 *  válida y 0,10 ± 0,005 aunque la estimación de frecuencia caiga bajo la
 *  frontera nominal.
 * ENG: 30.0 Hz and 100.0 Hz with 10 % 3rd harmonic must give a valid THD of 0.10 ± 0.005 even if
 * the frequency estimate falls below the nominal limit. */
static void check_fundamental_boundaries(void)
{
  const float boundary_hz[] = {30.0f, 100.0f};
  const float phases[] = {0.0f, 0.7f, 2.1f};
  uint32_t frequency_index;
  uint32_t phase_index;

  for (frequency_index = 0U; frequency_index < 2U; frequency_index++)
  {
    for (phase_index = 0U; phase_index < 3U; phase_index++)
    {
      SignalPowerQualityResult quality;

      run_processor_case(boundary_hz[frequency_index], phases[phase_index],
                         0.3f, 0.10f, 0.0f, &quality);
      assert(quality.voltage_thd_valid);
      assert(nearly_equal(quality.voltage_thd, 0.10f, 0.005f));
      assert(quality.power.fundamental_valid);
    }
  }
}

/*! @brief ESP: 50,25 Hz (10,05 ciclos en la ventana) en doce fases: P, S, FP, Q1 y
 *  D comparten el prefijo coherente y coinciden con los valores analíticos;
 *  la THD usa la ventana completa y se verifica con su propia tolerancia.
 * ENG: 50.25 Hz (10.05 cycles in the window) in twelve phases: P, S, PF, Q1 and D share the
 * coherent prefix and match the analytical values; the THD uses the whole window and has its own
 * tolerance. */
static void check_noncoherent_window(void)
{
  const float phi = 0.5f;
  const float v3 = 0.10f;
  const float i3 = 0.05f;
  const float k = 3.3f / 4095.0f;
  const float v1 = (float)PROCESSOR_CASE_VOLTAGE_CODES * k / 1.41421356f;
  const float i1 = (float)PROCESSOR_CASE_CURRENT_CODES * k / 1.41421356f;
  const float v_rms = v1 * sqrtf(1.0f + (v3 * v3));
  const float i_rms = i1 * sqrtf(1.0f + (i3 * i3));
  const float expected_s = v_rms * i_rms;
  const float expected_p = (v1 * i1 * cosf(phi)) + (v1 * v3 * i1 * i3);
  const float expected_q1 = v1 * i1 * sinf(phi);
  const float expected_n = sqrtf((expected_s * expected_s) -
                                 (expected_p * expected_p));
  const float expected_d = sqrtf((expected_n * expected_n) -
                                 (expected_q1 * expected_q1));
  uint32_t phase_index;

  assert(signal_coherent_sample_count(POWER_TEST_COUNT, 10000.0f, 50.25f) ==
         1990U);
  for (phase_index = 0U; phase_index < PROCESSOR_CASE_PHASE_COUNT;
       phase_index++)
  {
    SignalPowerQualityResult quality;
    float psi = (float)phase_index * (6.2831853f /
                                      (float)PROCESSOR_CASE_PHASE_COUNT);

    run_processor_case(50.25f, psi, phi, v3, i3, &quality);
    assert(nearly_equal(quality.power.apparent_power, expected_s,
                        1.0e-3f * expected_s));
    assert(nearly_equal(quality.power.active_power, expected_p,
                        1.0e-3f * expected_s));
    assert(nearly_equal(quality.power.power_factor, expected_p / expected_s,
                        1.0e-3f));
    assert(quality.power.fundamental_valid);
    assert(nearly_equal(quality.power.fundamental_reactive_power,
                        expected_q1, 2.0e-3f * expected_s));
    assert(nearly_equal(quality.power.distortion_power, expected_d,
                        5.0e-3f * expected_s));
    assert(quality.voltage_thd_valid);
    assert(nearly_equal(quality.voltage_thd, v3, HARMONIC_THD_TOLERANCE));
  }
}

/*! @brief ESP: Verifica decodificación, antirrebote, respaldo lógico e invalidación
 *  del selector físico de rango y la actualización de calibración en SignalProcessor.
 * ENG: Checks decoding, debounce, logical backup and invalidation of the physical range selector,
 * and the calibration update in SignalProcessor. */
static void check_range_selector(void)
{
  RangeSelector selector;
  Calibration cal;
  VoltageRangeId new_range = VOLTAGE_RANGE_ADC_DIRECT;
  bool updated;
  SignalProcessor processor;
  SignalChannelConfig configs[2];

  /* ESP: 1. Init fija 10 V, gain = 10.0 / 1.65, offset = -10.0, pero posición inválida
   * ENG: 1. Init sets 10 V, gain = 10.0 / 1.65, offset = -10.0, but invalid position */
  range_selector_init(&selector);
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_10V);
  assert(!range_selector_is_position_valid(&selector));
  range_selector_get_calibration(VOLTAGE_RANGE_10V, &cal);
  assert(nearly_equal(cal.gain, 10.0f / 1.65f, 1.0e-5f));
  assert(nearly_equal(cal.offset, -10.0f, 1.0e-5f));

  /* ESP: 2. active_low_mask = 0x01 (D2 / 0,1 V): t=10 y t=29 -> false, t=40 -> true
   * ENG: 2. active_low_mask = 0x01 (D2 / 0.1 V): t=10 and t=29 -> false, t=40 -> true */
  updated = range_selector_update(&selector, 0x01U, 10U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));

  updated = range_selector_update(&selector, 0x01U, 29U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));

  updated = range_selector_update(&selector, 0x01U, 40U, &new_range);
  assert(updated);
  assert(new_range == VOLTAGE_RANGE_0V1);
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_0V1);
  assert(range_selector_is_position_valid(&selector));

  /* ESP: Subsecuente llamada en el mismo estado no vuelve a disparar true
   * ENG: A later call in the same state does not return true again */
  updated = range_selector_update(&selector, 0x01U, 50U, &new_range);
  assert(!updated);
  assert(range_selector_is_position_valid(&selector));

  /* ESP: 3. Al iniciar con active_low_mask = 0x00U, queda en 10 V pero inválido;
   *    tras 100 ms + 30 ms se mantiene ese respaldo y sigue inválido.
   * ENG: 3. Starting with active_low_mask = 0x00U, it stays at 10 V but invalid; after 100 ms + 30
   * ms it keeps that backup and is still invalid. */
  range_selector_init(&selector);
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_10V);
  assert(!range_selector_is_position_valid(&selector));
  updated = range_selector_update(&selector, 0x00U, 10U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  updated = range_selector_update(&selector, 0x00U, 150U, &new_range);
  assert(!updated);
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_10V);
  assert(!range_selector_is_position_valid(&selector));

  /* ESP: 4. Desde rango activo (0,1 V), abrir todos los contactos invalida inmediatamente.
   *    Si una posición única aparece antes de 100 ms, se acepta tras 30 ms estables;
   *    si sigue abierto 100 ms, vuelve a 10 V y permanece inválido.
   * ENG: 4. From an active range (0.1 V), opening all contacts invalidates at once. If a single
   * position appears before 100 ms, it is accepted after 30 stable ms; if it stays open 100 ms, it
   * returns to 10 V and remains invalid. */
  updated = range_selector_update(&selector, 0x01U, 200U, &new_range);
  assert(!updated);
  updated = range_selector_update(&selector, 0x01U, 235U, &new_range);
  assert(updated);
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_0V1);
  assert(range_selector_is_position_valid(&selector));

  /* ESP: Abrimos contactos a t=240 ms: se invalida de inmediato
   * ENG: Contacts open at t=240 ms: invalid at once */
  updated = range_selector_update(&selector, 0x00U, 240U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_0V1);

  /* ESP: Aparece posición única 1 V (0x02U) a t=280 ms (40 ms tras abrirse, < 100 ms)
   * ENG: Single position 1 V (0x02U) at t=280 ms (40 ms after opening, < 100 ms) */
  updated = range_selector_update(&selector, 0x02U, 280U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  /* ESP: A los 30 ms estables (t=310 ms), se acepta 1 V
   * ENG: After 30 stable ms (t=310 ms), 1 V is accepted */
  updated = range_selector_update(&selector, 0x02U, 310U, &new_range);
  assert(updated);
  assert(new_range == VOLTAGE_RANGE_1V);
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_1V);
  assert(range_selector_is_position_valid(&selector));

  /* ESP: Ahora abrimos contactos y esperamos >= 100 ms
   * ENG: Now the contacts open for >= 100 ms */
  updated = range_selector_update(&selector, 0x00U, 320U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  updated = range_selector_update(&selector, 0x00U, 425U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_10V);

  /* ESP: 5. Posición con rebote reinicia el antirrebote.
   *    Al cerrar estable, pasa a válida y se informa una sola vez.
   * ENG: 5. A bouncing position restarts the debounce. Once stable it becomes valid and is reported
   * only once. */
  updated = range_selector_update(&selector, 0x04U, 500U, &new_range);
  assert(!updated);
  updated = range_selector_update(&selector, 0x04U, 520U, &new_range);
  assert(!updated);
  /* ESP: Rebote a abierto a t=522 ms | ENG: Bounce to open at t=522 ms */
  updated = range_selector_update(&selector, 0x00U, 522U, &new_range);
  assert(!updated);
  /* ESP: Vuelve 10 V a t=525 ms | ENG: 10 V returns at t=525 ms */
  updated = range_selector_update(&selector, 0x04U, 525U, &new_range);
  assert(!updated);
  updated = range_selector_update(&selector, 0x04U, 545U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  updated = range_selector_update(&selector, 0x04U, 555U, &new_range);
  assert(updated);
  assert(new_range == VOLTAGE_RANGE_10V);
  assert(range_selector_is_position_valid(&selector));

  /* ESP: 6. Con dos bits activos (0x03U), se invalida y conserva el rango lógico
   * ENG: 6. With two active bits (0x03U) it is invalidated and keeps the logical range */
  updated = range_selector_update(&selector, 0x03U, 600U, &new_range);
  assert(!updated);
  assert(!range_selector_is_position_valid(&selector));
  assert(range_selector_get_active(&selector) == VOLTAGE_RANGE_10V);

  /* ESP: 7. signal_processor_set_channel_calibration()
   * ENG: 7. signal_processor_set_channel_calibration() */
  configs[0].sample_rate_hz = 10000.0f;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = 2000U;
  configs[0].calibration.gain = 1.0f;
  configs[0].calibration.offset = 0.0f;

  configs[1] = configs[0];
  assert(signal_processor_init(&processor, configs, 2U));

  processor.pair_count = 500U;
  range_selector_get_calibration(VOLTAGE_RANGE_100V, &cal);
  assert(signal_processor_set_channel_calibration(&processor, 0U, &cal));
  assert(processor.pair_count == 0U);
  assert(nearly_equal(processor.channels[0].config.calibration.gain, 100.0f / 1.65f, 1.0e-5f));
  assert(nearly_equal(processor.channels[0].config.calibration.offset, -100.0f, 1.0e-5f));
  assert(nearly_equal(processor.channels[0].physical_offset, -100.0f, 1.0e-5f));

  /* ESP: Validación de errores | ENG: Error checks */
  assert(!signal_processor_set_channel_calibration(NULL, 0U, &cal));
  assert(!signal_processor_set_channel_calibration(&processor, 2U, &cal));
  cal.gain = 0.0f;
  assert(!signal_processor_set_channel_calibration(&processor, 0U, &cal));
}

/*! @brief ESP: Fija la calibración nominal de cada rango contra valores escritos
 *         a mano.
 *
 *  Los valores salen del switch de range_selector_get_calibration() anterior
 *  a 9f13ea8, que escribía rango por rango ganancia = V_FS / 1,65 y offset =
 *  −V_FS, con 1 y −1,65 para el ADC directo y el respaldo de 10 V para un
 *  identificador desconocido. Están en decimal y no calculados con
 *  range_selector_full_scale_volts(): si la tabla de fondos de escala
 *  cambiara, esta prueba tiene que fallar.
 * ENG: Checks the nominal calibration of each range against values written by hand: gain = V_FS /
 * 1.65 and offset = −V_FS, with 1 and −1.65 for the direct ADC and the 10 V backup for an unknown
 * identifier. They are not calculated from range_selector_full_scale_volts(), so that this test
 * fails if that table changes. */
static void check_range_nominal_calibration(void)
{
  static const float expected_gain[7] = {
      1.0f,         /* ESP: ADC directo | ENG: Direct ADC */
      0.06060606f,  /* ESP: 0,1 V  = 0,1 / 1,65 | ENG: 0.1 V  = 0.1 / 1.65 */
      0.6060606f,   /* ESP: 1 V    = 1 / 1,65 | ENG: 1 V    = 1 / 1.65 */
      6.060606f,    /* ESP: 10 V   = 10 / 1,65 | ENG: 10 V   = 10 / 1.65 */
      60.60606f,    /* ESP: 100 V  = 100 / 1,65 | ENG: 100 V  = 100 / 1.65 */
      242.4242f,    /* ESP: 220 Vrms = 400 / 1,65 | ENG: 220 Vrms = 400 / 1.65 */
      6.060606f};   /* ESP: desconocido: respaldo de 10 V | ENG: unknown: 10 V backup */
  static const float expected_offset[7] = {-1.65f, -0.1f,   -1.0f, -10.0f,
                                           -100.0f, -400.0f, -10.0f};
  Calibration cal;
  uint32_t range_id;

  for (range_id = 0U; range_id < 7U; range_id++)
  {
    cal.gain = 0.0f;
    cal.offset = 0.0f;
    range_selector_get_calibration((VoltageRangeId)range_id, &cal);
    assert(nearly_equal(cal.gain, expected_gain[range_id],
                        1.0e-6f * expected_gain[range_id]));
    assert(nearly_equal(cal.offset, expected_offset[range_id],
                        1.0e-6f * fabsf(expected_offset[range_id])));
  }

  /* ESP: Sin destino no hay nada que escribir.
   * ENG: Without a destination there is nothing to write. */
  range_selector_get_calibration(VOLTAGE_RANGE_10V, NULL);
}

/*! @brief ESP: Deja el selector con una posición válida en el rango pedido.
 * ENG: Leaves the selector with a valid position in the requested range. */
static void select_valid_range(RangeSelector *selector, uint8_t mask)
{
  VoltageRangeId new_range;

  range_selector_init(selector);
  (void)range_selector_update(selector, mask, 0U, &new_range);
  (void)range_selector_update(selector, mask, RANGE_SELECTOR_DEBOUNCE_MS,
                              &new_range);
  assert(range_selector_is_position_valid(selector));
}

/*! @brief ESP: El sobre-rango cruza en 0,95 · V_FS/raíz(2), rango por rango, y
 *         sólo con posición válida.
 * ENG: The over-range crosses at 0.95 · V_FS/sqrt(2), range by range, and only with a valid
 * position. */
static void check_range_over_range(void)
{
  static const float full_scale[6] = {1.65f, 0.1f, 1.0f, 10.0f, 100.0f,
                                      400.0f};
  RangeSelector selector;
  VoltageRangeId range_id;
  float threshold;

  for (range_id = VOLTAGE_RANGE_ADC_DIRECT;
       range_id <= VOLTAGE_RANGE_220VRMS; range_id++)
  {
    assert(nearly_equal(range_selector_full_scale_volts(range_id),
                        full_scale[range_id], 1.0e-6f));
  }
  assert(range_selector_full_scale_volts((VoltageRangeId)6) == 0.0f);

  for (range_id = VOLTAGE_RANGE_0V1; range_id <= VOLTAGE_RANGE_220VRMS;
       range_id++)
  {
    select_valid_range(&selector, (uint8_t)(1U << (range_id - 1U)));
    assert(range_selector_get_active(&selector) == range_id);
    threshold = 0.95f * full_scale[range_id] / 1.41421356f;

    assert(!range_selector_is_over_range(&selector, threshold * 0.99f));
    assert(range_selector_is_over_range(&selector, threshold * 1.01f));
  }

  /* ESP: Rango de 10 V: el umbral son 6,718 Vrms de alterna, que es lo que da el
     generador con 3,135 Vpp en el pin. Los 4,29 V de B3 quedan por debajo.
     ENG: 10 V range: the threshold is 6.718 Vrms AC, given by the generator with 3.135 Vpp at the
     pin. */
  select_valid_range(&selector, 0x04U);
  assert(!range_selector_is_over_range(&selector, 4.2855f));
  assert(!range_selector_is_over_range(&selector, 6.70f));
  assert(range_selector_is_over_range(&selector, 6.72f));

  /* ESP: Un RMS no finito no afirma nada. | ENG: A non-finite RMS states nothing. */
  assert(!range_selector_is_over_range(&selector, NAN));
  assert(!range_selector_is_over_range(&selector, INFINITY));

  /* ESP: Sin posición válida no hay rango contra el que comparar: ni con la
     llave al aire, ni con dos contactos, ni en pleno antirrebote.
     ENG: Without a valid position there is no range to compare with: switch open, two contacts or
     during the debounce. */
  range_selector_init(&selector);
  assert(!range_selector_is_over_range(&selector, 1000.0f));
  select_valid_range(&selector, 0x04U);
  (void)range_selector_update(&selector, 0x00U, 100U, NULL);
  assert(!range_selector_is_over_range(&selector, 1000.0f));
  select_valid_range(&selector, 0x04U);
  (void)range_selector_update(&selector, 0x06U, 100U, NULL);
  assert(!range_selector_is_over_range(&selector, 1000.0f));
  select_valid_range(&selector, 0x04U);
  (void)range_selector_update(&selector, 0x08U, 100U, NULL);
  assert(!range_selector_is_over_range(&selector, 1000.0f));
  assert(!range_selector_is_over_range(NULL, 1000.0f));
}

/*! @brief ESP: Umbral de sobre-rango con un reposo y una ganancia dados, en 10 V.
 *
 *  0,95 · |ganancia| · min(V_rep, 3,3 − V_rep) / raíz(2), con
 *  V_rep = −offset/ganancia: lo que el ADC admite antes de recortar.
 * ENG: Over-range threshold with a given rest level and gain, at 10 V: 0.95 · |gain| · min(V_rest,
 * 3.3 − V_rest) / sqrt(2), with V_rest = −offset/gain, which is what the ADC admits before
 * clipping. */
static float calibrated_threshold(float gain, float rest_v)
{
  float margin = fminf(rest_v, 3.3f - rest_v);

  return 0.95f * gain * margin / 1.41421356f;
}

/*! @brief ESP: El sobre-rango con la calibración aplicada (D8 del plan de
 *         calibración por rango).
 *
 *  Con la nominal coincide con el umbral de hoy. Con el reposo descentrado
 *  o con una ganancia menor que la nominal, el aviso se adelanta para llegar
 *  antes del recorte. Sin margen calculable, avisa.
 * ENG: Over-range with the calibration applied.
 * With the nominal values it matches the other threshold. With an off-centre rest level or a gain
 * below the nominal one, the warning comes earlier. Without a margin it warns. */
static void check_range_over_range_calibrated(void)
{
  RangeSelector selector;
  VoltageRangeId range_id;
  Calibration cal;
  float threshold;
  float gain_10v = 10.0f / 1.65f;

  for (range_id = VOLTAGE_RANGE_0V1; range_id <= VOLTAGE_RANGE_220VRMS;
       range_id++)
  {
    select_valid_range(&selector, (uint8_t)(1U << (range_id - 1U)));
    range_selector_get_calibration(range_id, &cal);
    threshold = 0.95f * range_selector_full_scale_volts(range_id) /
                1.41421356f;
    assert(!range_selector_is_over_range_calibrated(
        &selector, threshold * (1.0f - 1.0e-5f), &cal, 3.3f));
    assert(range_selector_is_over_range_calibrated(
        &selector, threshold * (1.0f + 1.0e-5f), &cal, 3.3f));
  }

  /* ESP: Reposo de 1,818 V (media de PA0 el 19/10): recorta arriba, al 89,8 %.
   * ENG: Rest level of 1.818 V: it clips at the top, at 89.8 %. */
  select_valid_range(&selector, 0x04U);
  cal.gain = gain_10v;
  cal.offset = -gain_10v * 1.818f;
  threshold = calibrated_threshold(gain_10v, 1.818f);
  assert(threshold < (0.95f * 10.0f / 1.41421356f) * 0.95f);
  assert(!range_selector_is_over_range_calibrated(&selector, threshold * 0.99f,
                                                  &cal, 3.3f));
  assert(range_selector_is_over_range_calibrated(&selector, threshold * 1.01f,
                                                 &cal, 3.3f));

  /* ESP: Reposo de 1,5525 V (PA1 el 17/10): recorta abajo.
   * ENG: Rest level of 1.5525 V: it clips at the bottom. */
  cal.offset = -gain_10v * 1.5525f;
  threshold = calibrated_threshold(gain_10v, 1.5525f);
  assert(!range_selector_is_over_range_calibrated(&selector, threshold * 0.99f,
                                                  &cal, 3.3f));
  assert(range_selector_is_over_range_calibrated(&selector, threshold * 1.01f,
                                                 &cal, 3.3f));

  /* ESP: Ganancia medida un 8 % menor que la nominal: el ADC recorta al 92 % del
     fondo de escala nominal, así que al 93 % ya tiene que avisar, aunque el
     umbral nominal (95 %) todavía no lo haga.
     ENG: Measured gain 8 % below the nominal one: the ADC clips at 92 % of the nominal full scale,
     so it must already warn at 93 %. */
  cal.gain = gain_10v * 0.92f;
  cal.offset = -cal.gain * 1.65f;
  threshold = 0.93f * 10.0f / 1.41421356f;
  assert(!range_selector_is_over_range(&selector, threshold));
  assert(range_selector_is_over_range_calibrated(&selector, threshold, &cal,
                                                 3.3f));

  /* ESP: Sin margen calculable, se avisa. | ENG: Without a margin, it warns. */
  cal.gain = 0.0f;
  cal.offset = -1.65f;
  assert(range_selector_is_over_range_calibrated(&selector, 0.1f, &cal, 3.3f));
  cal.gain = NAN;
  assert(range_selector_is_over_range_calibrated(&selector, 0.1f, &cal, 3.3f));
  cal.gain = gain_10v;
  cal.offset = gain_10v * 0.5f; /* ESP: reposo negativo, fuera del ADC | ENG: negative rest level, outside the ADC */
  assert(range_selector_is_over_range_calibrated(&selector, 0.1f, &cal, 3.3f));
  cal.offset = -gain_10v * 3.4f; /* ESP: reposo por encima de la referencia | ENG: rest level above the reference */
  assert(range_selector_is_over_range_calibrated(&selector, 0.1f, &cal, 3.3f));
  assert(range_selector_is_over_range_calibrated(&selector, 0.1f, NULL, 3.3f));

  /* ESP: Como la función de hoy: sin posición válida o sin RMS finito, nada.
   * ENG: Like the other function: without a valid position or finite RMS, nothing. */
  cal.offset = -gain_10v * 1.65f;
  assert(!range_selector_is_over_range_calibrated(&selector, NAN, &cal, 3.3f));
  range_selector_init(&selector);
  assert(!range_selector_is_over_range_calibrated(&selector, 1000.0f, &cal,
                                                  3.3f));
}

/* ---- Sobre-rango con onda cuadrada (banco del 26/10) --------------------- */

enum
{
  SQUARE_HALF_PERIOD = 100,     /* ESP: 50 Hz a 10 kS/s: 100 arriba y 100 abajo | ENG: 50 Hz at 10 kS/s: 100 high and 100 low */
  SQUARE_CLIP_LOW_CODE = 4,     /* ESP: umbrales de CLP de process_adc_block() | ENG: CLP thresholds of process_adc_block() */
  SQUARE_CLIP_HIGH_CODE = 4091
};

#define SQUARE_REST_V      1.65
#define SQUARE_CODES_PER_V (4095.0 / 3.3)

/*! @brief ESP: Procesa una ventana de cuadrada de 50 Hz y vpp volts pico a pico
 *         centrada en 1,65 V, la misma en los dos canales, con la
 *         calibración nominal del rango pedido, como en el banco del 26/10.
 *  @param range_id Rango cuya calibración nominal se aplica.
 *  @param vpp Amplitud pico a pico en el pin, en V.
 *  @param ac_rms Recibe el RMS de alterna de la tensión, ya calibrado.
 *  @param thd Recibe el THD de la tensión, en fracción.
 *
 *  Verifica además que ningún código llegue a los umbrales de CLP de
 *  process_adc_block(): el aviso que se prueba es el sobre-rango solo.
 * ENG: Processes a window of a 50 Hz square wave of vpp volts peak to peak centred at 1.65 V, the
 * same on both channels, with the nominal calibration of the range.
 * ac_rms: calibrated AC RMS of the voltage. thd: voltage THD, as a fraction. It also checks that no
 * code reaches the CLP thresholds. */
static void square_run(VoltageRangeId range_id, double vpp, float *ac_rms,
                       float *thd)
{
  static uint16_t samples[POWER_TEST_COUNT * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  AdcRmsResult results[2];
  uint32_t completion_offset = 0U;
  uint32_t index;
  double level;
  long code;

  configs[0].sample_rate_hz = 10000.0f;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = POWER_TEST_COUNT;
  range_selector_get_calibration(range_id, &configs[0].calibration);
  configs[1] = configs[0];
  for (index = 0U; index < POWER_TEST_COUNT; index++)
  {
    level = ((index % (2U * SQUARE_HALF_PERIOD)) < SQUARE_HALF_PERIOD)
                ? (0.5 * vpp)
                : (-0.5 * vpp);
    code = lround((SQUARE_REST_V + level) * SQUARE_CODES_PER_V);
    assert((code > SQUARE_CLIP_LOW_CODE) && (code < SQUARE_CLIP_HIGH_CODE));
    samples[2U * index] = (uint16_t)code;
    samples[(2U * index) + 1U] = (uint16_t)code;
  }
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_process_interleaved(&processor, samples,
                                               POWER_TEST_COUNT,
                                               &completion_offset));
  assert(signal_processor_take_results(&processor, results, 2U));
  assert(signal_processor_take_power_quality(&processor, &quality));
  assert(quality.voltage_thd_valid);
  *ac_rms = results[0].ac_rms_volts;
  *thd = quality.voltage_thd;
}

/*! @brief ESP: Una cuadrada de 2 Vpp no está en sobre-rango; una de 2,3 Vpp sí,
 *         sin recortar, en el rango de 1 V y en el de 10 V.
 *
 *  El umbral, 0,95 · V_FS/raíz(2), supone una senoidal: en el pin son
 *  1,108 Vrms en cualquier rango con la nominal, 3,135 Vpp de senoidal pero
 *  2,217 Vpp de cuadrada, cuyo RMS es su pico. 2 Vpp de cuadrada son 1,0 Vrms
 *  en el pin: el indicador en rojo de la foto del 26/10 no sale del umbral.
 *  La foto se tomó en el rango de 10 V (`D5`), que se prueba junto al de
 *  1 V: con la nominal, el rango cambia la escala del RMS y la del umbral
 *  por igual, así que el cruce sigue en 2,217 Vpp en el pin.
 *  El THD de una cuadrada muestreada a 200 muestras por período, con
 *  armónicas hasta la 40, es 47,2 %, el mismo de la pantalla.
 * ENG: A 2 Vpp square wave is not over-range; a 2.3 Vpp one is, without clipping, in the 1 V and 10
 * V ranges.
 * The threshold assumes a sine wave: at the pin it is 1.108 Vrms, 3.135 Vpp of sine but 2.217 Vpp
 * of square wave. The THD of a square wave with 200 samples per period and harmonics up to 40 is
 * 47.2 %. */
static void check_square_over_range(void)
{
  static const VoltageRangeId ranges[2] = {VOLTAGE_RANGE_1V,
                                           VOLTAGE_RANGE_10V};
  static const float full_scale[2] = {1.0f, 10.0f};
  RangeSelector selector;
  Calibration cal;
  float ac_rms;
  float thd;
  uint32_t case_index;
  VoltageRangeId range_id;
  float volts_per_pin_volt;

  for (case_index = 0U; case_index < 2U; case_index++)
  {
    range_id = ranges[case_index];
    volts_per_pin_volt = full_scale[case_index] / 1.65f;

    select_valid_range(&selector, (uint8_t)(1U << (range_id - 1U)));
    assert(range_selector_get_active(&selector) == range_id);
    range_selector_get_calibration(range_id, &cal);

    square_run(range_id, 2.0, &ac_rms, &thd);
    assert(nearly_equal(ac_rms, 1.0f * volts_per_pin_volt,
                        1.0e-3f * volts_per_pin_volt));
    assert(!range_selector_is_over_range_calibrated(&selector, ac_rms, &cal,
                                                    3.3f));
    assert(nearly_equal(thd, 0.472f, 0.002f));

    /* ESP: El umbral cae en 2,217 Vpp. | ENG: The threshold is at 2.217 Vpp. */
    square_run(range_id, 2.20, &ac_rms, &thd);
    assert(!range_selector_is_over_range_calibrated(&selector, ac_rms, &cal,
                                                    3.3f));
    square_run(range_id, 2.24, &ac_rms, &thd);
    assert(range_selector_is_over_range_calibrated(&selector, ac_rms, &cal,
                                                   3.3f));

    /* ESP: 2,3 Vpp: pico de 1,15 V, lejos de los 1,65 V del recorte.
     * ENG: 2.3 Vpp: peak of 1.15 V, far from the 1.65 V of clipping. */
    square_run(range_id, 2.3, &ac_rms, &thd);
    assert(nearly_equal(ac_rms, 1.15f * volts_per_pin_volt,
                        1.0e-3f * volts_per_pin_volt));
    assert(range_selector_is_over_range_calibrated(&selector, ac_rms, &cal,
                                                   3.3f));
  }
}

/* ---- Compensación de retardo entre canales (tarea 4, D4) ---------------- */

enum
{
  DELAY_WINDOW = 2000,
  DELAY_PRIMING = 62,
  DELAY_BLOCK = 128,
  DELAY_MIN_WINDOWS = 16
};

/*! ESP: Escena de las pruebas: 220 V y 10 A a 50 Hz con FP 0,5 inductivo, en la
 *  escala de 220 V (242,42 V/V, reposo 1,65 V) y con 20 A/V en corriente.
 * ENG: Test scene: 220 V and 10 A at 50 Hz with inductive PF 0.5, in the 220 V range (242.42 V/V,
 * rest level 1.65 V) and with 20 A/V in current. */
#define DELAY_VOLTAGE_RMS   220.0
#define DELAY_CURRENT_RMS   10.0
#define DELAY_PHI_RAD       (3.14159265358979323846 / 3.0)
#define DELAY_FREQUENCY_HZ  50.0
#define DELAY_SAMPLE_RATE   10000.0
#define DELAY_VOLTAGE_GAIN  242.42424f
#define DELAY_CURRENT_GAIN  20.0f
#define DELAY_REST_V        1.65f
#define DELAY_CODES_PER_V   (4095.0 / 3.3)

/*! @brief ESP: Configuración de los dos canales con la escena de las pruebas.
 * ENG: Configuration of both channels with the test scene. */
static void delay_configs(SignalChannelConfig configs[2])
{
  configs[0].sample_rate_hz = (float)DELAY_SAMPLE_RATE;
  configs[0].reference_voltage = 3.3f;
  configs[0].maximum_code = 4095U;
  configs[0].rms_window_samples = DELAY_WINDOW;
  configs[0].calibration.gain = DELAY_VOLTAGE_GAIN;
  configs[0].calibration.offset = -DELAY_VOLTAGE_GAIN * DELAY_REST_V;
  configs[1] = configs[0];
  configs[1].calibration.gain = DELAY_CURRENT_GAIN;
  configs[1].calibration.offset = -DELAY_CURRENT_GAIN * DELAY_REST_V;
}

/*! @brief ESP: Llena pares de códigos desde la muestra first. La corriente llega
 *         true_delay_us tarde (negativo: adelantada) y con fase extra.
 * ENG: Fills pairs of codes from sample first. The current arrives true_delay_us late (negative:
 * early) and with extra phase. */
static void delay_fill(uint16_t *samples, uint32_t first, uint32_t count,
                       double true_delay_us, double extra_phase)
{
  const double pi = 3.14159265358979323846;
  uint32_t index;

  for (index = 0U; index < count; index++)
  {
    double t = (double)(first + index) / DELAY_SAMPLE_RATE;
    double angle = (2.0 * pi * DELAY_FREQUENCY_HZ * t) + extra_phase;
    double late = 2.0 * pi * DELAY_FREQUENCY_HZ * true_delay_us * 1.0e-6;
    double voltage = sqrt(2.0) * DELAY_VOLTAGE_RMS * sin(angle) /
                     (double)DELAY_VOLTAGE_GAIN;
    double current = sqrt(2.0) * DELAY_CURRENT_RMS *
                     sin(angle - DELAY_PHI_RAD - late) /
                     (double)DELAY_CURRENT_GAIN;

    samples[2U * index] = (uint16_t)lround(
        ((double)DELAY_REST_V + voltage) * DELAY_CODES_PER_V);
    samples[(2U * index) + 1U] = (uint16_t)lround(
        ((double)DELAY_REST_V + current) * DELAY_CODES_PER_V);
  }
}

/*! @brief ESP: Una ventana completa con la corriente retrasada true_delay_us y la
 *         compensación pedida. Devuelve P y Q1 relativos a los verdaderos.
 * ENG: A complete window with the current delayed true_delay_us and the requested compensation.
 * Returns P and Q1 relative to the true ones. */
static void delay_run(double true_delay_us, float compensation_us,
                      bool enabled, float *p_error, float *q_error)
{
  static uint16_t samples[(DELAY_WINDOW + DELAY_PRIMING) * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  uint32_t completion_offset = 0U;
  double p_true = DELAY_VOLTAGE_RMS * DELAY_CURRENT_RMS * cos(DELAY_PHI_RAD);
  double q_true = DELAY_VOLTAGE_RMS * DELAY_CURRENT_RMS * sin(DELAY_PHI_RAD);

  delay_configs(configs);
  delay_fill(samples, 0U, DELAY_WINDOW + DELAY_PRIMING, true_delay_us, 0.0);
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_set_current_delay_us(&processor, compensation_us,
                                               enabled));
  assert(signal_processor_process_interleaved(
      &processor, samples, DELAY_WINDOW + DELAY_PRIMING, &completion_offset));
  assert(signal_processor_take_power_quality(&processor, &quality));
  assert(quality.power.fundamental_valid);
  *p_error = (float)(((double)quality.power.active_power / p_true) - 1.0);
  *q_error = (float)(((double)quality.power.fundamental_reactive_power /
                      q_true) - 1.0);
}

/*! @brief ESP: Con la corriente 150 µs tarde (2,7° a 50 Hz) P se equivoca un
 *         8,3 % a FP 0,5; compensado, menos de 0,05 %, con los dos signos.
 *         Con el signo invertido a propósito, el error se duplica: así nadie
 *         «arregla» la convención cambiando la prueba.
 * ENG: With the current 150 µs late (2.7° at 50 Hz) P has an error of 8.3 % at PF 0.5; compensated,
 * less than 0.05 %, with both signs. With the sign inverted on purpose the error doubles, which
 * protects the convention. */
static void check_delay_compensated_power(void)
{
  const double pi = 3.14159265358979323846;
  double shift_rad = 2.0 * pi * DELAY_FREQUENCY_HZ * 150.0e-6;
  float p_error;
  float q_error;

  delay_run(150.0, 0.0f, false, &p_error, &q_error);
  assert(nearly_equal(p_error,
                      (float)((cos(DELAY_PHI_RAD + shift_rad) /
                               cos(DELAY_PHI_RAD)) - 1.0),
                      0.002f));
  delay_run(150.0, 150.0f, true, &p_error, &q_error);
  assert(fabsf(p_error) <= 5.0e-4f);
  assert(fabsf(q_error) <= 1.0e-3f);
  delay_run(-150.0, -150.0f, true, &p_error, &q_error);
  assert(fabsf(p_error) <= 5.0e-4f);
  assert(fabsf(q_error) <= 1.0e-3f);
  delay_run(150.0, -150.0f, true, &p_error, &q_error);
  assert(nearly_equal(p_error,
                      (float)((cos(DELAY_PHI_RAD + (2.0 * shift_rad)) /
                               cos(DELAY_PHI_RAD)) - 1.0),
                      0.003f));
  /* ESP: En el límite de FRACTIONAL_DELAY_MAX_US, con los dos signos.
   * ENG: At the FRACTIONAL_DELAY_MAX_US limit, with both signs. */
  delay_run(500.0, 500.0f, true, &p_error, &q_error);
  assert(fabsf(p_error) <= 5.0e-4f);
  assert(fabsf(q_error) <= 1.0e-3f);
  delay_run(-500.0, -500.0f, true, &p_error, &q_error);
  assert(fabsf(p_error) <= 5.0e-4f);
  assert(fabsf(q_error) <= 1.0e-3f);
}

/*! @brief ESP: Revisión de la tarea 4: init apaga el retardo, la THD de corriente
 *         no se degrada con el retardo activo y un cambio de rango con el
 *         retardo activo vuelve a cebar sin apagarlo.
 * ENG: init turns off the delay, the current THD does not get worse with the delay active, and a
 * range change with the delay active primes again without turning it off. */
static void check_delay_review_cases(void)
{
  static uint16_t samples[(DELAY_WINDOW + DELAY_PRIMING) * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  Calibration voltage_cal = {DELAY_VOLTAGE_GAIN, -DELAY_VOLTAGE_GAIN * DELAY_REST_V};
  uint32_t offset = 0U;
  double p_true = DELAY_VOLTAGE_RMS * DELAY_CURRENT_RMS * cos(DELAY_PHI_RAD);

  delay_configs(configs);
  delay_fill(samples, 0U, DELAY_WINDOW + DELAY_PRIMING, 150.0, 0.0);

  /* ESP: init deja el bypass aunque antes hubiera un retardo cargado.
   * ENG: init leaves the bypass even if a delay was loaded before. */
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_set_current_delay_us(&processor, 150.0f, true));
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_process_interleaved(&processor, samples,
                                              DELAY_WINDOW, &offset));
  assert(offset == DELAY_WINDOW);

  /* ESP: Cambio de rango a mitad de ventana con el retardo activo: descarta la
     ventana, vuelve a cebar y sigue compensando.
     ENG: Range change in the middle of a window with the delay active: it discards the window,
     primes again and keeps compensating. */
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_set_current_delay_us(&processor, 150.0f, true));
  (void)signal_processor_process_interleaved(&processor, samples, 700U,
                                             &offset);
  assert(signal_processor_set_channel_calibration(&processor, 0U,
                                                  &voltage_cal));
  assert(processor.delay_enabled);
  assert(signal_processor_process_interleaved(
      &processor, samples, DELAY_WINDOW + DELAY_PRIMING, &offset));
  assert(offset == (DELAY_WINDOW + DELAY_PRIMING));
  assert(signal_processor_take_power_quality(&processor, &quality));
  assert(fabsf((float)(((double)quality.power.active_power / p_true) - 1.0)) <=
         5.0e-4f);

  /* ESP: La THD de una corriente senoidal sigue en cero con el FIR en el medio.
   * ENG: The THD of a sine current stays at zero with the FIR in between. */
  assert(quality.current_thd_valid);
  assert(quality.current_thd < 0.002f);
  assert(quality.voltage_thd_valid);
  assert(quality.voltage_thd < 0.002f);
}

/*! @brief ESP: Con enabled = false el procesador es bit a bit el de hoy, aunque
 *         antes se haya cargado un retardo.
 * ENG: With enabled = false the processor is bit by bit the original one, even if a delay was
 * loaded before. */
static void check_delay_bypass_is_identical(void)
{
  static uint16_t samples[DELAY_WINDOW * 2U];
  static SignalProcessor plain;
  static SignalProcessor bypassed;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult plain_quality;
  SignalPowerQualityResult bypassed_quality;
  uint32_t plain_offset = 0U;
  uint32_t bypassed_offset = 0U;

  delay_configs(configs);
  delay_fill(samples, 0U, DELAY_WINDOW, 150.0, 0.0);
  assert(signal_processor_init(&plain, configs, 2U));
  assert(signal_processor_init(&bypassed, configs, 2U));
  assert(signal_processor_set_current_delay_us(&bypassed, 150.0f, true));
  assert(signal_processor_set_current_delay_us(&bypassed, 0.0f, false));
  assert(signal_processor_process_interleaved(&plain, samples, DELAY_WINDOW,
                                              &plain_offset));
  assert(signal_processor_process_interleaved(&bypassed, samples, DELAY_WINDOW,
                                              &bypassed_offset));
  assert((plain_offset == DELAY_WINDOW) && (bypassed_offset == DELAY_WINDOW));
  assert(memcmp(plain.physical_windows, bypassed.physical_windows,
                sizeof(plain.physical_windows)) == 0);
  assert(signal_processor_take_power_quality(&plain, &plain_quality));
  assert(signal_processor_take_power_quality(&bypassed, &bypassed_quality));
  assert(plain_quality.power.active_power ==
         bypassed_quality.power.active_power);
  assert(plain_quality.power.fundamental_reactive_power ==
         bypassed_quality.power.fundamental_reactive_power);
  assert(plain_quality.current_thd == bypassed_quality.current_thd);
}

/*! @brief ESP: Con el retardo activo, la primera ventana RMS y la de potencia
 *         salen 62 muestras más tarde y en la misma muestra. Un retardo
 *         fuera de rango se rechaza y deja el bypass.
 * ENG: With the delay active, the first RMS and power windows come out 62 samples later and at the
 * same sample. An out-of-range delay is rejected and leaves the bypass. */
static void check_delay_priming_and_limits(void)
{
  static uint16_t samples[(DELAY_WINDOW + DELAY_PRIMING) * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  uint32_t offset = 0U;

  delay_configs(configs);
  delay_fill(samples, 0U, DELAY_WINDOW + DELAY_PRIMING, 0.0, 0.0);
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_set_current_delay_us(&processor, 100.0f, true));
  assert(!signal_processor_process_interleaved(
      &processor, samples, DELAY_WINDOW + DELAY_PRIMING - 1U, &offset));
  assert(!signal_processor_take_power_quality(&processor, &quality));
  signal_processor_reset(&processor);
  assert(signal_processor_process_interleaved(
      &processor, samples, DELAY_WINDOW + DELAY_PRIMING, &offset));
  assert(offset == (DELAY_WINDOW + DELAY_PRIMING));
  assert(signal_processor_take_power_quality(&processor, &quality));

  assert(!signal_processor_set_current_delay_us(&processor, 600.0f, true));
  assert(!signal_processor_set_current_delay_us(&processor, NAN, true));
  assert(signal_processor_process_interleaved(&processor, samples,
                                              DELAY_WINDOW, &offset));
  assert(offset == DELAY_WINDOW);
}

/*! @brief ESP: Recorre bloques de 128 muestras como process_adc_block() y cuenta
 *         ventanas. En cada bloque, la RMS y la de potencia llegan juntas o
 *         ninguna. Con reset_block > 0, reinicia el procesador antes de ese
 *         bloque, como ante una discontinuidad.
 * ENG: Goes through blocks of 128 samples like process_adc_block() and counts windows. In each
 * block the RMS and the power windows arrive together or not at all. With reset_block > 0 it resets
 * the processor before that block. */
static uint32_t delay_count_aligned_windows(bool enabled, uint32_t blocks,
                                            uint32_t reset_block)
{
  static uint16_t samples[DELAY_BLOCK * 2U];
  SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  AdcRmsResult results[2];
  uint32_t offset;
  uint32_t block;
  uint32_t windows = 0U;
  bool rms_ready;
  bool power_ready;

  delay_configs(configs);
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_set_current_delay_us(&processor, 150.0f, enabled));
  for (block = 0U; block < blocks; block++)
  {
    if ((reset_block != 0U) && (block == reset_block))
    {
      signal_processor_reset(&processor);
    }
    delay_fill(samples, block * DELAY_BLOCK, DELAY_BLOCK, 150.0, 0.0);
    rms_ready = signal_processor_process_interleaved(&processor, samples,
                                                     DELAY_BLOCK, &offset) &&
                signal_processor_take_results(&processor, results, 2U);
    power_ready = signal_processor_take_power_quality(&processor, &quality);
    assert(rms_ready == power_ready);
    windows += rms_ready ? 1U : 0U;
  }
  return windows;
}

/*! @brief ESP: Ventanas que caben en count muestras después del cebado.
 * ENG: Windows that fit in count samples after the priming. */
static uint32_t delay_expected_windows(uint32_t count, uint32_t priming)
{
  return (count > priming) ? ((count - priming) / DELAY_WINDOW) : 0U;
}

/*! @brief ESP: Alineación por bloques (D4): 17 ventanas, dos vueltas del patrón
 *         de 8 (8 · 2000 = 125 · 128), con y sin retardo, sin perder
 *         ninguna, también después de un reset a mitad de ventana.
 * ENG: Alignment by blocks: 17 windows, two rounds of the pattern of 8 (8 · 2000 = 125 · 128), with
 * and without delay, losing none, also after a reset in the middle of a window. */
static void check_delay_block_alignment(void)
{
  /* ESP: 267 bloques = 34 176 muestras: 17 ventanas con y sin cebado.
   * ENG: 267 blocks = 34,176 samples: 17 windows with and without priming. */
  uint32_t blocks = (((17U * DELAY_WINDOW) + DELAY_PRIMING) / DELAY_BLOCK) +
                    1U;
  /* ESP: Reset antes del bloque 70 (muestra 8960, a mitad de la quinta ventana),
     y después otros 267 bloques.
     ENG: Reset before block 70 (sample 8960, in the middle of the fifth window), and then another
     267 blocks. */
  uint32_t reset_block = 70U;
  uint32_t samples_before = reset_block * DELAY_BLOCK;
  uint32_t samples_after = blocks * DELAY_BLOCK;
  uint32_t priming;
  int mode;

  for (mode = 0; mode < 2; mode++)
  {
    priming = (mode == 1) ? (uint32_t)DELAY_PRIMING : 0U;
    assert(delay_expected_windows(samples_after, priming) >=
           (uint32_t)DELAY_MIN_WINDOWS);
    assert(delay_count_aligned_windows(mode == 1, blocks, 0U) ==
           delay_expected_windows(samples_after, priming));
    assert(delay_count_aligned_windows(mode == 1, reset_block + blocks,
                                       reset_block) ==
           (delay_expected_windows(samples_before, priming) +
            delay_expected_windows(samples_after, priming)));
  }
}

/*! @brief ESP: Discontinuidad (#12): tras un reset, la primera ventana es la
 *         misma que la de un procesador nuevo; nada viene de antes.
 * ENG: Discontinuity: after a reset, the first window is the same as that of a new processor. */
static void check_delay_discontinuity(void)
{
  static uint16_t before[1000U * 2U];
  static uint16_t after[(DELAY_WINDOW + DELAY_PRIMING) * 2U];
  static SignalProcessor used;
  static SignalProcessor fresh;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult used_quality;
  SignalPowerQualityResult fresh_quality;
  uint32_t offset;

  delay_configs(configs);
  delay_fill(before, 0U, 1000U, 150.0, 0.0);
  delay_fill(after, 0U, DELAY_WINDOW + DELAY_PRIMING, 150.0, 1.234);
  assert(signal_processor_init(&used, configs, 2U));
  assert(signal_processor_init(&fresh, configs, 2U));
  assert(signal_processor_set_current_delay_us(&used, 150.0f, true));
  assert(signal_processor_set_current_delay_us(&fresh, 150.0f, true));
  (void)signal_processor_process_interleaved(&used, before, 1000U, &offset);
  signal_processor_reset(&used);
  assert(signal_processor_process_interleaved(
      &used, after, DELAY_WINDOW + DELAY_PRIMING, &offset));
  assert(signal_processor_process_interleaved(
      &fresh, after, DELAY_WINDOW + DELAY_PRIMING, &offset));
  assert(memcmp(used.physical_windows, fresh.physical_windows,
                sizeof(used.physical_windows)) == 0);
  assert(signal_processor_take_power_quality(&used, &used_quality));
  assert(signal_processor_take_power_quality(&fresh, &fresh_quality));
  assert(used_quality.power.active_power == fresh_quality.power.active_power);
}

int main(void)
{
  enum { SYNTHETIC_COUNT = POWER_TEST_COUNT };
  const float rms_signal[] = {3.0f, 4.0f};
  const float crossings[] = {-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f};
  const float harmonics[] = {1.0f, 0.3f, 0.4f};
  const float voltage[] = {2.0f, -2.0f};
  const float current[] = {1.0f, -1.0f};
  const uint16_t adc_dc[] = {2048U, 2048U, 2048U, 2048U};
  const uint16_t adc_ac[] = {0U, 2U};
  Calibration calibration = {2.0f, -1.0f};
  SystemCalibration system_calibration;
  PowerMeasurement power;
  AdcRmsAccumulator rms_accumulator;
  AdcRmsResult rms_result;
  uint32_t completion_offset = 0U;
  const uint16_t interleaved[] = {
      1000U, 2000U, 1000U, 2000U, 1000U, 2000U, 1000U, 2000U};
  SignalProcessor processor;
  SignalChannelConfig channel_configs[2] = {
      {1000.0f, 3.3f, 4095U, 4U, {1.0f, 0.0f}},
      {1000.0f, 3.3f, 4095U, 4U, {2.0f, 0.0f}}};
  AdcRmsResult channel_results[2];
  SignalPowerQualityResult power_quality;
  static uint16_t power_samples[SYNTHETIC_COUNT * 2U];
  float centered[] = {1.0f, 2.0f, 3.0f};
  float synthetic[SYNTHETIC_COUNT];
  float extracted[HARMONICS_MAX_COUNT];
  uint32_t extracted_count = 0U;
  float estimated_frequency;
  const float boundary_frequencies[] = {30.0f, 100.0f};
  uint32_t index;

  assert(nearly_equal(calibration_apply(3.0f, &calibration), 5.0f, 1.0e-6f));
  calibration_init(&system_calibration);
  assert(nearly_equal(system_calibration.voltage.gain, 1.0f, 1.0e-6f));
  assert(nearly_equal(system_calibration.current.gain, 1.0f, 1.0e-6f));

  assert(nearly_equal(rms_calculate(rms_signal, 2U),
                      sqrtf(12.5f), 1.0e-6f));
  assert(nearly_equal(adc_rms_calculate_volts(adc_dc, 4U, 3.3f, 4095U),
                      2048.0f * 3.3f / 4095.0f, 1.0e-6f));
  assert(nearly_equal(adc_ac_rms_calculate_volts(adc_dc, 4U, 3.3f, 4095U),
                      0.0f, 1.0e-6f));
  assert(nearly_equal(adc_ac_rms_calculate_volts(adc_ac, 2U, 2.0f, 2U),
                      1.0f, 1.0e-6f));
  adc_rms_accumulator_init(&rms_accumulator, 4U);
  assert(!adc_rms_accumulator_update(&rms_accumulator, adc_dc, 2U,
                                     10000.0f, 3.3f, 4095U, &rms_result,
                                     &completion_offset));
  assert(adc_rms_accumulator_update(&rms_accumulator, &adc_dc[2], 2U,
                                    10000.0f, 3.3f, 4095U, &rms_result,
                                    &completion_offset));
  assert(completion_offset == 2U);
  assert(nearly_equal(rms_result.rms_volts,
                      2048.0f * 3.3f / 4095.0f, 1.0e-6f));
  assert(nearly_equal(rms_result.ac_rms_volts, 0.0f, 1.0e-6f));
  assert(nearly_equal(rms_result.dc_volts,
                      2048.0f * 3.3f / 4095.0f, 1.0e-6f));
  assert(nearly_equal(rms_result.frequency_hz, 0.0f, 1.0e-6f));
  assert(signal_processor_init(&processor, channel_configs, 2U));
  assert(signal_processor_process_interleaved(&processor, interleaved, 4U,
                                               &completion_offset));
  assert(completion_offset == 4U);
  assert(signal_processor_take_results(&processor, channel_results, 2U));
  assert(nearly_equal(channel_results[0].dc_volts,
                      1000.0f * 3.3f / 4095.0f, 1.0e-6f));
  assert(nearly_equal(channel_results[1].dc_volts,
                      2.0f * 2000.0f * 3.3f / 4095.0f, 1.0e-6f));
  channel_configs[0].sample_rate_hz = 10000.0f;
  channel_configs[0].rms_window_samples = SYNTHETIC_COUNT;
  channel_configs[1].sample_rate_hz = 10000.0f;
  channel_configs[1].rms_window_samples = SYNTHETIC_COUNT;
  channel_configs[1].calibration.gain = 1.0f;
  assert(signal_processor_init(&processor, channel_configs, 2U));
  for (index = 0U; index < SYNTHETIC_COUNT; index++)
  {
    const float pi = 3.14159265358979323846f;
    float phase = 2.0f * pi * 50.0f * (float)index / 10000.0f;
    power_samples[2U * index] =
        (uint16_t)lroundf(2048.0f + (1000.0f * sinf(phase)));
    /* ESP: 600 cuentas (29,3 % FS) superan el umbral del 12,5 % de THDi sin RC.
     * ENG: 600 counts (29.3 % FS) exceed the 12.5 % threshold of THDi without RC. */
    power_samples[(2U * index) + 1U] =
        (uint16_t)lroundf(2048.0f + (600.0f * sinf(phase)));
  }
  assert(signal_processor_process_interleaved(&processor, power_samples,
                                               SYNTHETIC_COUNT,
                                               &completion_offset));
  assert(signal_processor_take_power_quality(&processor, &power_quality));
  assert(nearly_equal(power_quality.power.power_factor, 1.0f, 1.0e-4f));
  assert(nearly_equal(power_quality.power.active_power,
                      0.5f * (1000.0f * 3.3f / 4095.0f) *
                          (600.0f * 3.3f / 4095.0f),
                      2.0e-4f));
  assert(power_quality.voltage_thd_valid);
  assert(power_quality.current_thd_valid);
  assert(power_quality.voltage_thd < 0.002f);
  assert(power_quality.current_thd < 0.002f);
  assert(power_quality.power.fundamental_valid);
  assert(nearly_equal(power_quality.power.fundamental_reactive_power, 0.0f,
                      1.0e-3f * power_quality.power.apparent_power));
  /* ESP: Corriente nula: bajo el umbral relativo invalida Q1, D y THD.
   * ENG: Zero current: below the relative threshold it invalidates Q1, D and THD. */
  for (index = 0U; index < SYNTHETIC_COUNT; index++)
  {
    power_samples[(2U * index) + 1U] = 2048U;
  }
  assert(signal_processor_process_interleaved(&processor, power_samples,
                                               SYNTHETIC_COUNT,
                                               &completion_offset));
  assert(signal_processor_take_power_quality(&processor, &power_quality));
  assert(!power_quality.current_thd_valid);
  assert(!power_quality.power.fundamental_valid);
  assert(power_quality.power.fundamental_reactive_power == 0.0f);
  assert(power_quality.power.distortion_power == 0.0f);
  signal_processor_reset(&processor);
  assert(!signal_processor_take_power_quality(&processor, &power_quality));
  assert(nearly_equal(signal_calculate_mean(centered, 3U), 2.0f, 1.0e-6f));
  signal_remove_dc_offset(centered, 3U, 2.0f);
  assert(nearly_equal(centered[0], -1.0f, 1.0e-6f));
  assert(nearly_equal(centered[2], 1.0f, 1.0e-6f));

  assert(nearly_equal(frequency_estimate(crossings, 7U, 1000.0f),
                      500.0f, 1.0e-3f));
  assert(nearly_equal(thd_calculate(harmonics, 3U), 0.5f, 1.0e-6f));

  for (index = 0U; index < SYNTHETIC_COUNT; index++)
  {
    const float pi = 3.14159265358979323846f;
    float time = (float)index / 10000.0f;
    synthetic[index] = sinf(2.0f * pi * 50.0f * time) +
                       (0.1f * sinf(2.0f * pi * 150.0f * time));
  }
  estimated_frequency = frequency_estimate_fundamental(
      synthetic, SYNTHETIC_COUNT, 10000.0f, 30.0f, 100.0f);
  assert(nearly_equal(estimated_frequency, 50.0f, 0.05f));
  assert(harmonics_extract(synthetic, SYNTHETIC_COUNT, 10000.0f,
                           estimated_frequency, 0.01f, extracted,
                           HARMONICS_MAX_COUNT,
                           &extracted_count) == HARMONICS_OK);
  assert(extracted_count == HARMONICS_MAX_COUNT);
  assert(nearly_equal(thd_calculate(extracted, extracted_count),
                      0.1f, 0.002f));
  assert(harmonics_extract(synthetic, SYNTHETIC_COUNT, 10000.0f,
                           estimated_frequency, 2.0f, extracted,
                           HARMONICS_MAX_COUNT,
                           &extracted_count) ==
         HARMONICS_FUNDAMENTAL_TOO_SMALL);
  assert(extracted_count == 0U);
  for (index = 0U;
       index < (sizeof(boundary_frequencies) /
                sizeof(boundary_frequencies[0]));
       index++)
  {
    uint32_t sample;
    const float pi = 3.14159265358979323846f;
    for (sample = 0U; sample < SYNTHETIC_COUNT; sample++)
    {
      synthetic[sample] = sinf(2.0f * pi * boundary_frequencies[index] *
                               (float)sample / 10000.0f);
    }
    estimated_frequency = frequency_estimate_fundamental(
        synthetic, SYNTHETIC_COUNT, 10000.0f, 30.0f, 100.0f);
    assert(nearly_equal(estimated_frequency, boundary_frequencies[index],
                        0.05f));
  }

  power_calculate(&power, voltage, current, 2U);
  assert(nearly_equal(power.active_power, 2.0f, 1.0e-6f));
  assert(nearly_equal(power.apparent_power, 2.0f, 1.0e-6f));
  assert(nearly_equal(power.nonactive_power, 0.0f, 1.0e-6f));
  assert(nearly_equal(power.power_factor, 1.0f, 1.0e-6f));
  assert(!power.fundamental_valid);
  assert(nearly_equal(power_calculate_nonactive(3.0f, 5.0f), 4.0f, 1.0e-6f));
  assert(nearly_equal(power_calculate_nonactive(5.0f, 3.0f), 0.0f, 1.0e-6f));
  assert(nearly_equal(power_calculate_distortion(5.0f, 3.0f), 4.0f, 1.0e-6f));
  assert(nearly_equal(power_calculate_distortion(3.0f, -5.0f), 0.0f, 1.0e-6f));

  /* ESP: Resistiva, inductiva (+30°), capacitiva (-30°), fuera de bin y con
   * corriente distorsionada: D^2 = V1^2*(I3^2 + I5^2).
   * ENG: Resistive, inductive (+30°), capacitive (-30°), off-bin and with distorted current: D^2 =
   * V1^2*(I3^2 + I5^2). */
  check_power_case(50.0f, 0.0f, 0.0f, 0.0f);
  check_power_case(50.0f, 0.5235988f, 0.0f, 0.0f);
  check_power_case(50.0f, -0.5235988f, 0.0f, 0.0f);
  check_power_case(51.3f, 0.5235988f, 0.0f, 0.0f);
  check_power_case(48.3f, -0.5235988f, 0.0f, 0.0f);
  check_power_case(50.0f, 0.5235988f, 1.5f, 1.0f);
  check_power_case(99.0f, 0.2f, 1.5f, 1.0f);
  check_power_case(30.5f, -0.2f, 1.5f, 1.0f);
  assert(!fundamental_phasors_estimate(voltage, current, 2U, 10000.0f,
                                       0.0f, NULL, NULL));
  check_fundamental_power_factor();
  check_crest_factor();
  check_processor_quality_fields();
  check_crest_factor_before_delay();
  check_crest_factor_triangle();

  assert(rms_calculate(NULL, 1U) == 0.0f);
  assert(adc_rms_calculate_volts(NULL, 1U, 3.3f, 4095U) == 0.0f);
  assert(frequency_estimate(NULL, 0U, 0.0f) == 0.0f);
  assert(thd_calculate(NULL, 0U) == 0.0f);

  check_frequency_stability();
  check_frequency_regularity();
  check_relative_thresholds_hysteresis();
  check_frequency_lpf_noisy_signal();
  check_coherent_sample_count();
  check_power_rms_floor();
  check_fundamental_boundaries();
  check_noncoherent_window();
  check_range_selector();
  check_range_nominal_calibration();
  check_range_over_range();
  check_range_over_range_calibrated();
  check_square_over_range();
  check_delay_compensated_power();
  check_delay_bypass_is_identical();
  check_delay_priming_and_limits();
  check_delay_block_alignment();
  check_delay_discontinuity();
  check_delay_review_cases();

  return 0;
}
