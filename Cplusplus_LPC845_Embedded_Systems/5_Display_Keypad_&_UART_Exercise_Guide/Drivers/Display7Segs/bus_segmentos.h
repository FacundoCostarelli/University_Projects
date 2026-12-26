/*
 * segmentosDirecto.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Carga los segmentos de un dígito del display.
 * [ENG] Sets the segments of a display digit. */

#ifndef SEGMENTOS_H_
#define SEGMENTOS_H_

#include "LPC845.h"
#include "gpio_out.h"

class bus_segmentos{

private:

	gpio_out * segs;

public:

	bus_segmentos ( gpio_out * vec_segs = nullptr );
	void setValor( uint8_t val);

};

#endif /* SEGMENTOS_H_ */
