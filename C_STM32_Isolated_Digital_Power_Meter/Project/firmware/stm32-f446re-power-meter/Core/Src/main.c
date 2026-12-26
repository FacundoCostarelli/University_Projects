/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <string.h>
#include "adc_acquisition.h"
#include "calibration_data.h"
#include "calibration_table.h"
#include "display_adapter.h"
#include "display_tft.h"
#include "measurement_window.h"
#include "process_timing.h"
#include "signal_tools.h"
#include "signal_processor.h"
#include "range_selector.h"
#include "telemetry.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define ADC_CHANNEL_COUNT          ADC_ACQUISITION_CHANNEL_COUNT
#define ADC_BITS                   12U
#define ADC_MAX_CODE               4095U
#define ADC_REFERENCE_VOLTAGE      3.3f
#define RMS_WINDOW_SAMPLES         2000U
#define ADC_SAMPLE_PERIOD_US       (1000000UL / ADC_SAMPLE_RATE_HZ)
#define ADC_SAMPLE_RATE_HZ         ADC_ACQUISITION_SAMPLE_RATE_HZ
#define ADC_SAMPLES_PER_BLOCK      ADC_ACQUISITION_SAMPLES_PER_CHANNEL
#define VOLTAGE_CAL_GAIN           1.0f
#define VOLTAGE_CAL_OFFSET         (-(ADC_REFERENCE_VOLTAGE / 2.0f))
/* ESP: Período del MSG_STATUS (issue #12). | ENG: Period of MSG_STATUS. */
#define STATUS_PERIOD_MS           1000U
/* ESP: La calibración de tensión y corriente, el retardo entre canales y las
 * banderas CALIBRATION_IDENTITY y PHASE_UNCALIBRATED salen del registro
 * compilado (calibration_data.c) a través de calibration_table, rango por
 * rango; con el registro vacío, la nominal y las dos banderas encendidas.
 * ENG: The voltage and current calibration, the inter-channel delay and the CALIBRATION_IDENTITY
 * and PHASE_UNCALIBRATED flags come from the compiled record (calibration_data.c) through
 * calibration_table, range by range; with an empty record, the nominal values and both flags set. */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

DMA_HandleTypeDef hdma_usart2_tx;

volatile float adc_rms_volts;
volatile float adc_ac_rms_volts;
volatile float adc_dc_volts;
volatile float adc_frequency_hz;
volatile float current_rms_amperes;
volatile float current_ac_rms_amperes;
volatile float active_power_watts;
volatile float apparent_power_va;
volatile float power_factor;
volatile float voltage_thd;
volatile float current_thd;
volatile float fundamental_reactive_power_var;
volatile float nonactive_power_var;
volatile float distortion_power_var;
static SignalProcessor signal_processor;
static CalibrationTable calibration_table;
/* ESP: Calibración de tensión aplicada en la ventana en curso: la usa el umbral
 * de sobre-rango (range_selector_is_over_range_calibrated).
 * ENG: Voltage calibration applied in the current window: used by the over-range threshold
 * (range_selector_is_over_range_calibrated). */
static Calibration applied_voltage_calibration;
/* ESP: true si el registro valida la fase del rango aplicado pero el procesador
 * rechazó el retardo: el bit 4 queda encendido aunque la tabla lo apague.
 * ENG: true if the record validates the phase of the applied range but the processor rejected the
 * delay: bit 4 stays set even if the table clears it. */
static bool phase_delay_rejected;
static RangeSelector voltage_range_selector;
/* ESP: Rango cuya calibración está cargada en el canal de tensión. Es lo que
 * transmiten los bits 8..10 de flags: con la llave abierta el selector cae a
 * su respaldo de 10 V, pero la calibración no cambia hasta que se acepta una
 * posición nueva, así que el rango del selector y el de los números pueden
 * diferir mientras la posición sea inválida.
 * ENG: Range whose calibration is loaded in the voltage channel, sent in bits 8..10 of flags. With
 * the switch open the selector falls back to 10 V, but the calibration does not change until a new
 * position is accepted, so both ranges can differ meanwhile. */
static VoltageRangeId applied_voltage_range = VOLTAGE_RANGE_10V;
/* ESP: Ventana de medición en curso: huecos, timestamp y recortes (issue #12).
 * ENG: Current measurement window: gaps, timestamp and clipping. */
