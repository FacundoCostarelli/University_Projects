/*! @file test_calibration_table.c
 *  @brief ESP: Pruebas en host de la tabla de calibración por rango.
 *
 *  Verifica la nominal de respaldo, que un slot sin su bit nunca se aplique,
 *  las banderas de la tabla D3 del plan de calibración por rango y los
 *  límites que arma calibration_table_limits().
 * ENG: Host tests of the calibration table per range.
 * They check the nominal backup, that a slot without its bit is never applied, the calibration
 * flags and the limits of calibration_table_limits().
 */
#include "calibration_table.h"
#include "calibration_data.h"
#include "fractional_delay.h"
#include "telemetry.h"
#include "fixtures/calibration_record_ejemplo.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#define TEST_RANGE_COUNT       6U
#define TEST_RELATIVE_TOL      1.0e-6f
#define TEST_PHASE_DELAY_US    150.0f
#define TEST_CURRENT_GAIN      7.5f
#define TEST_CURRENT_OFFSET    (-12.0f)
#define TEST_CORRUPTED_BYTE    20U
#define TEST_OVER_GAIN         1.41f
#define TEST_UNDER_GAIN        0.59f
#define TEST_MARGIN_GAIN       1.32f
#define TEST_X1_GAIN           101.0f
#define TEST_BETWEEN_GAIN      40.0f
#define TEST_REST_V            1.65f
#define TEST_IDENTITY_GAIN     1.0f
#define TEST_IDENTITY_OFFSET   (-1.65f)
#define TEST_BOTH_FLAGS                                                    \
  (MEAS_FLAG_CALIBRATION_IDENTITY | MEAS_FLAG_PHASE_UNCALIBRATED |        \
   MEAS_FLAG_INVALID)
#define TEST_PHASE_FLAGS (MEAS_FLAG_PHASE_UNCALIBRATED | MEAS_FLAG_INVALID)

/*! ESP: Nominal escrita a mano, igual que en test_signal_tools.c.
 * ENG: Nominal values written by hand, as in test_signal_tools.c. */
static const float expected_gain[TEST_RANGE_COUNT] = {
    1.0f, 0.06060606f, 0.6060606f, 6.060606f, 60.60606f, 242.4242f};
static const float expected_offset[TEST_RANGE_COUNT] = {
    -1.65f, -0.1f, -1.0f, -10.0f, -100.0f, -400.0f};

/*! @brief ESP: Compara con tolerancia relativa. | ENG: Compares with a relative tolerance. */
static bool nearly(float actual, float expected)
{
  return fabsf(actual - expected) <= (TEST_RELATIVE_TOL * fabsf(expected));
}

/*! @brief ESP: Serializa un registro y arma la tabla con esos bytes.
 * ENG: Serializes a record and builds the table with those bytes. */
static void load(CalibrationTable *table, const CalibrationRecord *record)
{
  uint8_t buffer[CALIBRATION_RECORD_SIZE];

  assert(calibration_record_serialize(record, buffer, sizeof(buffer)) ==
         CALIBRATION_RECORD_OK);
  calibration_table_init(table, buffer, sizeof(buffer));
}

/*! @brief ESP: Registro con 10 V y el sensor de 100 A validados.
 *
 *  El slot de 100 V trae números distintos de la nominal pero sin su bit:
 *  la tabla tiene que ignorarlos.
 * ENG: Record with 10 V and the 100 A sensor validated. The 100 V slot has numbers other than the
 * nominal ones but not its bit: the table must ignore them.
 */
static CalibrationRecord record_10v_and_sensor(void)
{
  CalibrationRecord record;

  calibration_table_nominal(&record);
  record.voltage[VOLTAGE_RANGE_10V].gain = 6.18f;
  record.voltage[VOLTAGE_RANGE_10V].offset = -10.26f;
  record.voltage[VOLTAGE_RANGE_100V].gain = 61.8f;
  record.voltage[VOLTAGE_RANGE_100V].offset = -102.6f;
  record.current[CURRENT_RANGE_100A_1V].gain = TEST_CURRENT_GAIN;
  record.current[CURRENT_RANGE_100A_1V].offset = TEST_CURRENT_OFFSET;
  record.voltage_validated_mask = 1UL << VOLTAGE_RANGE_10V;
  record.current_validated_mask = 1UL << CURRENT_RANGE_100A_1V;
  return record;
}

