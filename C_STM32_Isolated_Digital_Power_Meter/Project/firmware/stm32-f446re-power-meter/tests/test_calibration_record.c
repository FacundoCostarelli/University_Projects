/*! @file test_calibration_record.c
 *  @brief ESP: Pruebas en host del formato de registro de calibración v2 (F05).
 *
 *  El vector de referencia se generó de forma independiente con Python
 *  (`struct.pack("<IHH12f10f6ff4I", ...)` y `zlib.crc32`) el 2026-10-24, a
 *  partir de los mismos literales de `reference_values()`. Los límites los
 *  arma la prueba con los valores del plan de calibración por rango (D2),
 *  porque los de la aplicación los construye `calibration_table`.
 * ENG: Host tests of the calibration record format v2.
 * The reference vector was generated independently with Python (`struct.pack` and `zlib.crc32`)
 * from the same literals as `reference_values()`. The test builds the limits with the values of the
 * calibration plan.
 */
#include "calibration_record.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define TEST_CRC_CHECK          0xCBF43926UL
#define TEST_CORRUPTED_BYTE     10U
#define TEST_V1_RECORD_SIZE     44U
#define TEST_SERIALIZED_SIZE    144U
#define TEST_VOLTAGE_MASK       0x3EUL
#define TEST_CURRENT_MASK       0x02UL
#define TEST_PHASE_MASK         0x30UL
#define TEST_FOREIGN_BIT        0x80000000UL
#define TEST_REST_NOMINAL_V     1.65f
#define TEST_REST_SPAN_V        0.2475f
#define TEST_VOLTAGE_TOLERANCE  0.10f
#define TEST_MAX_PHASE_US       500.0f
#define TEST_SENSOR_REFERENCE_A 100.0f
#define TEST_GAIN_X13_MIN       6.6666667f /*!< ESP: 0,9 · 100/13,5 A/V. | ENG: 0.9 · 100/13.5 A/V. */
#define TEST_GAIN_X13_MAX       8.4615385f /*!< ESP: 1,1 · 100/13,0 A/V. | ENG: 1.1 · 100/13.0 A/V. */
#define TEST_GAIN_X1_MIN        90.0f      /*!< ESP: 0,9 · 100/1,0 A/V. | ENG: 0.9 · 100/1.0 A/V. */
#define TEST_GAIN_X1_MAX        114.23077f /*!< ESP: 1,1 · 100/0,963 A/V. | ENG: 1.1 · 100/0.963 A/V. */
#define TEST_EMPTY_MIN          1.0f
#define TEST_EMPTY_MAX          0.0f
#define TEST_OFFSET_PAYLOAD     6U
#define TEST_OFFSET_PHASE_0     96U
#define TEST_OFFSET_CRC         140U
#define TEST_BAD_PAYLOAD_SIZE   0x80U
#define TEST_BYTE_BITS          8U
#define TEST_BYTE_MASK          0xFFU
#define TEST_OVER_DELAY_US      600.0f
#define TEST_HIGH_GAIN_10V      6.8f    /*!< ESP: +12 % sobre la nominal de 10 V. | ENG: +12 % over the nominal value of 10 V. */
#define TEST_NOMINAL_GAIN_10V   6.0606061f
#define TEST_LOW_REST_V         1.40f
#define TEST_HIGH_REST_V        1.90f
#define TEST_OFF_CENTER_REST_V  1.818f  /*!< ESP: Media de PA0 el 19/10. | ENG: Mean of PA0 on Oct. 19. */
#define TEST_PA1_REST_V         1.5525f /*!< ESP: Reposo de PA1 el 17/10. | ENG: Rest level of PA1 on Oct. 17. */
#define TEST_SENSOR_REST_V      1.60f
#define TEST_GAIN_X13_INSIDE    7.7f
#define TEST_GAIN_X1_INSIDE     104.0f
#define TEST_GAIN_BETWEEN       40.0f
#define TEST_GAIN_60A           4.5f    /*!< ESP: Dentro de la ventana ×13,5 de 60 A. | ENG: Inside the ×13.5 window of 60 A. */
#define TEST_IDENTITY_GAIN      1.0f
#define TEST_IDENTITY_OFFSET    (-1.65f)
#define TEST_BAD_RANGE_ID       99U
#define TEST_RANGE_ID_ABOVE     5U
#define TEST_LOW_REFERENCE_V    2.5f
#define TEST_HIGH_REFERENCE_V   3.7f

