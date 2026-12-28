/**
 ******************************************************************************
 * @file    ecg_dsp.h
 * @brief   ESP: Procesamiento digital del ECG en tiempo real (etapa PROCESAR).
 *
 * @details La tarea DSP despierta cada 100 ms (notificacion del DMA) y
 *          procesa un bloque:
 *          @verbatim
 *          200 crudas (2 kHz)
 *            -> decimacion x8 por promedio ........ 25 muestras a 250 Hz
 *            -> pasa-altos Butterworth 0,5 Hz ..... quita la deriva de linea de base
 *            -> pasa-bajos FIR 83 coef. (43 Hz) ... quita 50 Hz y ruido muscular
 *                 |-> ECG "de pantalla" -> pantalla, SD y UART
 *                 |-> pasa-banda 5-15 Hz -> detector de QRS + SQI (ecg_qrs.c)
 *          @endverbatim
 *          Todos los filtros son de CMSIS-DSP en punto flotante (el
 *          Cortex-M4F tiene FPU de simple precision).
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: Real-time digital processing of the ECG (PROCESS stage).
 * The DSP task wakes up every 100 ms (DMA notification) and processes one block: 200 raw samples (2
 * kHz) -> decimation by 8 with averaging (25 samples at 250 Hz) -> 0.5 Hz Butterworth high-pass
 * (removes baseline wander) -> 83-tap FIR low-pass at 43 Hz (removes 50 Hz and muscle noise).
 * The result goes to the display, SD and UART, and also through a 5-15 Hz band-pass to the QRS
 * detector + SQI (ecg_qrs.c).
 * All the filters are floating-point CMSIS-DSP (the Cortex-M4F has a single-precision FPU).
 ******************************************************************************
 */
#ifndef ECG_DSP_H
#define ECG_DSP_H

#include "main.h"
#include "ecg_config.h"

/**
 * @brief  ESP: Crea la tarea DSP (prioridad ECG_DSP_TASK_PRIO).
 * @param  huart_plot  UART por donde se envia el ECG filtrado como texto
 *                     (una muestra por linea) para el Serial Plotter.
 *                     NULL = no enviar.
 * @note   Llamar antes de osKernelStart(). La tarea arranca la adquisicion.
 * ENG: Creates the DSP task (priority ECG_DSP_TASK_PRIO).
 * huart_plot: UART that sends the filtered ECG as text (one sample per line) to the Serial Plotter.
 * NULL = do not send.
 * Note: call it before osKernelStart(). The task starts the acquisition.
 */
void ECG_DSP_Start(UART_HandleTypeDef *huart_plot);

/* ---- Variables de diagnostico (para Live Expressions)
        Diagnostic variables (for Live Expressions) ---- */

/** ESP: Indice absoluto de la primera muestra del proximo bloque (250 por segundo).
 * ENG: Absolute index of the first sample of the next block (250 per second). */
extern volatile uint32_t ecg_abs_base;

/** ESP: 1 = algun electrodo desconectado (comparadores LO+ / LO- del AD8232).
 * ENG: 1 = some electrode is disconnected (AD8232 LO+ / LO- comparators). */
extern volatile uint8_t  ecg_lead_status;

/** ESP: 1 = el ADC estuvo pegado al riel durante el ultimo bloque (saturacion).
 * ENG: 1 = the ADC was stuck at a rail during the last block (saturation). */
extern volatile uint8_t  ecg_adc_sat;

/** ESP: Veces que la tarea DSP no llego a tiempo (debe quedar en 0).
 * ENG: Times the DSP task was late (it must stay at 0). */
extern volatile uint32_t dsp_overrun_count;

/** ESP: Ciclos de CPU del ultimo bloque y el maximo (presupuesto: 8,4 M = 100 ms).
 * ENG: CPU cycles of the last block and the maximum (budget: 8.4 M = 100 ms). */
extern volatile uint32_t dsp_cycles_last;
extern volatile uint32_t dsp_cycles_max;

#endif /* ECG_DSP_H */
