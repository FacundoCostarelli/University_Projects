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
	// [ESP] Conversion de codigo de un display, proveniente de un vector, a codigo en segmentos binario en una sola variable tipo uint8_t
	//Extraigo de la tabla el dato que necesito
	// [ENG] Convert a display code from a vector into binary segments in a single uint8_t variable.
	// Take the required value from the table
	uint8_t auxiliar = TablaConversion[val];

	// [ESP] Conversion de codigo de un display en segmentos en binario hacia encendido o apagado de los segmentos individuales
	//Aplico operadores de bits
	// [ENG] Turn each segment on or off from the binary segment code,
	// using bitwise operators

	// [ESP] Opcion 1 / [ENG] Option 1
	for(uint8_t i = 0; i < 7; i++)
	{
		segs[i].setValor( (auxiliar & 0x01) );
	    auxiliar >>= 1;
	}
	// [ESP] Opcion 2 / [ENG] Option 2
	//for(uint8_t i = 0; i < 7; i++)
	//	segs[i].setValor( (auxiliar>>i) & 1 );


}