/*! ESP: Fondo de escala nominal de cada VoltageRangeId, en V de pico.
 * ENG: Nominal full scale of each VoltageRangeId, in peak V. */
static const float test_full_scale_v[CALIBRATION_VOLTAGE_RANGE_COUNT] = {
    1.65f, 0.1f, 1.0f, 10.0f, 100.0f, 400.0f};
/*! ESP: Corriente nominal de cada CurrentRangeId para 1 V RMS, en A.
 * ENG: Rated current of each CurrentRangeId for 1 V RMS, in A. */
static const float test_sensor_a[CALIBRATION_CURRENT_RANGE_COUNT] = {
    0.0f, 100.0f, 60.0f, 50.0f, 30.0f};

static const uint8_t reference_record[TEST_SERIALIZED_SIZE] = {
    0x50U, 0x4DU, 0x43U, 0x4CU, 0x02U, 0x00U, 0x84U, 0x00U, 0x00U, 0x00U,
    0x80U, 0x3FU, 0x33U, 0x33U, 0xD3U, 0xBFU, 0xFFU, 0x21U, 0x7DU, 0x3DU,
    0xF3U, 0x1FU, 0xD2U, 0xBDU, 0x3FU, 0x35U, 0x1EU, 0x3FU, 0xF8U, 0x53U,
    0x83U, 0xBFU, 0x8FU, 0xC2U, 0xC5U, 0x40U, 0xF6U, 0x28U, 0x24U, 0xC1U,
    0x33U, 0x33U, 0x77U, 0x42U, 0x33U, 0x33U, 0xCDU, 0xC2U, 0x33U, 0x33U,
    0x77U, 0x43U, 0x33U, 0x33U, 0xCDU, 0xC3U, 0x00U, 0x00U, 0x80U, 0x3FU,
    0x33U, 0x33U, 0xD3U, 0xBFU, 0x00U, 0x00U, 0xF0U, 0x40U, 0x00U, 0x00U,
    0x40U, 0xC1U, 0x00U, 0x00U, 0x80U, 0x3FU, 0x33U, 0x33U, 0xD3U, 0xBFU,
    0x00U, 0x00U, 0x80U, 0x3FU, 0x33U, 0x33U, 0xD3U, 0xBFU, 0x00U, 0x00U,
    0x80U, 0x3FU, 0x33U, 0x33U, 0xD3U, 0xBFU, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x16U, 0x43U, 0x00U, 0x00U, 0x34U, 0x43U,
    0x33U, 0x33U, 0x53U, 0x40U, 0x01U, 0x00U, 0x00U, 0x00U, 0x3EU, 0x00U,
    0x00U, 0x00U, 0x02U, 0x00U, 0x00U, 0x00U, 0x30U, 0x00U, 0x00U, 0x00U,
    0xE1U, 0x18U, 0x13U, 0x4BU};

/*! ESP: Registro v1 del 2026-09-29 (32 bytes de carga útil).
 * ENG: v1 record of 2026-09-29 (32 payload bytes). */
static const uint8_t v1_record[TEST_V1_RECORD_SIZE] = {
    0x50U, 0x4DU, 0x43U, 0x4CU, 0x01U, 0x00U, 0x20U, 0x00U, 0x00U, 0x00U,
    0xA0U, 0x3FU, 0x00U, 0x00U, 0x00U, 0xBFU, 0x00U, 0x00U, 0x70U, 0x42U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x48U, 0x41U, 0x33U, 0x33U,
    0x53U, 0x40U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xDFU, 0x45U, 0x2CU, 0xC9U};

/*! @brief ESP: Asigna ganancia y offset a una calibración.
 * ENG: Sets the gain and offset of a calibration. */
static void set_calibration(Calibration *calibration, float gain, float offset)
{
  calibration->gain = gain;
  calibration->offset = offset;
}

