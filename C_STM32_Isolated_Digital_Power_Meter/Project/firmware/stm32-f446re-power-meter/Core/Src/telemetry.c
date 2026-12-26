#include "telemetry.h"

#include <stddef.h>
#include <string.h>

#define PROTOCOL_VERSION          0x01U
#define MSG_SAMPLES               0x01U
#define MSG_MEASUREMENTS          0x02U
#define MSG_STATUS                0x03U
#define STATUS_VERSION            0x01U
#define STATUS_FIELD_COUNT        13U
#define STATUS_DATA_SIZE          60U
#define MSG_POWER_MEASUREMENTS    0x06U
/* ESP: Versión 2 de MSG_POWER_MEASUREMENTS: agrega Q1, N y D después de flags
 * (F06). La versión 1 de 60 bytes queda supersedida.
 * ENG: Version 2 of MSG_POWER_MEASUREMENTS: it adds Q1, N and D after flags. It replaces version 1,
 * of 60 bytes. */
#define POWER_MEASUREMENT_VERSION 0x02U
#define POWER_MEASUREMENT_FLOAT_COUNT 12U
#define POWER_MEASUREMENT_EXTRA_FLOAT_COUNT 3U

#define SAMPLE_FRAME_HEADER_SIZE  16U
#define MEASUREMENT_DATA_SIZE     24U
#define POWER_MEASUREMENT_DATA_SIZE 72U
#define CRC_SIZE                  2U
#define FRAME_DELIMITER           0x00U

#define FRAME_RAW_MAX_SIZE \
  (SAMPLE_FRAME_HEADER_SIZE + \
   (TELEMETRY_MAX_CHANNELS * TELEMETRY_MAX_SAMPLES_PER_CHANNEL * 2U) + \
   CRC_SIZE)
#define FRAME_ENCODED_MAX_SIZE \
  (FRAME_RAW_MAX_SIZE + (FRAME_RAW_MAX_SIZE / 254U) + 3U)

typedef enum
{
  UART_BUFFER_FREE = 0,
  UART_BUFFER_BUILDING,
  UART_BUFFER_READY,
  UART_BUFFER_TRANSMITTING
} UartBufferState;

typedef struct
{
  uint8_t data[FRAME_ENCODED_MAX_SIZE];
  uint16_t length;
  uint32_t ready_order;
  volatile UartBufferState state;
} UartTxBuffer;

static UART_HandleTypeDef *telemetry_uart;
static UartTxBuffer uart_tx_buffers[2];
static volatile bool uart_tx_busy;
static uint16_t sequence;
static uint32_t next_ready_order;
static uint8_t raw_frame[FRAME_RAW_MAX_SIZE];

volatile uint32_t telemetry_dropped_frame_count;

_Static_assert(sizeof(float) == 4U,
               "measurement telemetry requires 32-bit floats");

static void write_u16_le(uint8_t *buffer, uint16_t value)
{
  buffer[0] = (uint8_t)(value & 0xFFU);
  buffer[1] = (uint8_t)((value >> 8U) & 0xFFU);
}

static void write_u32_le(uint8_t *buffer, uint32_t value)
{
  buffer[0] = (uint8_t)(value & 0xFFUL);
  buffer[1] = (uint8_t)((value >> 8U) & 0xFFUL);
  buffer[2] = (uint8_t)((value >> 16U) & 0xFFUL);
  buffer[3] = (uint8_t)((value >> 24U) & 0xFFUL);
}

static void write_float_le(uint8_t *buffer, float value)
{
  uint32_t bits;

  memcpy(&bits, &value, sizeof(bits));
  write_u32_le(buffer, bits);
}

static uint16_t crc16_ccitt(const uint8_t *data, size_t length)
{
  uint16_t crc = 0xFFFFU;
  size_t byte_index;
  uint8_t bit_index;

  for (byte_index = 0U; byte_index < length; byte_index++)
  {
    crc ^= (uint16_t)data[byte_index] << 8U;
    for (bit_index = 0U; bit_index < 8U; bit_index++)
    {
      crc = ((crc & 0x8000U) != 0U)
                ? (uint16_t)((crc << 1U) ^ 0x1021U)
                : (uint16_t)(crc << 1U);
    }
  }
  return crc;
}

