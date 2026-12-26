/*! @file calibration_record.c
 *  @brief ESP: Serialización y validación del registro de calibración v2.
 *
 *  Disposición little-endian (offsets en bytes):
 *  0 magic u32, 4 versión u16, 6 tamaño de carga útil u16,
 *  8 tensión[6] (ganancia f32, offset f32), 56 corriente[5] (ídem),
 *  96 retardo de fase[6] f32 en µs, 120 referencia ADC V f32,
 *  124 id de sensor de corriente u32, 128 máscara de tensión u32,
 *  132 máscara de corriente u32, 136 máscara de fase u32,
 *  140 CRC-32 u32 sobre 0..139.
 * ENG: Serialization and validation of calibration record v2.
 * Little-endian layout (offsets in bytes): 0 magic u32, 4 version u16, 6 payload size u16, 8
 * voltage[6] (gain f32, offset f32), 56 current[5] (same), 96 phase delay[6] f32 in µs, 120 ADC
 * reference V f32, 124 current sensor id u32, 128 voltage mask u32, 132 current mask u32, 136 phase
 * mask u32, 140 CRC-32 u32 over 0..139.
 */
#include "calibration_record.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define CRC32_INITIAL        0xFFFFFFFFUL
#define CRC32_FINAL_XOR      0xFFFFFFFFUL
#define CRC32_POLYNOMIAL     0xEDB88320UL
#define BITS_PER_BYTE        8U
#define BYTE_MASK            0xFFU

#define OFFSET_MAGIC         0U
#define OFFSET_VERSION       4U
#define OFFSET_PAYLOAD_SIZE  6U
#define OFFSET_VOLTAGE       8U
#define OFFSET_CURRENT       56U
#define OFFSET_PHASE         96U
#define OFFSET_REFERENCE     120U
#define OFFSET_RANGE_ID      124U
#define OFFSET_VOLTAGE_MASK  128U
#define OFFSET_CURRENT_MASK  132U
#define OFFSET_PHASE_MASK    136U
#define OFFSET_CRC \
  (CALIBRATION_RECORD_HEADER_SIZE + CALIBRATION_RECORD_PAYLOAD_SIZE)
#define FLOAT_SIZE           4U
#define CALIBRATION_SIZE     (2U * FLOAT_SIZE)

_Static_assert(OFFSET_CURRENT ==
                   OFFSET_VOLTAGE +
                       (CALIBRATION_VOLTAGE_RANGE_COUNT * CALIBRATION_SIZE),
               "calibration record layout changed");
_Static_assert(OFFSET_PHASE ==
                   OFFSET_CURRENT +
                       (CALIBRATION_CURRENT_RANGE_COUNT * CALIBRATION_SIZE),
               "calibration record layout changed");
_Static_assert(OFFSET_REFERENCE ==
                   OFFSET_PHASE + (CALIBRATION_VOLTAGE_RANGE_COUNT * FLOAT_SIZE),
               "calibration record layout changed");
_Static_assert(OFFSET_CRC == 140U, "calibration record layout changed");
_Static_assert(sizeof(float) == FLOAT_SIZE, "calibration record requires float32");

/*! @brief ESP: Escribe un entero de 16 bits en little-endian.
 * ENG: Writes a 16-bit integer in little-endian. */
static void write_u16_le(uint8_t *buffer, uint16_t value)
{
  buffer[0] = (uint8_t)(value & BYTE_MASK);
  buffer[1] = (uint8_t)((value >> BITS_PER_BYTE) & BYTE_MASK);
}

/*! @brief ESP: Escribe un entero de 32 bits en little-endian.
 * ENG: Writes a 32-bit integer in little-endian. */
static void write_u32_le(uint8_t *buffer, uint32_t value)
{
  uint32_t index;

  for (index = 0U; index < sizeof(value); index++)
  {
    buffer[index] = (uint8_t)((value >> (index * BITS_PER_BYTE)) & BYTE_MASK);
  }
}

/*! @brief ESP: Escribe un float32 IEEE 754 en little-endian.
 * ENG: Writes an IEEE 754 float32 in little-endian. */
static void write_float_le(uint8_t *buffer, float value)
{
  uint32_t bits;

  memcpy(&bits, &value, sizeof(bits));
  write_u32_le(buffer, bits);
}

/*! @brief ESP: Lee un entero de 16 bits en little-endian.
 * ENG: Reads a 16-bit integer in little-endian. */
static uint16_t read_u16_le(const uint8_t *buffer)
{
  return (uint16_t)(buffer[0] | ((uint16_t)buffer[1] << BITS_PER_BYTE));
}

/*! @brief ESP: Lee un entero de 32 bits en little-endian.
 * ENG: Reads a 32-bit integer in little-endian. */
