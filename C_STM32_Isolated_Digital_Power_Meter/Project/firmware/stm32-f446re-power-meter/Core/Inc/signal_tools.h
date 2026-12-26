#ifndef SIGNAL_TOOLS_H_
#define SIGNAL_TOOLS_H_

#include <stdbool.h>
#include <stdint.h>

#define ADC_RMS_MAX_WINDOW_SIZE 2000U
#define HARMONICS_MAX_COUNT 40U

typedef struct
{
  float gain;
  float offset;
} Calibration;

typedef struct
{
  Calibration voltage;
  Calibration current;
} SystemCalibration;

typedef enum
{
  CALIBRATION_OK = 0,
  CALIBRATION_ERROR,
  CALIBRATION_INVALID_DATA,
  CALIBRATION_FLASH_ERROR
} CalibrationStatus;

/*! @brief ESP: Fasor RMS de una componente sinusoidal: módulo = valor eficaz,
 *  argumento = ángulo de fase respecto de cos(2*pi*f*n/fs).
 * ENG: RMS phasor of a sine component: magnitude = RMS value, argument = phase angle with respect
 * to cos(2*pi*f*n/fs). */
typedef struct
{
  float real;
  float imaginary;
} Phasor;

/*! @brief ESP: Magnitudes de potencia de una ventana, según
 *  docs/references/definiciones_potencias_IEEE1459.md.
 *
 *  - nonactive_power: N = sqrt(max(0, S^2 - P^2)) (§2.3), siempre calculada.
 *  - fundamental_reactive_power: Q = Q1 = V1*I1*sin(phi1) (§2.1), con signo.
 *  - distortion_power: D = sqrt(max(0, N^2 - Q1^2)) (§2.2).
 *  - fundamental_power_factor: FP1 = cos(phi1) = P1/S1, el factor de
 *    potencia de desplazamiento (§8, issue #31).
 *  Q1, D y FP1 sólo son significativos si fundamental_valid es verdadero; en
 *  caso contrario valen 0.
 * ENG: Power quantities of a window, according to
 * docs/references/definiciones_potencias_IEEE1459.md.
 * - nonactive_power: N = sqrt(max(0, S^2 - P^2)), always calculated.
 * - fundamental_reactive_power: Q = Q1 = V1*I1*sin(phi1), with sign.
 * - distortion_power: D = sqrt(max(0, N^2 - Q1^2)).
 * - fundamental_power_factor: PF1 = cos(phi1) = P1/S1, displacement PF.
 * Q1, D and PF1 are meaningful only if fundamental_valid is true; otherwise they are 0. */
typedef struct
{
  float active_power;
  float apparent_power;
  float power_factor;
  float nonactive_power;
  float fundamental_reactive_power;
  float distortion_power;
  float fundamental_power_factor;
  bool fundamental_valid;
} PowerMeasurement;

typedef struct
{
  uint32_t sample_count;
  uint32_t window_size;
  float volts_per_code;
  float signal[ADC_RMS_MAX_WINDOW_SIZE];
} AdcRmsAccumulator;

typedef struct
{
  float rms_volts;
  float ac_rms_volts;
  float dc_volts;
  float frequency_hz;
} AdcRmsResult;

typedef enum
{
  HARMONICS_OK = 0,
  HARMONICS_INVALID_ARGUMENT,
  HARMONICS_FUNDAMENTAL_OUT_OF_RANGE,
  HARMONICS_FUNDAMENTAL_TOO_SMALL
} HarmonicsStatus;

void calibration_init(SystemCalibration *calibration);
float calibration_apply(float value, const Calibration *calibration);
CalibrationStatus calibration_save(const SystemCalibration *calibration);
CalibrationStatus calibration_load(SystemCalibration *calibration);

float rms_calculate(const float *signal, uint32_t sample_count);
float adc_rms_calculate_volts(const uint16_t *samples, uint32_t sample_count,
                              float reference_voltage, uint16_t maximum_code);
float adc_ac_rms_calculate_volts(const uint16_t *samples,
                                 uint32_t sample_count,
                                 float reference_voltage,
                                 uint16_t maximum_code);