/*! @brief ESP: Sin registro: nominal en todo y las dos banderas en los seis.
 * ENG: Without a record: nominal values everywhere and both flags in all six ranges. */
static void test_empty(void)
{
  CalibrationTable table;
  Calibration cal;
  uint32_t range;

  calibration_table_init(&table, NULL, 0U);
  assert(table.status != CALIBRATION_RECORD_OK);
  for (range = 0U; range < TEST_RANGE_COUNT; range++)
  {
    assert(!calibration_table_voltage(&table, (VoltageRangeId)range, &cal));
    assert(nearly(cal.gain, expected_gain[range]));
    assert(nearly(cal.offset, expected_offset[range]));
    assert(calibration_table_flags(&table, (VoltageRangeId)range) ==
           TEST_BOTH_FLAGS);
  }
  assert(!calibration_table_current(&table, &cal));
  assert((cal.gain == TEST_IDENTITY_GAIN) &&
         (cal.offset == TEST_IDENTITY_OFFSET));
}

/*! @brief ESP: El registro compilado trae las 4 escalas de tensión y 100A_1V.
 * ENG: The compiled record brings the 4 voltage ranges and 100A_1V. */
static void test_initial_data(void)
{
  const uint8_t *data;
  uint32_t size;
  CalibrationTable table;
  Calibration cal;
  float delay_us;

  data = NULL;
  size = 0U;
  calibration_data_get(&data, &size);
  assert(size == CALIBRATION_RECORD_SIZE);
  calibration_table_init(&table, data, size);
  assert(table.status == CALIBRATION_RECORD_OK);
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_0V1, &cal));
  assert(nearly(cal.gain, 0.07317434f) && nearly(cal.offset, -0.133387f));
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_1V, &cal));
  assert(nearly(cal.gain, 0.80321886f) && nearly(cal.offset, -1.445199f));
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_10V, &cal));
  assert(nearly(cal.gain, 7.86224098f) && nearly(cal.offset, -14.115647f));
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_100V, &cal));
  assert(nearly(cal.gain, 79.46014546f) && nearly(cal.offset, -142.749948f));
  assert(!calibration_table_voltage(&table, VOLTAGE_RANGE_220VRMS, &cal));
  assert(nearly(cal.gain, expected_gain[VOLTAGE_RANGE_220VRMS]));
  assert(calibration_table_current(&table, &cal));
  assert(nearly(cal.gain, 7.82912787f) && nearly(cal.offset, -12.202778f));
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_10V) ==
         TEST_PHASE_FLAGS);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_100V) == 0UL);
  assert(calibration_table_phase_delay_us(&table, VOLTAGE_RANGE_100V,
                                          &delay_us));
  assert(nearly(delay_us, -42.29f));
  assert(!calibration_table_phase_delay_us(&table, VOLTAGE_RANGE_10V,
                                           &delay_us));
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_220VRMS) ==
         TEST_BOTH_FLAGS);
}

/*! @brief ESP: Un slot sin su bit da la nominal aunque traiga números.
 * ENG: A slot without its bit gives the nominal values even if it has numbers. */
static void test_partial(void)
{
  CalibrationTable table;
  CalibrationRecord record;
  Calibration cal;

  record = record_10v_and_sensor();
  load(&table, &record);
  assert(table.status == CALIBRATION_RECORD_OK);
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_10V, &cal));
  assert((cal.gain == 6.18f) && (cal.offset == -10.26f));
  assert(!calibration_table_voltage(&table, VOLTAGE_RANGE_100V, &cal));
  assert(nearly(cal.gain, expected_gain[VOLTAGE_RANGE_100V]));
  assert(nearly(cal.offset, expected_offset[VOLTAGE_RANGE_100V]));
  assert(calibration_table_current(&table, &cal));
  assert((cal.gain == TEST_CURRENT_GAIN) && (cal.offset == TEST_CURRENT_OFFSET));
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_10V) ==
         TEST_PHASE_FLAGS);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_100V) ==
         TEST_BOTH_FLAGS);
}

/*! @brief ESP: Con la fase de 100 V validada se apagan las dos banderas.
 * ENG: With the 100 V phase validated both flags are cleared. */