static size_t cobs_encode(const uint8_t *input, size_t input_length,
                          uint8_t *output)
{
  size_t read_index = 0U;
  size_t write_index = 1U;
  size_t code_index = 0U;
  uint8_t code = 1U;

  while (read_index < input_length)
  {
    if (input[read_index] == 0U)
    {
      output[code_index] = code;
      code_index = write_index++;
      code = 1U;
      read_index++;
    }
    else
    {
      output[write_index++] = input[read_index++];
      code++;
      if (code == 0xFFU)
      {
        output[code_index] = code;
        code_index = write_index++;
        code = 1U;
      }
    }
  }
  output[code_index] = code;
  return write_index;
}

/*! @brief ESP: Registra una trama descartada por falta de buffer UART.
 *
 * Consume un número de secuencia para que el receptor detecte el hueco
 * mediante el salto de `sequence`, sin modificar el formato de trama.
 * ENG: Registers a frame dropped because there was no free UART buffer.
 * It uses a sequence number so that the receiver detects the gap by the jump of `sequence`, without
 * changing the frame format.
 */
static void discard_frame_without_buffer(void)
{
  telemetry_dropped_frame_count++;
  sequence++;
}

static UartTxBuffer *claim_free_buffer(void)
{
  UartTxBuffer *buffer = NULL;
  uint32_t index;
  uint32_t primask = __get_PRIMASK();

  __disable_irq();
  for (index = 0U; index < 2U; index++)
  {
    if (uart_tx_buffers[index].state == UART_BUFFER_FREE)
    {
      buffer = &uart_tx_buffers[index];
      buffer->state = UART_BUFFER_BUILDING;
      break;
    }
  }
  if (primask == 0U)
  {
    __enable_irq();
  }
  return buffer;
}

static bool publish_raw_frame(UartTxBuffer *buffer, size_t raw_length)
{
  size_t encoded_length;

  if ((buffer == NULL) || (raw_length == 0U) ||
      (raw_length > FRAME_RAW_MAX_SIZE))
  {
    return false;
  }
  encoded_length = cobs_encode(raw_frame, raw_length, buffer->data);
  if (encoded_length >= FRAME_ENCODED_MAX_SIZE)
  {
    buffer->state = UART_BUFFER_FREE;
    return false;
  }
  buffer->data[encoded_length++] = FRAME_DELIMITER;
  buffer->length = (uint16_t)encoded_length;
  buffer->ready_order = next_ready_order++;
  buffer->state = UART_BUFFER_READY;
  return true;
}

bool telemetry_init(UART_HandleTypeDef *uart)
{
  telemetry_uart = uart;
  return (uart != NULL) &&
         (crc16_ccitt((const uint8_t *)"123456789", 9U) == 0x29B1U);
}

bool telemetry_queue_samples(const uint16_t *samples,
                             uint8_t channel_count,
                             uint16_t samples_per_channel,
                             uint32_t sample_rate_hz,
                             uint8_t adc_bits,
                             uint32_t timestamp_us)
{
  UartTxBuffer *buffer;
  uint32_t total_samples;
  uint32_t sample_index;
  size_t index = 0U;
  uint16_t crc;

  if ((samples == NULL) || (channel_count == 0U) ||
      (channel_count > TELEMETRY_MAX_CHANNELS) ||
      (samples_per_channel == 0U) ||
      (samples_per_channel > TELEMETRY_MAX_SAMPLES_PER_CHANNEL) ||
      (sample_rate_hz == 0U) || (adc_bits == 0U))
  {
    return false;
  }
  buffer = claim_free_buffer();
  if (buffer == NULL)
  {
    discard_frame_without_buffer();
    return false;
  }

  raw_frame[index++] = PROTOCOL_VERSION;
  raw_frame[index++] = MSG_SAMPLES;
  write_u16_le(&raw_frame[index], sequence++);
  index += 2U;
  write_u32_le(&raw_frame[index], timestamp_us);
  index += 4U;
  write_u32_le(&raw_frame[index], sample_rate_hz);
  index += 4U;
  write_u16_le(&raw_frame[index], samples_per_channel);
  index += 2U;
  raw_frame[index++] = channel_count;
  raw_frame[index++] = adc_bits;

  total_samples = (uint32_t)channel_count * samples_per_channel;
  for (sample_index = 0U; sample_index < total_samples; sample_index++)
  {
    write_u16_le(&raw_frame[index], samples[sample_index]);
    index += 2U;
  }
  crc = crc16_ccitt(raw_frame, index);
  write_u16_le(&raw_frame[index], crc);
  if (!publish_raw_frame(buffer, index + CRC_SIZE))
  {
    telemetry_dropped_frame_count++;
    return false;
  }
  telemetry_poll();
  return true;
}

