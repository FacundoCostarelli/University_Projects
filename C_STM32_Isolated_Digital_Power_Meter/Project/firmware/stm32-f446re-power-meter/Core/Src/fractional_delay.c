/*! @file fractional_delay.c
 *  @brief ESP: Línea de retardo fraccionario: FIR sinc enventanado (Blackman).
 *
 *  h[n] = w[n] · sinc(n − D), normalizado a suma 1, con D el retardo total y
 *  w la ventana Blackman fija, centrada en el tap FRACTIONAL_DELAY_CENTER.
 *  Escribiendo n − D = m − δ, con m = n − CENTER entero y δ = D − CENTER, el
 *  seno del numerador es sin(π(m − δ)) = −(−1)^m · sin(πδ): se calcula una
 *  sola vez y no depende de la reducción de argumento de sinf para m grande.
 * ENG: Fractional delay line: windowed sinc FIR (Blackman).
 * h[n] = w[n] · sinc(n − D), normalized to sum 1, with D the total delay and w the fixed Blackman
 * window centred on tap FRACTIONAL_DELAY_CENTER. Writing n − D = m − δ, with m = n − CENTER integer
 * and δ = D − CENTER, the sine of the numerator is −(−1)^m · sin(πδ): it is computed only once and
 * does not depend on the argument reduction of sinf for large m.
 */
#include "fractional_delay.h"

#include "arm_math.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define DELAY_PI                 3.14159265358979323846f
#define BLACKMAN_A0              0.42f
#define BLACKMAN_A1              0.5f
#define BLACKMAN_A2              0.08f
/*! ESP: Por debajo de esta distancia al centro, sinc(x) = 1.
 * ENG: Below this distance from the centre, sinc(x) = 1. */
#define SINC_ZERO_TOLERANCE      1.0e-6f

/*! @brief ESP: Ventana Blackman en el tap n de un FIR de FRACTIONAL_DELAY_TAPS.
 * ENG: Blackman window at tap n of a FIR of FRACTIONAL_DELAY_TAPS. */
static float blackman(uint32_t n)
{
  float phase = (2.0f * DELAY_PI * (float)n) /
                (float)(FRACTIONAL_DELAY_TAPS - 1U);

  return BLACKMAN_A0 - (BLACKMAN_A1 * cosf(phase)) +
         (BLACKMAN_A2 * cosf(2.0f * phase));
}

/*! @brief ESP: sinc(m − δ) con sin(πδ) ya calculado.
 * ENG: sinc(m − δ) with sin(πδ) already computed. */
static float shifted_sinc(int32_t m, float shift, float sine_of_shift)
{
  float x = (float)m - shift;
  float sign = ((m % 2) == 0) ? -1.0f : 1.0f;

  if (fabsf(x) < SINC_ZERO_TOLERANCE)
  {
    return 1.0f;
  }
  return (sign * sine_of_shift) / (DELAY_PI * x);
}

bool fractional_delay_init(FractionalDelay *line, float delay_samples)
{
  float shift;
  float sine_of_shift;
  float sum;
  uint32_t n;

  if ((line == NULL) || !isfinite(delay_samples))
  {
    return false;
  }
  shift = delay_samples - (float)FRACTIONAL_DELAY_CENTER;
  if (!(fabsf(shift) <= FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES))
  {
    return false;
  }
  sine_of_shift = sinf(DELAY_PI * shift);
  sum = 0.0f;
  for (n = 0U; n < FRACTIONAL_DELAY_TAPS; n++)
  {
    line->coefficients[n] =
        blackman(n) *
        shifted_sinc((int32_t)n - (int32_t)FRACTIONAL_DELAY_CENTER, shift,
                     sine_of_shift);
    sum += line->coefficients[n];
  }
  for (n = 0U; n < FRACTIONAL_DELAY_TAPS; n++)
  {
    line->coefficients[n] /= sum;
  }
  fractional_delay_reset(line);
  return true;
}

bool fractional_delay_init_integer(FractionalDelay *line)
{
  return fractional_delay_init(line, (float)FRACTIONAL_DELAY_CENTER);
}

bool fractional_delay_process(FractionalDelay *line, float input,
                              float *output)
{
  float32_t result;

  if ((line == NULL) || (output == NULL))
  {
    return false;
  }
  /* ESP: La posición baja con cada muestra: history[p .. p + TAPS − 1] queda
     ordenada de la más nueva a la más vieja, como h[0 .. TAPS − 1].
     ENG: The position goes down with each sample: history[p .. p + TAPS − 1] is ordered from newest
     to oldest, like h[0 .. TAPS − 1]. */
  line->position = (line->position == 0U) ? (FRACTIONAL_DELAY_TAPS - 1U)
                                          : (line->position - 1U);
  line->history[line->position] = input;
  line->history[line->position + FRACTIONAL_DELAY_TAPS] = input;
  arm_dot_prod_f32(line->coefficients, &line->history[line->position],
                   FRACTIONAL_DELAY_TAPS, &result);
  *output = result;
  if (line->primed < FRACTIONAL_DELAY_PRIMING_SAMPLES)
  {
    line->primed++;
    return false;
  }
  return true;
}

void fractional_delay_reset(FractionalDelay *line)
{
  if (line == NULL)
  {
    return;
  }
  memset(line->history, 0, sizeof(line->history));
  line->position = 0U;
  line->primed = 0U;
}
