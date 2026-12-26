/*
 * digitosDirecto.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Habilita los dígitos del display de a uno.
 * [ENG] Enables the display digits one at a time. */

#ifndef DIGITOSDIRECTO_H_
#define DIGITOSDIRECTO_H_

#include "gpio_out.h"
#include "LPC845.h"

class bus_habilitaciones {

	uint8_t digito_actual;
	uint8_t cantidad;

	gpio_out *habilitaciones;

public:

	bus_habilitaciones( uint8_t cant_digitos = 0, gpio_out * vec_habilitaciones = nullptr);
	// [ESP] Sin conocer previamente el valor del iterador digito_actual,
	//no puedo encender el siguiente display. El iterador va iterando, no es fijo
	// [ENG] The next display cannot be turned on without knowing digito_actual,
	// since the iterator changes and is not fixed
	void encenderSiguiente();

	///////////// [ESP] Metodos agregados por mi durante la evaluación / [ENG] Methods I added during the exam/////////////
	void encenderSiguiente(uint8_t digito_actual);
	void setValor(bool val);
};

#endif /* DIGITOSDIRECTO_H_ */