void adc_rms_accumulator_init(AdcRmsAccumulator *accumulator,
                              uint32_t window_size);
bool adc_rms_accumulator_update(AdcRmsAccumulator *accumulator,
                                const uint16_t *samples,
                                uint32_t sample_count,
                                float sample_rate_hz,
                                float reference_voltage,
                                uint16_t maximum_code,
                                AdcRmsResult *result,
                                uint32_t *completion_offset);
float signal_calculate_dc_offset(const float *signal, uint32_t sample_count);
#define signal_calculate_mean signal_calculate_dc_offset
void signal_remove_dc_offset(float *signal, uint32_t sample_count, float offset);
/*! @brief ESP: Estima la frecuencia por cruces ascendentes por cero con
 *  histéresis adaptativa (15 % del RMS de la señal, sin hold-off fijo) y
 *  criterio de regularidad entre intervalos (máx - mín <= 5 % del medio).
 *  La señal debe estar centrada (sin continua). Devuelve 0 si la entrada es
 *  inválida, el RMS es menor a 1 mV, hay menos de tres cruces o los
 *  intervalos entre cruces consecutivos son irregulares.
 * ENG: Estimates the frequency from rising zero crossings with adaptive hysteresis (15 % of the
 * RMS) and a regularity criterion between intervals (max - min <= 5 % of the mean). The signal must
 * have no DC. Returns 0 if the input is not valid, the RMS is below 1 mV, there are fewer than
 * three crossings or the intervals are irregular. */
float frequency_estimate(const float *signal, uint32_t sample_count,
                         float sample_rate_hz);
/*! @brief ESP: Cantidad de muestras que abarcan un número entero de períodos.
 *  Devuelve sample_count intacto si la frecuencia es inválida, está fuera de
 *  (0, fs/2) o la ventana contiene menos de 2 ciclos enteros (K < 2).
 * ENG: Number of samples that cover an integer number of periods. Returns sample_count unchanged if
 * the frequency is not valid, is outside (0, fs/2) or the window has fewer than 2 whole cycles. */
uint32_t signal_coherent_sample_count(uint32_t sample_count,
                                      float sample_rate_hz,
                                      float frequency_hz);
/*! @brief ESP: Factor de cresta: el pico de una señal respecto de su continua
 *  dividido por su RMS de alterna, los dos en las mismas unidades.
 *  @return 0 si el pico no es finito o el RMS queda por debajo del piso de
 *          P y S (1e-3 en unidades de entrada): ahí lo que queda al restar
 *          la continua es redondeo, y un canal plano daría 1. Un factor de
 *          cresta definido vale al menos 1.
 * ENG: Crest factor: peak of a signal with respect to its DC value, divided by its AC RMS. Returns
 * 0 if the peak is not finite or the RMS is below the floor of P and S (1e-3 in input units); a
 * defined crest factor is at least 1. */
float signal_crest_factor(float peak, float rms);
float thd_calculate(const float *harmonics, uint32_t harmonic_count);
float frequency_estimate_fundamental(const float *signal,
                                     uint32_t sample_count,
                                     float sample_rate_hz,
                                     float minimum_hz,
                                     float maximum_hz);
HarmonicsStatus harmonics_extract(const float *signal,
                                  uint32_t sample_count,
                                  float sample_rate_hz,
                                  float fundamental_hz,
                                  float minimum_fundamental,
                                  float *harmonics,
                                  uint32_t harmonic_capacity,
                                  uint32_t *harmonic_count);

float power_calculate_active(const float *voltage, const float *current,
                             uint32_t sample_count);
float power_calculate_apparent(float voltage_rms, float current_rms);
/*! @brief ESP: Potencia no activa N = sqrt(max(0, S^2 - P^2)) (IEEE 1459, §2.3
 *  de definiciones_potencias_IEEE1459.md). Reemplaza a la antigua
 *  power_calculate_reactive(), que calculaba la misma expresión con un
 *  nombre que la confundía con Q (supersedido, hallazgo F06).
 * ENG: Non-active power N = sqrt(max(0, S^2 - P^2)) (IEEE 1459). It replaces the old
 * power_calculate_reactive(), whose name was confused with Q. */
