/*! @file main.c
 *  @brief ESP: Demostración en host del motor DSP y calibración real del STM32.
 * ENG: Host demonstration of the DSP engine and the real calibration of the STM32. */

#include "calibration_data.h"
#include "calibration_table.h"
#include "range_selector.h"
#include "signal_processor.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HOST_SAMPLE_RATE_HZ         10000.0f
#define HOST_WINDOW_SAMPLES         2000U
#define HOST_BLOCK_SAMPLES          128U
#define HOST_SIMULATED_BLOCKS       33U
#define HOST_ADC_REFERENCE_VOLTS    3.3f
#define HOST_ADC_MAX_CODE           4095U
#define HOST_CHANNEL_COUNT          2U
#define HOST_VOLTAGE_CH             0U
#define HOST_CURRENT_CH             1U
#define HOST_TWO_PI                 6.28318530717958647692f
#define HOST_SQRT2                  1.41421356237309504880f
#define HOST_LINE_FREQ_HZ           50.0f
#define HOST_TEST_V_RMS             50.0f
#define HOST_TEST_I1_RMS            4.0f
#define HOST_TEST_PHASE_RAD         (HOST_TWO_PI / 12.0f)
#define HOST_TEST_H3_RATIO          0.15f
#define HOST_PERCENT_SCALE          100.0f
#define HOST_MICROSECONDS_PER_S     1.0e6f
#define HOST_H3_INDEX               1U

#define HOST_TOL_V_RMS              0.25f
#define HOST_TOL_I_RMS              0.05f
#define HOST_TOL_FREQ_HZ            0.05f
#define HOST_TOL_POWER_W            1.5f
#define HOST_TOL_Q1_VAR             1.5f
#define HOST_TOL_D_VAR              1.5f
#define HOST_TOL_PF                 0.01f
#define HOST_TOL_THD_RATIO          0.01f

typedef struct
{
  Calibration voltage_cal;
  Calibration current_cal;
  float delay_us;
  uint32_t sample_index;
} HostSimulationContext;

/*! @brief ESP: Convierte un valor físico de un canal a código ADC de 12 bits.
 * ENG: Converts a physical value of a channel to a 12-bit ADC code. */
static uint16_t physical_to_adc_code(float physical_value,
                                     const Calibration *calibration)
{
  float pin_volts;
  float scaled_code;
  long rounded;

  pin_volts = (physical_value - calibration->offset) / calibration->gain;
  scaled_code = (pin_volts / HOST_ADC_REFERENCE_VOLTS) *
                (float)HOST_ADC_MAX_CODE;
  rounded = lroundf(scaled_code);
  if (rounded < 0L)
  {
    return 0U;
  }
  if (rounded > (long)HOST_ADC_MAX_CODE)
  {
    return HOST_ADC_MAX_CODE;
  }
  return (uint16_t)rounded;
}

/*! @brief ESP: Carga la calibración compilada R01 y el procesador de señales.
 * ENG: Loads the compiled R01 calibration and the signal processor. */
static bool setup_calibrated_processor(SignalProcessor *processor,
                                       HostSimulationContext *context)
{
  const uint8_t *raw_data = NULL;
  uint32_t raw_size = 0U;
  CalibrationTable table;
  SignalChannelConfig configs[HOST_CHANNEL_COUNT];

  calibration_data_get(&raw_data, &raw_size);
  calibration_table_init(&table, raw_data, raw_size);
  if (!calibration_table_voltage(&table, VOLTAGE_RANGE_100V,
                                 &context->voltage_cal) ||
      !calibration_table_current(&table, &context->current_cal) ||
      !calibration_table_phase_delay_us(&table, VOLTAGE_RANGE_100V,
                                        &context->delay_us))
  {
    return false;
  }

  memset(configs, 0, sizeof(configs));
  configs[HOST_VOLTAGE_CH].sample_rate_hz = HOST_SAMPLE_RATE_HZ;
  configs[HOST_VOLTAGE_CH].reference_voltage = HOST_ADC_REFERENCE_VOLTS;
  configs[HOST_VOLTAGE_CH].maximum_code = HOST_ADC_MAX_CODE;
  configs[HOST_VOLTAGE_CH].rms_window_samples = HOST_WINDOW_SAMPLES;
  configs[HOST_VOLTAGE_CH].calibration = context->voltage_cal;

  configs[HOST_CURRENT_CH] = configs[HOST_VOLTAGE_CH];
  configs[HOST_CURRENT_CH].calibration = context->current_cal;

  if (!signal_processor_init(processor, configs, HOST_CHANNEL_COUNT))
  {
    return false;
  }
  return signal_processor_set_current_delay_us(processor, context->delay_us,
                                               true);
}

