/**
 ******************************************************************************
 * @file    ad8232.h
 * @brief   ESP: Front-end analogico AD8232 y adquisicion de la senal (etapa ESCRUTAR).
 *
 * @details El modulo AD8232 amplifica (~1100 veces) y filtra la diferencia de
 *          potencial entre los electrodos RA y LA; el electrodo LL es la
 *          referencia activa (pierna derecha). Su salida analogica, centrada
 *          en Vs/2 = 1,65 V, entra al ADC1 del STM32.
 *
 *          Conexionado (placa Nucleo-F446RE):
 *          | Senal AD8232 | Pin MCU  | Funcion                                 |
 *          |--------------|----------|-----------------------------------------|
 *          | OUTPUT       | PC0 (A5) | ADC1 canal 10                           |
 *          | LO+          | PC10     | entrada, alto = electrodo LA suelto     |
 *          | LO-          | PC11     | entrada, alto = electrodo RA suelto     |
 *          | SDN (negado) | PC12     | salida, bajo = modulo apagado           |
 *
 *          Adquisicion sin intervencion de la CPU:
 *          @verbatim
 *          TIM3 (TRGO 2 kHz) --dispara--> ADC1 --pide--> DMA2 Stream0
 *              DMA circular de 400 muestras: interrumpe en la mitad y al final
 *              ISR -> xTaskNotifyFromISR(tarea DSP, mitad 1 o mitad 2)
 *          @endverbatim
 *          Mientras la CPU procesa una mitad, el DMA llena la otra.
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: AD8232 analog front end and signal acquisition (SCAN stage).
 * The module amplifies (~1100 times) and filters the voltage between electrodes RA and LA; LL is
 * the active reference (right leg). Its output, centred at Vs/2 = 1.65 V, goes to ADC1.
 * Wiring (Nucleo-F446RE): OUTPUT -> PC0 (ADC1 channel 10); LO+ -> PC10 (high = LA electrode off);
 * LO- -> PC11 (high = RA electrode off); SDN (active low) -> PC12 (low = module off).
 * Acquisition without the CPU: TIM3 triggers ADC1 at 2 kHz and DMA2 Stream0 fills a circular buffer
 * of 400 samples. It interrupts at the half and at the end, and the ISR notifies the DSP task.
 * While the CPU processes one half, the DMA fills the other.
 ******************************************************************************
 */
#ifndef AD8232_H
#define AD8232_H

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "ecg_config.h"

/** ESP: Salida del AD8232 en reposo (REFOUT = Vs/2 = 1,65 V) en counts.
 * ENG: AD8232 output at rest (REFOUT = Vs/2 = 1.65 V), in counts. */
#define AD8232_VREF_COUNTS   2048.0f

/** ESP: Promedio de 8 crudas <= a esto: salida pegada al riel de 0 V (~80 mV).
 * ENG: Average of 8 raw samples <= this: output stuck at the 0 V rail (~80 mV). */
#define AD8232_RAIL_LO        100u

/** ESP: Promedio de 8 crudas >= a esto: salida pegada al riel de 3,3 V.
 * ENG: Average of 8 raw samples >= this: output stuck at the 3.3 V rail. */
#define AD8232_RAIL_HI       3995u

/** ESP: Bit de notificacion: el DMA termino la primera mitad del buffer.
 * ENG: Notification bit: the DMA filled the first half of the buffer. */
#define AD8232_NOTIF_HALF1   0x01u

/** ESP: Bit de notificacion: el DMA termino la segunda mitad del buffer.
 * ENG: Notification bit: the DMA filled the second half of the buffer. */
#define AD8232_NOTIF_HALF2   0x02u

/**
 * @brief  ESP: Guarda los perifericos a usar y enciende el AD8232 (SDN en alto).
 * @param  hadc  ADC ya configurado por CubeMX (ADC1, canal 10, disparo TIM3).
 * @param  htim  Timer que dispara las conversiones (TIM3 a 2 kHz).
 * @note   No arranca la adquisicion: eso lo hace AD8232_Start() desde la
 *         tarea DSP, cuando ya existe la tarea a notificar.
 * ENG: Stores the peripherals to use and turns the AD8232 on (SDN high).
 * hadc: ADC already configured by CubeMX (ADC1, channel 10, TIM3 trigger). htim: timer that
 * triggers the conversions (TIM3 at 2 kHz).
 * Note: it does not start the acquisition; AD8232_Start() does it from the DSP task, once the task
 * to notify exists.
 */
void AD8232_Init(ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim);

/**
 * @brief  ESP: Arranca el DMA circular y el timer: comienza el muestreo.
 * @param  task  Tarea que recibe una notificacion por cada mitad del buffer.
 * ENG: Starts the circular DMA and the timer: sampling begins.
 * task: task notified for each half of the buffer.
 */
void AD8232_Start(TaskHandle_t task);

/**
 * @brief  ESP: Devuelve la mitad del buffer del DMA que ya esta completa.
 * @param  half  0 = primera mitad, 1 = segunda mitad.
 * @return Puntero a ECG_ADC_HALF_LEN muestras crudas de 12 bits.
 * ENG: Returns the half of the DMA buffer that is already complete.
 * half: 0 = first half, 1 = second half. Returns a pointer to ECG_ADC_HALF_LEN raw 12-bit samples.
 */
const uint16_t *AD8232_GetHalf(uint32_t half);

/**
 * @brief  ESP: Lee los comparadores de electrodo suelto del AD8232.
 * @return 1 si algun electrodo esta desconectado (LO+ o LO- en alto), 0 si no.
 * ENG: Reads the lead-off comparators of the AD8232.
 * Returns 1 if any electrode is disconnected (LO+ or LO- high), 0 if not.
 */
uint8_t AD8232_LeadsOff(void);

/**
 * @brief  ESP: Apaga o enciende el AD8232 con su pin SDN (activo en bajo).
 * @param  off  1 = apagado (consumo < 1 uA), 0 = funcionando.
 * ENG: Turns the AD8232 off or on with its SDN pin (active low).
 * off: 1 = off (consumption < 1 uA), 0 = running.
 */
void AD8232_SetShutdown(uint8_t off);

#endif /* AD8232_H */