float power_calculate_nonactive(float active_power, float apparent_power);
float power_calculate_factor(float active_power, float apparent_power);
/*! @brief ESP: Calcula P, S, FP y N sobre señales sin componente continua.
 *  Deja Q1 y D en 0 con fundamental_valid = false; para completarlas se
 *  llama luego a power_calculate_fundamental().
 * ENG: Calculates P, S, PF and N on signals without DC. It leaves Q1 and D at 0 with
 * fundamental_valid = false; power_calculate_fundamental() completes them. */
void power_calculate(PowerMeasurement *measurement, const float *voltage,
                     const float *current, uint32_t sample_count);

/*! @brief ESP: Estima los fasores RMS de la fundamental de tensión y corriente
 *  mediante proyección con ventana de Hann simétrica a la frecuencia
 *  fundamental_hz. Ambos canales comparten ventana y oscilador, de modo que
 *  el error común no altera la diferencia de fase.
 *  @return false si los argumentos son inválidos.
 * ENG: Estimates the RMS phasors of the voltage and current fundamentals by projection with a
 * symmetric Hann window at fundamental_hz. Both channels share window and oscillator, so the common
 * error does not change the phase difference. Returns false if the arguments are not valid. */
bool fundamental_phasors_estimate(const float *voltage, const float *current,
                                  uint32_t sample_count, float sample_rate_hz,
                                  float fundamental_hz, Phasor *voltage_phasor,
                                  Phasor *current_phasor);
/*! @brief ESP: Valor eficaz (módulo) de un fasor RMS.
 * ENG: RMS value (magnitude) of an RMS phasor. */
float phasor_rms(const Phasor *phasor);
/*! @brief ESP: Potencia reactiva de la fundamental
 *  Q1 = V1*I1*sin(theta_v1 - theta_i1) = Im(V1 * conj(I1)) (§2.1).
 *  Positiva para carga inductiva, negativa para capacitiva.
 * ENG: Reactive power of the fundamental Q1 = V1*I1*sin(theta_v1 - theta_i1) = Im(V1 * conj(I1)).
 * Positive for an inductive load, negative for a capacitive one. */
float power_calculate_fundamental_reactive(const Phasor *voltage,
                                           const Phasor *current);
/*! @brief ESP: Potencia de distorsión D = sqrt(max(0, N^2 - Q1^2)) (§2.2).
 * ENG: Distortion power D = sqrt(max(0, N^2 - Q1^2)). */
float power_calculate_distortion(float nonactive_power,
                                 float fundamental_reactive_power);
/*! @brief ESP: Factor de potencia de desplazamiento
 *  FP1 = cos(theta_v1 - theta_i1) = Re(V1 * conj(I1)) / (|V1| * |I1|) (§8).
 *  Negativo si la potencia activa de la fundamental es entregada; el
 *  carácter inductivo o capacitivo lo da el signo de Q1, no éste.
 *  @return 0 si algún fasor es nulo o falta.
 * ENG: Displacement power factor PF1 = cos(theta_v1 - theta_i1) = Re(V1 * conj(I1)) / (|V1| *
 * |I1|). Negative if the active power of the fundamental is delivered; the sign of Q1, not this
 * one, tells inductive from capacitive. Returns 0 if a phasor is zero or missing. */
float power_calculate_fundamental_factor(const Phasor *voltage,
                                         const Phasor *current);
/*! @brief ESP: Completa Q1, D y FP1 de una medición ya calculada con
 *  power_calculate() a partir de los fasores fundamentales, y marca
 *  fundamental_valid.
 * ENG: Completes Q1, D and PF1 of a measurement already calculated with power_calculate(), from the
 * fundamental phasors, and sets fundamental_valid. */
void power_calculate_fundamental(PowerMeasurement *measurement,
                                 const Phasor *voltage,
                                 const Phasor *current);

#endif /* SIGNAL_TOOLS_H_ */
