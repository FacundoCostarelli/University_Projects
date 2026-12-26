/*! @file test_harmonic_accuracy.c
 *  @brief ESP: Error de los armónicos 2 a 15 que calcula el procesador, con una
 *         cuadrada y una triangular entre 49,5 y 50,5 Hz.
 *
 *  Medición para la propuesta de armónicos en la página 3 de la pantalla.
 *  Incluye signal_processor.c para llamar a calculate_harmonics_rfft(), que
 *  es estática: los armónicos son los que calcula el firmware, no una copia.
 *  En cada caso verifica primero que el THD de esos armónicos sea, bit a
 *  bit, el que publica el procesador.
 *
 *  Cuatro señales de 2 Vpp en el pin, la misma en los dos canales:
 *   - cuadrada muestreada sin filtro, como el generador conectado directo al
 *     pin: los armónicos de más de 5 kHz se pliegan sobre la banda, y los
 *     flancos caen en instantes de muestreo, de a 100 µs;
 *   - cuadrada de banda limitada (la serie de Fourier hasta 5 kHz), que
 *     separa el error del método del de ese muestreo;
 *   - triangular muestreada sin filtro, cuyo plegado decae como 1/h²;
 *   - senoidal pura, que da el piso: lo que se lee sin armónicos.
 *
 *  Barre la frecuencia de 49,50 a 50,50 Hz cada 0,05 Hz, con 8 fases por
 *  frecuencia. Para cada armónico informa el rango medido y el error máximo
 *  en puntos porcentuales de la fundamental. Falla si el THD de los
 *  armónicos difiere del del procesador, o si un error supera las cotas de
 *  regresión de abajo, que son aparte para los armónicos pares e impares.
 *
 *  Corre en `tools/build_firmware.py --test` con las mismas fuentes DSP de
 *  test_signal_tools, sin signal_processor.c, que ya entra por el include.
 * ENG: Error of harmonics 2 to 15 calculated by the processor, with a square and a triangular wave
 * between 49.5 and 50.5 Hz.
 * It includes signal_processor.c to call calculate_harmonics_rfft(), which is static: the harmonics
 * are those of the firmware. In each case it first checks that their THD is, bit by bit, the
 * published one.
 * Four signals of 2 Vpp at the pin, the same on both channels: square wave sampled without filter
 * (harmonics above 5 kHz fold back), band-limited square wave (Fourier series up to 5 kHz),
 * triangular wave without filter, and pure sine, which gives the floor.
 * It sweeps from 49.50 to 50.50 Hz every 0.05 Hz, with 8 phases per frequency, and reports the
 * range and the maximum error in percentage points of the fundamental. It fails if the THD differs
 * or an error exceeds the regression limits. It runs in `tools/build_firmware.py --test`.
 */
#include "../Core/Src/signal_processor.c"

#include <assert.h>
#include <math.h>
#include <stdio.h>

#define TEST_SAMPLE_RATE_HZ   10000.0
#define TEST_WINDOW           2000U
#define TEST_REFERENCE_V      3.3
#define TEST_MAXIMUM_CODE     4095U
#define TEST_REST_V           1.65
#define TEST_PEAK_V           1.0
#define TEST_FREQUENCY_MIN_HZ 49.5
#define TEST_FREQUENCY_STEP   0.05
#define TEST_FREQUENCY_STEPS  21U
#define TEST_PHASES           8U
#define TEST_FIRST_HARMONIC   2U
#define TEST_LAST_HARMONIC    15U
#define TEST_PI               3.14159265358979323846
#define TEST_PERCENT          100.0
/* ESP: Cotas de regresión, en puntos porcentuales de la fundamental: algo más
 * que el peor error medido el 05/11 con el firmware de main (dcdc877).
 * Redefinibles en compilación para explorar otras señales o radios.
 * ENG: Regression limits, in percentage points of the fundamental: slightly above the worst
 * measured error. They can be redefined at compile time. */
#ifndef TEST_BOUND_ODD_PP
#define TEST_BOUND_ODD_PP                 0.08
#endif
#ifndef TEST_BOUND_EVEN_SAMPLED_SQUARE_PP
#define TEST_BOUND_EVEN_SAMPLED_SQUARE_PP 0.85
#endif
#ifndef TEST_BOUND_EVEN_PP
#define TEST_BOUND_EVEN_PP                0.12
#endif

