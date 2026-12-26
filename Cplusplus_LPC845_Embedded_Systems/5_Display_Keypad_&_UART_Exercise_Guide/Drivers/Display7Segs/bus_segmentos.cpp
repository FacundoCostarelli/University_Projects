/*
 * segmentosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación de la carga de los segmentos.
 * [ENG] Segment output implementation. */

#include <bus_segmentos.h>

bus_segmentos::bus_segmentos( gpio_out * vec_segs )
{
	segs = vec_segs;
}

void bus_segmentos::setValor( uint8_t val)
{
	for ( int i = 0 ; i < 4 ; i++ )
	{
		segs[i].setValor( val & 0x01 );
		val >>= 1;
	}
}