static void test_phase(void)
{
  CalibrationTable table;
  CalibrationRecord record;
  float delay_us;

  record = record_10v_and_sensor();
  record.voltage_validated_mask |= 1UL << VOLTAGE_RANGE_100V;
  record.phase_validated_mask = 1UL << VOLTAGE_RANGE_100V;
  record.phase_delay_us[VOLTAGE_RANGE_100V] = TEST_PHASE_DELAY_US;
  record.phase_delay_us[VOLTAGE_RANGE_10V] = TEST_PHASE_DELAY_US;
  load(&table, &record);
  assert(table.status == CALIBRATION_RECORD_OK);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_100V) == 0UL);
  assert(calibration_table_phase_delay_us(&table, VOLTAGE_RANGE_100V,
                                          &delay_us));
  assert(delay_us == TEST_PHASE_DELAY_US);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_10V) ==
         TEST_PHASE_FLAGS);
  assert(!calibration_table_phase_delay_us(&table, VOLTAGE_RANGE_10V,
                                           &delay_us));
  assert(delay_us == 0.0f);
}

/*! @brief ESP: Un registro corrupto o fuera de límites deja la nominal en todo.
 * ENG: A corrupt or out-of-limits record leaves the nominal values everywhere. */
static void test_rejected(void)
{
  CalibrationTable table;
  CalibrationRecord record;
  Calibration cal;
  uint8_t buffer[CALIBRATION_RECORD_SIZE];

  record = record_10v_and_sensor();
  assert(calibration_record_serialize(&record, buffer, sizeof(buffer)) ==
         CALIBRATION_RECORD_OK);
  buffer[TEST_CORRUPTED_BYTE] ^= 0x01U;
  calibration_table_init(&table, buffer, sizeof(buffer));
  assert(table.status == CALIBRATION_RECORD_BAD_CRC);
  assert(!calibration_table_voltage(&table, VOLTAGE_RANGE_10V, &cal));
  assert(nearly(cal.gain, expected_gain[VOLTAGE_RANGE_10V]));
  assert(!calibration_table_current(&table, &cal));
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_10V) ==
         TEST_BOTH_FLAGS);
  record.phase_validated_mask = 1UL << VOLTAGE_RANGE_10V;
  load(&table, &record);
  assert(table.status == CALIBRATION_RECORD_OUT_OF_LIMITS);
  assert(!calibration_table_voltage(&table, VOLTAGE_RANGE_10V, &cal));
  assert(!calibration_table_current(&table, &cal));
}

/*! @brief ESP: Aplica los límites de la tabla a un registro de prueba.
 * ENG: Applies the limits of the table to a test record. */
static CalibrationRecordStatus check(const CalibrationRecord *record)
{
  CalibrationLimits limits;

  calibration_table_limits(&limits);
  return calibration_record_check_limits(record, &limits);
}

/*! @brief ESP: Valida un único slot de tensión con la ganancia escalada.
 * ENG: Validates a single voltage slot with the scaled gain. */
static CalibrationRecordStatus check_voltage(uint32_t range, float factor)
{
  CalibrationRecord record;

  calibration_table_nominal(&record);
  record.voltage[range].gain = expected_gain[range] * factor;
  record.voltage[range].offset = -record.voltage[range].gain * TEST_REST_V;
  record.voltage_validated_mask = 1UL << range;
  return check(&record);
}

/*! @brief ESP: Valida el sensor de 100 A con la ganancia dada.
 * ENG: Validates the 100 A sensor with the given gain. */
static CalibrationRecordStatus check_current(float gain)
{
  CalibrationRecord record;

  calibration_table_nominal(&record);
  record.current[CURRENT_RANGE_100A_1V].gain = gain;
  record.current[CURRENT_RANGE_100A_1V].offset = -gain * TEST_REST_V;
  record.current_validated_mask = 1UL << CURRENT_RANGE_100A_1V;
  return check(&record);
}

/*! @brief ESP: Límites: ±40 % en tensión; dos ventanas en corriente, sin la
 *         identidad.
 * ENG: Limits: ±40 % in voltage; two windows in current, without the identity. */