static MeasurementWindow measurement_window;
/* ESP: Tiempo de process_adc_block en ciclos, con los bloques que cierran
 * ventana aparte. Se transmite en el MSG_STATUS.
 * ENG: Time of process_adc_block in cycles, with the window-closing blocks apart. Sent in
 * MSG_STATUS. */
static ProcessTiming process_timing;
/* ESP: Timestamp del último bloque procesado: fecha el MSG_STATUS en la misma
 * base que MSG_SAMPLES.
 * ENG: Timestamp of the last processed block: it dates MSG_STATUS on the same base as MSG_SAMPLES. */
static uint32_t last_block_timestamp_us;
/* ESP: HAL_GetTick() del último MSG_STATUS emitido.
 * ENG: HAL_GetTick() of the last MSG_STATUS sent. */
static uint32_t last_status_ms;
static uint32_t measurement_flags;
static bool clock_hsi_fallback;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);

/* USER CODE BEGIN PFP */
static void MX_DMA_Init(void);
static bool process_adc_block(const AdcAcquisitionBlock *block);
static uint32_t base_measurement_flags(void);
static uint8_t read_range_selector_mask(void);
static void poll_range_selector(void);
static void apply_range_calibration(VoltageRangeId range);
static bool system_clock_runs_on_hse(void);
static void enable_cycle_counter(void);
static void poll_status(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static uint32_t base_measurement_flags(void)
{
  uint32_t flags = 0U;

  flags |= calibration_table_flags(&calibration_table, applied_voltage_range);
  if (phase_delay_rejected)
  {
    flags |= MEAS_FLAG_PHASE_UNCALIBRATED | MEAS_FLAG_INVALID;
  }
  if (clock_hsi_fallback)
  {
    flags |= MEAS_FLAG_CLOCK_HSI_FALLBACK | MEAS_FLAG_INVALID;
  }
  flags |= MEAS_FLAG_ENCODE_VOLTAGE_RANGE(applied_voltage_range);
  if (!range_selector_is_position_valid(&voltage_range_selector))
  {
    flags |= MEAS_FLAG_RANGE_UNSTABLE | MEAS_FLAG_INVALID;
  }
  return flags;
}

/*! @brief Indica si SYSCLK sale del PLL alimentado por HSE.
 *  @return false si SystemClock_Config() tuvo que caer al HSI de respaldo.
 *
 *  Se lee del RCC en lugar de anotarlo dentro de SystemClock_Config(), que
 *  está fuera de los bloques USER CODE y CubeMX lo regenera: así la bandera
 *  describe el reloj que quedó configurado, cualquiera sea el camino. */
static bool system_clock_runs_on_hse(void)
{
  return (__HAL_RCC_GET_SYSCLK_SOURCE() == RCC_SYSCLKSOURCE_STATUS_PLLCLK) &&
         (__HAL_RCC_GET_PLL_OSCSOURCE() == RCC_PLLSOURCE_HSE);
}

/*! @brief ESP: Habilita el contador de ciclos DWT->CYCCNT, con el que se mide
 *         process_adc_block.
 *
 *  Leerlo son dos accesos a un registro por bloque: el costo es
 *  despreciable frente a los milisegundos que se miden. Desborda cada
 *  2^32 ciclos (51 s a 84 MHz), y la resta módulo 2^32 vale mientras un
 *  bloque dure menos que eso.
 * ENG: Enables the cycle counter DWT->CYCCNT, used to time process_adc_block.
 * Its cost is negligible. It overflows every 2^32 cycles (51 s at 84 MHz), and the subtraction
 * modulo 2^32 is valid while a block lasts less than that. */
static void enable_cycle_counter(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/*! @brief ESP: Emite el MSG_STATUS una vez por segundo.
 *
 *  Lleva los contadores de pérdidas de la adquisición y de la telemetría y
 *  el tiempo de process_adc_block. telemetry_queue_status() sólo emite con
 *  la UART libre; si no pudo, se reintenta en la vuelta siguiente del lazo.
 * ENG: Sends MSG_STATUS once per second.
 * It carries the loss counters of the acquisition and the telemetry and the time of
 * process_adc_block. It is sent only with the UART free; otherwise it is retried in the next
 * iteration.
 */
static void poll_status(void)
{
  TelemetryStatus status;
  AdcAcquisitionCounters counters;
  uint32_t now_ms = HAL_GetTick();

  if ((uint32_t)(now_ms - last_status_ms) < STATUS_PERIOD_MS)
  {
    return;
  }
  adc_acquisition_get_counters(&counters);
  status.uptime_ms = now_ms;
  status.core_clock_hz = SystemCoreClock;
  status.blocks_acquired = counters.blocks_published;
  status.queue_overruns = counters.queue_overruns;
  status.adc_restarts = counters.adc_restarts;
  status.time_gaps = counters.time_gaps;
  status.telemetry_dropped_frames = telemetry_dropped_frame_count;
  status.block_cycles_last = process_timing.block.last;
  status.block_cycles_min = process_timing.block.min;
  status.block_cycles_max = process_timing.block.max;
  status.window_cycles_last = process_timing.window.last;
  status.window_cycles_min = process_timing.window.min;
  status.window_cycles_max = process_timing.window.max;
  if (telemetry_queue_status(&status, last_block_timestamp_us))
  {
    last_status_ms = now_ms;
  }
}

/*! @brief ESP: Lee los pines del selector de rango y genera la máscara activa en bajo.
 * ENG: Reads the pins of the range selector and builds the active-low mask. */
static uint8_t read_range_selector_mask(void)
{
  uint8_t mask = 0U;

  if (HAL_GPIO_ReadPin(RANGE_0V1_GPIO_Port, RANGE_0V1_Pin) == GPIO_PIN_RESET)
  {
    mask |= 0x01U;
  }
  if (HAL_GPIO_ReadPin(RANGE_1V_GPIO_Port, RANGE_1V_Pin) == GPIO_PIN_RESET)
  {
    mask |= 0x02U;
  }
  if (HAL_GPIO_ReadPin(RANGE_10V_GPIO_Port, RANGE_10V_Pin) == GPIO_PIN_RESET)
  {
    mask |= 0x04U;
  }
  if (HAL_GPIO_ReadPin(RANGE_100V_GPIO_Port, RANGE_100V_Pin) == GPIO_PIN_RESET)
  {
    mask |= 0x08U;
  }
  if (HAL_GPIO_ReadPin(RANGE_220VRMS_GPIO_Port, RANGE_220VRMS_Pin) ==
      GPIO_PIN_RESET)
  {
    mask |= 0x10U;
  }
  return mask;
}

/*! @brief ESP: Carga, para un rango, la calibración de los dos canales y el
 *         retardo entre canales del registro, y reinicia el procesador.
 *
 *  Coeficientes, retardo y banderas cambian juntos: la ventana en curso se
 *  descarta y ninguna mezcla la ganancia de un rango con las banderas de
 *  otro. Un slot sin validar da la nominal y el retardo queda en bypass.
 * ENG: Loads, for a range, the calibration of both channels and the inter-channel delay of the
 * record, and resets the processor.
 * Coefficients, delay and flags change together: the current window is discarded. A slot that is
 * not validated gives the nominal values and the delay stays in bypass. */
static void apply_range_calibration(VoltageRangeId range)
{
  Calibration voltage;
  Calibration current;
  float delay_us;
  bool phase_validated;
  bool delay_loaded;

  (void)calibration_table_voltage(&calibration_table, range, &voltage);
  (void)calibration_table_current(&calibration_table, &current);
  phase_validated =
      calibration_table_phase_delay_us(&calibration_table, range, &delay_us);
  (void)signal_processor_set_channel_calibration(&signal_processor,
                                                 ADC_CHANNEL_VOLTAGE, &voltage);
  (void)signal_processor_set_channel_calibration(&signal_processor,
                                                 ADC_CHANNEL_CURRENT, &current);
  delay_loaded = signal_processor_set_current_delay_us(
      &signal_processor, delay_us, phase_validated);
  phase_delay_rejected = phase_validated && !delay_loaded;
  applied_voltage_calibration = voltage;
  applied_voltage_range = range;
}

/*! @brief ESP: Sondea el selector de rango y aplica nueva calibración o invalidación.
 * ENG: Polls the range selector and applies the new calibration or the invalid state. */
static void poll_range_selector(void)
{
  uint8_t mask = read_range_selector_mask();
  VoltageRangeId new_range;

  if (range_selector_update(&voltage_range_selector, mask, HAL_GetTick(),
                            &new_range))
  {
    if (new_range != applied_voltage_range)
    {
      apply_range_calibration(new_range);
    }
    else
    {
      signal_processor_reset(&signal_processor);
    }
    measurement_flags = base_measurement_flags();
  }

  if (!range_selector_is_position_valid(&voltage_range_selector))
  {
    measurement_flags |= MEAS_FLAG_RANGE_UNSTABLE | MEAS_FLAG_INVALID;
  }
}

/*! @brief ESP: Copia a las variables de depuración los resultados de una ventana.
 * ENG: Copies the results of a window to the debug variables. */
static void store_window_results(const MeasurementWindowResult *window)
{
  adc_rms_volts = window->rms[ADC_CHANNEL_VOLTAGE].rms_volts;
  adc_ac_rms_volts = window->rms[ADC_CHANNEL_VOLTAGE].ac_rms_volts;
  adc_dc_volts = window->rms[ADC_CHANNEL_VOLTAGE].dc_volts;
  adc_frequency_hz = window->rms[ADC_CHANNEL_VOLTAGE].frequency_hz;
  current_rms_amperes = window->rms[ADC_CHANNEL_CURRENT].rms_volts;
  current_ac_rms_amperes = window->rms[ADC_CHANNEL_CURRENT].ac_rms_volts;
  if (!window->power_quality_ready)
  {
    return;
  }
  active_power_watts = window->power_quality.power.active_power;
  apparent_power_va = window->power_quality.power.apparent_power;
  power_factor = window->power_quality.power.power_factor;
  voltage_thd = window->power_quality.voltage_thd;
  current_thd = window->power_quality.current_thd;
  fundamental_reactive_power_var =
      window->power_quality.power.fundamental_reactive_power;
  nonactive_power_var = window->power_quality.power.nonactive_power;
  distortion_power_var = window->power_quality.power.distortion_power;
}

/*! @brief ESP: Banderas de una ventana: las del equipo (rango, calibración,
 *         reloj) más las que dependen de sus muestras.
 * ENG: Flags of a window: those of the instrument (range, calibration, clock) plus those that
 * depend on its samples. */
static uint32_t window_flags(const MeasurementWindowResult *window)
{
  uint32_t flags = measurement_flags;

  if (window->clipped[ADC_CHANNEL_VOLTAGE])
  {
    flags |= MEAS_FLAG_VOLTAGE_CLIPPED | MEAS_FLAG_INVALID;
  }
  if (window->clipped[ADC_CHANNEL_CURRENT])
  {
    flags |= MEAS_FLAG_CURRENT_CLIPPED | MEAS_FLAG_INVALID;
  }
  if (window->discontinuity)
  {
    flags |= MEAS_FLAG_ADC_DISCONTINUITY | MEAS_FLAG_INVALID;
  }
  if (!window->power_quality.power.fundamental_valid)
  {
    flags |= MEAS_FLAG_FUNDAMENTAL_INVALID | MEAS_FLAG_INVALID;
  }
  if (!window->power_quality.voltage_thd_valid)
  {
    flags |= MEAS_FLAG_VOLTAGE_THD_INVALID | MEAS_FLAG_INVALID;
  }
  if (!window->power_quality.current_thd_valid)
  {
    flags |= MEAS_FLAG_CURRENT_THD_INVALID | MEAS_FLAG_INVALID;
  }
  /* ESP: El umbral de sobre-rango vive en range_selector: la pantalla y el visor
     sólo leen la bandera, así que nunca pueden discrepar sobre él. Se
     calcula con la calibración aplicada, para que llegue antes del recorte
     aunque el reposo esté descentrado o la ganancia medida sea menor que la
     nominal (D8 del plan de calibración por rango).
     ENG: The over-range threshold is in range_selector: the display and the viewer only read the
     flag. It uses the applied calibration, so that it arrives before clipping even if the rest
     level is off-centre or the measured gain is below the nominal one. */
  if (range_selector_is_over_range_calibrated(&voltage_range_selector,
                                              adc_ac_rms_volts,
                                              &applied_voltage_calibration,
                                              ADC_REFERENCE_VOLTAGE))
  {
    flags |= MEAS_FLAG_VOLTAGE_OVER_RANGE;
  }
  return flags;
}

/* ESP: La pantalla y el procesador hablan de los mismos armónicos (issue #31).
 * ENG: The display and the processor refer to the same harmonics. */
_Static_assert(DISPLAY_HARMONIC_FIRST == SIGNAL_HARMONIC_RATIO_FIRST,
               "primer armonico distinto en el procesador y la pantalla");
_Static_assert(DISPLAY_HARMONIC_COUNT == SIGNAL_HARMONIC_RATIO_COUNT,
               "cantidad de armonicos distinta en el procesador y la pantalla");

/*! @brief ESP: Copia la calidad de una ventana que sólo muestra la pantalla:
 *         armónicos de la corriente, cos phi1 y factores de cresta (issue
 *         #31). No viaja en la telemetría.
 *  @param window Ventana cerrada.
 *  @param quality Recibe los valores o, si la ventana no trae calidad, la
 *         calidad no disponible, que la pantalla muestra con guiones.
 * ENG: Copies the quality data that only the display shows: current harmonics, cos phi1 and crest
 * factors. They do not travel in the telemetry.
 * quality: the values or, if the window has none, the not-available quality, shown as dashes.
 */
static void load_display_quality(const MeasurementWindowResult *window,
                                 DisplayPowerQuality *quality)
{
  if (!window->power_quality_ready)
  {
    display_power_quality_unavailable(quality);
    return;
  }
  memcpy(quality->current_harmonic_ratio,
         window->power_quality.current_harmonic_ratio,
         sizeof(quality->current_harmonic_ratio));
  quality->fundamental_power_factor =
      window->power_quality.power.fundamental_power_factor;
  quality->voltage_crest_factor = window->power_quality.voltage_crest_factor;
  quality->current_crest_factor = window->power_quality.current_crest_factor;
}

/*! @brief ESP: Publica una ventana cerrada en la pantalla y en la telemetría,
 *         fechada con su primera muestra.
 * ENG: Publishes a closed window on the display and in the telemetry, dated with its first sample. */
static void publish_window(const MeasurementWindowResult *window)
{
  TelemetryPowerMeasurement measurement;
  DisplayPowerQuality quality;

  measurement.voltage_rms_v = adc_rms_volts;
  measurement.current_rms_a = current_rms_amperes;
  measurement.voltage_ac_rms_v = adc_ac_rms_volts;
  measurement.current_ac_rms_a = current_ac_rms_amperes;
  measurement.voltage_dc_v = adc_dc_volts;
  measurement.current_dc_a = window->rms[ADC_CHANNEL_CURRENT].dc_volts;
  measurement.frequency_hz = adc_frequency_hz;
  measurement.active_power_w = active_power_watts;
  measurement.apparent_power_va = apparent_power_va;
  measurement.power_factor = power_factor;
  measurement.voltage_thd = voltage_thd;
  measurement.current_thd = current_thd;
  measurement.flags = window_flags(window);
  measurement.fundamental_reactive_power_var = fundamental_reactive_power_var;
  measurement.nonactive_power_var = nonactive_power_var;
  measurement.distortion_power_var = distortion_power_var;
  load_display_quality(window, &quality);
  display_adapter_publish(&measurement, &quality, window->timestamp_us);
  (void)telemetry_queue_power_measurement(&measurement,
                                          window->timestamp_us);
  measurement_flags = base_measurement_flags();
}

/*! @brief ESP: Procesa un bloque del ADC: lo pasa por la ventana de medición,
 *         publica la ventana que cierre y encola el MSG_SAMPLES.
 *
 *  Los huecos de la adquisición, el timestamp de cada ventana y los
 *  recortes los resuelve measurement_window (issue #12).
 *  @return true si en este bloque cerró una ventana.
 * ENG: Processes an ADC block: passes it through the measurement window, publishes the window that
 * closes and queues MSG_SAMPLES.
 * measurement_window handles the gaps, the timestamp and the clipping. Returns true if a window
 * closed in this block.
 */
static bool process_adc_block(const AdcAcquisitionBlock *block)
{
  MeasurementBlock measurement_block;
  MeasurementWindowResult window;
  bool window_closed;

  measurement_block.samples = block->samples;
  measurement_block.samples_per_channel = block->samples_per_channel;
  measurement_block.timestamp_us = block->timestamp_us;
  measurement_block.gap_before = block->gap_before;
  window_closed = measurement_window_process(
      &measurement_window, &signal_processor, &measurement_block, &window);
  if (window_closed)
  {
    store_window_results(&window);
    if (window.power_quality_ready)
    {
      publish_window(&window);
    }
  }
  (void)telemetry_queue_samples(block->samples, ADC_CHANNEL_COUNT,
                                ADC_SAMPLES_PER_BLOCK, ADC_SAMPLE_RATE_HZ,
                                ADC_BITS, block->timestamp_us);
  return window_closed;
}

/* USER CODE END 0 */

/**
  * @brief  ENG: The application entry point.
  * @retval int
  * ESP: Punto de entrada de la aplicación.
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  clock_hsi_fallback = !system_clock_runs_on_hse();
  MX_DMA_Init();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */

  range_selector_init(&voltage_range_selector);

  if (!telemetry_init(&huart2))
  {
    Error_Handler();
  }
  (void)display_adapter_init();

  {
    const uint8_t *calibration_bytes;
    uint32_t calibration_size;

    calibration_data_get(&calibration_bytes, &calibration_size);
    calibration_table_init(&calibration_table, calibration_bytes,
                           calibration_size);
  }

  {
    Calibration initial_voltage_cal;
    Calibration initial_current_cal;
    (void)calibration_table_voltage(&calibration_table, applied_voltage_range,
                                    &initial_voltage_cal);
    (void)calibration_table_current(&calibration_table, &initial_current_cal);
    const SignalChannelConfig signal_configs[ADC_CHANNEL_COUNT] = {
        {(float)ADC_SAMPLE_RATE_HZ, ADC_REFERENCE_VOLTAGE, ADC_MAX_CODE,
         RMS_WINDOW_SAMPLES, initial_voltage_cal},
        {(float)ADC_SAMPLE_RATE_HZ, ADC_REFERENCE_VOLTAGE, ADC_MAX_CODE,
         RMS_WINDOW_SAMPLES, initial_current_cal}};
    if (!signal_processor_init(&signal_processor, signal_configs,
                               ADC_CHANNEL_COUNT))
    {
      Error_Handler();
    }
  }
  apply_range_calibration(applied_voltage_range);
  measurement_window_init(&measurement_window, &signal_processor,
                          ADC_SAMPLE_PERIOD_US);
  measurement_flags = base_measurement_flags();
  process_timing_init(&process_timing);
  enable_cycle_counter();

  if ((adc_acquisition_init() != HAL_OK) ||
      (adc_acquisition_start() != HAL_OK))
  {
    Error_Handler();
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    poll_range_selector();

    AdcAcquisitionBlock adc_block;
    uint32_t block_start_cycles;
    bool window_closed;
    while (adc_acquisition_take_block(&adc_block))
    {
      block_start_cycles = DWT->CYCCNT;
      window_closed = process_adc_block(&adc_block);
      process_timing_record(&process_timing,
                            DWT->CYCCNT - block_start_cycles, window_closed);
      last_block_timestamp_us = adc_block.timestamp_us;
      adc_acquisition_release_block(&adc_block);
    }
    poll_status();

    telemetry_poll();
    display_adapter_poll();
    display_tft_poll();

  }

  /* USER CODE END 3 */
}

/**
  * @brief ENG: System Clock Configuration
  * @retval None
  * ESP: Configuración del reloj del sistema.
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** ENG: Configure the main internal regulator output voltage
  * ESP: Configura la tensión de salida del regulador interno principal.
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** ESP: Initializes the RCC Oscillators:
   *  Se selecciona HSE Bypass (8 MHz provisto por ST-LINK MCO en Nucleo-64)
   *  con PLLM=8, PLLN=336, PLLP=4 para generar SYSCLK=84 MHz con base
   *  de tiempo de alta precisión. Si HSE no responde, se prueba con cristal
   *  directo (RCC_HSE_ON); si ambos fallan, se recurre a HSI interno con PLLM=16.
   * ENG: HSE Bypass is selected (8 MHz from the ST-LINK MCO on the Nucleo-64) with PLLM=8,
   * PLLN=336, PLLP=4 for SYSCLK=84 MHz. If the HSE does not answer, a crystal is tried
   * (RCC_HSE_ON); if both fail, the internal HSI is used with PLLM=16.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;

  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    /* ESP: Apagar PLL antes de reintentar con otra fuente
     * ENG: Turn off the PLL before trying another source */
    __HAL_RCC_PLL_DISABLE();

    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
      __HAL_RCC_PLL_DISABLE();

      /* ESP: Respaldo seguro en HSI interno si HSE no responde
       * ENG: Safe backup on the internal HSI if the HSE does not answer */
      memset(&RCC_OscInitStruct, 0, sizeof(RCC_OscInitStruct));
      RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
      RCC_OscInitStruct.HSIState = RCC_HSI_ON;
      RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
      RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
      RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
      RCC_OscInitStruct.PLL.PLLM = 16;
      RCC_OscInitStruct.PLL.PLLN = 336;
      RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
      RCC_OscInitStruct.PLL.PLLQ = 2;
      RCC_OscInitStruct.PLL.PLLR = 2;
      if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
      {
        Error_Handler();
      }
    }
  }

  /** ENG: Initializes the CPU, AHB and APB buses clocks
  * ESP: Inicializa los relojes de la CPU y de los buses AHB y APB.
  */
  RCC_ClkInitStruct.ClockType =
      RCC_CLOCKTYPE_HCLK |
      RCC_CLOCKTYPE_SYSCLK |
      RCC_CLOCKTYPE_PCLK1 |
      RCC_CLOCKTYPE_PCLK2;

  RCC_ClkInitStruct.SYSCLKSource =
      RCC_SYSCLKSOURCE_PLLCLK;

  RCC_ClkInitStruct.AHBCLKDivider =
      RCC_SYSCLK_DIV1;

  RCC_ClkInitStruct.APB1CLKDivider =
      RCC_HCLK_DIV2;

  RCC_ClkInitStruct.APB2CLKDivider =
      RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct,
                          FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ENG: ADC1 Initialization Function
  * @param None
  * @retval None
  * ESP: Inicialización del ADC1.
  */
