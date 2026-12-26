/*! @file test_fractional_delay.c
 *  @brief ESP: Pruebas en host del filtro de retardo fraccionario (D4 del plan de
 *         calibración por rango).
 *
 *  Magnitud y fase se miden con un ajuste de tres parámetros a frecuencia
 *  conocida (A·cos + B·sin + C, en double) sobre la salida en régimen, contra
 *  el seno ideal retrasado FRACTIONAL_DELAY_CENTER − d·fs muestras.
 * ENG: Host tests of the fractional delay filter.
 * Magnitude and phase are measured with a three-parameter fit at a known frequency (A·cos + B·sin +
 * C, in double) on the steady output, against the ideal sine delayed FRACTIONAL_DELAY_CENTER − d·fs
 * samples.
 */
#include "fractional_delay.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>

#define TEST_SAMPLE_RATE_HZ   10000.0
#define TEST_PI               3.14159265358979323846
#define TEST_DEGREES_PER_RAD  (180.0 / TEST_PI)
#define TEST_SAMPLES          4000U
#define TEST_SETTLE_SAMPLES   200U
#define TEST_AMPLITUDE        1.0
#define TEST_MAX_MAG_ERROR    1.0e-4  /*!< ESP: 0,01 %. | ENG: 0.01 %. */
#define TEST_MAX_PHASE_DEG    0.005
#define TEST_MAX_PHASE_50_DEG 0.002
#define TEST_SUM_TOLERANCE    1.0e-6f
#define TEST_US_PER_S         1.0e6
#define TEST_DELAY_COUNT      7U
#define TEST_FREQUENCY_COUNT  6U
#define TEST_OVER_SHIFT       6.0f    /*!< ESP: 600 µs a 10 kS/s. | ENG: 600 µs at 10 kS/s. */
#define TEST_EDGE_SHIFT       5.0f    /*!< ESP: 500 µs a 10 kS/s: el límite. | ENG: 500 µs at 10 kS/s: the limit. */
#define TEST_FIFTY_HZ         50.0

static const double test_delays_us[TEST_DELAY_COUNT] = {
    -300.0, -150.0, -37.5, 0.0, 37.5, 150.0, 300.0};
static const double test_frequencies_hz[TEST_FREQUENCY_COUNT] = {
    50.0, 150.0, 500.0, 1000.0, 2000.0, 2500.0};

/*! @brief ESP: Resultado del ajuste: amplitud y fase de A·cos + B·sin.
 * ENG: Result of the fit: amplitude and phase of A·cos + B·sin. */
typedef struct
{
  double amplitude;
  double phase_rad;
} SineFit;

/*! @brief ESP: Resuelve un sistema 3×3 por Cramer. | ENG: Solves a 3×3 system by Cramer's rule. */
static void solve3(const double m[3][3], const double b[3], double x[3])
{
  double det;
  double t[3][3];
  unsigned column;
  unsigned row;
  unsigned k;

  det = (m[0][0] * ((m[1][1] * m[2][2]) - (m[1][2] * m[2][1]))) -
        (m[0][1] * ((m[1][0] * m[2][2]) - (m[1][2] * m[2][0]))) +
        (m[0][2] * ((m[1][0] * m[2][1]) - (m[1][1] * m[2][0])));
  for (k = 0U; k < 3U; k++)
  {
    for (row = 0U; row < 3U; row++)
    {
      for (column = 0U; column < 3U; column++)
      {
        t[row][column] = (column == k) ? b[row] : m[row][column];
      }
    }
    x[k] = ((t[0][0] * ((t[1][1] * t[2][2]) - (t[1][2] * t[2][1]))) -
            (t[0][1] * ((t[1][0] * t[2][2]) - (t[1][2] * t[2][0]))) +
            (t[0][2] * ((t[1][0] * t[2][1]) - (t[1][1] * t[2][0])))) /
           det;
  }
}

/*! @brief ESP: Ajusta y[n] ≈ A·cos(ωn) + B·sin(ωn) + C por mínimos cuadrados.
 * ENG: Fits y[n] ≈ A·cos(ωn) + B·sin(ωn) + C by least squares. */
