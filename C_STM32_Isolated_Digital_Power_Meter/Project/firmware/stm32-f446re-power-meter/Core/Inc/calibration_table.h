/*! @file calibration_table.h
 *  @brief ESP: Tabla de calibración por rango con la nominal como respaldo.
 *
 *  Deserializa el registro de calibración, lo valida contra límites armados
 *  a partir de la nominal y responde, para el rango de tensión aplicado y el
 *  sensor de corriente instalado, qué coeficientes usar y qué banderas de
 *  calibración encender. Un slot sin su bit de validado siempre devuelve la
 *  nominal. Es portable entre el host y el STM32.
 * ENG: Calibration table per range, with the nominal values as a backup.
 * It decodes the calibration record, checks it against limits built from the nominal values and
 * tells, for the applied voltage range and the installed current sensor, which coefficients to use
 * and which calibration flags to set. A slot without its validation bit always returns the nominal
 * values. Portable between the host and the STM32.
 */
#ifndef POWERMETER_CORE_INC_CALIBRATION_TABLE_H_
#define POWERMETER_CORE_INC_CALIBRATION_TABLE_H_

#include "calibration_record.h"
#include "range_selector.h"

#include <stdbool.h>
#include <stdint.h>

/*! ESP: Módulo máximo del retardo de fase aceptado, en µs (cinco muestras).
 * ENG: Maximum magnitude of the accepted phase delay, in µs (five samples). */
#define CALIBRATION_TABLE_MAX_PHASE_DELAY_US 500.0f

/*! @brief ESP: Registro vigente y resultado de su carga.
 * ENG: Current record and result of its load. */
typedef struct
{
  CalibrationRecord record;       /*!< ESP: Registro aceptado o nominal. | ENG: Accepted or nominal record. */
  CalibrationRecordStatus status; /*!< ESP: Resultado de la carga. | ENG: Result of the load. */
} CalibrationTable;

/*! @brief ESP: Carga la tabla desde un registro serializado.
 *
 *  Si el registro falta, no pasa CRC, versión o finitud, o queda fuera de
 *  los límites de calibration_table_limits(), la tabla queda con la nominal
 *  y sin ningún slot validado.
 *  @param table Tabla a inicializar.
 *  @param data Bytes del registro; NULL equivale a registro vacío.
 *  @param size Cantidad de bytes.
 * ENG: Loads the table from a serialized record.
 * If the record is missing, fails CRC, version or finite checks, or is outside
 * calibration_table_limits(), the table keeps the nominal values with no validated slot.
 * data: bytes of the record; NULL means empty record.
 */
void calibration_table_init(CalibrationTable *table, const uint8_t *data,
                            uint32_t size);

/*! @brief ESP: Arma el registro nominal: sin validar, sensor de 100 A.
 *  @param record Destino.
 * ENG: Builds the nominal record: not validated, 100 A sensor.
 */
void calibration_table_nominal(CalibrationRecord *record);

/*! @brief ESP: Arma los límites de plausibilidad del hardware R01.
 *
 *  Tensión: ±10 % de la nominal de cada rango. Corriente: dos ventanas de
 *  ±10 % alrededor de las hipótesis de ganancia de U11A (×13,5 y ×1),
 *  escaladas con la corriente nominal de cada sensor. Reposo implícito:
 *  1,65 V ± 15 %. Retardo: CALIBRATION_TABLE_MAX_PHASE_DELAY_US.
 *  @param limits Destino.
 * ENG: Builds the plausibility limits of the R01 hardware.
 * Voltage: ±10 % of the nominal value of each range. Current: two ±10 % windows around the possible
 * gains of U11A (×13.5 and ×1), scaled with the rated current of each sensor. Implicit rest level:
 * 1.65 V ± 15 %. Delay: CALIBRATION_TABLE_MAX_PHASE_DELAY_US.
 */
void calibration_table_limits(CalibrationLimits *limits);

/*! @brief ESP: Coeficientes de tensión para un rango.
 *  @param table Tabla cargada.
 *  @param range Rango de tensión aplicado.
 *  @param out Recibe el medido si el rango está validado, o la nominal.
 *  @return true sólo si el rango está validado.
 * ENG: Voltage coefficients of a range.
 * out: the measured ones if the range is validated, or the nominal ones. Returns true only if the
 * range is validated.
 */
bool calibration_table_voltage(const CalibrationTable *table,
                               VoltageRangeId range, Calibration *out);

/*! @brief ESP: Coeficientes de corriente para el sensor instalado.
 *  @param table Tabla cargada.
 *  @param out Recibe el medido si el sensor está validado, o la nominal.
 *  @return true sólo si el sensor está validado.
 * ENG: Current coefficients of the installed sensor.
 * out: the measured ones if the sensor is validated, or the nominal ones. Returns true only if the
 * sensor is validated.
 */
bool calibration_table_current(const CalibrationTable *table,
                               Calibration *out);

/*! @brief ESP: Retardo de la corriente respecto de la tensión para un rango.
 *  @param table Tabla cargada.
 *  @param range Rango de tensión aplicado.
 *  @param delay_us Recibe el retardo validado, o 0 si no lo está.
 *  @return true sólo si la fase está validada en ese rango.
 * ENG: Delay of the current with respect to the voltage for a range.
 * delay_us: the validated delay, or 0. Returns true only if the phase is validated in that range.
 */
bool calibration_table_phase_delay_us(const CalibrationTable *table,
                                      VoltageRangeId range, float *delay_us);

/*! @brief ESP: Banderas de calibración para un rango (tabla D3 del plan).
 *
 *  MEAS_FLAG_CALIBRATION_IDENTITY si no están validados el rango y el
 *  sensor; MEAS_FLAG_PHASE_UNCALIBRATED si la fase del rango no lo está.
 *  Cada una va acompañada de MEAS_FLAG_INVALID.
 *  @param table Tabla cargada.
 *  @param range Rango de tensión aplicado.
 *  @return Combinación de MEAS_FLAG_*.
 * ENG: Calibration flags of a range.
 * MEAS_FLAG_CALIBRATION_IDENTITY if the range and the sensor are not validated;
 * MEAS_FLAG_PHASE_UNCALIBRATED if the phase of the range is not. Each one comes with
 * MEAS_FLAG_INVALID.
 */
uint32_t calibration_table_flags(const CalibrationTable *table,
                                 VoltageRangeId range);

#endif /* POWERMETER_CORE_INC_CALIBRATION_TABLE_H_ */