typedef enum
{
  WAVE_SQUARE_SAMPLED = 0,
  WAVE_SQUARE_BANDLIMITED,
  WAVE_TRIANGLE,
  WAVE_SINE,
  WAVE_COUNT
} Wave;

typedef struct
{
  double minimum[TEST_LAST_HARMONIC + 1U];
  double maximum[TEST_LAST_HARMONIC + 1U];
  double thd_minimum;
  double thd_maximum;
  double frequency_error_max;
} WaveStats;

static const char *const wave_names[WAVE_COUNT] = {
  "cuadrada directa al pin", "cuadrada de banda limitada", "triangular",
  "senoidal pura"
};

/* ESP: El muestreo de los flancos de la cuadrada pone armónicos pares: medio
 * paso de muestreo de asimetría en un período de 200 muestras es un
 * ciclo de trabajo de 50,25 %, y eso da pi·0,0025 = 0,79 % en cada par.
 * ENG: Sampling the edges of the square wave adds even harmonics: half a sampling step of asymmetry
 * in 200 samples is a duty cycle of 50.25 %, which gives pi·0.0025 = 0.79 % in each even one. */
static const double even_bounds_pp[WAVE_COUNT] = {
  TEST_BOUND_EVEN_SAMPLED_SQUARE_PP, TEST_BOUND_EVEN_PP, TEST_BOUND_EVEN_PP,
  TEST_BOUND_EVEN_PP
};

/*! @brief ESP: Valor de la señal, de amplitud 1, en `cycles` períodos.
 *  @param wave Señal.
 *  @param cycles Fase en períodos de la fundamental (f·t más la inicial).
 *  @param fundamental_hz Fundamental, para cortar la serie en 5 kHz.
 * ENG: Value of the signal, of amplitude 1, at `cycles` periods.
 * cycles: phase in periods of the fundamental. fundamental_hz: used to cut the series at 5 kHz.
 */
static double wave_value(Wave wave, double cycles, double fundamental_hz)
{
  double fraction = cycles - floor(cycles);
  double sum = 0.0;
  unsigned harmonic;

  switch (wave)
  {
    case WAVE_SQUARE_SAMPLED:
      return (fraction < 0.5) ? 1.0 : -1.0;
    case WAVE_SQUARE_BANDLIMITED:
      for (harmonic = 1U;
           ((double)harmonic * fundamental_hz) < (0.5 * TEST_SAMPLE_RATE_HZ);
           harmonic += 2U)
      {
        sum += sin(2.0 * TEST_PI * (double)harmonic * cycles) /
               (double)harmonic;
      }
      return (4.0 / TEST_PI) * sum;
    case WAVE_TRIANGLE:
      return (2.0 / TEST_PI) * asin(sin(2.0 * TEST_PI * cycles));
    case WAVE_SINE:
    default:
      return sin(2.0 * TEST_PI * cycles);
  }
}

/*! @brief ESP: Armónico teórico de la señal analógica, en % de la fundamental.
 * ENG: Theoretical harmonic of the analog signal, in % of the fundamental. */
static double theory_percent(Wave wave, unsigned harmonic)
{
  if (((harmonic % 2U) == 0U) || (wave == WAVE_SINE))
  {
    return 0.0;
  }
  if (wave == WAVE_TRIANGLE)
  {
    return TEST_PERCENT / ((double)harmonic * (double)harmonic);
  }
  return TEST_PERCENT / (double)harmonic;
}

/*! @brief ESP: Procesa una ventana y devuelve los armónicos de la corriente.
 *  @param harmonics Recibe HARMONICS_MAX_COUNT amplitudes del firmware.
 *  @param thd Recibe el THD de la corriente que publica el procesador.
 *  @param fundamental_hz Recibe la fundamental que estimó el procesador.
 * ENG: Processes a window and returns the current harmonics.
 * harmonics: HARMONICS_MAX_COUNT amplitudes. thd: published current THD. fundamental_hz: estimated
 * fundamental.
 */
