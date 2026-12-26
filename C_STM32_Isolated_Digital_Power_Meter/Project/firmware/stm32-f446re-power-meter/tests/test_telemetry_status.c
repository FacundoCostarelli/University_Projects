/*! @file test_telemetry_status.c
 *  @brief ESP: Prueba el MSG_STATUS (issue #12): formato y emisión sólo con la
 *         UART libre.
 *
 *  El estado se manda una vez por segundo y nunca compite con las muestras:
 *  si la UART tiene algo en curso o en espera, telemetry_queue_status() no
 *  emite, no consume secuencia y no cuenta un descarte, y main.c lo vuelve
 *  a intentar en la vuelta siguiente del lazo.
 * ENG: Tests MSG_STATUS: format and transmission only with the UART free.
 * The status is sent once per second and never competes with the samples: if the UART is busy,
 * telemetry_queue_status() sends nothing, uses no sequence number and counts no drop, and main.c
 * tries again later.
 */

#include "telemetry.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define STATUS_RAW_SIZE 62U

static uint8_t captured_frames[4][600U];
static uint16_t captured_lengths[4];
static uint32_t captured_count;

HAL_StatusTypeDef HAL_UART_Transmit_DMA(UART_HandleTypeDef *uart,
                                        const uint8_t *data,
                                        uint16_t size)
{
  (void)uart;
  assert(captured_count < 4U);
  assert(size <= sizeof(captured_frames[0]));
  memcpy(captured_frames[captured_count], data, size);
  captured_lengths[captured_count] = size;
  captured_count++;
  return HAL_OK;
}

/*! @brief ESP: Decodifica COBS sin el delimitador final y devuelve el largo.
 * ENG: Decodes COBS without the final delimiter and returns the length. */
static uint16_t cobs_decode(const uint8_t *encoded, uint16_t length,
                            uint8_t *decoded)
{
  uint8_t code;
  uint16_t decoded_index = 0U;
  uint16_t encoded_index = 0U;

  while (encoded_index < (uint16_t)(length - 1U))
  {
    code = encoded[encoded_index++];
    assert(code != 0U);
    while ((code-- > 1U) && (encoded_index < (uint16_t)(length - 1U)))
    {
      decoded[decoded_index++] = encoded[encoded_index++];
    }
    if ((code == 0U) && (encoded_index < (uint16_t)(length - 1U)))
    {
      decoded[decoded_index++] = 0U;
    }
  }
  return decoded_index;
}

/*! @brief ESP: CRC-16/CCITT-FALSE, como el del protocolo.
 * ENG: CRC-16/CCITT-FALSE, like that of the protocol. */
static uint16_t crc16(const uint8_t *data, size_t length)
{
  uint16_t crc = 0xFFFFU;
  size_t index;
  uint8_t bit;

  for (index = 0U; index < length; index++)
  {
    crc ^= (uint16_t)data[index] << 8U;
    for (bit = 0U; bit < 8U; bit++)
    {
      crc = ((crc & 0x8000U) != 0U) ? (uint16_t)((crc << 1U) ^ 0x1021U)
                                    : (uint16_t)(crc << 1U);
    }
  }
  return crc;
}

static uint32_t read_u32(const uint8_t *data)
{
  return (uint32_t)data[0] | ((uint32_t)data[1] << 8U) |
         ((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
}

/*! @brief ESP: Un estado con un valor distinto en cada campo.
 * ENG: A status with a different value in each field. */
static TelemetryStatus example_status(void)
{
  TelemetryStatus status;

  status.uptime_ms = 61000U;
  status.core_clock_hz = 84000000U;
  status.blocks_acquired = 4700U;
  status.queue_overruns = 2U;
  status.adc_restarts = 1U;
  status.time_gaps = 3U;
  status.telemetry_dropped_frames = 5U;
  status.block_cycles_last = 116719U;
  status.block_cycles_min = 110000U;
  status.block_cycles_max = 130000U;
  status.window_cycles_last = 260960U;
  status.window_cycles_min = 250000U;
  status.window_cycles_max = 270000U;
  return status;
}

/*! @brief ESP: Con la UART libre sale un MSG_STATUS v1 de 62 bytes, con los
 *         campos en el orden de PROTOCOL.md y el CRC correcto.
 * ENG: With the UART free, a 62-byte MSG_STATUS v1 is sent, with the fields in the order of
 * PROTOCOL.md and the right CRC. */
static void check_layout(UART_HandleTypeDef *uart)
{
  static const uint32_t expected[13] = {
      61000U, 84000000U, 4700U, 2U, 1U, 3U, 5U,
      116719U, 110000U, 130000U, 260960U, 250000U, 270000U};
  TelemetryStatus status = example_status();
  uint8_t raw[600U];
  uint16_t length;
  uint32_t field;

  assert(telemetry_queue_status(&status, 1280000U));
  assert(captured_count == 1U);
  length = cobs_decode(captured_frames[0], captured_lengths[0], raw);
  assert(length == STATUS_RAW_SIZE);
  assert(raw[0] == 1U);
  assert(raw[1] == 0x03U);
  assert((raw[2] | (raw[3] << 8U)) == 0U);
  assert(read_u32(&raw[4]) == 1280000U);
  for (field = 0U; field < 13U; field++)
  {
    assert(read_u32(&raw[8U + (4U * field)]) == expected[field]);
  }
  assert(crc16(raw, STATUS_RAW_SIZE - 2U) ==
         (uint16_t)(raw[60] | (raw[61] << 8U)));
  telemetry_uart_tx_complete(uart);
}

/*! @brief ESP: Con la UART ocupada no se emite, no se consume secuencia ni se
 *         cuenta un descarte: la próxima trama sigue la numeración.
 * ENG: With the UART busy nothing is sent, no sequence number is used and no drop is counted. */
static void check_busy_uart_defers(UART_HandleTypeDef *uart)
{
  TelemetryStatus status = example_status();
  uint16_t samples[2U] = {2048U, 2048U};
  uint32_t dropped = telemetry_dropped_frame_count;
  uint8_t raw[600U];

  assert(telemetry_queue_samples(samples, 2U, 1U, 10000U, 12U, 0U));
  assert(captured_count == 2U);
  assert(!telemetry_queue_status(&status, 0U));
  assert(captured_count == 2U);
  assert(telemetry_dropped_frame_count == dropped);
  telemetry_uart_tx_complete(uart);
  assert(telemetry_queue_status(&status, 0U));
  assert(captured_count == 3U);
  (void)cobs_decode(captured_frames[2], captured_lengths[2], raw);
  assert((raw[2] | (raw[3] << 8U)) == 2U);
}

int main(void)
{
  UART_HandleTypeDef uart;

  memset(&uart, 0, sizeof(uart));
  assert(telemetry_init(&uart));
  check_layout(&uart);
  check_busy_uart_defers(&uart);
  return 0;
}
