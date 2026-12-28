/**
 ******************************************************************************
 * @file    ecg_logger.h
 * @brief   ESP: Registro del ECG en la tarjeta microSD en formato CSV (etapa ACTIVAR).
 *
 * @details Capas usadas para escribir en la tarjeta:
 *          @verbatim
 *          ecg_logger.c  (f_open / f_write / f_sync)
 *             -> FatFs (ff.c)            sistema de archivos FAT32
 *             -> user_diskio.c           lectura/escritura de sectores
 *             -> sd_spi.c                comandos de la SD en modo SPI
 *             -> HAL SPI1 (PA5/PA6/PA7) + CS en PB6
 *          @endverbatim
 *          Cada vez que se enciende la medicion se crea un archivo nuevo
 *          (ECG_0001.CSV, ECG_0002.CSV...) con una fila por muestra (250 por
 *          segundo). Al apagarla desde el teclado el archivo se cierra.
 *          @verbatim
 *          muestra,ecg,bpm,rr_ms,qrs_ms,r_mv,sqi,evento
 *          @endverbatim
 *          evento = 1 en la fila donde se marco un evento desde el menu.
 *          La tarea tiene la prioridad mas baja de la aplicacion: si la SD se
 *          demora escribiendo, nunca frena la adquisicion ni el dibujo.
 *
 * @note    La tarjeta debe estar en FAT32 (exFAT deshabilitado en ffconf.h).
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: ECG recording on the microSD card in CSV format (ACT stage).
 * Layers used to write to the card: ecg_logger.c (f_open / f_write / f_sync) -> FatFs (ff.c), FAT32
 * file system -> user_diskio.c, sector read/write -> sd_spi.c, SD commands in SPI mode -> HAL SPI1
 * (PA5/PA6/PA7) + CS on PB6.
 * Each time the measurement is turned on, a new file is created (ECG_0001.CSV, ECG_0002.CSV...)
 * with one row per sample (250 per second). Turning it off from the keypad closes the file.
 * Columns: muestra (sample), ecg, bpm, rr_ms, qrs_ms, r_mv, sqi, evento (event, 1 in the row where
 * an event was marked from the menu).
 * The task has the lowest priority of the application: a slow SD never stops the acquisition or the
 * drawing.
 * Note: the card must be FAT32 (exFAT is disabled in ffconf.h).
 ******************************************************************************
 */
#ifndef ECG_LOGGER_H
#define ECG_LOGGER_H

#include "ecg_config.h"

/**
 * @brief  ESP: Crea el StreamBuffer por el que llegan los bloques de la tarea DSP.
 * @note   Llamar entre osKernelInitialize() y osKernelStart().
 * ENG: Creates the StreamBuffer that receives the blocks from the DSP task.
 * Note: call it between osKernelInitialize() and osKernelStart().
 */
void ECG_Logger_CreateQueue(void);

/**
 * @brief  ESP: Crea la tarea de registro (prioridad ECG_LOG_TASK_PRIO).
 * @note   La tarea monta la tarjeta y reintenta cada 2 s si no esta.
 * ENG: Creates the logging task (priority ECG_LOG_TASK_PRIO).
 * Note: the task mounts the card and retries every 2 s if it is missing.
 */
void ECG_Logger_Start(void);

/**
 * @brief  ESP: Envia un bloque al registro sin bloquear (lo llama la tarea DSP).
 * @param  block  ECG_BLOCK_LEN muestras filtradas en counts.
 * @note   Si la cola esta llena (SD lenta) el bloque se descarta entero.
 * ENG: Sends a block to the logger without blocking (called by the DSP task).
 * block: ECG_BLOCK_LEN filtered samples in counts.
 * Note: if the queue is full (slow SD) the whole block is dropped.
 */
void ECG_Logger_Push(const int16_t *block);

/* ---- Variables de diagnostico (para Live Expressions)
        Diagnostic variables (for Live Expressions) ---- */
extern volatile uint8_t  sd_logging_ok;    /**< ESP: 1 = tarjeta montada y escribiendo. | ENG: 1 = card mounted and writing. */
extern volatile int      sd_fresult;       /**< ESP: Ultimo codigo FRESULT (0 = FR_OK). | ENG: Last FRESULT code (0 = FR_OK). */
extern volatile uint32_t sd_write_errors;  /**< ESP: Escrituras fallidas (debe ser 0). | ENG: Failed writes (it must be 0). */
extern volatile uint16_t sd_file_num;      /**< ESP: Numero nnnn del ECG_nnnn.CSV actual. | ENG: Number nnnn of the current ECG_nnnn.CSV. */
extern volatile uint32_t sd_rec_samples;   /**< ESP: Muestras grabadas en el archivo actual. | ENG: Samples recorded in the current file. */
extern volatile uint16_t sd_events;        /**< ESP: Eventos marcados en el archivo actual. | ENG: Events marked in the current file. */

#endif /* ECG_LOGGER_H */
