/*
 * Segmentos.h
 *
 *  Created on: 23 ago. 2024
 *      Author: chor
 */

#ifndef DISPLAY7SEGS_SEGMENTOS_H_
#define DISPLAY7SEGS_SEGMENTOS_H_

#include <gpio_out.h>
#include <LPC845.h>

class Segmentos {
protected:
	gpio_out * segmentos;

public:
	Segmentos( gpio_out * s):segmentos(s){}
	virtual void setValor( uint8_t ) = 0;

};

#endif /* DISPLAY7SEGS_SEGMENTOS_H_ */
