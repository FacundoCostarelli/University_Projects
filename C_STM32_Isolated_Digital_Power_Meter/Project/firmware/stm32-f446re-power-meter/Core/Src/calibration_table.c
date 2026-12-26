/*! @file calibration_table.c
 *  @brief ESP: Tabla de calibración por rango con la nominal como respaldo.
 *
 *  La nominal de tensión es la de range_selector_get_calibration(). La de
 *  corriente sigue en identidad (1 A/V, −1,65 A) hasta que la medición M1
 *  determine la ganancia de U11A: TODO(M1). Mientras tanto, un sensor
 *  validado se acepta si su ganancia cae en alguna de las dos ventanas de
 *  las hipótesis ×13,5 y ×1 (plan de calibración por rango, D3).
 * ENG: Calibration table per range, with the nominal values as a backup.
 * The nominal voltage values come from range_selector_get_calibration(). The current ones stay as
 * identity (1 A/V, −1.65 A) until measurement M1 gives the gain of U11A: TODO(M1). Meanwhile a
 * validated sensor is accepted if its gain falls in one of the two windows (×13.5 or ×1).
 */
#include "calibration_table.h"

#include "telemetry.h"

#include <stddef.h>
#include <string.h>

/*! ESP: Nominal de corriente: identidad, sin escala a amperes. TODO(M1).
 * ENG: Nominal current: identity, no scale to amperes. TODO(M1). */
#define CURRENT_NOMINAL_GAIN          1.0f
#define CURRENT_NOMINAL_OFFSET        (-1.65f)
/*! ESP: Referencia del ADC que supone la nominal, en V.
 * ENG: ADC reference assumed by the nominal values, in V. */
#define NOMINAL_REFERENCE_V           3.3f
/*! ESP: Tolerancia de ganancia de tensión alrededor de la nominal (±40 % para cubrir
 *  el hardware R01 as-built con R9 = 8,2 kΩ y divisores 1/11, 1/111, 1/1111).
 * ENG: Tolerance of the voltage gain around the nominal one (±40 %, to cover the R01 board as built
 * with R9 = 8.2 kΩ and dividers 1/11, 1/111, 1/1111). */
#define VOLTAGE_GAIN_TOLERANCE        0.40f
/*! ESP: Tolerancia de ganancia de corriente alrededor de cada hipótesis.
 * ENG: Tolerance of the current gain around each possible value. */
#define CURRENT_GAIN_TOLERANCE        0.10f
/*! ESP: Reposo implícito admitido: 1,65 V ± 15 % de la semiexcursión.
 * ENG: Accepted implicit rest level: 1.65 V ± 15 % of the half swing. */
#define REST_NOMINAL_V                1.65f
#define REST_TOLERANCE                0.15f
/*! ESP: Sensibilidad de los sensores SCT-013: 1 V RMS a corriente nominal.
 * ENG: Sensitivity of the SCT-013 sensors: 1 V RMS at rated current. */
#define SENSOR_OUTPUT_V               1.0f
/*! ESP: Ganancia AC neta de U11A sin rework: 13,5 · 26/27 = 13,0 a 13,5.
 * ENG: Net AC gain of U11A without rework: 13.5 · 26/27 = 13.0 to 13.5. */
#define AFE_GAIN_X13_LOW              13.0f
#define AFE_GAIN_X13_HIGH             13.5f
/*! ESP: Ganancia AC neta de U11A con rework unitario: 26/27 = 0,963 a 1,0.
 * ENG: Net AC gain of U11A with unity rework: 26/27 = 0.963 to 1.0. */
#define AFE_GAIN_X1_LOW               (26.0f / 27.0f)
#define AFE_GAIN_X1_HIGH              1.0f

_Static_assert(CALIBRATION_VOLTAGE_SLOT_ADC_DIRECT ==
                   (uint32_t)VOLTAGE_RANGE_ADC_DIRECT,
               "slot de tension distinto de VoltageRangeId");
