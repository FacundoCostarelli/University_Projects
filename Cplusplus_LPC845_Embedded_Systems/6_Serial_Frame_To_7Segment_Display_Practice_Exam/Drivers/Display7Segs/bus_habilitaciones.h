/*
 * digitosDirecto.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */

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
	//Sin conocer previamente el valor del iterador digito_actual,
	//no puedo encender el siguiente display. El iterador va iterando, no es fijo
	void encenderSiguiente();

	/////////////Metodos agregados por mi durante la evaluación/////////////
	void encenderSiguiente(uint8_t digito_actual);
	void setValor(bool val);
};

#endif /* DIGITOSDIRECTO_H_ */