/*! @brief ESP: Registro del vector: cinco tensiones, 100 A y fase en 100 y 220 V.
 *
 *  Tensiones con +2 % de ganancia y reposo de 1,66 V; corriente de 7,5 A/V
 *  con reposo de 1,60 V, dentro de la ventana ×13,5. La identidad queda en
 *  los slots de corriente sin validar, que es lo que trae un registro real
 *  cuando sólo se calibró un sensor.
 * ENG: Record of the vector: five voltages, 100 A and phase at 100 and 220 V.
 * Voltages with +2 % of gain and rest level of 1.66 V; current of 7.5 A/V with rest level of 1.60
 * V, inside the ×13.5 window. The current slots that are not validated keep the identity.
 */
static CalibrationRecord reference_values(void)
{
  CalibrationRecord record;
  uint32_t index;

  memset(&record, 0, sizeof(record));
  set_calibration(&record.voltage[0], 1.0f, -1.65f);
  set_calibration(&record.voltage[1], 0.0618f, -0.1026f);
  set_calibration(&record.voltage[2], 0.618f, -1.026f);
  set_calibration(&record.voltage[3], 6.18f, -10.26f);
  set_calibration(&record.voltage[4], 61.8f, -102.6f);
  set_calibration(&record.voltage[5], 247.2f, -410.4f);
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    set_calibration(&record.current[index], 1.0f, -1.65f);
  }
  set_calibration(&record.current[CURRENT_RANGE_100A_1V], 7.5f, -12.0f);
  record.phase_delay_us[CALIBRATION_VOLTAGE_SLOT_100V] = 150.0f;
  record.phase_delay_us[CALIBRATION_VOLTAGE_SLOT_220V] = 180.0f;
  record.reference_voltage = 3.3f;
  record.current_range_id = (uint32_t)CURRENT_RANGE_100A_1V;
  record.voltage_validated_mask = TEST_VOLTAGE_MASK;
  record.current_validated_mask = TEST_CURRENT_MASK;
  record.phase_validated_mask = TEST_PHASE_MASK;
  return record;
}

/*! @brief ESP: Límites de D2: ±10 % en tensión, dos ventanas en corriente.
 * ENG: Limits: ±10 % in voltage, two windows in current. */
static CalibrationLimits reference_limits(void)
{
  CalibrationLimits limits;
  float nominal;
  float scale;
  uint32_t index;

  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    nominal = test_full_scale_v[index] / TEST_REST_NOMINAL_V;
    limits.voltage_gain[index][0].minimum =
        nominal * (1.0f - TEST_VOLTAGE_TOLERANCE);
    limits.voltage_gain[index][0].maximum =
        nominal * (1.0f + TEST_VOLTAGE_TOLERANCE);
    limits.voltage_gain[index][1].minimum = TEST_EMPTY_MIN;
    limits.voltage_gain[index][1].maximum = TEST_EMPTY_MAX;
  }
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    scale = test_sensor_a[index] / TEST_SENSOR_REFERENCE_A;
    limits.current_gain[index][0].minimum = TEST_GAIN_X13_MIN * scale;
    limits.current_gain[index][0].maximum = TEST_GAIN_X13_MAX * scale;
    limits.current_gain[index][1].minimum = TEST_GAIN_X1_MIN * scale;
    limits.current_gain[index][1].maximum = TEST_GAIN_X1_MAX * scale;
  }
  limits.minimum_rest_v = TEST_REST_NOMINAL_V - TEST_REST_SPAN_V;
  limits.maximum_rest_v = TEST_REST_NOMINAL_V + TEST_REST_SPAN_V;
  limits.maximum_abs_phase_delay_us = TEST_MAX_PHASE_US;
  return limits;
}

/*! @brief ESP: Aplica límites dados a un registro. | ENG: Applies given limits to a record. */
static CalibrationRecordStatus check_with(const CalibrationRecord *record,
                                          const CalibrationLimits *limits)
{
  return calibration_record_check_limits(record, limits);
}

/*! @brief ESP: Aplica los límites de referencia a un registro.
 * ENG: Applies the reference limits to a record. */
