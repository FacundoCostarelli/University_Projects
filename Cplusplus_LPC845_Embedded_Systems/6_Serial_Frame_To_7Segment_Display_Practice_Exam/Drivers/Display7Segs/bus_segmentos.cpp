/*
 * segmentosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */

#include <bus_segmentos.h>

bus_segmentos::bus_segmentos( gpio_out * vec_segs )
{
	segs = vec_segs;
}

void bus_segmentos::setValor( uint8_t val)
{
	//Conversion de codigo de un display, proveniente de un vector, a codigo en segmentos binario en una sola variable tipo uint8_t
	//Extraigo de la tabla el dato que necesito
	uint8_t auxiliar = TablaConversion[val];

	//Conversion de codigo de un display en segmentos en binario hacia encendido o apagado de los segmentos individuales
	//Aplico operadores de bits

	//Opcion 1
	for(uint8_t i = 0; i < 7; i++)
	{
		segs[i].setValor( (auxiliar & 0x01) );
	    auxiliar >>= 1;
	}
	//Opcion 2
	//for(uint8_t i = 0; i < 7; i++)
	//	segs[i].setValor( (auxiliar>>i) & 1 );


}

