/*
 * digitosDirecto.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */

#ifndef DIGITOSDIRECTO_H_
#define DIGITOSDIRECTO_H_

#include <Habilitaciones.h>
#include "gpio_out.h"
#include "LPC845.h"

class HabilitacionesDirecto:public Habilitaciones {

public:

	HabilitacionesDirecto( gpio_out * h , uint8_t cant):Habilitaciones(h,cant){}
	void encenderSiguiente(uint8_t );
};

#endif /* DIGITOSDIRECTO_H_ */