static CalibrationRecordStatus check(const CalibrationRecord *record)
{
  CalibrationLimits limits;

  limits = reference_limits();
  return check_with(record, &limits);
}

/*! @brief ESP: Escribe el CRC-32 de los bytes 0..139 en su lugar.
 * ENG: Writes the CRC-32 of bytes 0..139 in its place. */
static void refresh_crc(uint8_t *buffer)
{
  uint32_t crc;
  uint32_t index;

  crc = calibration_record_crc32(buffer, TEST_OFFSET_CRC);
  for (index = 0U; index < sizeof(crc); index++)
  {
    buffer[TEST_OFFSET_CRC + index] =
        (uint8_t)((crc >> (index * TEST_BYTE_BITS)) & TEST_BYTE_MASK);
  }
}

/*! @brief ESP: Verifica serialización contra el vector y la ida y vuelta.
 * ENG: Checks the serialization against the vector and the round trip. */
static void test_round_trip(void)
{
  CalibrationRecord record;
  CalibrationRecord decoded;
  uint8_t buffer[CALIBRATION_RECORD_SIZE];

  assert(CALIBRATION_RECORD_SIZE == TEST_SERIALIZED_SIZE);
  assert(CALIBRATION_RECORD_FORMAT_VERSION == 2U);
  record = reference_values();
  assert(calibration_record_serialize(&record, buffer, sizeof(buffer)) ==
         CALIBRATION_RECORD_OK);
  assert(memcmp(buffer, reference_record, sizeof(buffer)) == 0);
  assert(calibration_record_deserialize(buffer, sizeof(buffer), &decoded) ==
         CALIBRATION_RECORD_OK);
  assert(memcmp(&decoded, &record, sizeof(decoded)) == 0);
  assert(check(&decoded) == CALIBRATION_RECORD_OK);
}

/*! @brief ESP: Verifica los rechazos de cabecera, versión, tamaño, CRC y finitud.
 * ENG: Checks the rejections by header, version, size, CRC and finite values. */
static void test_rejections(void)
{
  CalibrationRecord decoded;
  uint8_t buffer[CALIBRATION_RECORD_SIZE];
  float not_a_number;

  memcpy(buffer, reference_record, sizeof(buffer));
  buffer[TEST_CORRUPTED_BYTE] ^= 0x01U;
  assert(calibration_record_deserialize(buffer, sizeof(buffer), &decoded) ==
         CALIBRATION_RECORD_BAD_CRC);
  memcpy(buffer, reference_record, sizeof(buffer));
  buffer[0] = 0x00U;
  assert(calibration_record_deserialize(buffer, sizeof(buffer), &decoded) ==
         CALIBRATION_RECORD_BAD_MAGIC);
  assert(calibration_record_deserialize(v1_record, sizeof(v1_record),
                                        &decoded) ==
         CALIBRATION_RECORD_UNSUPPORTED_VERSION);
  assert(calibration_record_deserialize(reference_record,
                                        CALIBRATION_RECORD_SIZE - 1U,
                                        &decoded) ==
         CALIBRATION_RECORD_BUFFER_TOO_SMALL);
  memcpy(buffer, reference_record, sizeof(buffer));
  buffer[TEST_OFFSET_PAYLOAD] = TEST_BAD_PAYLOAD_SIZE;
  refresh_crc(buffer);
  assert(calibration_record_deserialize(buffer, sizeof(buffer), &decoded) ==
         CALIBRATION_RECORD_BAD_SIZE);
  memcpy(buffer, reference_record, sizeof(buffer));
  not_a_number = NAN;
  memcpy(&buffer[TEST_OFFSET_PHASE_0], &not_a_number, sizeof(not_a_number));
  refresh_crc(buffer);
  assert(calibration_record_deserialize(buffer, sizeof(buffer), &decoded) ==
         CALIBRATION_RECORD_NON_FINITE);
}

/*! @brief ESP: Verifica bits fuera de lo definido y la regla 1 de las máscaras.
 * ENG: Checks undefined bits and rule 1 of the masks. */
