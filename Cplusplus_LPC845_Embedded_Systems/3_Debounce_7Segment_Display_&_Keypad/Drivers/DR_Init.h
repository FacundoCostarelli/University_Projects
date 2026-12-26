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

#include <LPC845.h>
#include <gpio_in.h>
#include <gpio_out.h>
#include <PinInt.h>
#include <Timer.h>
#include <Systick.h>
#include <PerifericoTemporizado.h>

// [ESP] Registros de control del FRO y del CLK / [ENG] FRO and CLK control registers

// [ESP] Direccion de la funcion de ROM para setear la frecuencia del oscilador:
// [ENG] Address of the ROM function that sets the oscillator frequency:
#define FRO_SET_FRECUENCY_FUNC (void (*)(int))(0x0F0026F5U)

void InicializarPLL (void);
void InicializarHW (void);
void recorridoPTs (void);

// [ESP] Declaro los siguientes punteros a objetos globales como externos,
//para poder usarlos en la aplicación:
// [ENG] Declare these pointers to global objects as extern,
// so the application can use them:
extern gpio_out *ledR;
extern gpio_out *ledG;
extern gpio_out *ledB;

extern gpio_in *swUsr;
extern gpio_in *swIsp;

#define PRESIONADA	0
#define SUELTA		1

#define	LED_ON		0
#define	LED_OFF		1


#endif /* DR_INIT_H_ */