/*! @brief ESP: Genera un bloque intercalado de tensión y corriente a 50 Hz.
 * ENG: Generates an interleaved block of voltage and current at 50 Hz. */
static void generate_adc_block(HostSimulationContext *context,
                               uint16_t *interleaved_block)
{
  uint32_t index;
  float omega = HOST_TWO_PI * HOST_LINE_FREQ_HZ;
  float delay_s = context->delay_us / HOST_MICROSECONDS_PER_S;

  for (index = 0U; index < HOST_BLOCK_SAMPLES; index++)
  {
    float t_v = (float)context->sample_index / HOST_SAMPLE_RATE_HZ;
    float t_i = t_v - delay_s;
    float v_phys = HOST_SQRT2 * HOST_TEST_V_RMS * cosf(omega * t_v);
    float i_fund = HOST_SQRT2 * HOST_TEST_I1_RMS *
                   cosf((omega * t_i) - HOST_TEST_PHASE_RAD);
    float i_h3 = HOST_SQRT2 * (HOST_TEST_I1_RMS * HOST_TEST_H3_RATIO) *
                 cosf(3.0f * (omega * t_i));
    float i_phys = i_fund + i_h3;

    interleaved_block[(2U * index) + HOST_VOLTAGE_CH] =
        physical_to_adc_code(v_phys, &context->voltage_cal);
    interleaved_block[(2U * index) + HOST_CURRENT_CH] =
        physical_to_adc_code(i_phys, &context->current_cal);
    context->sample_index++;
  }
}

/*! @brief ESP: Verifica las magnitudes IEEE 1459 contra la referencia analítica.
 * ENG: Checks the IEEE 1459 quantities against the analytical reference. */
static bool verify_results(const AdcRmsResult *rms,
                           const SignalPowerQualityResult *pq)
{
  float expected_i_rms = HOST_TEST_I1_RMS *
                         sqrtf(1.0f + (HOST_TEST_H3_RATIO * HOST_TEST_H3_RATIO));
  float expected_p = HOST_TEST_V_RMS * HOST_TEST_I1_RMS *
                     cosf(HOST_TEST_PHASE_RAD);
  float expected_q1 = HOST_TEST_V_RMS * HOST_TEST_I1_RMS *
                      sinf(HOST_TEST_PHASE_RAD);
  float expected_d = HOST_TEST_V_RMS * HOST_TEST_I1_RMS * HOST_TEST_H3_RATIO;
  float expected_s = HOST_TEST_V_RMS * expected_i_rms;
  float expected_pf = expected_p / expected_s;
  float expected_fp1 = cosf(HOST_TEST_PHASE_RAD);

  return pq->power.fundamental_valid &&
         pq->current_thd_valid &&
         (fabsf(rms[HOST_VOLTAGE_CH].ac_rms_volts - HOST_TEST_V_RMS) <=
          HOST_TOL_V_RMS) &&
         (fabsf(rms[HOST_CURRENT_CH].ac_rms_volts - expected_i_rms) <=
          HOST_TOL_I_RMS) &&
         (fabsf(rms[HOST_VOLTAGE_CH].frequency_hz - HOST_LINE_FREQ_HZ) <=
          HOST_TOL_FREQ_HZ) &&
         (fabsf(pq->power.active_power - expected_p) <= HOST_TOL_POWER_W) &&
         (fabsf(pq->power.fundamental_reactive_power - expected_q1) <=
          HOST_TOL_Q1_VAR) &&
         (fabsf(pq->power.distortion_power - expected_d) <= HOST_TOL_D_VAR) &&
         (fabsf(pq->power.power_factor - expected_pf) <= HOST_TOL_PF) &&
         (fabsf(pq->power.fundamental_power_factor - expected_fp1) <=
          HOST_TOL_PF) &&
         (fabsf(pq->current_thd - HOST_TEST_H3_RATIO) <= HOST_TOL_THD_RATIO) &&
         (fabsf(pq->current_harmonic_ratio[HOST_H3_INDEX] -
                HOST_TEST_H3_RATIO) <= HOST_TOL_THD_RATIO);
}

