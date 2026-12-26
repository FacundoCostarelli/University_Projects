/*
 * segmentosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Envía el dígito en BCD a un decodificador 4511.
 * [ENG] Sends the digit in BCD to a 4511 decoder. */

#include "Segmentos4511.h"

void Segmentos4511::setValor( uint8_t val)
{
	for ( int i = 0 ; i < 4 ; i++ )
	{
		segmentos[i].setValor( val & 0x01 );
		val >>= 1;
	}
}

