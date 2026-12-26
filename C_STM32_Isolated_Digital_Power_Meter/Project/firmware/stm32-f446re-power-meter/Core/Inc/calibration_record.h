/*! @file calibration_record.h
 *  @brief ESP: Formato versionado del registro persistente de calibración.
 *
 *  Define la serialización little-endian, independiente del empaquetado del
 *  compilador, de los coeficientes de calibración por rango de tensión y por
 *  sensor de corriente, el retardo de fase por toma y las máscaras de
 *  validado. El módulo no accede a Flash: el backend de almacenamiento no
 *  volátil queda pendiente (hallazgo F05, auditoría 2026-09-28). Es portable
 *  entre el host y el STM32.
 * ENG: Versioned format of the persistent calibration record.
 * Little-endian serialization, independent of the compiler packing, of the calibration coefficients
 * per voltage range and current sensor, the phase delay per tap and the validation masks. The
 * module does not access Flash. Portable between the host and the STM32.
 */
#ifndef POWERMETER_CORE_INC_CALIBRATION_RECORD_H_
#define POWERMETER_CORE_INC_CALIBRATION_RECORD_H_

#include "signal_tools.h"

#include <stdint.h>

/*! ESP: Identificador "PMCL" en little-endian. | ENG: Identifier "PMCL" in little-endian. */
#define CALIBRATION_RECORD_MAGIC           0x4C434D50UL
/*! ESP: Versión vigente del formato serializado; la v1 nunca se persistió.
 * ENG: Current version of the serialized format; v1 was never stored. */
#define CALIBRATION_RECORD_FORMAT_VERSION  2U
/*! ESP: Bytes de cabecera: magic (4), versión (2) y tamaño de carga útil (2).
 * ENG: Header bytes: magic (4), version (2) and payload size (2). */
#define CALIBRATION_RECORD_HEADER_SIZE     8U
/*! ESP: Slots de tensión, uno por VoltageRangeId (0..5).
 * ENG: Voltage slots, one per VoltageRangeId (0..5). */
#define CALIBRATION_VOLTAGE_RANGE_COUNT    6U
/*! ESP: Slots de corriente, uno por CurrentRangeId (0..4).
 * ENG: Current slots, one per CurrentRangeId (0..4). */
#define CALIBRATION_CURRENT_RANGE_COUNT    5U
/*! ESP: Bytes de carga útil: 6 + 5 calibraciones, 6 retardos, referencia y
 *  cuatro uint32 (sensor y tres máscaras).
 * ENG: Payload bytes: 6 + 5 calibrations, 6 delays, reference and four uint32 (sensor and three
 * masks). */
#define CALIBRATION_RECORD_PAYLOAD_SIZE    132U
/*! ESP: Bytes del CRC-32 final. | ENG: Bytes of the final CRC-32. */
#define CALIBRATION_RECORD_CRC_SIZE        4U
/*! ESP: Tamaño total del registro serializado. | ENG: Total size of the serialized record. */
#define CALIBRATION_RECORD_SIZE \
  (CALIBRATION_RECORD_HEADER_SIZE + CALIBRATION_RECORD_PAYLOAD_SIZE + \
   CALIBRATION_RECORD_CRC_SIZE)

/*! ESP: Índices de slot de tensión. Coinciden con VoltageRangeId; lo verifica
 *  calibration_table.c, para que este módulo no dependa de range_selector.
 * ENG: Voltage slot indexes. They match VoltageRangeId; calibration_table.c checks it, so this
 * module does not depend on range_selector. */
#define CALIBRATION_VOLTAGE_SLOT_ADC_DIRECT 0U
#define CALIBRATION_VOLTAGE_SLOT_0V1        1U
#define CALIBRATION_VOLTAGE_SLOT_1V         2U
#define CALIBRATION_VOLTAGE_SLOT_10V        3U
#define CALIBRATION_VOLTAGE_SLOT_100V       4U
#define CALIBRATION_VOLTAGE_SLOT_220V       5U

/*! ESP: Bits de tensión que pueden validarse: 0,1, 1, 10, 100 y 220 V.
 * ENG: Voltage bits that can be validated: 0.1, 1, 10, 100 and 220 V. */
#define CALIBRATION_VOLTAGE_MASK_DEFINED   0x3EUL
/*! ESP: Bits de corriente que pueden validarse: los cuatro sensores.
 * ENG: Current bits that can be validated: the four sensors. */
#define CALIBRATION_CURRENT_MASK_DEFINED   0x1EUL
/*! ESP: Bits de fase que pueden validarse: sólo 100 V y 220 V.
 * ENG: Phase bits that can be validated: only 100 V and 220 V. */