static SineFit fit_sine(const float *y, unsigned first, unsigned count,
                        double omega)
{
  double m[3][3] = {{0.0}};
  double b[3] = {0.0};
  double x[3];
  double basis[3];
  unsigned n;
  unsigned row;
  unsigned column;
  SineFit fit;

  for (n = first; n < (first + count); n++)
  {
    basis[0] = cos(omega * (double)n);
    basis[1] = sin(omega * (double)n);
    basis[2] = 1.0;
    for (row = 0U; row < 3U; row++)
    {
      b[row] += basis[row] * (double)y[n];
      for (column = 0U; column < 3U; column++)
      {
        m[row][column] += basis[row] * basis[column];
      }
    }
  }
  solve3(m, b, x);
  fit.amplitude = hypot(x[0], x[1]);
  fit.phase_rad = atan2(-x[1], x[0]);
  return fit;
}

/*! @brief ESP: Diferencia de fase reducida a (−π, π].
 * ENG: Phase difference reduced to (−π, π]. */
static double wrap(double angle)
{
  while (angle > TEST_PI)
  {
    angle -= 2.0 * TEST_PI;
  }
  while (angle <= -TEST_PI)
  {
    angle += 2.0 * TEST_PI;
  }
  return angle;
}

/*! @brief ESP: Pasa un seno por la línea y mide errores contra el ideal.
 * ENG: Passes a sine through the line and measures errors against the ideal one. */
static void measure(FractionalDelay *line, double frequency_hz,
                    double total_delay_samples, double *mag_error,
                    double *phase_error_deg)
{
  static float output[TEST_SAMPLES];
  double omega = 2.0 * TEST_PI * frequency_hz / TEST_SAMPLE_RATE_HZ;
  SineFit fit;
  unsigned n;
  float value;

  for (n = 0U; n < TEST_SAMPLES; n++)
  {
    (void)fractional_delay_process(
        line, (float)(TEST_AMPLITUDE * cos(omega * (double)n)), &value);
    output[n] = value;
  }
  fit = fit_sine(output, TEST_SETTLE_SAMPLES,
                 TEST_SAMPLES - TEST_SETTLE_SAMPLES, omega);
  /* ESP: El ideal es cos(ω(n − D)), cuya fase en esta convención es −ω·D.
   * ENG: The ideal one is cos(ω(n − D)), whose phase in this convention is −ω·D. */
  *mag_error = fabs((fit.amplitude / TEST_AMPLITUDE) - 1.0);
  *phase_error_deg =
      fabs(wrap(fit.phase_rad + (omega * total_delay_samples))) *
      TEST_DEGREES_PER_RAD;
}

/*! @brief ESP: Magnitud y fase dentro de lo prometido en D4, de 50 Hz a 2,5 kHz.
 * ENG: Magnitude and phase within the specification, from 50 Hz to 2.5 kHz. */
static void test_accuracy(void)
{
  FractionalDelay line;
  double shift;
  double mag_error;
  double phase_error;
  unsigned d;
  unsigned f;

  for (d = 0U; d < TEST_DELAY_COUNT; d++)
  {
    shift = test_delays_us[d] * TEST_SAMPLE_RATE_HZ / TEST_US_PER_S;
    for (f = 0U; f < TEST_FREQUENCY_COUNT; f++)
    {
      assert(fractional_delay_init(
          &line, (float)((double)FRACTIONAL_DELAY_CENTER - shift)));
      measure(&line, test_frequencies_hz[f],
              (double)FRACTIONAL_DELAY_CENTER - shift, &mag_error,
              &phase_error);
      assert(mag_error <= TEST_MAX_MAG_ERROR);
      assert(phase_error <= TEST_MAX_PHASE_DEG);
      if (test_frequencies_hz[f] == TEST_FIFTY_HZ)
      {
        assert(phase_error <= TEST_MAX_PHASE_50_DEG);
      }
    }
  }
}

/*! @brief ESP: Coeficientes con ganancia 1 en continua; límites del retardo.
 * ENG: Coefficients with unity DC gain; limits of the delay. */
