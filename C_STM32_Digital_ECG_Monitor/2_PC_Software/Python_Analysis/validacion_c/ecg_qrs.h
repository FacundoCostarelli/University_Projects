/**
 ******************************************************************************
 * @file    ecg_qrs.h
 * @brief   ESP: Detector de complejos QRS e indice de calidad de senal (SQI).
 *
 * @details Recibe, muestra a muestra y a 250 Hz, dos senales:
 *          - pDet: ECG filtrado pasa-banda 5-15 Hz (para detectar).
 *          - pEcg: ECG filtrado de pantalla (para medir la R, el ancho del
 *            QRS y armar la plantilla de calidad).
 *          y publica la frecuencia cardiaca y los parametros del latido SOLO
 *          si la senal es confiable (ecg_sqi_ok = 1).
 *
 *          Uso desde la tarea DSP (una vez por bloque):
 *          @code
 *          ECG_QRS_Process(senal_5_15Hz, ecg_filtrado, 25, indice_abs, adc_saturado);
 *          if (ecg_sqi_ok) { mostrar(ecg_bpm); }
 *          @endcode
 *          Con electrodo suelto: ECG_QRS_Reset().
 *
 *          No depende de la HAL: se compila igual en la PC para validarlo con
 *          registros reales (ver el informe, seccion de validacion).
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: QRS complex detector and signal quality index (SQI).
 * It receives two signals sample by sample at 250 Hz: pDet, 5-15 Hz band-pass ECG (for detection),
 * and pEcg, display ECG (to measure R, the QRS width and build the quality template). It publishes
 * the heart rate and the beat parameters ONLY if the signal is reliable (ecg_sqi_ok = 1).
 * Use from the DSP task, once per block: ECG_QRS_Process(...); if (ecg_sqi_ok), show ecg_bpm. With
 * an electrode off: ECG_QRS_Reset().
 * It does not depend on the HAL: it builds unchanged on a PC to validate it with real recordings
 * (see the validation section of the report).
 ******************************************************************************
 */
#ifndef ECG_QRS_H
#define ECG_QRS_H

#include <stdint.h>
#include "ecg_config.h"

/**
 * @brief  ESP: Vuelve el detector al estado inicial (2 s de aprendizaje).
 * ENG: Returns the detector to its initial state (2 s of learning).
 */
void ECG_QRS_Reset(void);

/**
 * @brief  ESP: Procesa un bloque de muestras.
 * @param  pDet      Senal de deteccion (pasa-banda 5-15 Hz), n muestras.
 * @param  pEcg      ECG filtrado de pantalla en counts, n muestras.
 * @param  n         Cantidad de muestras del bloque.
 * @param  abs_base  Indice absoluto de pDet[0] / pEcg[0].
 * @param  adc_sat   1 si el ADC estuvo en el riel en este bloque.
 * ENG: Processes one block of samples.
 * pDet: detection signal (5-15 Hz band-pass), n samples. pEcg: filtered display ECG in counts, n
 * samples. n: samples in the block. abs_base: absolute index of pDet[0] / pEcg[0]. adc_sat: 1 if
 * the ADC was at a rail in this block.
 */
void ECG_QRS_Process(const float *pDet, const float *pEcg, uint16_t n,
                     uint32_t abs_base, uint8_t adc_sat);

/* ---- Resultados (validos solo con ecg_sqi_ok = 1)
        Results (valid only with ecg_sqi_ok = 1) ---- */
extern volatile uint16_t ecg_bpm;          /**< ESP: Frecuencia cardiaca [lpm]; 0 = sin dato. | ENG: Heart rate [bpm]; 0 = no data. */
extern volatile uint16_t ecg_rr_ms;        /**< ESP: Intervalo R-R (mediana) [ms]. | ENG: R-R interval (median) [ms]. */
extern volatile uint16_t ecg_qrs_ms;       /**< ESP: Duracion del QRS [ms]. | ENG: QRS duration [ms]. */
extern volatile uint8_t  ecg_regular;      /**< ESP: 1 = ritmo regular (VAR < 20 %). | ENG: 1 = regular rhythm (VAR < 20 %). */
extern volatile float    ecg_r_mv;         /**< ESP: Amplitud de la onda R [mV]. | ENG: R-wave amplitude [mV]. */
extern volatile uint8_t  ecg_rr_var_pct;   /**< ESP: Variabilidad R-R: (max - min) / media [%]. | ENG: R-R variability: (max - min) / mean [%]. */
extern volatile uint8_t  ecg_sqi_ok;       /**< ESP: 1 = senal limpia, datos confiables. | ENG: 1 = clean signal, reliable data. */
extern volatile uint8_t  ecg_sqi_cc;       /**< ESP: Correlacion media con la plantilla x100. | ENG: Mean correlation with the template x100. */
extern volatile uint32_t ecg_beat_count;   /**< ESP: Latidos aceptados desde el arranque. | ENG: Accepted beats since start-up. */

/** ESP: Posicion absoluta de la R del ultimo latido VALIDO (para la pantalla).
 * ENG: Absolute position of the R of the last VALID beat (for the display). */
extern volatile uint32_t ecg_beat_r_abs;
/** ESP: Contador que cambia con cada latido valido nuevo (se escribe despues de la posicion).
 * ENG: Counter that changes with each new valid beat (written after the position). */
extern volatile uint32_t ecg_beat_seq;

#endif /* ECG_QRS_H */