bool telemetry_queue_measurement(const TelemetryMeasurement *measurement,
                                 uint32_t timestamp_us)
{
  UartTxBuffer *buffer;
  size_t index = 0U;
  uint16_t crc;

  if (measurement == NULL)
  {
    return false;
  }
  buffer = claim_free_buffer();
  if (buffer == NULL)
  {
    discard_frame_without_buffer();
    return false;
  }

  raw_frame[index++] = PROTOCOL_VERSION;
  raw_frame[index++] = MSG_MEASUREMENTS;
  write_u16_le(&raw_frame[index], sequence++);
  index += 2U;
  write_u32_le(&raw_frame[index], timestamp_us);
  index += 4U;
  write_float_le(&raw_frame[index], measurement->rms_volts);
  index += 4U;
  write_float_le(&raw_frame[index], measurement->ac_rms_volts);
  index += 4U;
  write_float_le(&raw_frame[index], measurement->dc_volts);
  index += 4U;
  write_float_le(&raw_frame[index], measurement->frequency_hz);
  index += 4U;
  if (index != MEASUREMENT_DATA_SIZE)
  {
    buffer->state = UART_BUFFER_FREE;
    telemetry_dropped_frame_count++;
    return false;
  }
  crc = crc16_ccitt(raw_frame, index);
  write_u16_le(&raw_frame[index], crc);
  if (!publish_raw_frame(buffer, index + CRC_SIZE))
  {
    telemetry_dropped_frame_count++;
    return false;
  }
  telemetry_poll();
  return true;
}

bool telemetry_queue_power_measurement(
    const TelemetryPowerMeasurement *measurement,
    uint32_t timestamp_us)
{
  const float values[POWER_MEASUREMENT_FLOAT_COUNT] = {
      measurement != NULL ? measurement->voltage_rms_v : 0.0f,
      measurement != NULL ? measurement->current_rms_a : 0.0f,
      measurement != NULL ? measurement->voltage_ac_rms_v : 0.0f,
      measurement != NULL ? measurement->current_ac_rms_a : 0.0f,
      measurement != NULL ? measurement->voltage_dc_v : 0.0f,
      measurement != NULL ? measurement->current_dc_a : 0.0f,
      measurement != NULL ? measurement->frequency_hz : 0.0f,
      measurement != NULL ? measurement->active_power_w : 0.0f,
      measurement != NULL ? measurement->apparent_power_va : 0.0f,
      measurement != NULL ? measurement->power_factor : 0.0f,
      measurement != NULL ? measurement->voltage_thd : 0.0f,
      measurement != NULL ? measurement->current_thd : 0.0f};
  const float extra_values[POWER_MEASUREMENT_EXTRA_FLOAT_COUNT] = {
      measurement != NULL ? measurement->fundamental_reactive_power_var : 0.0f,
      measurement != NULL ? measurement->nonactive_power_var : 0.0f,
      measurement != NULL ? measurement->distortion_power_var : 0.0f};
  UartTxBuffer *buffer;
  size_t index = 0U;
  uint32_t value_index;
  uint16_t crc;

  if (measurement == NULL)
  {
    return false;
  }
  buffer = claim_free_buffer();
  if (buffer == NULL)
  {
    discard_frame_without_buffer();
    return false;
  }
  raw_frame[index++] = POWER_MEASUREMENT_VERSION;
  raw_frame[index++] = MSG_POWER_MEASUREMENTS;
  write_u16_le(&raw_frame[index], sequence++);
  index += 2U;
  write_u32_le(&raw_frame[index], timestamp_us);
  index += 4U;
  for (value_index = 0U; value_index < POWER_MEASUREMENT_FLOAT_COUNT;
       value_index++)
  {
    write_float_le(&raw_frame[index], values[value_index]);
    index += 4U;
  }
  write_u32_le(&raw_frame[index], measurement->flags);
  index += 4U;
  for (value_index = 0U; value_index < POWER_MEASUREMENT_EXTRA_FLOAT_COUNT;
       value_index++)
  {
    write_float_le(&raw_frame[index], extra_values[value_index]);
    index += 4U;
  }
  if (index != POWER_MEASUREMENT_DATA_SIZE)
  {
    buffer->state = UART_BUFFER_FREE;
    telemetry_dropped_frame_count++;
    return false;
  }
  crc = crc16_ccitt(raw_frame, index);
  write_u16_le(&raw_frame[index], crc);
  if (!publish_raw_frame(buffer, index + CRC_SIZE))
  {
    telemetry_dropped_frame_count++;
    return false;
  }
  telemetry_poll();
  return true;
}

