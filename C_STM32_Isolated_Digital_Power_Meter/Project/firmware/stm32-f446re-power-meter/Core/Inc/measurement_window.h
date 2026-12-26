/*! @file measurement_window.h
 *  @brief Continuidad de las ventanas de medición (issue #12).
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
 */
#ifndef POWERMETER_CORE_INC_MEASUREMENT_WINDOW_H_
#define POWERMETER_CORE_INC_MEASUREMENT_WINDOW_H_

#include "signal_processor.h"

#include <stdbool.h>
#include <stdint.h>

/*! Códigos del ADC a partir de los cuales una muestra cuenta como
 *  recortada: a 4 cuentas o menos de cada extremo de la escala de 12 bits. */
#define MEASUREMENT_WINDOW_CLIP_LOW_CODE   4U
#define MEASUREMENT_WINDOW_CLIP_HIGH_CODE  4091U

/*! @brief Bloque de muestras intercaladas, con su tiempo y su marca de hueco. */
typedef struct
{
  const uint16_t *samples;
  uint32_t samples_per_channel;
  uint32_t timestamp_us;   /*!< primera muestra del bloque, módulo 2^32 */
  bool gap_before;         /*!< se perdieron muestras antes o dentro de él */
} MeasurementBlock;

/*! @brief Una ventana cerrada. */
typedef struct
{
  AdcRmsResult rms[SIGNAL_PROCESSOR_MAX_CHANNELS];
  SignalPowerQualityResult power_quality;
  bool power_quality_ready;  /*!< la ventana de potencia cerró junto a la RMS */
  uint32_t timestamp_us;     /*!< primera muestra de la ventana */
  bool clipped[SIGNAL_PROCESSOR_MAX_CHANNELS];
  bool discontinuity;        /*!< es la primera ventana después de un hueco */
} MeasurementWindowResult;

/*! @brief Estado de la ventana en curso. */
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

/*! @brief Inicializa la ventana para un procesador ya inicializado.
 *  @param window Estado a inicializar.
 *  @param processor Procesador al que se le pasarán los bloques.
 *  @param sample_period_us Período de muestreo, en µs.
 */
void measurement_window_init(MeasurementWindow *window,
                             const SignalProcessor *processor,
                             uint32_t sample_period_us);

/*! @brief Procesa un bloque y devuelve la ventana que cierre en él.
 *  @param window Estado de la ventana en curso.
 *  @param processor Procesador de señal de dos canales.
 *  @param block Bloque a procesar.
 *  @param result Recibe la ventana cerrada, si la hay.
 *  @return true si una ventana RMS cerró en este bloque.
 */
bool measurement_window_process(MeasurementWindow *window,
                                SignalProcessor *processor,
                                const MeasurementBlock *block,
                                MeasurementWindowResult *result);

#endif /* POWERMETER_CORE_INC_MEASUREMENT_WINDOW_H_ */
