/**
 ******************************************************************************
 * @file    ecg_config.h
 * @brief   ESP: Parametros comunes del monitor de ECG.
 *
 * @details Unico lugar donde se definen los valores que comparten varios
 *          modulos: frecuencias de muestreo, tamano de bloque, calibracion,
 *          prioridades y pilas de las tareas de FreeRTOS y el mensaje que
 *          viaja de la tarea DSP a la tarea de pantalla.
 *
 *          No incluye la HAL a proposito: asi ecg_qrs.c se puede compilar
 *          y probar en una PC con el mismo codigo que corre en la placa.
 *
 *          Cadena de tiempos:
 *          @verbatim
 *          TIM3 (2 kHz) -> ADC1 -> DMA (400 muestras, doble buffer)
 *               cada 200 crudas (100 ms) -> 1 bloque de 25 muestras a 250 Hz
 *          @endverbatim
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: Common parameters of the ECG monitor.
 * Single place for the values shared by several modules: sampling rates, block size, calibration,
 * priorities and stacks of the FreeRTOS tasks, and the message from the DSP task to the display
 * task.
 * It does not include the HAL on purpose: ecg_qrs.c can be built and tested on a PC with the same
 * code that runs on the board.
 * Timing chain: TIM3 (2 kHz) -> ADC1 -> DMA (400 samples, double buffer); every 200 raw samples
 * (100 ms) -> 1 block of 25 samples at 250 Hz.
 ******************************************************************************
 */
#ifndef ECG_CONFIG_H
#define ECG_CONFIG_H

#include <stdint.h>

/* ========================================================================== */
/* ESP: Adquisicion y procesamiento | ENG: Acquisition and processing */
/* ========================================================================== */

/** ESP: Frecuencia de muestreo del ADC [Hz] (TIM3: 84 MHz / 8400 / 5).
 * ENG: ADC sampling rate [Hz] (TIM3: 84 MHz / 8400 / 5). */
#define ECG_ADC_FS_HZ        2000u

/** ESP: Factor de sobremuestreo: se promedian 8 muestras crudas por muestra util.
 * ENG: Oversampling factor: 8 raw samples are averaged for each useful one. */
#define ECG_OSR                 8u

/** ESP: Frecuencia de trabajo de todo el procesamiento [Hz] = 2000 / 8.
 * ENG: Working rate of the whole processing chain [Hz] = 2000 / 8. */
#define ECG_FS_HZ             250u

/** ESP: Muestras utiles por bloque de procesamiento (25 a 250 Hz = 100 ms).
 * ENG: Useful samples per processing block (25 at 250 Hz = 100 ms). */
#define ECG_BLOCK_LEN          25u

/** ESP: Muestras crudas en cada mitad del buffer del DMA (= 1 bloque).
 * ENG: Raw samples in each half of the DMA buffer (= 1 block). */
#define ECG_ADC_HALF_LEN     (ECG_BLOCK_LEN * ECG_OSR)

/** ESP: Largo total del buffer circular del DMA (doble buffer).
 * ENG: Total length of the circular DMA buffer (double buffer). */
#define ECG_ADC_BUF_LEN      (ECG_ADC_HALF_LEN * 2u)

/** ESP: Convierte milisegundos a muestras a ECG_FS_HZ (division entera).
 * ENG: Converts milliseconds to samples at ECG_FS_HZ (integer division). */
#define ECG_MS_TO_SAMPLES(ms) ((uint32_t)(ms) * ECG_FS_HZ / 1000u)

/**
 * @brief ESP: Calibracion de amplitud [counts por mV en la piel].
 *
 * Ganancia total del modulo AD8232 ~1100 y ADC de 12 bits sobre 3,3 V:
 * 1 mV -> 1,1 V -> 1,1 * 4096 / 3,3 = ~1365 counts.
 * Calibrar si el modulo usado tiene otra ganancia.
 * ENG: Amplitude calibration [counts per mV on the skin].
 * Total gain of the AD8232 module ~1100 and 12-bit ADC over 3.3 V: 1 mV -> 1.1 V -> 1.1 * 4096 /
 * 3.3 = ~1365 counts.
 * Calibrate it if the module has a different gain.
 */
