/*! @file calibration_record.h
 *  @brief Formato versionado del registro persistente de calibración.
 *
 *  Define la serialización little-endian, independiente del empaquetado del
 *  compilador, de los coeficientes de calibración por rango de tensión y por
 *  sensor de corriente, el retardo de fase por toma y las máscaras de
 *  validado. El módulo no accede a Flash: el backend de almacenamiento no
 *  volátil queda pendiente (hallazgo F05, auditoría 2026-09-28). Es portable
 *  entre el host y el STM32.
 */
#ifndef POWERMETER_CORE_INC_CALIBRATION_RECORD_H_
#define POWERMETER_CORE_INC_CALIBRATION_RECORD_H_

#include "signal_tools.h"

#include <stdint.h>

/*! Identificador "PMCL" en little-endian. */
#define CALIBRATION_RECORD_MAGIC           0x4C434D50UL
/*! Versión vigente del formato serializado; la v1 nunca se persistió. */
#define CALIBRATION_RECORD_FORMAT_VERSION  2U
/*! Bytes de cabecera: magic (4), versión (2) y tamaño de carga útil (2). */
#define CALIBRATION_RECORD_HEADER_SIZE     8U
/*! Slots de tensión, uno por VoltageRangeId (0..5). */
#define CALIBRATION_VOLTAGE_RANGE_COUNT    6U
/*! Slots de corriente, uno por CurrentRangeId (0..4). */
#define CALIBRATION_CURRENT_RANGE_COUNT    5U
/*! Bytes de carga útil: 6 + 5 calibraciones, 6 retardos, referencia y
 *  cuatro uint32 (sensor y tres máscaras). */
#define CALIBRATION_RECORD_PAYLOAD_SIZE    132U
/*! Bytes del CRC-32 final. */
#define CALIBRATION_RECORD_CRC_SIZE        4U
/*! Tamaño total del registro serializado. */
#define CALIBRATION_RECORD_SIZE \
  (CALIBRATION_RECORD_HEADER_SIZE + CALIBRATION_RECORD_PAYLOAD_SIZE + \
   CALIBRATION_RECORD_CRC_SIZE)

/*! Índices de slot de tensión. Coinciden con VoltageRangeId; lo verifica
 *  calibration_table.c, para que este módulo no dependa de range_selector. */
#define CALIBRATION_VOLTAGE_SLOT_ADC_DIRECT 0U
#define CALIBRATION_VOLTAGE_SLOT_0V1        1U
#define CALIBRATION_VOLTAGE_SLOT_1V         2U
#define CALIBRATION_VOLTAGE_SLOT_10V        3U
#define CALIBRATION_VOLTAGE_SLOT_100V       4U
#define CALIBRATION_VOLTAGE_SLOT_220V       5U

/*! Bits de tensión que pueden validarse: 0,1, 1, 10, 100 y 220 V. */
#define CALIBRATION_VOLTAGE_MASK_DEFINED   0x3EUL
/*! Bits de corriente que pueden validarse: los cuatro sensores. */
#define CALIBRATION_CURRENT_MASK_DEFINED   0x1EUL
/*! Bits de fase que pueden validarse: sólo 100 V y 220 V. */
#define CALIBRATION_PHASE_MASK_DEFINED     0x30UL

/*! Ventanas de ganancia por slot; una con mínimo > máximo está vacía. */
#define CALIBRATION_GAIN_WINDOW_COUNT      2U
/*! Rango admitido de la referencia del ADC usada al calibrar, en V. */
#define CALIBRATION_REFERENCE_MIN_V        3.0f
#define CALIBRATION_REFERENCE_MAX_V        3.6f

/*! @brief Identificadores numéricos estables para perfiles de sensor de corriente. */
typedef enum
{
  CURRENT_RANGE_UNCONFIGURED = 0,
  CURRENT_RANGE_100A_1V     = 1, /*!< SCT013-100 (100 A / 1 V RMS) - Sensor físico vigente */
  CURRENT_RANGE_60A_1V      = 2, /*!< SCT013-060 (60 A / 1 V RMS) - Antecedente P0 */
  CURRENT_RANGE_50A_1V      = 3, /*!< SCT013-050 (50 A / 1 V RMS) */
  CURRENT_RANGE_30A_1V      = 4  /*!< SCT013-030 (30 A / 1 V RMS) */
} CurrentRangeId;

/*! @brief Resultado de las operaciones sobre el registro. */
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

