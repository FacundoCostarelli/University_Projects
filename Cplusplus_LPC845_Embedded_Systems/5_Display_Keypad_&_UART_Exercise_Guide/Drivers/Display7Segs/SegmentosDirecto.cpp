/*
 * segmentosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Convierte el dígito y maneja los 7 segmentos con un pin cada uno.
 * [ENG] Converts the digit and drives the 7 segments with one pin each. */

#include "SegmentosDirecto.h"

void SegmentosDirecto::setValor( uint8_t val)
{
	uint8_t auxiliar = TablaConversion[ val ];

	for ( int i = 0 ; i < 7 ; i++ )
	{
		segmentos[i].setValor( auxiliar & 0x01 );
		auxiliar >>= 1;
	}
}
