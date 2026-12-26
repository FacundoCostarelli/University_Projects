/*
 * digitos4017.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Habilita los dígitos con un contador CD4017.
 * [ENG] Enables the digits with a CD4017 counter. */

#include "HabilitacionesCD4017.h"

void HabilitacionesCD4017::encenderSiguiente( uint8_t digito_actual )
{

	if ( digito_actual == 0 )
	{
		habilitaciones[1].setValor(1);
		habilitaciones[1].setValor(0);
	}
	else
	{
		habilitaciones[0].setValor(1);
		habilitaciones[0].setValor(0);
	}

}