_Static_assert(CALIBRATION_VOLTAGE_SLOT_0V1 == (uint32_t)VOLTAGE_RANGE_0V1,
               "slot de tension distinto de VoltageRangeId");
_Static_assert(CALIBRATION_VOLTAGE_SLOT_1V == (uint32_t)VOLTAGE_RANGE_1V,
               "slot de tension distinto de VoltageRangeId");
_Static_assert(CALIBRATION_VOLTAGE_SLOT_10V == (uint32_t)VOLTAGE_RANGE_10V,
               "slot de tension distinto de VoltageRangeId");
_Static_assert(CALIBRATION_VOLTAGE_SLOT_100V == (uint32_t)VOLTAGE_RANGE_100V,
               "slot de tension distinto de VoltageRangeId");
_Static_assert(CALIBRATION_VOLTAGE_SLOT_220V ==
                   (uint32_t)VOLTAGE_RANGE_220VRMS,
               "slot de tension distinto de VoltageRangeId");

/*! ESP: Corriente nominal de cada CurrentRangeId para 1 V RMS, en A.
 * ENG: Rated current of each CurrentRangeId for 1 V RMS, in A. */
static const float sensor_nominal_a[CALIBRATION_CURRENT_RANGE_COUNT] = {
    0.0f, 100.0f, 60.0f, 50.0f, 30.0f};

/*! @brief ESP: Indica si el bit k de una máscara está encendido.
 *
 *  Quien llama acota k al número de slots, que es menor que 32.
 * ENG: Tells whether bit k of a mask is set. The caller limits k to the number of slots, below 32.
 */
static bool mask_has(uint32_t mask, uint32_t index)
{
  return (mask & (1UL << index)) != 0UL;
}

/*! @brief ESP: Nominal de corriente vigente.
 * ENG: Current nominal calibration of the current channel. */
static void current_nominal(Calibration *calibration)
{
  calibration->gain = CURRENT_NOMINAL_GAIN;
  calibration->offset = CURRENT_NOMINAL_OFFSET;
}

void calibration_table_nominal(CalibrationRecord *record)
{
  uint32_t index;

  if (record == NULL)
  {
    return;
  }
  memset(record, 0, sizeof(*record));
  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    range_selector_get_calibration((VoltageRangeId)index,
                                   &record->voltage[index]);
  }
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    current_nominal(&record->current[index]);
  }
  record->reference_voltage = NOMINAL_REFERENCE_V;
  record->current_range_id = (uint32_t)CURRENT_RANGE_100A_1V;
}

/*! @brief ESP: Ventana de ±tolerance alrededor de [low, high].
 * ENG: Window of ±tolerance around [low, high]. */
static void set_window(CalibrationGainWindow *window, float low, float high,
                       float tolerance)
{
  window->minimum = low * (1.0f - tolerance);
  window->maximum = high * (1.0f + tolerance);
}

void calibration_table_limits(CalibrationLimits *limits)
{
  float nominal;
  float per_volt;
  uint32_t index;

  if (limits == NULL)
  {
    return;
  }
  for (index = 0U; index < CALIBRATION_VOLTAGE_RANGE_COUNT; index++)
  {
    nominal = range_selector_full_scale_volts((VoltageRangeId)index) /
              RANGE_VREF_HALF_VOLTS;
    set_window(&limits->voltage_gain[index][0], nominal, nominal,
               VOLTAGE_GAIN_TOLERANCE);
    limits->voltage_gain[index][1].minimum = 1.0f;
    limits->voltage_gain[index][1].maximum = 0.0f;
  }
  for (index = 0U; index < CALIBRATION_CURRENT_RANGE_COUNT; index++)
  {
    per_volt = sensor_nominal_a[index] / SENSOR_OUTPUT_V;
    set_window(&limits->current_gain[index][0], per_volt / AFE_GAIN_X13_HIGH,
               per_volt / AFE_GAIN_X13_LOW, CURRENT_GAIN_TOLERANCE);
    set_window(&limits->current_gain[index][1], per_volt / AFE_GAIN_X1_HIGH,
               per_volt / AFE_GAIN_X1_LOW, CURRENT_GAIN_TOLERANCE);
  }
  limits->minimum_rest_v = REST_NOMINAL_V * (1.0f - REST_TOLERANCE);
  limits->maximum_rest_v = REST_NOMINAL_V * (1.0f + REST_TOLERANCE);
  limits->maximum_abs_phase_delay_us = CALIBRATION_TABLE_MAX_PHASE_DELAY_US;
}