static void test_masks(void)
{
  CalibrationRecord record;
  CalibrationLimits limits;

  record = reference_values();
  record.voltage_validated_mask |= 1UL;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  /* ESP: El slot 0 de corriente lleva números que sus ventanas aceptan: sólo la
     máscara puede rechazarlo.
     ENG: Current slot 0 has numbers accepted by its windows: only the mask can reject it. */
  record = reference_values();
  limits = reference_limits();
  memcpy(limits.current_gain[0], limits.current_gain[CURRENT_RANGE_100A_1V],
         sizeof(limits.current_gain[0]));
  record.current[0] = record.current[CURRENT_RANGE_100A_1V];
  assert(check_with(&record, &limits) == CALIBRATION_RECORD_OK);
  record.current_validated_mask |= 1UL;
  assert(check_with(&record, &limits) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.voltage_validated_mask &= ~(1UL << CALIBRATION_VOLTAGE_SLOT_220V);
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.phase_validated_mask |= 1UL << CALIBRATION_VOLTAGE_SLOT_10V;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
}

/*! @brief ESP: La fase exige validado el sensor instalado, no cualquier sensor.
 * ENG: The phase requires the installed sensor to be validated, not just any sensor. */
static void test_phase_sensor(void)
{
  CalibrationRecord record;

  record = reference_values();
  record.current_validated_mask = 0U;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.phase_validated_mask = 0U;
  assert(check(&record) == CALIBRATION_RECORD_OK);
  record = reference_values();
  set_calibration(&record.current[CURRENT_RANGE_60A_1V], TEST_GAIN_60A,
                  -TEST_GAIN_60A * TEST_SENSOR_REST_V);
  record.current_validated_mask = 1UL << CURRENT_RANGE_60A_1V;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.phase_validated_mask = 0U;
  assert(check(&record) == CALIBRATION_RECORD_OK);
}

/*! @brief ESP: Verifica la ganancia de tensión validada y sin validar.
 * ENG: Checks the voltage gain, validated and not validated. */
static void test_voltage_gain(void)
{
  CalibrationRecord record;

  record = reference_values();
  set_calibration(&record.voltage[CALIBRATION_VOLTAGE_SLOT_10V],
                  TEST_HIGH_GAIN_10V,
                  -TEST_HIGH_GAIN_10V * TEST_REST_NOMINAL_V);
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.voltage_validated_mask &= ~(1UL << CALIBRATION_VOLTAGE_SLOT_10V);
  assert(check(&record) == CALIBRATION_RECORD_OK);
}

/*! @brief ESP: Valida el sensor de 100 A con una ganancia y reposo de 1,60 V.
 * ENG: Validates the 100 A sensor with a gain and rest level of 1.60 V. */
static CalibrationRecordStatus check_sensor_gain(float gain)
{
  CalibrationRecord record;

  record = reference_values();
  set_calibration(&record.current[CURRENT_RANGE_100A_1V], gain,
                  -gain * TEST_SENSOR_REST_V);
  return check(&record);
}

/*! @brief ESP: Verifica las dos ventanas de ganancia de corriente (D3).
 * ENG: Checks both current gain windows. */
static void test_current_gain(void)
{
  CalibrationRecord record;

  assert(check_sensor_gain(TEST_GAIN_X13_INSIDE) == CALIBRATION_RECORD_OK);
  assert(check_sensor_gain(TEST_GAIN_X1_INSIDE) == CALIBRATION_RECORD_OK);
  assert(check_sensor_gain(TEST_GAIN_BETWEEN) ==
         CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  set_calibration(&record.current[CURRENT_RANGE_100A_1V], TEST_IDENTITY_GAIN,
                  TEST_IDENTITY_OFFSET);
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.current_validated_mask = 0U;
  record.phase_validated_mask = 0U;
  assert(check(&record) == CALIBRATION_RECORD_OK);
}

/*! @brief ESP: Valida el slot de 10 V con la nominal y el reposo dado.
 * ENG: Validates the 10 V slot with the nominal values and the given rest level. */
static CalibrationRecordStatus check_rest(float rest_v)
{
  CalibrationRecord record;

  record = reference_values();
  set_calibration(&record.voltage[CALIBRATION_VOLTAGE_SLOT_10V],
                  TEST_NOMINAL_GAIN_10V, -TEST_NOMINAL_GAIN_10V * rest_v);
  return check(&record);
}

/*! @brief ESP: Verifica la ventana de reposo implícito −offset/gain (D2).
 * ENG: Checks the window of the implicit rest level −offset/gain. */
static void test_rest_window(void)
{
  CalibrationRecord record;

  assert(check_rest(TEST_LOW_REST_V) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  assert(check_rest(TEST_HIGH_REST_V) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  assert(check_rest(TEST_OFF_CENTER_REST_V) == CALIBRATION_RECORD_OK);
  assert(check_rest(TEST_PA1_REST_V) == CALIBRATION_RECORD_OK);
  record = reference_values();
  set_calibration(&record.current[CURRENT_RANGE_100A_1V], TEST_GAIN_X13_INSIDE,
                  -TEST_GAIN_X13_INSIDE * TEST_LOW_REST_V);
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
}

/*! @brief ESP: Verifica el retardo en tomas con y sin fase validada.
 * ENG: Checks the delay on taps with and without validated phase. */
static void test_delay(void)
{
  CalibrationRecord record;
  CalibrationLimits limits;

  record = reference_values();
  record.phase_delay_us[CALIBRATION_VOLTAGE_SLOT_220V] = TEST_OVER_DELAY_US;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.phase_delay_us[CALIBRATION_VOLTAGE_SLOT_220V] = -TEST_OVER_DELAY_US;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.phase_delay_us[CALIBRATION_VOLTAGE_SLOT_10V] = TEST_OVER_DELAY_US;
  assert(check(&record) == CALIBRATION_RECORD_OK);
  record = reference_values();
  limits = reference_limits();
  limits.maximum_abs_phase_delay_us = NAN;
  assert(check_with(&record, &limits) == CALIBRATION_RECORD_OUT_OF_LIMITS);
}

/*! @brief ESP: Verifica finitud en slots sin validar y en la referencia.
 * ENG: Checks finite values in slots not validated and in the reference. */
static void test_finite(void)
{
  CalibrationRecord record;
  uint8_t buffer[CALIBRATION_RECORD_SIZE];

  record = reference_values();
  record.current[CURRENT_RANGE_30A_1V].gain = NAN;
  assert(check(&record) == CALIBRATION_RECORD_NON_FINITE);
  assert(calibration_record_serialize(&record, buffer, sizeof(buffer)) ==
         CALIBRATION_RECORD_NON_FINITE);
  record = reference_values();
  record.phase_delay_us[CALIBRATION_VOLTAGE_SLOT_ADC_DIRECT] = NAN;
  assert(check(&record) == CALIBRATION_RECORD_NON_FINITE);
  record = reference_values();
  record.reference_voltage = INFINITY;
  assert(check(&record) == CALIBRATION_RECORD_NON_FINITE);
}

/*! @brief ESP: Verifica sensor, referencia y bits ajenos (reglas de main).
 * ENG: Checks sensor, reference and foreign bits. */
static void test_header_fields(void)
{
  CalibrationRecord record;

  record = reference_values();
  record.phase_validated_mask = 0U;
  record.current_range_id = TEST_BAD_RANGE_ID;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.current_range_id = (uint32_t)CURRENT_RANGE_UNCONFIGURED;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.current_range_id = TEST_RANGE_ID_ABOVE;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.reference_voltage = TEST_LOW_REFERENCE_V;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record.reference_voltage = TEST_HIGH_REFERENCE_V;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.voltage_validated_mask |= TEST_FOREIGN_BIT;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.current_validated_mask |= TEST_FOREIGN_BIT;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
  record = reference_values();
  record.phase_validated_mask |= TEST_FOREIGN_BIT;
  assert(check(&record) == CALIBRATION_RECORD_OUT_OF_LIMITS);
}

int main(void)
{
  assert(calibration_record_crc32((const uint8_t *)"123456789", 9U) ==
         TEST_CRC_CHECK);
  test_round_trip();
  test_rejections();
  test_masks();
  test_phase_sensor();
  test_voltage_gain();
  test_current_gain();
  test_rest_window();
  test_delay();
  test_finite();
  test_header_fields();
  return 0;
}
