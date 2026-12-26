/*! @file calibration_data.h
 *  @brief Registro de calibración compilado dentro del firmware.
 *
 *  Mientras no haya backend de Flash (F05), el registro se genera con
 *  tools/generate_calibration_data.py a partir de un JSON versionado en
 *  docs/calibration/datos/ y se compila. Recalibrar es regenerar, compilar y
 *  grabar.
 */
#ifndef POWERMETER_CORE_INC_CALIBRATION_DATA_H_
#define POWERMETER_CORE_INC_CALIBRATION_DATA_H_

#include <stdint.h>

/*! @brief Entrega los bytes del registro compilado.
 *  @param data Recibe el puntero a los bytes; NULL si no hay registro.
 *  @param size Recibe la cantidad de bytes; 0 si no hay registro.
 */
void calibration_data_get(const uint8_t **data, uint32_t *size);

#endif /* POWERMETER_CORE_INC_CALIBRATION_DATA_H_ */