static void run_window(Wave wave, double frequency_hz, double phase,
                       float *harmonics, float *thd, float *fundamental_hz)
{
  static uint16_t samples[TEST_WINDOW * 2U];
  static SignalProcessor processor;
  SignalChannelConfig configs[2];
  SignalPowerQualityResult quality;
  uint32_t completion_offset = 0U;
  uint32_t harmonic_count = 0U;
  uint32_t index;
  double cycles;
  long code;

  for (index = 0U; index < TEST_WINDOW; index++)
  {
    cycles = (frequency_hz * (double)index / TEST_SAMPLE_RATE_HZ) + phase;
    code = lround((TEST_REST_V +
                   (TEST_PEAK_V * wave_value(wave, cycles, frequency_hz))) *
                  ((double)TEST_MAXIMUM_CODE / TEST_REFERENCE_V));
    assert((code > 0L) && (code < (long)TEST_MAXIMUM_CODE));
    samples[2U * index] = (uint16_t)code;
    samples[(2U * index) + 1U] = (uint16_t)code;
  }

  configs[0].sample_rate_hz = (float)TEST_SAMPLE_RATE_HZ;
  configs[0].reference_voltage = (float)TEST_REFERENCE_V;
  configs[0].maximum_code = TEST_MAXIMUM_CODE;
  configs[0].rms_window_samples = TEST_WINDOW;
  configs[0].calibration.gain = 1.0f;
  configs[0].calibration.offset = 0.0f;
  configs[1] = configs[0];
  assert(signal_processor_init(&processor, configs, 2U));
  assert(signal_processor_process_interleaved(&processor, samples,
                                               TEST_WINDOW,
                                               &completion_offset));
  assert(processor.power_quality_ready);
  assert(processor.current_thd_valid);

  /* ESP: La ventana física quedó sin continua y sin reemplazar: son las mismas
     muestras y la misma fundamental que usó calculate_power_quality().
     ENG: The physical window has no DC and was not replaced: they are the same samples and
     fundamental used by calculate_power_quality(). */
  *fundamental_hz = validated_fundamental_hz(&processor);
  assert(calculate_harmonics_rfft(
      processor.physical_windows[SIGNAL_CURRENT_CHANNEL], TEST_WINDOW,
      (float)TEST_SAMPLE_RATE_HZ, *fundamental_hz,
      channel_full_scale_peak(&processor.channels[SIGNAL_CURRENT_CHANNEL]) *
          SIGNAL_THD_MIN_FS_RATIO,
      harmonics, &harmonic_count));
  assert(harmonic_count == HARMONICS_MAX_COUNT);
  *thd = processor.current_thd;
  assert(thd_calculate(harmonics, harmonic_count) == *thd);

  /* ESP: Lo que el procesador publica para la página 3 son estos mismos
     armónicos, divididos por la fundamental (issue #31).
     ENG: What the processor publishes for page 3 are these same harmonics, divided by the
     fundamental. */
  assert(signal_processor_take_power_quality(&processor, &quality));
  for (index = 0U; index < SIGNAL_HARMONIC_RATIO_COUNT; index++)
  {
    assert(quality.current_harmonic_ratio[index] ==
           harmonics[index + SIGNAL_HARMONIC_RATIO_FIRST - 1U] /
               harmonics[0]);
  }
}

/*! @brief ESP: Barre frecuencia y fase y acumula el rango medido.
 * ENG: Sweeps frequency and phase and accumulates the measured range. */