static uint32_t read_u32_le(const uint8_t *buffer)
{
  uint32_t value;
  uint32_t index;

  value = 0U;
  for (index = 0U; index < sizeof(value); index++)
  {
    value |= (uint32_t)buffer[index] << (index * BITS_PER_BYTE);
  }
  return value;
}

/*! @brief ESP: Lee un float32 IEEE 754 en little-endian.
 * ENG: Reads an IEEE 754 float32 in little-endian. */
static float read_float_le(const uint8_t *buffer)
{
  uint32_t bits;
  float value;

  bits = read_u32_le(buffer);
  memcpy(&value, &bits, sizeof(value));
  return value;
}

/*! @brief ESP: Indica si una calibración tiene ganancia y offset finitos.
 * ENG: Tells whether a calibration has finite gain and offset. */
static bool calibration_is_finite(const Calibration *calibration)
{
  return isfinite(calibration->gain) && isfinite(calibration->offset);
}

/*! @brief ESP: Indica si todos los valores reales del registro son finitos.
 * ENG: Tells whether all the real values of the record are finite. */
static bool record_is_finite(const CalibrationRecord *record)
{
  uint32_t index;

  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    if (!calibration_is_finite(&record->voltage[index]) ||
        !isfinite(record->phase_delay_us[index]))
    {
      return false;
    }
  }
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    if (!calibration_is_finite(&record->current[index]))
    {
      return false;
    }
  }
  return isfinite(record->reference_voltage);
}

/*! @brief ESP: Indica si el bit k de una máscara está encendido.
 * ENG: Tells whether bit k of a mask is set. */
static bool mask_has(uint32_t mask, uint32_t index)
{
  return (mask & (1UL << index)) != 0UL;
}

/*! @brief ESP: Indica si la ganancia cae en alguna de las ventanas del slot.
 * ENG: Tells whether the gain falls in one of the windows of the slot. */
static bool gain_in_windows(float gain, const CalibrationGainWindow *windows)
{
  uint32_t index;

  for (index = 0U; index < CALIBRATION_GAIN_WINDOW_COUNT; index++)
  {
    if ((gain >= windows[index].minimum) && (gain <= windows[index].maximum))
    {
      return true;
    }
  }
  return false;
}

/*! @brief ESP: Verifica ganancia y reposo implícito −offset/gain de un slot.
 * ENG: Checks the gain and the implicit rest level −offset/gain of a slot. */
static bool slot_within(const Calibration *calibration,
                        const CalibrationGainWindow *windows,
                        const CalibrationLimits *limits)
{
  float rest_v;

  if (!gain_in_windows(calibration->gain, windows) ||
      (calibration->gain == 0.0f))
  {
    return false;
  }
  rest_v = -calibration->offset / calibration->gain;
  return (rest_v >= limits->minimum_rest_v) &&
         (rest_v <= limits->maximum_rest_v);
}

/*! @brief ESP: Verifica sensor, referencia y bits definidos de las máscaras.
 * ENG: Checks sensor, reference and defined bits of the masks. */
static bool header_fields_valid(const CalibrationRecord *record)
{
  if ((record->current_range_id < (uint32_t)CURRENT_RANGE_100A_1V) ||
      (record->current_range_id > (uint32_t)CURRENT_RANGE_30A_1V))
  {
    return false;
  }
  if ((record->reference_voltage < CALIBRATION_REFERENCE_MIN_V) ||
      (record->reference_voltage > CALIBRATION_REFERENCE_MAX_V))
  {
    return false;
  }
  return ((record->voltage_validated_mask &
           ~CALIBRATION_VOLTAGE_MASK_DEFINED) == 0UL) &&
         ((record->current_validated_mask &
           ~CALIBRATION_CURRENT_MASK_DEFINED) == 0UL) &&
         ((record->phase_validated_mask & ~CALIBRATION_PHASE_MASK_DEFINED) ==
          0UL);
}

/*! @brief ESP: Verifica cada toma de tensión validada y su fase (reglas 1 a 3).
 *
 *  Las comparaciones contra límites se escriben de modo que un límite NaN
 *  rechace: `!(x <= max)` en lugar de `x > max`.
 * ENG: Checks each validated voltage tap and its phase (rules 1 to 3).
 * The comparisons are written so that a NaN limit rejects: `!(x <= max)` instead of `x > max`.
 */
static bool voltage_slots_valid(const CalibrationRecord *record,
                                const CalibrationLimits *limits)
{
  bool sensor_validated;
  uint32_t index;

  sensor_validated =
      mask_has(record->current_validated_mask, record->current_range_id);
  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    if (mask_has(record->voltage_validated_mask, index) &&
        !slot_within(&record->voltage[index], limits->voltage_gain[index],
                     limits))
    {
      return false;
    }
    if (mask_has(record->phase_validated_mask, index) &&
        (!mask_has(record->voltage_validated_mask, index) ||
         !sensor_validated ||
         !(fabsf(record->phase_delay_us[index]) <=
           limits->maximum_abs_phase_delay_us)))
    {
      return false;
    }
  }
  return true;
}

