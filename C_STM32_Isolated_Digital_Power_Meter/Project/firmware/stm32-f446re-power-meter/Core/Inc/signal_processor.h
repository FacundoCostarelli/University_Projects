#ifndef SIGNAL_PROCESSOR_H_
#define SIGNAL_PROCESSOR_H_

#include "fractional_delay.h"
#include "signal_tools.h"

#include <stdbool.h>
#include <stdint.h>

#define SIGNAL_PROCESSOR_MAX_CHANNELS 2U
/* Armónicos de la corriente que se publican para la página 3 de la
 * pantalla, del 2 al 15 (issue #31). */
#define SIGNAL_HARMONIC_RATIO_FIRST 2U
#define SIGNAL_HARMONIC_RATIO_COUNT 14U

typedef struct
{
  float sample_rate_hz;
  float reference_voltage;
  uint16_t maximum_code;
  uint32_t rms_window_samples;
  Calibration calibration;
} SignalChannelConfig;

typedef struct
{
  SignalChannelConfig config;
  float physical_units_per_code;
  float physical_offset;
  AdcRmsAccumulator accumulator;
  AdcRmsResult result;
  bool result_ready;
  /* Estado de histéresis del RMS de alterna frente al umbral relativo del
   * fondo de escala del canal (issue #41, 2 % / 2,5 %). */
  bool ac_active;
} SignalChannel;

/*! @brief Filtro pasabajos Butterworth de 2.º orden (150 Hz) para el
 *  detector de cruces por cero de la frecuencia de tensión (issue #41).
 *  Corre continuo entre ventanas y se reinicia ante discontinuidades o
 *  cambios de calibración. */
typedef struct
{
  float b0;
  float b1;
  float b2;
  float a1;
  float a2;
  float x1;
  float x2;
  float y1;
  float y2;
  bool enabled;
  bool initialized;
} FrequencyLowPassFilter;

typedef struct
{
  SignalChannel channels[SIGNAL_PROCESSOR_MAX_CHANNELS];
  uint8_t channel_count;
  float physical_windows[SIGNAL_PROCESSOR_MAX_CHANNELS]
                        [ADC_RMS_MAX_WINDOW_SIZE];
  float voltage_freq_filtered[ADC_RMS_MAX_WINDOW_SIZE];
  FrequencyLowPassFilter voltage_freq_filter;
  bool voltage_freq_settled;
  uint32_t pair_count;
  PowerMeasurement power;
  float voltage_thd;
  float current_thd;
  /* Armónicos de la corriente del 2 al 15, en fracción de la fundamental:
   * los mismos con que se calcula current_thd, y 0 si no es válido. */
  float current_harmonic_ratio[SIGNAL_HARMONIC_RATIO_COUNT];
  /* Pico sobre RMS de alterna de cada canal; 0 si el canal no tiene señal
   * (ver signal_crest_factor()). */
  float voltage_crest_factor;
  float current_crest_factor;
  /* Extremos de los códigos crudos de cada canal en la ventana en curso,
   * para el factor de cresta. Son de antes del retardo fraccionario, cuya
   * interpolación agrega rizado en los flancos. */
  uint16_t window_code_min[SIGNAL_PROCESSOR_MAX_CHANNELS];
  uint16_t window_code_max[SIGNAL_PROCESSOR_MAX_CHANNELS];
  bool voltage_thd_valid;
  bool current_thd_valid;
  /* Estados de histéresis de los umbrales relativos al fondo de escala
   * (issue #41): se activan en 1,25 · T, caen debajo de T y se reinician
   * con la calibración o al descartar la ventana. */
  bool voltage_fundamental_active;
  bool current_fundamental_active;
  bool voltage_thd_active;
  bool current_thd_active;
  bool power_quality_ready;
  /* Compensación del retardo de la corriente respecto de la tensión (D4 del
   * plan de calibración por rango). Sólo afecta a physical_windows; con
   * delay_enabled = false el procesador es bit a bit el de antes. */
  FractionalDelay voltage_delay;
  FractionalDelay current_delay;
  bool delay_enabled;
  /* Cantidad de reinicios desde signal_processor_init(), sea por una
   * discontinuidad, por una calibración o por un retardo nuevos. Con ella
   * measurement_window sabe que la ventana en curso se descartó y que la
   * próxima arranca en el bloque siguiente, sin que main.c tenga que
   * avisarle cada vez (issue #12). */
  uint32_t reset_count;
} SignalProcessor;

typedef struct
{
  PowerMeasurement power;
  float voltage_thd;
  float current_thd;
  float current_harmonic_ratio[SIGNAL_HARMONIC_RATIO_COUNT];
  float voltage_crest_factor;
  float current_crest_factor;
  bool voltage_thd_valid;
  bool current_thd_valid;
} SignalPowerQualityResult;

bool signal_processor_init(SignalProcessor *processor,
                           const SignalChannelConfig *configs,
                           uint8_t channel_count);
bool signal_processor_process_interleaved(SignalProcessor *processor,
                                           const uint16_t *samples,
                                           uint32_t samples_per_channel,
                                           uint32_t *completion_offset);
bool signal_processor_take_results(SignalProcessor *processor,
                                   AdcRmsResult *results,
                                   uint8_t result_capacity);
bool signal_processor_take_power_quality(
    SignalProcessor *processor,
    SignalPowerQualityResult *result);
void signal_processor_reset(SignalProcessor *processor);
bool signal_processor_set_channel_calibration(
    SignalProcessor *processor,
    uint8_t channel,
    const Calibration *calibration);

/*! @brief Carga la compensación del retardo entre canales.
 *
 *  delay_us > 0 significa que la corriente llega delay_us tarde respecto de
 *  la tensión (es −temporal_skew_us de acquire_signals.py). La tensión pasa
 *  por un retardo entero de FRACTIONAL_DELAY_CENTER muestras y la corriente
 *  por uno de FRACTIONAL_DELAY_CENTER − delay_us · fs; sólo en las muestras
 *  de physical_windows (P, S, FP, Q1, N, D, THD). Durante el cebado, las
 *  primeras FRACTIONAL_DELAY_PRIMING_SAMPLES muestras tras cargar el retardo
 *  o tras un reset no entran ni a la ventana de potencia ni a los
 *  acumuladores RMS, para que las dos ventanas terminen en la misma muestra:
 *  main.c sólo publica si terminan en el mismo bloque. Siempre reinicia el
 *  procesador.
 *
 *  Las dos ventanas terminan en la misma muestra de entrada, pero la de
 *  potencia cubre muestras crudas FRACTIONAL_DELAY_CENTER anteriores (3,1 ms
 *  a 10 kS/s): un recorte en las últimas 31 muestras de una ventana entra en
 *  la potencia de la siguiente, que se publica sin esa bandera. Es de la
 *  misma familia que H03 (issue #12).
 *  @param processor Procesador de dos canales inicializado.
 *  @param delay_us Retardo de la corriente, en µs.
 *  @param enabled false deja el procesador en bypass.
 *  @return true con enabled = false (bypass pedido) o con el retardo
 *          cargado. false si se pidió el retardo y no es finito, supera
 *          FRACTIONAL_DELAY_MAX_US o el procesador no tiene dos canales; en
 *          ese caso queda en bypass.
 */
bool signal_processor_set_current_delay_us(SignalProcessor *processor,
                                           float delay_us, bool enabled);

#endif /* SIGNAL_PROCESSOR_H_ */