static void sweep(Wave wave, WaveStats *stats)
{
  float harmonics[HARMONICS_MAX_COUNT];
  float thd;
  float fundamental_hz;
  double frequency_hz;
  double percent;
  unsigned step;
  unsigned phase;
  unsigned harmonic;

  for (harmonic = 0U; harmonic <= TEST_LAST_HARMONIC; harmonic++)
  {
    stats->minimum[harmonic] = INFINITY;
    stats->maximum[harmonic] = -INFINITY;
  }
  stats->thd_minimum = INFINITY;
  stats->thd_maximum = -INFINITY;
  stats->frequency_error_max = 0.0;

  for (step = 0U; step < TEST_FREQUENCY_STEPS; step++)
  {
    frequency_hz = TEST_FREQUENCY_MIN_HZ + ((double)step * TEST_FREQUENCY_STEP);
    for (phase = 0U; phase < TEST_PHASES; phase++)
    {
      run_window(wave, frequency_hz, (double)phase / (double)TEST_PHASES,
                 harmonics, &thd, &fundamental_hz);
      for (harmonic = TEST_FIRST_HARMONIC; harmonic <= TEST_LAST_HARMONIC;
           harmonic++)
      {
        percent = TEST_PERCENT * (double)harmonics[harmonic - 1U] /
                  (double)harmonics[0];
        stats->minimum[harmonic] = fmin(stats->minimum[harmonic], percent);
        stats->maximum[harmonic] = fmax(stats->maximum[harmonic], percent);
      }
      stats->thd_minimum = fmin(stats->thd_minimum, TEST_PERCENT * thd);
      stats->thd_maximum = fmax(stats->thd_maximum, TEST_PERCENT * thd);
      stats->frequency_error_max =
          fmax(stats->frequency_error_max,
               fabs((double)fundamental_hz - frequency_hz));
    }
  }
}

/*! @brief ESP: Error máximo, en puntos porcentuales, contra la señal analógica.
 * ENG: Maximum error, in percentage points, against the analog signal. */
static double max_error_pp(Wave wave, const WaveStats *stats,
                           unsigned harmonic)
{
  double theory = theory_percent(wave, harmonic);

  return fmax(fabs(stats->minimum[harmonic] - theory),
              fabs(stats->maximum[harmonic] - theory));
}

/*! @brief ESP: Imprime la tabla de una señal y verifica sus cotas de regresión.
 * ENG: Prints the table of a signal and checks its regression limits. */
static void report(Wave wave, const WaveStats *stats)
{
  unsigned harmonic;
  double error;
  double worst_odd = 0.0;
  double worst_even = 0.0;

  printf("\n%s: THD (2 a 40) entre %.3f y %.3f %%; fundamental estimada "
         "con error de hasta %.4f Hz\n",
         wave_names[wave], stats->thd_minimum, stats->thd_maximum,
         stats->frequency_error_max);
  printf("  h   teórico %%   medido %% (mín a máx)   error máx (pp)\n");
  for (harmonic = TEST_FIRST_HARMONIC; harmonic <= TEST_LAST_HARMONIC;
       harmonic++)
  {
    error = max_error_pp(wave, stats, harmonic);
    if ((harmonic % 2U) == 0U)
    {
      worst_even = fmax(worst_even, error);
    }
    else
    {
      worst_odd = fmax(worst_odd, error);
    }
    printf("  %2u  %9.3f   %8.3f a %8.3f   %8.3f\n", harmonic,
           theory_percent(wave, harmonic), stats->minimum[harmonic],
           stats->maximum[harmonic], error);
  }
  printf("  peor error: impares %.3f pp (cota %.2f), pares %.3f pp "
         "(cota %.2f)\n", worst_odd, TEST_BOUND_ODD_PP, worst_even,
         even_bounds_pp[wave]);
  assert(worst_odd <= TEST_BOUND_ODD_PP);
  assert(worst_even <= even_bounds_pp[wave]);
}

int main(void)
{
  static WaveStats stats[WAVE_COUNT];
  unsigned wave;

  printf("Armónicos 2 a 15 de la corriente, en %% de la fundamental: "
         "%.2f a %.2f Hz cada %.2f Hz, %u fases, ventana de %u muestras a "
         "%.0f Hz, 2 Vpp en el pin.\n",
         TEST_FREQUENCY_MIN_HZ,
         TEST_FREQUENCY_MIN_HZ +
             ((TEST_FREQUENCY_STEPS - 1U) * TEST_FREQUENCY_STEP),
         TEST_FREQUENCY_STEP, TEST_PHASES, TEST_WINDOW, TEST_SAMPLE_RATE_HZ);
  for (wave = 0U; wave < (unsigned)WAVE_COUNT; wave++)
  {
    sweep((Wave)wave, &stats[wave]);
    report((Wave)wave, &stats[wave]);
  }
  printf("\ntest_harmonic_accuracy: APROBADO\n");
  return 0;
}