/*! @brief ESP: Indica si los dos buffers de transmisión están libres.
 * ENG: Tells whether both transmission buffers are free. */
static bool uart_idle(void)
{
  return (uart_tx_buffers[0].state == UART_BUFFER_FREE) &&
         (uart_tx_buffers[1].state == UART_BUFFER_FREE);
}

bool telemetry_queue_status(const TelemetryStatus *status,
                            uint32_t timestamp_us)
{
  const uint32_t fields[STATUS_FIELD_COUNT] = {
      status != NULL ? status->uptime_ms : 0U,
      status != NULL ? status->core_clock_hz : 0U,
      status != NULL ? status->blocks_acquired : 0U,
      status != NULL ? status->queue_overruns : 0U,
      status != NULL ? status->adc_restarts : 0U,
      status != NULL ? status->time_gaps : 0U,
      status != NULL ? status->telemetry_dropped_frames : 0U,
      status != NULL ? status->block_cycles_last : 0U,
      status != NULL ? status->block_cycles_min : 0U,
      status != NULL ? status->block_cycles_max : 0U,
      status != NULL ? status->window_cycles_last : 0U,
      status != NULL ? status->window_cycles_min : 0U,
      status != NULL ? status->window_cycles_max : 0U};
  UartTxBuffer *buffer;
  size_t index = 0U;
  uint32_t field;

  if ((status == NULL) || !uart_idle())
  {
    return false;
  }
  buffer = claim_free_buffer();
  if (buffer == NULL)
  {
    return false;
  }
  raw_frame[index++] = STATUS_VERSION;
  raw_frame[index++] = MSG_STATUS;
  write_u16_le(&raw_frame[index], sequence++);
  index += 2U;
  write_u32_le(&raw_frame[index], timestamp_us);
  index += 4U;
  for (field = 0U; field < STATUS_FIELD_COUNT; field++)
  {
    write_u32_le(&raw_frame[index], fields[field]);
    index += 4U;
  }
  write_u16_le(&raw_frame[index], crc16_ccitt(raw_frame, index));
  if ((index != STATUS_DATA_SIZE) ||
      !publish_raw_frame(buffer, index + CRC_SIZE))
  {
    telemetry_dropped_frame_count++;
    return false;
  }
  telemetry_poll();
  return true;
}

void telemetry_poll(void)
{
  UartTxBuffer *oldest_ready = NULL;
  uint32_t index;

  if ((telemetry_uart == NULL) || uart_tx_busy)
  {
    return;
  }
  for (index = 0U; index < 2U; index++)
  {
    if ((uart_tx_buffers[index].state == UART_BUFFER_READY) &&
        ((oldest_ready == NULL) ||
         ((int32_t)(uart_tx_buffers[index].ready_order -
                    oldest_ready->ready_order) < 0)))
    {
      oldest_ready = &uart_tx_buffers[index];
    }
  }
  if (oldest_ready != NULL)
  {
    oldest_ready->state = UART_BUFFER_TRANSMITTING;
    uart_tx_busy = true;
    if (HAL_UART_Transmit_DMA(telemetry_uart, oldest_ready->data,
                              oldest_ready->length) != HAL_OK)
    {
      uart_tx_busy = false;
      oldest_ready->state = UART_BUFFER_READY;
    }
  }
}

void telemetry_uart_tx_complete(UART_HandleTypeDef *uart)
{
  uint32_t index;

  if ((telemetry_uart == NULL) || (uart != telemetry_uart))
  {
    return;
  }
  for (index = 0U; index < 2U; index++)
  {
    if (uart_tx_buffers[index].state == UART_BUFFER_TRANSMITTING)
    {
      uart_tx_buffers[index].state = UART_BUFFER_FREE;
      break;
    }
  }
  uart_tx_busy = false;
}