#define CALIBRATION_PHASE_MASK_DEFINED     0x30UL

/*! ESP: Ventanas de ganancia por slot; una con mínimo > máximo está vacía.
 * ENG: Gain windows per slot; one with minimum > maximum is empty. */
#define CALIBRATION_GAIN_WINDOW_COUNT      2U
/*! ESP: Rango admitido de la referencia del ADC usada al calibrar, en V.
 * ENG: Accepted range of the ADC reference used in the calibration, in V. */
#define CALIBRATION_REFERENCE_MIN_V        3.0f
#define CALIBRATION_REFERENCE_MAX_V        3.6f

/*! @brief ESP: Identificadores numéricos estables para perfiles de sensor de corriente.
 * ENG: Stable numeric identifiers of the current sensor profiles. */
typedef enum
{
  CURRENT_RANGE_UNCONFIGURED = 0,
  CURRENT_RANGE_100A_1V     = 1, /*!< ESP: SCT013-100 (100 A / 1 V RMS) - Sensor físico vigente | ENG: SCT013-100 (100 A / 1 V RMS) - Current physical sensor */
  CURRENT_RANGE_60A_1V      = 2, /*!< ESP: SCT013-060 (60 A / 1 V RMS) - Antecedente P0 | ENG: SCT013-060 (60 A / 1 V RMS) - P0 predecessor */
  CURRENT_RANGE_50A_1V      = 3, /*!< ESP: SCT013-050 (50 A / 1 V RMS) | ENG: SCT013-050 (50 A / 1 V RMS) */
  CURRENT_RANGE_30A_1V      = 4  /*!< ESP: SCT013-030 (30 A / 1 V RMS) | ENG: SCT013-030 (30 A / 1 V RMS) */
} CurrentRangeId;

/*! @brief ESP: Resultado de las operaciones sobre el registro.
 * ENG: Result of the operations on the record. */
typedef enum
{
  CALIBRATION_RECORD_OK = 0,
  CALIBRATION_RECORD_INVALID_ARGUMENT,
  CALIBRATION_RECORD_BUFFER_TOO_SMALL,
  CALIBRATION_RECORD_BAD_MAGIC,
  CALIBRATION_RECORD_UNSUPPORTED_VERSION,
  CALIBRATION_RECORD_BAD_SIZE,
  CALIBRATION_RECORD_BAD_CRC,
  CALIBRATION_RECORD_NON_FINITE,
  CALIBRATION_RECORD_OUT_OF_LIMITS
} CalibrationRecordStatus;

/*! @brief ESP: Contenido lógico del registro de calibración v2.
 *
 *  Los coeficientes se aplican por muestra sobre la tensión del pin:
 *  x = gain · v_pin + offset (tensión en V/V y V; corriente en A/V y A).
 *  Un slot sin su bit de validado nunca se aplica, traiga lo que traiga.
 * ENG: Logical content of calibration record v2.
 * The coefficients are applied per sample to the pin voltage: x = gain · v_pin + offset (voltage in
 * V/V and V; current in A/V and A). A slot without its validation bit is never applied.
 */
typedef struct
{
  Calibration voltage[CALIBRATION_VOLTAGE_RANGE_COUNT]; /*!< ESP: Por VoltageRangeId. | ENG: Per VoltageRangeId. */
  Calibration current[CALIBRATION_CURRENT_RANGE_COUNT]; /*!< ESP: Por CurrentRangeId. | ENG: Per CurrentRangeId. */
  float phase_delay_us[CALIBRATION_VOLTAGE_RANGE_COUNT]; /*!< ESP: Retardo de la
      corriente respecto de la tensión, por toma de tensión, en µs.
      ENG: Delay of the current with respect to the voltage, per voltage tap, in µs. */
  float reference_voltage;         /*!< ESP: Referencia ADC usada al calibrar, en V. | ENG: ADC reference used in the calibration, in V. */
  uint32_t current_range_id;       /*!< ESP: Sensor instalado (CurrentRangeId). | ENG: Installed sensor (CurrentRangeId). */
  uint32_t voltage_validated_mask; /*!< ESP: Bit k: VoltageRangeId k validado. | ENG: Bit k: VoltageRangeId k validated. */
  uint32_t current_validated_mask; /*!< ESP: Bit k: CurrentRangeId k validado. | ENG: Bit k: CurrentRangeId k validated. */
  uint32_t phase_validated_mask;   /*!< ESP: Bit k: fase validada en la toma k. | ENG: Bit k: phase validated on tap k. */
} CalibrationRecord;

