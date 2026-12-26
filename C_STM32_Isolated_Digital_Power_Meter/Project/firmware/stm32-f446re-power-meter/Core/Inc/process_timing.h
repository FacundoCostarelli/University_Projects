/*! @file process_timing.h
 *  @brief ESP: Tiempo de process_adc_block en ciclos de CPU (issue #12).
 *
 *  main.c lee DWT->CYCCNT antes y después de cada bloque, dos lecturas de
 *  registro, y le pasa la diferencia a este módulo, que guarda el último, el
 *  mínimo y el máximo. Los bloques que cierran ventana van aparte: hacen las
 *  dos RFFT del THD, los fasores y P, S, Q1, N y D, y publican la medición,
 *  así que son los que fijan el peor caso. Se lee en la placa con el
 *  MSG_STATUS (ver PROTOCOL.md), que lleva también la frecuencia del núcleo
 *  para pasarlo a microsegundos.
 *
 *  No depende del HAL: se prueba en el host (tests/test_process_timing.c).
 * ENG: Time of process_adc_block in CPU cycles.
 * main.c reads DWT->CYCCNT before and after each block and passes the difference to this module,
 * which keeps the last, minimum and maximum. The blocks that close a window are counted apart: they
 * do the two RFFTs, the phasors and the powers, so they set the worst case. It is read with
 * MSG_STATUS (see PROTOCOL.md). It does not depend on the HAL (tests/test_process_timing.c).
 */
#ifndef POWERMETER_CORE_INC_PROCESS_TIMING_H_
#define POWERMETER_CORE_INC_PROCESS_TIMING_H_

#include <stdbool.h>
#include <stdint.h>

/*! ESP: Valor de `min` mientras no se registró ningún bloque.
 * ENG: Value of `min` while no block has been registered. */
#define PROCESS_TIMING_NO_SAMPLE 0xFFFFFFFFUL

/*! @brief ESP: Estadística de una clase de bloques, en ciclos.
 * ENG: Statistics of one class of blocks, in cycles. */
typedef struct
{
  uint32_t last;
  uint32_t min;
  uint32_t max;
  uint32_t count; /*!< ESP: satura en 2^32 − 1 | ENG: saturates at 2^32 − 1 */
} ProcessTimingStats;

/*! @brief ESP: Bloques intermedios y bloques que cierran ventana, por separado.
 * ENG: Intermediate blocks and window-closing blocks, separately. */
typedef struct
{
  ProcessTimingStats block;
  ProcessTimingStats window;
} ProcessTiming;

/*! @brief ESP: Deja las dos estadísticas vacías.
 *  @param timing Estadística a inicializar.
 * ENG: Clears both statistics.
 */
void process_timing_init(ProcessTiming *timing);

/*! @brief ESP: Registra el tiempo de un bloque.
 *  @param timing Estadística.
 *  @param cycles Ciclos de CPU que tomó process_adc_block.
 *  @param closes_window true si en ese bloque cerró una ventana.
 * ENG: Registers the time of a block.
 * cycles: CPU cycles taken by process_adc_block. closes_window: true if a window closed in that
 * block.
 */
void process_timing_record(ProcessTiming *timing, uint32_t cycles,
                           bool closes_window);

#endif /* POWERMETER_CORE_INC_PROCESS_TIMING_H_ */
