/*! @file process_timing.h
 *  @brief Tiempo de process_adc_block en ciclos de CPU (issue #12).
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
 */
#ifndef POWERMETER_CORE_INC_PROCESS_TIMING_H_
#define POWERMETER_CORE_INC_PROCESS_TIMING_H_

#include <stdbool.h>
#include <stdint.h>

/*! Valor de `min` mientras no se registró ningún bloque. */
#define PROCESS_TIMING_NO_SAMPLE 0xFFFFFFFFUL

/*! @brief Estadística de una clase de bloques, en ciclos. */
typedef struct
{
  uint32_t last;
  uint32_t min;
  uint32_t max;
  uint32_t count; /*!< satura en 2^32 − 1 */
} ProcessTimingStats;

/*! @brief Bloques intermedios y bloques que cierran ventana, por separado. */
typedef struct
{
  ProcessTimingStats block;
  ProcessTimingStats window;
} ProcessTiming;

/*! @brief Deja las dos estadísticas vacías.
 *  @param timing Estadística a inicializar.
 */
void process_timing_init(ProcessTiming *timing);

/*! @brief Registra el tiempo de un bloque.
 *  @param timing Estadística.
 *  @param cycles Ciclos de CPU que tomó process_adc_block.
 *  @param closes_window true si en ese bloque cerró una ventana.
 */
void process_timing_record(ProcessTiming *timing, uint32_t cycles,
                           bool closes_window);

#endif /* POWERMETER_CORE_INC_PROCESS_TIMING_H_ */