/*! @brief ESP: Verifica cada sensor de corriente validado (regla 2).
 * ENG: Checks each validated current sensor (rule 2). */
static bool current_slots_valid(const CalibrationRecord *record,
                                const CalibrationLimits *limits)
{
  uint32_t index;

  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    if (mask_has(record->current_validated_mask, index) &&
        !slot_within(&record->current[index], limits->current_gain[index],
                     limits))
    {
      return false;
    }
  }
  return true;
}

/*! @brief ESP: Escribe una calibración (ganancia y offset) en little-endian.
 * ENG: Writes a calibration (gain and offset) in little-endian. */
static void write_calibration_le(uint8_t *buffer,
                                 const Calibration *calibration)
{
  write_float_le(buffer, calibration->gain);
  write_float_le(&buffer[FLOAT_SIZE], calibration->offset);
}

/*! @brief ESP: Lee una calibración (ganancia y offset) en little-endian.
 * ENG: Reads a calibration (gain and offset) in little-endian. */
static void read_calibration_le(const uint8_t *buffer,
                                Calibration *calibration)
{
  calibration->gain = read_float_le(buffer);
  calibration->offset = read_float_le(&buffer[FLOAT_SIZE]);
}

uint32_t calibration_record_crc32(const uint8_t *data, uint32_t length)
{
  uint32_t crc;
  uint32_t byte_index;
  uint32_t bit_index;

  crc = CRC32_INITIAL;
  for (byte_index = 0U; (data != NULL) && (byte_index < length); byte_index++)
  {
    crc ^= data[byte_index];
    for (bit_index = 0U; bit_index < BITS_PER_BYTE; bit_index++)
    {
      crc = ((crc & 1UL) != 0UL) ? ((crc >> 1U) ^ CRC32_POLYNOMIAL)
                                 : (crc >> 1U);
    }
  }
  return crc ^ CRC32_FINAL_XOR;
}

/*! @brief ESP: Escribe la carga útil en el orden de campos del registro.
 * ENG: Writes the payload in the field order of the record. */
static void write_payload(const CalibrationRecord *record, uint8_t *buffer)
{
  uint32_t index;

  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    write_calibration_le(&buffer[OFFSET_VOLTAGE + (index * CALIBRATION_SIZE)],
                         &record->voltage[index]);
    write_float_le(&buffer[OFFSET_PHASE + (index * FLOAT_SIZE)],
                   record->phase_delay_us[index]);
  }
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    write_calibration_le(&buffer[OFFSET_CURRENT + (index * CALIBRATION_SIZE)],
                         &record->current[index]);
  }
  write_float_le(&buffer[OFFSET_REFERENCE], record->reference_voltage);
  write_u32_le(&buffer[OFFSET_RANGE_ID], record->current_range_id);
  write_u32_le(&buffer[OFFSET_VOLTAGE_MASK], record->voltage_validated_mask);
  write_u32_le(&buffer[OFFSET_CURRENT_MASK], record->current_validated_mask);
  write_u32_le(&buffer[OFFSET_PHASE_MASK], record->phase_validated_mask);
}

/*! @brief ESP: Lee la carga útil en el orden de campos del registro.
 * ENG: Reads the payload in the field order of the record. */
static void read_payload(const uint8_t *buffer, CalibrationRecord *record)
{
  uint32_t index;

  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    read_calibration_le(&buffer[OFFSET_VOLTAGE + (index * CALIBRATION_SIZE)],
                        &record->voltage[index]);
    record->phase_delay_us[index] =
        read_float_le(&buffer[OFFSET_PHASE + (index * FLOAT_SIZE)]);
  }
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    read_calibration_le(&buffer[OFFSET_CURRENT + (index * CALIBRATION_SIZE)],
                        &record->current[index]);
  }
  record->reference_voltage = read_float_le(&buffer[OFFSET_REFERENCE]);
  record->current_range_id = read_u32_le(&buffer[OFFSET_RANGE_ID]);
  record->voltage_validated_mask = read_u32_le(&buffer[OFFSET_VOLTAGE_MASK]);
  record->current_validated_mask = read_u32_le(&buffer[OFFSET_CURRENT_MASK]);
  record->phase_validated_mask = read_u32_le(&buffer[OFFSET_PHASE_MASK]);
}

