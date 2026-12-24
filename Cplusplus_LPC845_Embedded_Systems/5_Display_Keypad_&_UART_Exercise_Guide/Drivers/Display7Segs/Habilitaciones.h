/*
 * Habilitaciones.h
 *
 *  Created on: 23 ago. 2024
 *      Author: chor
 */

#ifndef DISPLAY7SEGS_HABILITACIONES_H_
#define DISPLAY7SEGS_HABILITACIONES_H_

#include <LPC845.h>
#include <gpio_out.h>

class Habilitaciones {

protected:
	gpio_out * habilitaciones;
	uint8_t cant_digitos;

public:
	Habilitaciones( gpio_out * h , uint8_t cantidad ):habilitaciones(h),cant_digitos(cantidad){}
	virtual void encenderSiguiente (uint8_t ) = 0;

};

#endif /* DISPLAY7SEGS_HABILITACIONES_H_ */
