/*
 * DR_Init.h
 *
 *  Created on: 8 ago. 2021
 *      Author: chor
 */
/* [ESP] Declaraciones para inicializar el reloj y la placa.
 * [ENG] Declarations to initialize the clock and the board. */

#ifndef DR_INIT_H_
#define DR_INIT_H_

// [ESP] Registros de control del FRO y del CLK / [ENG] FRO and CLK control registers

// [ESP] Direccion de la funcion de ROM para setear la frecuencia del oscilador:
// [ENG] Address of the ROM function that sets the oscillator frequency:
#define FRO_SET_FRECUENCY_FUNC (void (*)(int))(0x0F0026F5U)

void Inicializar (void);

#if defined (__cplusplus)
extern "C" {

void SysTick_Handler (void);
}
#endif


#endif /* DR_INIT_H_ */