/*! @brief ESP: Intervalo cerrado de ganancia admitida. | ENG: Closed interval of accepted gain. */
typedef struct
{
  float minimum; /*!< ESP: Ganancia mínima. | ENG: Minimum gain. */
  float maximum; /*!< ESP: Ganancia máxima. | ENG: Maximum gain. */
} CalibrationGainWindow;

/*! @brief ESP: Límites de plausibilidad; los arma la aplicación según hardware.
 * ENG: Plausibility limits; the application sets them according to the hardware. */
typedef struct
{
  CalibrationGainWindow voltage_gain[CALIBRATION_VOLTAGE_RANGE_COUNT]
                                    [CALIBRATION_GAIN_WINDOW_COUNT];
  CalibrationGainWindow current_gain[CALIBRATION_CURRENT_RANGE_COUNT]
                                    [CALIBRATION_GAIN_WINDOW_COUNT];
  float minimum_rest_v;             /*!< ESP: Reposo implícito mínimo, en V. | ENG: Minimum implicit rest level, in V. */
  float maximum_rest_v;             /*!< ESP: Reposo implícito máximo, en V. | ENG: Maximum implicit rest level, in V. */
  float maximum_abs_phase_delay_us; /*!< ESP: Módulo máximo del retardo. | ENG: Maximum magnitude of the delay. */
} CalibrationLimits;

/*! @brief ESP: Calcula CRC-32 (IEEE 802.3, reflejado, polinomio 0xEDB88320).
 *  @param data Bytes de entrada.
 *  @param length Cantidad de bytes.
 *  @return CRC-32 final; "123456789" produce 0xCBF43926.
 * ENG: Computes CRC-32 (IEEE 802.3, reflected, polynomial 0xEDB88320). "123456789" gives
 * 0xCBF43926.
 */
uint32_t calibration_record_crc32(const uint8_t *data, uint32_t length);

/*! @brief ESP: Serializa el registro con cabecera, versión y CRC-32.
 *  @param record Registro a serializar; sus valores deben ser finitos.
 *  @param buffer Destino de al menos CALIBRATION_RECORD_SIZE bytes.
 *  @param buffer_size Capacidad del destino en bytes.
 *  @return CALIBRATION_RECORD_OK o la causa del rechazo.
 * ENG: Serializes the record with header, version and CRC-32.
 * record: its values must be finite. buffer: at least CALIBRATION_RECORD_SIZE bytes. Returns
 * CALIBRATION_RECORD_OK or the cause of the rejection.
 */
CalibrationRecordStatus calibration_record_serialize(
    const CalibrationRecord *record, uint8_t *buffer, uint32_t buffer_size);

/*! @brief ESP: Valida magic, versión, tamaño, CRC y finitud, y decodifica.
 *  @param buffer Registro serializado.
 *  @param buffer_size Bytes disponibles en buffer.
 *  @param record Destino; sólo se escribe si el resultado es OK.
 *  @return CALIBRATION_RECORD_OK o la causa del rechazo.
 * ENG: Checks magic, version, size, CRC and finite values, and decodes.
 * record: written only if the result is OK. Returns CALIBRATION_RECORD_OK or the cause of the
 * rejection.
 */
CalibrationRecordStatus calibration_record_deserialize(
    const uint8_t *buffer, uint32_t buffer_size, CalibrationRecord *record);

/*! @brief ESP: Verifica máscaras y coeficientes contra límites de la aplicación.
 *
 *  Rechaza máscaras con bits fuera de lo definido, fase validada sin su
 *  tensión o sin el sensor instalado, y, en cada slot validado, ganancias
 *  fuera de sus ventanas, reposo implícito −offset/gain fuera de
 *  [minimum_rest_v, maximum_rest_v] y retardos mayores que el máximo.
 *  @param record Registro decodificado.
 *  @param limits Límites de plausibilidad del hardware vigente.
 *  @return CALIBRATION_RECORD_OK, CALIBRATION_RECORD_INVALID_ARGUMENT,
 *          CALIBRATION_RECORD_NON_FINITE u CALIBRATION_RECORD_OUT_OF_LIMITS.
 * ENG: Checks masks and coefficients against the application limits.
 * Rejects masks with undefined bits, phase validated without its voltage or without the installed
 * sensor and, in each validated slot, gains outside their windows, implicit rest level −offset/gain
 * outside [minimum_rest_v, maximum_rest_v] and delays above the maximum.
 */
CalibrationRecordStatus calibration_record_check_limits(
    const CalibrationRecord *record, const CalibrationLimits *limits);

#endif /* POWERMETER_CORE_INC_CALIBRATION_RECORD_H_ */