CalibrationRecordStatus calibration_record_serialize(
    const CalibrationRecord *record, uint8_t *buffer, uint32_t buffer_size)
{
  if ((record == NULL) || (buffer == NULL))
  {
    return CALIBRATION_RECORD_INVALID_ARGUMENT;
  }
  if (buffer_size < CALIBRATION_RECORD_SIZE)
  {
    return CALIBRATION_RECORD_BUFFER_TOO_SMALL;
  }
  if (!record_is_finite(record))
  {
    return CALIBRATION_RECORD_NON_FINITE;
  }
  write_u32_le(&buffer[OFFSET_MAGIC], CALIBRATION_RECORD_MAGIC);
  write_u16_le(&buffer[OFFSET_VERSION], CALIBRATION_RECORD_FORMAT_VERSION);
  write_u16_le(&buffer[OFFSET_PAYLOAD_SIZE], CALIBRATION_RECORD_PAYLOAD_SIZE);
  write_payload(record, buffer);
  write_u32_le(&buffer[OFFSET_CRC],
               calibration_record_crc32(buffer, OFFSET_CRC));
  return CALIBRATION_RECORD_OK;
}

/*! @brief ESP: Valida magic y versión con sólo la cabecera disponible.
 *
 *  Se revisa antes que el tamaño total para que un registro de otra versión,
 *  que puede ser más corto, se informe como versión no soportada.
 * ENG: Checks magic and version with only the header available.
 * It is done before checking the total size, so that a record of another version, which may be
 * shorter, is reported as an unsupported version.
 */
static CalibrationRecordStatus check_header(const uint8_t *buffer,
                                            uint32_t buffer_size)
{
  if (buffer_size < CALIBRATION_RECORD_HEADER_SIZE)
  {
    return CALIBRATION_RECORD_BUFFER_TOO_SMALL;
  }
  if (read_u32_le(&buffer[OFFSET_MAGIC]) != CALIBRATION_RECORD_MAGIC)
  {
    return CALIBRATION_RECORD_BAD_MAGIC;
  }
  if (read_u16_le(&buffer[OFFSET_VERSION]) !=
      CALIBRATION_RECORD_FORMAT_VERSION)
  {
    return CALIBRATION_RECORD_UNSUPPORTED_VERSION;
  }
  return CALIBRATION_RECORD_OK;
}

/*! @brief ESP: Valida cabecera, tamaño y CRC de un registro serializado.
 * ENG: Checks header, size and CRC of a serialized record. */
static CalibrationRecordStatus check_envelope(const uint8_t *buffer,
                                              uint32_t buffer_size)
{
  CalibrationRecordStatus status;

  status = check_header(buffer, buffer_size);
  if (status != CALIBRATION_RECORD_OK)
  {
    return status;
  }
  if (buffer_size < CALIBRATION_RECORD_SIZE)
  {
    return CALIBRATION_RECORD_BUFFER_TOO_SMALL;
  }
  if (read_u16_le(&buffer[OFFSET_PAYLOAD_SIZE]) !=
      CALIBRATION_RECORD_PAYLOAD_SIZE)
  {
    return CALIBRATION_RECORD_BAD_SIZE;
  }
  if (read_u32_le(&buffer[OFFSET_CRC]) !=
      calibration_record_crc32(buffer, OFFSET_CRC))
  {
    return CALIBRATION_RECORD_BAD_CRC;
  }
  return CALIBRATION_RECORD_OK;
}

CalibrationRecordStatus calibration_record_deserialize(
    const uint8_t *buffer, uint32_t buffer_size, CalibrationRecord *record)
{
  CalibrationRecord decoded;
  CalibrationRecordStatus status;

  if ((buffer == NULL) || (record == NULL))
  {
    return CALIBRATION_RECORD_INVALID_ARGUMENT;
  }
  status = check_envelope(buffer, buffer_size);
  if (status != CALIBRATION_RECORD_OK)
  {
    return status;
  }
  memset(&decoded, 0, sizeof(decoded));
  read_payload(buffer, &decoded);
  if (!record_is_finite(&decoded))
  {
    return CALIBRATION_RECORD_NON_FINITE;
  }
  *record = decoded;
  return CALIBRATION_RECORD_OK;
}

CalibrationRecordStatus calibration_record_check_limits(
    const CalibrationRecord *record, const CalibrationLimits *limits)
{
  if ((record == NULL) || (limits == NULL))
  {
    return CALIBRATION_RECORD_INVALID_ARGUMENT;
  }
  if (!record_is_finite(record))
  {
    return CALIBRATION_RECORD_NON_FINITE;
  }
  if (!header_fields_valid(record) || !voltage_slots_valid(record, limits) ||
      !current_slots_valid(record, limits))
  {
    return CALIBRATION_RECORD_OUT_OF_LIMITS;
  }
  return CALIBRATION_RECORD_OK;
}
