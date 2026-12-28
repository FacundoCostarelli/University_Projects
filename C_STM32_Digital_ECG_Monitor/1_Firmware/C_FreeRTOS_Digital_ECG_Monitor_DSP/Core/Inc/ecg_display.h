/**
 ******************************************************************************
 * @file    ecg_display.h
 * @brief   ESP: Interfaz de usuario en la pantalla TFT ILI9341 (etapa ACTIVAR).
 *
 * @details Pantalla vertical de 240 x 320 dividida en dos:
 *          @verbatim
 *          y = 0..155    PANEL: FC, RR, QRS, R, VAR con su valor en vivo,
 *                        la referencia normal y el estado (NORMAL/ALTO/BAJO)
 *          y = 160..319  GRAFICO: un latido completo sobre grilla de papel
 *          @endverbatim
 *          Modo "latido": cada 1 s se dibuja el ultimo latido VALIDO con la
 *          onda R siempre en la misma columna (x = 96): el trazo queda quieto
 *          y centrado. Sin latidos validos durante 3 s se muestra la senal
 *          libre (ultimos 0,96 s) con la ganancia congelada.
 *
 *          Recibe los datos de la tarea DSP por un StreamBuffer de FreeRTOS.
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: User interface on the ILI9341 TFT screen (ACT stage).
 * Vertical 240 x 320 screen in two parts: y = 0..155 PANEL with FC (heart rate), RR, QRS, R and
 * VAR, each with its live value, normal reference and state (NORMAL/ALTO/BAJO = normal/high/low); y
 * = 160..319 GRAPH with one full beat on ECG paper.
 * "Beat" mode: every 1 s it draws the last VALID beat with the R wave always in the same column (x
 * = 96), so the trace stays still and centred. With no valid beat for 3 s it shows the free-running
 * signal (last 0.96 s) with the gain frozen.
 * The data come from the DSP task through a FreeRTOS StreamBuffer.
 ******************************************************************************
 */
#ifndef ECG_DISPLAY_H
#define ECG_DISPLAY_H

#include "ecg_config.h"

/**
 * @brief  ESP: Inicializa el ILI9341 y dibuja la parte fija del panel.
 * @note   Llamar ANTES de osKernelInitialize(): usa HAL_Delay(), y una vez
 *         que se llama a cualquier funcion de FreeRTOS las interrupciones
 *         quedan enmascaradas hasta que arranca el planificador.
 * ENG: Initializes the ILI9341 and draws the fixed part of the panel.
 * Note: call it BEFORE osKernelInitialize(). It uses HAL_Delay(), and after any FreeRTOS call the
 * interrupts stay masked until the scheduler starts.
 */
void ECG_Display_Init(void);

/**
 * @brief  ESP: Crea el StreamBuffer por el que llegan los bloques de la tarea DSP.
 * @note   Llamar entre osKernelInitialize() y osKernelStart().
 * ENG: Creates the StreamBuffer that receives the blocks from the DSP task.
 * Note: call it between osKernelInitialize() and osKernelStart().
 */
void ECG_Display_CreateQueue(void);

/**
 * @brief  ESP: Envia un bloque a la pantalla sin bloquear (lo llama la tarea DSP).
 * @param  msg  Bloque con su indice absoluto.
 * @note   Envio ATOMICO: si no entra el mensaje completo se descarta entero.
 *         Un envio parcial dejaba al receptor desfasado.
 * ENG: Sends a block to the display without blocking (called by the DSP task).
 * msg: block with its absolute index.
 * Note: the send is ATOMIC. If the whole message does not fit, it is dropped; a partial send left
 * the receiver out of step.
 */
void ECG_Display_Push(const ecg_msg_t *msg);

/**
 * @brief  ESP: Cuerpo de la tarea de pantalla (no retorna).
 * @param  argument  No usado.
 * @note   Se llama desde StartDefaultTask() (tarea creada por CubeMX).
 * ENG: Body of the display task (it does not return).
 * argument: not used.
 * Note: called from StartDefaultTask() (task created by CubeMX).
 */
void ECG_Display_Task(void *argument);

/** ESP: Bloques que la pantalla no alcanzo a leer (debe quedar en 0).
 * ENG: Blocks that the display could not read in time (it must stay at 0). */
extern volatile uint32_t disp_gap_count;

#endif /* ECG_DISPLAY_H */