#define ECG_COUNTS_PER_MV    1365.0f

/* ========================================================================== */
/* ESP: Tareas de FreeRTOS | ENG: FreeRTOS tasks */
/* ESP: (la tarea de pantalla es la defaultTask de CubeMX: osPriorityNormal = 24,
 * ENG: (the display task is the CubeMX defaultTask: osPriorityNormal = 24, */
/* ESP: pila de 1024 palabras; se configura en el .ioc)
 * ENG: 1024-word stack; it is configured in the .ioc) */
/* ========================================================================== */

/** ESP: Prioridad de la tarea DSP (40 = osPriorityHigh): la de tiempo real.
 * ENG: Priority of the DSP task (40 = osPriorityHigh): the real-time one. */
#define ECG_DSP_TASK_PRIO      40

/** ESP: Pila de la tarea DSP en palabras de 32 bits (512 = 2 KB).
 * ENG: Stack of the DSP task in 32-bit words (512 = 2 KB). */
#define ECG_DSP_TASK_STACK    512u

/** ESP: Prioridad de la tarea de registro en SD (16 = osPriorityBelowNormal).
 * ENG: Priority of the SD logging task (16 = osPriorityBelowNormal). */
#define ECG_LOG_TASK_PRIO      16

/** ESP: Pila de la tarea de registro en palabras (1024 = 4 KB: sprintf con float).
 * ENG: Stack of the logging task in words (1024 = 4 KB: sprintf with float). */
#define ECG_LOG_TASK_STACK   1024u

/** ESP: Prioridad de la tarea del teclado (32 = osPriorityAboveNormal): corre cada
    10 ms y dura microsegundos; asi la SD nunca atrasa la lectura de teclas.
    ENG: Priority of the keypad task (32 = osPriorityAboveNormal): it runs every 10 ms and takes
    microseconds, so the SD never delays the reading of the keys. */
#define ECG_KEYS_TASK_PRIO     32

/** ESP: Pila de la tarea del teclado en palabras (128 = 512 bytes).
 * ENG: Stack of the keypad task in words (128 = 512 bytes). */
#define ECG_KEYS_TASK_STACK   128u

/** ESP: Prioridad de la tarea USB (20): por debajo de la pantalla (24) y por
    encima del registro en SD (16). Si la PC no lee, solo espera.
    ENG: Priority of the USB task (20): below the display (24) and above the SD logging (16). If the
    PC does not read, it just waits. */
#define ECG_USB_TASK_PRIO      20

/** ESP: Pila de la tarea USB en palabras (384 = 1,5 KB; no usa printf).
 * ENG: Stack of the USB task in words (384 = 1.5 KB; it does not use printf). */
#define ECG_USB_TASK_STACK    384u

/* ========================================================================== */
/* ESP: Mensaje entre tareas | ENG: Message between tasks */
/* ========================================================================== */

/**
 * @brief ESP: Bloque de ECG filtrado que la tarea DSP envia a la de pantalla.
 *
 * Lleva el indice absoluto de su primera muestra: la pantalla puede ubicar
 * la onda R exacta dentro de su anillo y detectar bloques perdidos.
 * ENG: Block of filtered ECG that the DSP task sends to the display task.
 * It carries the absolute index of its first sample: the display can place the exact R wave in its
 * ring buffer and detect lost blocks.
 */
typedef struct
{
    uint32_t base;                 /**< ESP: Indice absoluto de s[0]. | ENG: Absolute index of s[0]. */
    int16_t  s[ECG_BLOCK_LEN];     /**< ESP: ECG filtrado en counts del ADC. | ENG: Filtered ECG in ADC counts. */
} ecg_msg_t;

#endif /* ECG_CONFIG_H */
