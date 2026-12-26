/*! @file test_telemetry_buffer_drop.c
 *  @brief ESP: Prueba el consumo de secuencia cuando la cola UART está llena.
 *
 *  Es el mecanismo que explica los saltos de secuencia del ensayo B2 del
 *  18/10/2026: `telemetry.c` tiene dos buffers de transmisión, y cuando los
 *  dos están ocupados la trama se descarta consumiendo igual un número de
 *  secuencia, de modo que el receptor ve un hueco. El caso quedó
 *  documentado como hallazgo F01 de la auditoría del 28/09 y su harness
 *  estaba escrito pero sin ejecutar por falta de compilador; ahora corre en
 *  host contra los sustitutos de `tests/host_stubs`.
 *
 *  Lo que esta prueba NO dice es cada cuánto ocurre: eso depende de cuánto
 *  bloquee el lazo principal, porque `telemetry_poll()` es lo único que
 *  arranca la transmisión siguiente. Ver el presupuesto de etapas en
 *  `tft_pantallas.h`.
 * ENG: Tests that a sequence number is used when the UART queue is full.
 * `telemetry.c` has two transmission buffers; when both are busy the frame is dropped but still
 * uses a sequence number, so the receiver sees a gap. How often it happens depends on how long the
 * main loop is blocked, because only `telemetry_poll()` starts the next transmission.
 */

#include "telemetry.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static uint8_t captured_frames[3][600U];
static uint16_t captured_lengths[3];
static uint32_t captured_count;

HAL_StatusTypeDef HAL_UART_Transmit_DMA(UART_HandleTypeDef *uart,
                                        const uint8_t *data,
                                        uint16_t size)
{
  (void)uart;
  assert(captured_count < 3U);
  assert(size <= sizeof(captured_frames[0]));
  memcpy(captured_frames[captured_count], data, size);
  captured_lengths[captured_count] = size;
  captured_count++;
  return HAL_OK;
}

static uint16_t frame_sequence(const uint8_t *encoded, uint16_t length)
{
  uint8_t code;
  uint16_t decoded_index = 0U;
  uint16_t encoded_index = 0U;
  uint8_t decoded[600U];

  assert(length > 1U);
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
  assert(decoded_index >= 4U);
  return (uint16_t)decoded[2] | ((uint16_t)decoded[3] << 8U);
}

int main(void)
{
  UART_HandleTypeDef uart;
  uint16_t samples[2U] = {2048U, 2048U};

  memset(&uart, 0, sizeof(uart));
  assert(telemetry_init(&uart));
  assert(telemetry_queue_samples(samples, 2U, 1U, 10000U, 12U, 1U));
  assert(telemetry_queue_samples(samples, 2U, 1U, 10000U, 12U, 2U));
  assert(!telemetry_queue_samples(samples, 2U, 1U, 10000U, 12U, 3U));
  assert(telemetry_dropped_frame_count == 1U);
  assert(captured_count == 1U);

  telemetry_uart_tx_complete(&uart);
  telemetry_poll();
  assert(captured_count == 2U);
  assert(frame_sequence(captured_frames[0], captured_lengths[0]) == 0U);
  assert(frame_sequence(captured_frames[1], captured_lengths[1]) == 1U);

  /* ESP: Con un buffer libre otra vez, la trama siguiente sale con la secuencia
     3: la 2 se la llevó el descarte. Eso es exactamente lo que el receptor
     cuenta como un salto de secuencia, y es la razón por la que un salto no
     distingue por sí solo una trama descartada por el firmware de unos
     bytes perdidos en la PC.
     ENG: With a free buffer again, the next frame has sequence 3: the drop used 2. That is what the
     receiver counts as a sequence jump, and why a jump alone does not tell a dropped frame from
     bytes lost on the PC. */
  telemetry_uart_tx_complete(&uart);
  assert(telemetry_queue_samples(samples, 2U, 1U, 10000U, 12U, 4U));
  assert(captured_count == 3U);
  assert(frame_sequence(captured_frames[2], captured_lengths[2]) == 3U);
  assert(telemetry_dropped_frame_count == 1U);

  return 0;
}
