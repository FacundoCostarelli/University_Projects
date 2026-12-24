/*
 * DR_Init.h
 *
 *  Created on: 8 ago. 2021
 *      Author: chor
 */

#ifndef DR_INIT_H_
#define DR_INIT_H_

#include "../Drivers/DigitalInput.h"
#include "../Drivers/gpio/gpio_in.h"
#include "../Drivers/gpio/gpio_out.h"
#include "../Drivers/LPC845.h"
#include "../Drivers/PerifericoTemporizado.h"
#include "../Drivers/PinInt.h"
#include "../Drivers/Systick.h"
#include "../Drivers/Timer.h"
#include <serialCom.h>

//Registros de control del FRO y del CLK

//Direccion de la funcion de ROM para setear la frecuencia del oscilador:
#define FRO_SET_FRECUENCY_FUNC (void (*)(int))(0x0F0026F5U)

void InicializarPLL (void);
void InicializarHW (void);
void recorridoPTs (void);

//Declaro los siguientes punteros a objetos globales como externos,
//para poder usarlos en la aplicación:

//#define PRESIONADO	0  ----> SE USA PARA PININT, no para digitalinput
//#define SUELTO		1  ----> SE USA PARA PININT, no para digitalinput

#define	LED_ON		0
#define	LED_OFF		1


#endif /* DR_INIT_H_ */