/*! @brief Contenido lógico del registro de calibración v2.
 *
 *  Los coeficientes se aplican por muestra sobre la tensión del pin:
 *  x = gain · v_pin + offset (tensión en V/V y V; corriente en A/V y A).
 *  Un slot sin su bit de validado nunca se aplica, traiga lo que traiga.
 */
typedef struct
{
  Calibration voltage[CALIBRATION_VOLTAGE_RANGE_COUNT]; /*!< Por VoltageRangeId. */
  Calibration current[CALIBRATION_CURRENT_RANGE_COUNT]; /*!< Por CurrentRangeId. */
  float phase_delay_us[CALIBRATION_VOLTAGE_RANGE_COUNT]; /*!< Retardo de la
      corriente respecto de la tensión, por toma de tensión, en µs. */
  float reference_voltage;         /*!< Referencia ADC usada al calibrar, en V. */
  uint32_t current_range_id;       /*!< Sensor instalado (CurrentRangeId). */
  uint32_t voltage_validated_mask; /*!< Bit k: VoltageRangeId k validado. */
  uint32_t current_validated_mask; /*!< Bit k: CurrentRangeId k validado. */
  uint32_t phase_validated_mask;   /*!< Bit k: fase validada en la toma k. */
} CalibrationRecord;

/*! @brief Intervalo cerrado de ganancia admitida. */
typedef struct
{
  float minimum; /*!< Ganancia mínima. */
  float maximum; /*!< Ganancia máxima. */
} CalibrationGainWindow;

/*! @brief Límites de plausibilidad; los arma la aplicación según hardware. */
typedef struct
{
  CalibrationGainWindow voltage_gain[CALIBRATION_VOLTAGE_RANGE_COUNT]
                                    [CALIBRATION_GAIN_WINDOW_COUNT];
  CalibrationGainWindow current_gain[CALIBRATION_CURRENT_RANGE_COUNT]
                                    [CALIBRATION_GAIN_WINDOW_COUNT];
  float minimum_rest_v;             /*!< Reposo implícito mínimo, en V. */
  float maximum_rest_v;             /*!< Reposo implícito máximo, en V. */
  float maximum_abs_phase_delay_us; /*!< Módulo máximo del retardo. */
} CalibrationLimits;

/*! @brief Calcula CRC-32 (IEEE 802.3, reflejado, polinomio 0xEDB88320).
 *  @param data Bytes de entrada.
 *  @param length Cantidad de bytes.
 *  @return CRC-32 final; "123456789" produce 0xCBF43926.
 */
uint32_t calibration_record_crc32(const uint8_t *data, uint32_t length);

/*! @brief Serializa el registro con cabecera, versión y CRC-32.
 *  @param record Registro a serializar; sus valores deben ser finitos.
 *  @param buffer Destino de al menos CALIBRATION_RECORD_SIZE bytes.
 *  @param buffer_size Capacidad del destino en bytes.
 *  @return CALIBRATION_RECORD_OK o la causa del rechazo.
 */
CalibrationRecordStatus calibration_record_serialize(
    const CalibrationRecord *record, uint8_t *buffer, uint32_t buffer_size);

/*! @brief Valida magic, versión, tamaño, CRC y finitud, y decodifica.
 *  @param buffer Registro serializado.
 *  @param buffer_size Bytes disponibles en buffer.
 *  @param record Destino; sólo se escribe si el resultado es OK.
 *  @return CALIBRATION_RECORD_OK o la causa del rechazo.
 */
CalibrationRecordStatus calibration_record_deserialize(
    const uint8_t *buffer, uint32_t buffer_size, CalibrationRecord *record);

/*! @brief Verifica máscaras y coeficientes contra límites de la aplicación.
 *
 *  Rechaza máscaras con bits fuera de lo definido, fase validada sin su
 *  tensión o sin el sensor instalado, y, en cada slot validado, ganancias
 *  fuera de sus ventanas, reposo implícito −offset/gain fuera de
 *  [minimum_rest_v, maximum_rest_v] y retardos mayores que el máximo.
 *  @param record Registro decodificado.
 *  @param limits Límites de plausibilidad del hardware vigente.
 *  @return CALIBRATION_RECORD_OK, CALIBRATION_RECORD_INVALID_ARGUMENT,
 *          CALIBRATION_RECORD_NON_FINITE u CALIBRATION_RECORD_OUT_OF_LIMITS.
 */
CalibrationRecordStatus calibration_record_check_limits(
    const CalibrationRecord *record, const CalibrationLimits *limits);

#endif /* POWERMETER_CORE_INC_CALIBRATION_RECORD_H_ */
