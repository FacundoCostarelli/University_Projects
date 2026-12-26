/*! @file measurement_window.h
 *  @brief ESP: Continuidad de las ventanas de medición (issue #12).
 *
 *  Entre la cola de bloques del ADC y el procesador de señal. Por cada
 *  bloque decide si entra en una ventana, fecha las ventanas y les asigna
 *  los recortes:
 *
 *  - **Hueco.** Un bloque con `gap_before` no entra en ninguna ventana: el
 *    procesador se reinicia en ese bloque, la ventana en curso se descarta y
 *    la siguiente arranca en el bloque que sigue, con la marca de
 *    discontinuidad. Con TIM2 detenido el corte cae dentro del propio bloque
 *    marcado, en un lugar que no se conoce, así que no puede ir con ninguno
 *    de los dos lados. Ninguna ventana junta muestras de antes y de después
 *    de un hueco.
 *  - **Reinicio sin hueco** (cambio de rango o de calibración, que
 *    reinician el procesador entre dos bloques): la ventana nueva arranca en
 *    el bloque siguiente, sin la marca de discontinuidad.
 *  - **Timestamp.** El de la primera muestra de la ventana: la que sigue a
 *    la última de la ventana anterior o, después de un reinicio, la primera
 *    del bloque más el cebado del retardo entre canales, si está activo.
 *  - **Recortes.** Muestra por muestra, a la ventana que las contiene: un
 *    bloque puede cerrar una ventana a la mitad. Con el retardo activo, la
 *    ventana de potencia usa además las FRACTIONAL_DELAY_PRIMING_SAMPLES
 *    muestras crudas anteriores a su comienzo, así que un recorte en las
 *    últimas de una ventana se asigna también a la siguiente, y uno en el
 *    cebado, a la primera.
 *
 *  Con adquisición continua, el procesador recibe los mismos bloques en el
 *  mismo orden que antes: las ventanas son las mismas, bit a bit.
 *
 *  No depende del HAL: se prueba en el host contra el procesador real
 *  (tests/test_measurement_window.c).
 * ENG: Continuity of the measurement windows, between the ADC block queue and the signal processor.
 * For each block it decides whether it enters a window, dates the windows and assigns the clipped
 * samples:
 * - Gap: a block with `gap_before` enters no window. The processor restarts, the current window is
 * discarded and the next one starts at the following block with the discontinuity mark. No window
 * joins samples from before and after a gap.
 * - Restart without a gap (range or calibration change): the new window starts at the next block,
 * without the mark.
 * - Timestamp: that of the first sample of the window, including the priming of the inter-channel
 * delay if active.
 * - Clipping: assigned sample by sample to the windows that contain them. With the delay active,
 * the power window also uses the FRACTIONAL_DELAY_PRIMING_SAMPLES raw samples before its start, so
 * clipping there counts for both windows.
 * With continuous acquisition the windows are the same as before, bit by bit. It does not depend on
 * the HAL (tests/test_measurement_window.c).
 */
#ifndef POWERMETER_CORE_INC_MEASUREMENT_WINDOW_H_
#define POWERMETER_CORE_INC_MEASUREMENT_WINDOW_H_

#include "signal_processor.h"

#include <stdbool.h>
#include <stdint.h>

/*! ESP: Códigos del ADC a partir de los cuales una muestra cuenta como
 *  recortada: a 4 cuentas o menos de cada extremo de la escala de 12 bits.
 * ENG: ADC codes beyond which a sample counts as clipped: 4 counts or less from each end of the
 * 12-bit scale. */
#define MEASUREMENT_WINDOW_CLIP_LOW_CODE   4U
#define MEASUREMENT_WINDOW_CLIP_HIGH_CODE  4091U

/*! @brief ESP: Bloque de muestras intercaladas, con su tiempo y su marca de hueco.
 * ENG: Block of interleaved samples, with its time and its gap mark. */
typedef struct
{
  const uint16_t *samples;
  uint32_t samples_per_channel;
  uint32_t timestamp_us;   /*!< ESP: primera muestra del bloque, módulo 2^32 | ENG: first sample of the block, modulo 2^32 */
  bool gap_before;         /*!< ESP: se perdieron muestras antes o dentro de él | ENG: samples were lost before or inside it */
} MeasurementBlock;

/*! @brief ESP: Una ventana cerrada. | ENG: A closed window. */
typedef struct
{
  AdcRmsResult rms[SIGNAL_PROCESSOR_MAX_CHANNELS];
  SignalPowerQualityResult power_quality;
  bool power_quality_ready;  /*!< ESP: la ventana de potencia cerró junto a la RMS | ENG: the power window closed together with the RMS one */
  uint32_t timestamp_us;     /*!< ESP: primera muestra de la ventana | ENG: first sample of the window */
  bool clipped[SIGNAL_PROCESSOR_MAX_CHANNELS];
  bool discontinuity;        /*!< ESP: es la primera ventana después de un hueco | ENG: it is the first window after a gap */
} MeasurementWindowResult;

/*! @brief ESP: Estado de la ventana en curso. | ENG: State of the current window. */
typedef struct
{
  uint32_t sample_period_us;
  uint32_t seen_reset_count;
  bool started;
  bool discontinuity_pending;
  uint32_t start_timestamp_us;
  bool pending_clip[SIGNAL_PROCESSOR_MAX_CHANNELS];
  uint32_t samples_since_clip[SIGNAL_PROCESSOR_MAX_CHANNELS];
} MeasurementWindow;

/*! @brief ESP: Inicializa la ventana para un procesador ya inicializado.
 *  @param window Estado a inicializar.
 *  @param processor Procesador al que se le pasarán los bloques.
 *  @param sample_period_us Período de muestreo, en µs.
 * ENG: Initializes the window for a processor that is already initialized. sample_period_us:
 * sampling period, in µs.
 */
void measurement_window_init(MeasurementWindow *window,
                             const SignalProcessor *processor,
                             uint32_t sample_period_us);

/*! @brief ESP: Procesa un bloque y devuelve la ventana que cierre en él.
 *  @param window Estado de la ventana en curso.
 *  @param processor Procesador de señal de dos canales.
 *  @param block Bloque a procesar.
 *  @param result Recibe la ventana cerrada, si la hay.
 *  @return true si una ventana RMS cerró en este bloque.
 * ENG: Processes a block and returns the window that closes in it. Returns true if an RMS window
 * closed in this block.
 */
bool measurement_window_process(MeasurementWindow *window,
                                SignalProcessor *processor,
                                const MeasurementBlock *block,
                                MeasurementWindowResult *result);

#endif /* POWERMETER_CORE_INC_MEASUREMENT_WINDOW_H_ */