void calibration_table_init(CalibrationTable *table, const uint8_t *data,
                            uint32_t size)
{
  CalibrationRecord decoded;
  CalibrationLimits limits;

  if (table == NULL)
  {
    return;
  }
  calibration_table_nominal(&table->record);
  table->status = calibration_record_deserialize(data, size, &decoded);
  if (table->status != CALIBRATION_RECORD_OK)
  {
    return;
  }
  calibration_table_limits(&limits);
  table->status = calibration_record_check_limits(&decoded, &limits);
  if (table->status == CALIBRATION_RECORD_OK)
  {
    table->record = decoded;
  }
}

/*! @brief ESP: Indica si la tensión de un rango está validada en la tabla.
 * ENG: Tells whether the voltage of a range is validated in the table. */
static bool voltage_validated(const CalibrationTable *table,
                              VoltageRangeId range)
{
  return (table != NULL) && ((uint32_t)range < CALIBRATION_VOLTAGE_RANGE_COUNT) &&
         mask_has(table->record.voltage_validated_mask, (uint32_t)range);
}

/*! @brief ESP: Indica si el sensor instalado está validado en la tabla.
 * ENG: Tells whether the installed sensor is validated in the table. */
static bool current_validated(const CalibrationTable *table)
{
  return (table != NULL) &&
         (table->record.current_range_id < CALIBRATION_CURRENT_RANGE_COUNT) &&
         mask_has(table->record.current_validated_mask,
                  table->record.current_range_id);
}

/*! @brief ESP: Indica si la fase de un rango está validada en la tabla.
 * ENG: Tells whether the phase of a range is validated in the table. */
static bool phase_validated(const CalibrationTable *table,
                            VoltageRangeId range)
{
  return (table != NULL) && ((uint32_t)range < CALIBRATION_VOLTAGE_RANGE_COUNT) &&
         mask_has(table->record.phase_validated_mask, (uint32_t)range);
}

bool calibration_table_voltage(const CalibrationTable *table,
                               VoltageRangeId range, Calibration *out)
{
  if (out == NULL)
  {
    return false;
  }
  if (!voltage_validated(table, range))
  {
    range_selector_get_calibration(range, out);
    return false;
  }
  *out = table->record.voltage[range];
  return true;
}

bool calibration_table_current(const CalibrationTable *table,
                               Calibration *out)
{
  if (out == NULL)
  {
    return false;
  }
  if (!current_validated(table))
  {
    current_nominal(out);
    return false;
  }
  *out = table->record.current[table->record.current_range_id];
  return true;
}

bool calibration_table_phase_delay_us(const CalibrationTable *table,
                                      VoltageRangeId range, float *delay_us)
{
  if (delay_us == NULL)
  {
    return false;
  }
  if (!phase_validated(table, range))
  {
    *delay_us = 0.0f;
    return false;
  }
  *delay_us = table->record.phase_delay_us[range];
  return true;
}

uint32_t calibration_table_flags(const CalibrationTable *table,
                                 VoltageRangeId range)
{
  uint32_t flags;

  flags = 0UL;
  if (!voltage_validated(table, range) || !current_validated(table))
  {
    flags |= MEAS_FLAG_CALIBRATION_IDENTITY | MEAS_FLAG_INVALID;
  }
  if (!phase_validated(table, range))
  {
    flags |= MEAS_FLAG_PHASE_UNCALIBRATED | MEAS_FLAG_INVALID;
  }
  return flags;
}
