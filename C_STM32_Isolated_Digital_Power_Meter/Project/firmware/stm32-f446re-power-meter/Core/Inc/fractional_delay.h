/*! @file fractional_delay.h
 *  @brief Línea de retardo fraccionario: FIR sinc enventanado (Blackman).
 *
 *  Wrapper DSP sobre arm_dot_prod_f32 (la aplicación no llama a arm_*). Un
 *  FIR de FRACTIONAL_DELAY_TAPS coeficientes retrasa la señal un número no
 *  entero de muestras, centrado en FRACTIONAL_DELAY_CENTER ± hasta
 *  FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES. Con el retardo en el centro exacto el
 *  filtro es una delta y el retardo entero es exacto. Error calculado con
 *  |desplazamiento| ≤ 3 muestras, de 50 Hz a 2,5 kHz a 10 kS/s: menor que
 *  0,001 % en magnitud y 0,0001° en fase (D4 del plan de calibración por
 *  rango).
 */
#ifndef POWERMETER_CORE_INC_FRACTIONAL_DELAY_H_
#define POWERMETER_CORE_INC_FRACTIONAL_DELAY_H_

#include <stdbool.h>
#include <stdint.h>

/*! Coeficientes del FIR. */
#define FRACTIONAL_DELAY_TAPS              63U
/*! Retardo entero del centro del FIR, en muestras. */
#define FRACTIONAL_DELAY_CENTER            ((FRACTIONAL_DELAY_TAPS - 1U) / 2U)
/*! Muestras que llenan la historia antes de la primera salida válida. */
#define FRACTIONAL_DELAY_PRIMING_SAMPLES   (FRACTIONAL_DELAY_TAPS - 1U)
/*! Desplazamiento máximo respecto del centro, en muestras. */
#define FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES 5.0f
/*! Módulo máximo del retardo entre canales que se compensa, en µs. */
#define FRACTIONAL_DELAY_MAX_US            500.0f

/*! @brief Estado de una línea de retardo. */
typedef struct
{
  float coefficients[FRACTIONAL_DELAY_TAPS]; /*!< h[0..62], suma 1. */
  float history[2U * FRACTIONAL_DELAY_TAPS]; /*!< Historia duplicada: cada
      muestra se escribe en p y en p + TAPS para que la ventana sea contigua. */
  uint32_t position;                         /*!< Posición de la muestra nueva. */
  uint32_t primed;                           /*!< Muestras de cebado vistas. */
} FractionalDelay;

/*! @brief Diseña el FIR para un retardo total y vacía la historia.
 *  @param line Línea a inicializar.
 *  @param delay_samples Retardo total en muestras; tiene que quedar dentro
 *         de FRACTIONAL_DELAY_CENTER ± FRACTIONAL_DELAY_MAX_SHIFT_SAMPLES.
 *  @return false si la línea es NULL o el retardo no es finito o queda
 *          fuera de rango; la línea no se modifica.
 */
bool fractional_delay_init(FractionalDelay *line, float delay_samples);

/*! @brief Retardo entero exacto de FRACTIONAL_DELAY_CENTER muestras.
 *  @param line Línea a inicializar.
 *  @return false si la línea es NULL.
 */
bool fractional_delay_init_integer(FractionalDelay *line);

/*! @brief Procesa una muestra.
 *  @param line Línea inicializada.
 *  @param input Muestra nueva.
 *  @param output Recibe la salida retrasada.
 *  @return false mientras se ceba (las primeras
 *          FRACTIONAL_DELAY_PRIMING_SAMPLES muestras tras init o reset) o
 *          con argumentos NULL; la salida de esas muestras no se usa.
 */
bool fractional_delay_process(FractionalDelay *line, float input,
                              float *output);

/*! @brief Vacía la historia y vuelve a cebar, sin cambiar los coeficientes.
 *  @param line Línea a reiniciar.
 */
void fractional_delay_reset(FractionalDelay *line);

#endif /* POWERMETER_CORE_INC_FRACTIONAL_DELAY_H_ */
