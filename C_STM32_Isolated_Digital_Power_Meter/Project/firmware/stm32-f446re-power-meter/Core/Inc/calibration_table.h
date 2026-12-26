/*! @file calibration_table.h
 *  @brief Tabla de calibración por rango con la nominal como respaldo.
 *
 *  Deserializa el registro de calibración, lo valida contra límites armados
 *  a partir de la nominal y responde, para el rango de tensión aplicado y el
 *  sensor de corriente instalado, qué coeficientes usar y qué banderas de
 *  calibración encender. Un slot sin su bit de validado siempre devuelve la
 *  nominal. Es portable entre el host y el STM32.
 */
#ifndef POWERMETER_CORE_INC_CALIBRATION_TABLE_H_
#define POWERMETER_CORE_INC_CALIBRATION_TABLE_H_

#include "calibration_record.h"
#include "range_selector.h"

#include <stdbool.h>
#include <stdint.h>

/*! Módulo máximo del retardo de fase aceptado, en µs (cinco muestras). */
#define CALIBRATION_TABLE_MAX_PHASE_DELAY_US 500.0f

/*! @brief Registro vigente y resultado de su carga. */
typedef struct
{
  CalibrationRecord record;       /*!< Registro aceptado o nominal. */
  CalibrationRecordStatus status; /*!< Resultado de la carga. */
} CalibrationTable;

/*! @brief Carga la tabla desde un registro serializado.
 *
 *  Si el registro falta, no pasa CRC, versión o finitud, o queda fuera de
 *  los límites de calibration_table_limits(), la tabla queda con la nominal
 *  y sin ningún slot validado.
 *  @param table Tabla a inicializar.
 *  @param data Bytes del registro; NULL equivale a registro vacío.
 *  @param size Cantidad de bytes.
 */
void calibration_table_init(CalibrationTable *table, const uint8_t *data,
                            uint32_t size);

/*! @brief Arma el registro nominal: sin validar, sensor de 100 A.
 *  @param record Destino.
 */
void calibration_table_nominal(CalibrationRecord *record);

/*! @brief Arma los límites de plausibilidad del hardware R01.
 *
 *  Tensión: ±10 % de la nominal de cada rango. Corriente: dos ventanas de
 *  ±10 % alrededor de las hipótesis de ganancia de U11A (×13,5 y ×1),
 *  escaladas con la corriente nominal de cada sensor. Reposo implícito:
 *  1,65 V ± 15 %. Retardo: CALIBRATION_TABLE_MAX_PHASE_DELAY_US.
 *  @param limits Destino.
 */
void calibration_table_limits(CalibrationLimits *limits);

/*! @brief Coeficientes de tensión para un rango.
 *  @param table Tabla cargada.
 *  @param range Rango de tensión aplicado.
 *  @param out Recibe el medido si el rango está validado, o la nominal.
 *  @return true sólo si el rango está validado.
 */
bool calibration_table_voltage(const CalibrationTable *table,
                               VoltageRangeId range, Calibration *out);

/*! @brief Coeficientes de corriente para el sensor instalado.
 *  @param table Tabla cargada.
 *  @param out Recibe el medido si el sensor está validado, o la nominal.
 *  @return true sólo si el sensor está validado.
 */
bool calibration_table_current(const CalibrationTable *table,
                               Calibration *out);

/*! @brief Retardo de la corriente respecto de la tensión para un rango.
 *  @param table Tabla cargada.
 *  @param range Rango de tensión aplicado.
 *  @param delay_us Recibe el retardo validado, o 0 si no lo está.
 *  @return true sólo si la fase está validada en ese rango.
 */
bool calibration_table_phase_delay_us(const CalibrationTable *table,
                                      VoltageRangeId range, float *delay_us);

/*! @brief Banderas de calibración para un rango (tabla D3 del plan).
 *
 *  MEAS_FLAG_CALIBRATION_IDENTITY si no están validados el rango y el
 *  sensor; MEAS_FLAG_PHASE_UNCALIBRATED si la fase del rango no lo está.
 *  Cada una va acompañada de MEAS_FLAG_INVALID.
 *  @param table Tabla cargada.
 *  @param range Rango de tensión aplicado.
 *  @return Combinación de MEAS_FLAG_*.
 */
uint32_t calibration_table_flags(const CalibrationTable *table,
                                 VoltageRangeId range);

#endif /* POWERMETER_CORE_INC_CALIBRATION_TABLE_H_ */