static void test_limits(void)
{
  CalibrationRecord record;
  uint32_t range;

  calibration_table_nominal(&record);
  assert(check(&record) == CALIBRATION_RECORD_OK);
  for (range = VOLTAGE_RANGE_0V1; range < TEST_RANGE_COUNT; range++)
  {
    assert(check_voltage(range, 1.0f) == CALIBRATION_RECORD_OK);
    assert(check_voltage(range, TEST_MARGIN_GAIN) == CALIBRATION_RECORD_OK);
    assert(check_voltage(range, TEST_OVER_GAIN) ==
           CALIBRATION_RECORD_OUT_OF_LIMITS);
    assert(check_voltage(range, TEST_UNDER_GAIN) ==
           CALIBRATION_RECORD_OUT_OF_LIMITS);
  }
  assert(check_current(TEST_CURRENT_GAIN) == CALIBRATION_RECORD_OK);
  assert(check_current(TEST_X1_GAIN) == CALIBRATION_RECORD_OK);
  assert(check_current(TEST_BETWEEN_GAIN) ==
         CALIBRATION_RECORD_OUT_OF_LIMITS);
  assert(check_current(TEST_IDENTITY_GAIN) ==
         CALIBRATION_RECORD_OUT_OF_LIMITS);
}

/*! @brief ESP: Nominal del registro: identidad en corriente, sensor de 100 A.
 * ENG: Nominal record: identity in current, 100 A sensor. */
static void test_nominal_record(void)
{
  CalibrationRecord record;
  uint32_t range;

  calibration_table_nominal(&record);
  for (range = 0U; range < TEST_RANGE_COUNT; range++)
  {
    assert(nearly(record.voltage[range].gain, expected_gain[range]));
    assert(record.phase_delay_us[range] == 0.0f);
  }
  assert(record.current[CURRENT_RANGE_100A_1V].gain == TEST_IDENTITY_GAIN);
  assert(record.current[CURRENT_RANGE_100A_1V].offset ==
         TEST_IDENTITY_OFFSET);
  assert(record.current_range_id == (uint32_t)CURRENT_RANGE_100A_1V);
  assert((record.voltage_validated_mask | record.current_validated_mask |
          record.phase_validated_mask) == 0UL);
}

/*! @brief ESP: Prueba cruzada: el registro que genera Python lo acepta C.
 *
 *  Los valores esperados son los de tests/fixtures/calibracion_ejemplo.json:
 *  10 V y 100 V con la nominal, el sensor de 100 A con 7,5 A/V y reposo de
 *  1,65 V, y la fase de 100 V con +100 µs.
 * ENG: Cross test: C accepts the record generated by Python.
 * The expected values are those of tests/fixtures/calibracion_ejemplo.json: 10 V and 100 V nominal,
 * the 100 A sensor with 7.5 A/V and rest level of 1.65 V, and the 100 V phase with +100 µs.
 */
static void test_generated_fixture(void)
{
  CalibrationTable table;
  Calibration cal;
  float delay_us;

  calibration_table_init(&table, calibration_record_ejemplo,
                         CALIBRATION_RECORD_EJEMPLO_SIZE);
  assert(table.status == CALIBRATION_RECORD_OK);
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_10V, &cal));
  assert(nearly(cal.gain, expected_gain[VOLTAGE_RANGE_10V]));
  assert(cal.offset == -10.0f);
  assert(calibration_table_voltage(&table, VOLTAGE_RANGE_100V, &cal));
  assert(!calibration_table_voltage(&table, VOLTAGE_RANGE_220VRMS, &cal));
  assert(calibration_table_current(&table, &cal));
  assert((cal.gain == TEST_CURRENT_GAIN) && (cal.offset == -12.375f));
  assert(calibration_table_phase_delay_us(&table, VOLTAGE_RANGE_100V,
                                          &delay_us));
  assert(delay_us == 100.0f);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_100V) == 0UL);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_10V) ==
         TEST_PHASE_FLAGS);
  assert(calibration_table_flags(&table, VOLTAGE_RANGE_1V) == TEST_BOTH_FLAGS);
}

/*! @brief ESP: El retardo que acepta la tabla es el que compensa el filtro.
 * ENG: The delay accepted by the table is the one compensated by the filter. */
static void test_delay_limit_matches_filter(void)
{
  CalibrationLimits limits;

  calibration_table_limits(&limits);
  assert(CALIBRATION_TABLE_MAX_PHASE_DELAY_US == FRACTIONAL_DELAY_MAX_US);
  assert(limits.maximum_abs_phase_delay_us == FRACTIONAL_DELAY_MAX_US);
}

int main(void)
{
  test_delay_limit_matches_filter();
  test_nominal_record();
  test_generated_fixture();
  test_empty();
  test_initial_data();
  test_partial();
  test_phase();
  test_rejected();
  test_limits();
  return 0;
}