/*! @brief ESP: Imprime la calibración activa y la última ventana medida.
 * ENG: Prints the active calibration and the last measured window. */
static void print_summary(const HostSimulationContext *context,
                          const AdcRmsResult *rms,
                          const SignalPowerQualityResult *pq)
{
  printf("Calibración R01 cargada (100V / 100A_1V):\n");
  printf("  V: gain=%.4f V/V, offset=%.4f V, fase=%.2f us\n",
         context->voltage_cal.gain, context->voltage_cal.offset,
         context->delay_us);
  printf("  I: gain=%.4f A/V, offset=%.4f A\n",
         context->current_cal.gain, context->current_cal.offset);
  printf("Ventana IEEE 1459 (50 Vrms, 4 Arms + 15%% h3, phi1=30 deg ind):\n");
  printf("  Vrms-AC=%.3f V, Irms-AC=%.3f A, f=%.3f Hz\n",
         rms[HOST_VOLTAGE_CH].ac_rms_volts,
         rms[HOST_CURRENT_CH].ac_rms_volts,
         rms[HOST_VOLTAGE_CH].frequency_hz);
  printf("  P=%.3f W, S=%.3f VA, Q1=%.3f var, N=%.3f var, D=%.3f var\n",
         pq->power.active_power, pq->power.apparent_power,
         pq->power.fundamental_reactive_power, pq->power.nonactive_power,
         pq->power.distortion_power);
  printf("  FP=%.4f, FP1=%.4f, THD-I=%.2f %%, h3/h1=%.2f %%, FC_V=%.2f, "
         "FC_I=%.2f\n",
         pq->power.power_factor, pq->power.fundamental_power_factor,
         pq->current_thd * HOST_PERCENT_SCALE,
         pq->current_harmonic_ratio[HOST_H3_INDEX] * HOST_PERCENT_SCALE,
         pq->voltage_crest_factor, pq->current_crest_factor);
}

/*! @brief ESP: Punto de entrada de la simulación en host Linux/WSL.
 * ENG: Entry point of the host simulation on Linux/WSL. */
int main(void)
{
  SignalProcessor processor;
  HostSimulationContext context;
  uint16_t block[HOST_CHANNEL_COUNT * HOST_BLOCK_SAMPLES];
  AdcRmsResult rms[HOST_CHANNEL_COUNT];
  AdcRmsResult last_rms[HOST_CHANNEL_COUNT];
  SignalPowerQualityResult pq;
  SignalPowerQualityResult last_pq;
  uint32_t block_index;
  uint32_t windows = 0U;

  memset(&context, 0, sizeof(context));
  memset(last_rms, 0, sizeof(last_rms));
  memset(&last_pq, 0, sizeof(last_pq));
  if (!setup_calibrated_processor(&processor, &context))
  {
    fprintf(stderr, "Error inicializando SignalProcessor con R01.\n");
    return 1;
  }

  for (block_index = 0U; block_index < HOST_SIMULATED_BLOCKS; block_index++)
  {
    generate_adc_block(&context, block);
    if (signal_processor_process_interleaved(&processor, block,
                                             HOST_BLOCK_SAMPLES, NULL) &&
        signal_processor_take_results(&processor, rms, HOST_CHANNEL_COUNT) &&
        signal_processor_take_power_quality(&processor, &pq))
    {
      memcpy(last_rms, rms, sizeof(last_rms));
      last_pq = pq;
      windows++;
    }
  }

  if (windows < 2U)
  {
    fprintf(stderr, "Ventanas insuficientes: %lu\n", (unsigned long)windows);
    return 1;
  }
  print_summary(&context, last_rms, &last_pq);
  if (!verify_results(last_rms, &last_pq))
  {
    fprintf(stderr, "Fallo en la verificación metrológica de host.\n");
    return 1;
  }
  printf("Host DSP OK (%lu ventanas verificadas).\n", (unsigned long)windows);
  return 0;
}
