/*! @file fractional_delay.h
 *  @brief ESP: Línea de retardo fraccionario: FIR sinc enventanado (Blackman).
 *
 *  Wrapper DSP sobre arm_dot_prod_f32 (la aplicación no llama a arm_*). Un
 *  FIR de FRACTIONAL_DELAY_TAPS coeficientes retrasa la señal un número no
 *  entero de muestras, centrado en FRACTIONAL_DELAY_CENTER ± hasta
 *  FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES. Con el retardo en el centro exacto el
 *  filtro es una delta y el retardo entero es exacto. Error calculado con
 *  |desplazamiento| ≤ 3 muestras, de 50 Hz a 2,5 kHz a 10 kS/s: menor que
 *  0,001 % en magnitud y 0,0001° en fase (D4 del plan de calibración por
 *  rango).
 * ENG: Fractional delay line: windowed sinc FIR (Blackman).
 * DSP wrapper over arm_dot_prod_f32. A FIR of FRACTIONAL_DELAY_TAPS coefficients delays the signal
 * by a non-integer number of samples, centred on FRACTIONAL_DELAY_CENTER ±
 * FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES. With the delay exactly at the centre the filter is a delta.
 * Computed error with |shift| ≤ 3 samples, from 50 Hz to 2.5 kHz at 10 kS/s: below 0.001 % in
 * magnitude and 0.0001° in phase.
 */
#ifndef POWERMETER_CORE_INC_FRACTIONAL_DELAY_H_
#define POWERMETER_CORE_INC_FRACTIONAL_DELAY_H_

#include <stdbool.h>
#include <stdint.h>

/*! ESP: Coeficientes del FIR. | ENG: FIR coefficients. */
#define FRACTIONAL_DELAY_TAPS              63U
/*! ESP: Retardo entero del centro del FIR, en muestras.
 * ENG: Integer delay of the FIR centre, in samples. */
#define FRACTIONAL_DELAY_CENTER            ((FRACTIONAL_DELAY_TAPS - 1U) / 2U)
/*! ESP: Muestras que llenan la historia antes de la primera salida válida.
 * ENG: Samples that fill the history before the first valid output. */
#define FRACTIONAL_DELAY_PRIMING_SAMPLES   (FRACTIONAL_DELAY_TAPS - 1U)
/*! ESP: Desplazamiento máximo respecto del centro, en muestras.
 * ENG: Maximum shift from the centre, in samples. */
#define FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES 5.0f
/*! ESP: Módulo máximo del retardo entre canales que se compensa, en µs.
 * ENG: Maximum magnitude of the compensated delay between channels, in µs. */
#define FRACTIONAL_DELAY_MAX_US            500.0f

/*! @brief ESP: Estado de una línea de retardo. | ENG: State of a delay line. */
typedef struct
{
  float coefficients[FRACTIONAL_DELAY_TAPS]; /*!< ESP: h[0..62], suma 1. | ENG: h[0..62], sum 1. */
  float history[2U * FRACTIONAL_DELAY_TAPS]; /*!< ESP: Historia duplicada: cada
      muestra se escribe en p y en p + TAPS para que la ventana sea contigua.
      ENG: Duplicated history: each sample is written at p and at p + TAPS so that the window is
      contiguous. */
  uint32_t position;                         /*!< ESP: Posición de la muestra nueva. | ENG: Position of the new sample. */
  uint32_t primed;                           /*!< ESP: Muestras de cebado vistas. | ENG: Priming samples seen. */
} FractionalDelay;

/*! @brief ESP: Diseña el FIR para un retardo total y vacía la historia.
 *  @param line Línea a inicializar.
 *  @param delay_samples Retardo total en muestras; tiene que quedar dentro
 *         de FRACTIONAL_DELAY_CENTER ± FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES.
 *  @return false si la línea es NULL o el retardo no es finito o queda
 *          fuera de rango; la línea no se modifica.
 * ENG: Designs the FIR for a total delay and clears the history.
 * delay_samples: total delay, within FRACTIONAL_DELAY_CENTER ± FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES.
 * Returns false if the line is NULL or the delay is out of range or not finite; the line is not
 * modified.
 */
bool fractional_delay_init(FractionalDelay *line, float delay_samples);

/*! @brief ESP: Retardo entero exacto de FRACTIONAL_DELAY_CENTER muestras.
 *  @param line Línea a inicializar.
 *  @return false si la línea es NULL.
 * ENG: Exact integer delay of FRACTIONAL_DELAY_CENTER samples. Returns false if the line is NULL.
 */
bool fractional_delay_init_integer(FractionalDelay *line);

/*! @brief ESP: Procesa una muestra.
 *  @param line Línea inicializada.
 *  @param input Muestra nueva.
 *  @param output Recibe la salida retrasada.
 *  @return false mientras se ceba (las primeras
 *          FRACTIONAL_DELAY_PRIMING_SAMPLES muestras tras init o reset) o
 *          con argumentos NULL; la salida de esas muestras no se usa.
 * ENG: Processes one sample.
 * Returns false while priming (the first FRACTIONAL_DELAY_PRIMING_SAMPLES samples after init or
 * reset) or with NULL arguments; the output of those samples is not used.
 */
bool fractional_delay_process(FractionalDelay *line, float input,
                              float *output);

/*! @brief ESP: Vacía la historia y vuelve a cebar, sin cambiar los coeficientes.
 *  @param line Línea a reiniciar.
 * ENG: Clears the history and primes again, without changing the coefficients.
 */
void fractional_delay_reset(FractionalDelay *line);

#endif /* POWERMETER_CORE_INC_FRACTIONAL_DELAY_H_ */
