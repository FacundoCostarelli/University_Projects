/*
 * digitos4017.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Habilita los dígitos del display de a uno.
 * [ENG] Enables the display digits one at a time. */

#ifndef DIGITOS4017_H_
#define DIGITOS4017_H_

#include "gpio_out.h"
#include "LPC845.h"

class bus_habilitaciones{

	uint8_t digito_actual;
	uint8_t cantidad;
	gpio_out clk;
	gpio_out rst;

public:

	bus_habilitaciones( uint8_t cant_digitos, gpio_out &_clk , gpio_out &_rst);
	void encenderSiguiente();

};

#endif /* DIGITOS4017_H_ */