static void test_design(void)
{
  FractionalDelay line;
  float sum;
  unsigned n;

  assert(fractional_delay_init(&line, (float)FRACTIONAL_DELAY_CENTER - 1.5f));
  sum = 0.0f;
  for (n = 0U; n < FRACTIONAL_DELAY_TAPS; n++)
  {
    sum += line.coefficients[n];
  }
  assert(fabsf(sum - 1.0f) <= TEST_SUM_TOLERANCE);
  assert(fractional_delay_init(&line,
                               (float)FRACTIONAL_DELAY_CENTER + TEST_EDGE_SHIFT));
  assert(fractional_delay_init(&line,
                               (float)FRACTIONAL_DELAY_CENTER - TEST_EDGE_SHIFT));
  assert(!fractional_delay_init(&line,
                                (float)FRACTIONAL_DELAY_CENTER + TEST_OVER_SHIFT));
  assert(!fractional_delay_init(&line,
                                (float)FRACTIONAL_DELAY_CENTER - TEST_OVER_SHIFT));
  assert(!fractional_delay_init(&line, NAN));
  assert(!fractional_delay_init(&line, INFINITY));
  assert(!fractional_delay_init(NULL, (float)FRACTIONAL_DELAY_CENTER));
}

/*! @brief ESP: El retardo entero es exacto: la salida es la entrada 31 muestras
 *         antes, bit a bit.
 * ENG: The integer delay is exact: the output is the input 31 samples earlier, bit by bit. */
static void test_integer_delay(void)
{
  FractionalDelay line;
  float output;
  float input;
  unsigned n;

  assert(fractional_delay_init_integer(&line));
  for (n = 0U; n < (3U * FRACTIONAL_DELAY_TAPS); n++)
  {
    input = (float)n * 0.37f - 5.0f;
    (void)fractional_delay_process(&line, input, &output);
    if (n >= FRACTIONAL_DELAY_CENTER)
    {
      assert(output == ((float)(n - FRACTIONAL_DELAY_CENTER) * 0.37f - 5.0f));
    }
  }
}

/*! @brief ESP: Cebado: 62 salidas falsas, después verdaderas; reset vuelve a cebar.
 * ENG: Priming: 62 false outputs, then true ones; reset primes again. */
static void test_priming(void)
{
  FractionalDelay line;
  float output;
  unsigned n;

  assert(FRACTIONAL_DELAY_PRIMING_SAMPLES == (FRACTIONAL_DELAY_TAPS - 1U));
  assert(fractional_delay_init(&line, (float)FRACTIONAL_DELAY_CENTER - 1.5f));
  for (n = 0U; n < FRACTIONAL_DELAY_PRIMING_SAMPLES; n++)
  {
    assert(!fractional_delay_process(&line, 1.0f, &output));
  }
  assert(fractional_delay_process(&line, 1.0f, &output));
  assert(fabsf(output - 1.0f) <= TEST_SUM_TOLERANCE);
  fractional_delay_reset(&line);
  for (n = 0U; n < FRACTIONAL_DELAY_PRIMING_SAMPLES; n++)
  {
    assert(!fractional_delay_process(&line, 1.0f, &output));
  }
  assert(fractional_delay_process(&line, 1.0f, &output));
  assert(!fractional_delay_process(NULL, 1.0f, &output));
}

/*! @brief ESP: Después de un reset no queda nada de la historia anterior.
 * ENG: After a reset nothing remains of the previous history. */
static void test_reset_clears_history(void)
{
  FractionalDelay used;
  FractionalDelay fresh;
  float out_used;
  float out_fresh;
  unsigned n;

  assert(fractional_delay_init(&used, (float)FRACTIONAL_DELAY_CENTER + 2.25f));
  assert(fractional_delay_init(&fresh, (float)FRACTIONAL_DELAY_CENTER + 2.25f));
  for (n = 0U; n < 100U; n++)
  {
    (void)fractional_delay_process(&used, 1000.0f, &out_used);
  }
  fractional_delay_reset(&used);
  for (n = 0U; n < (2U * FRACTIONAL_DELAY_TAPS); n++)
  {
    (void)fractional_delay_process(&used, sinf((float)n), &out_used);
    (void)fractional_delay_process(&fresh, sinf((float)n), &out_fresh);
    assert(out_used == out_fresh);
  }
}

int main(void)
{
  test_design();
  test_integer_delay();
  test_priming();
  test_reset_clears_history();
  test_accuracy();
  return 0;
}