/**
  * @brief ENG: USART2 Initialization Function
  * @param None
  * @retval None
  * ESP: Inicialización del USART2.
  */
static void MX_USART2_UART_Init(void)
{
  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */

  huart2.Instance = USART2;

  huart2.Init.BaudRate =
      921600;

  huart2.Init.WordLength =
      UART_WORDLENGTH_8B;

  huart2.Init.StopBits =
      UART_STOPBITS_1;

  huart2.Init.Parity =
      UART_PARITY_NONE;

  huart2.Init.Mode =
      UART_MODE_TX;

  huart2.Init.HwFlowCtl =
      UART_HWCONTROL_NONE;

  huart2.Init.OverSampling =
      UART_OVERSAMPLING_16;

  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */
}

/**
  * @brief ENG: GPIO Initialization Function
  * @param None
  * @retval None
  * ESP: Inicialización de los GPIO.
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port,
                    LD2_Pin,
                    GPIO_PIN_RESET);

  /* Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(LD2_GPIO_Port,
                &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  GPIO_InitStruct.Pin = RANGE_0V1_Pin | RANGE_220VRMS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = RANGE_1V_Pin | RANGE_10V_Pin | RANGE_100V_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/**
  * @brief ENG: Enable DMA controller clocks and interrupts for telemetry.
  * ESP: Habilita el reloj del DMA y las interrupciones de la telemetría.
  */
static void MX_DMA_Init(void)
{
  __HAL_RCC_DMA1_CLK_ENABLE();

  HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);
  HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  telemetry_uart_tx_complete(huart);
}

/* USER CODE END 4 */

/**
  * @brief  ENG: This function is executed in case of error occurrence.
  * @retval None
  * ESP: Se ejecuta si ocurre un error.
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */

  __disable_irq();

  while (1)
  {
  }

  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT

/**
  * @brief  ENG: Reports the name of the source file and the source line number
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  * ESP: Informa el archivo y la línea donde falló assert_param.
  */
void assert_failed(uint8_t *file,
                   uint32_t line)
{
  /* USER CODE BEGIN 6 */

  /* USER CODE END 6 */
}

#endif /* USE_FULL_ASSERT */
