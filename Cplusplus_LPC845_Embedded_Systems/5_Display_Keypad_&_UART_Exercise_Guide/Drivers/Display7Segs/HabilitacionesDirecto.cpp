/*
 * digitosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */

#include "HabilitacionesDirecto.h"

void HabilitacionesDirecto::encenderSiguiente( uint8_t digito_actual )
{
	habilitaciones[digito_actual].setValor(1);
	digito_actual++;
	digito_actual %= cant_digitos;
	habilitaciones[digito_actual].setValor(0);
}

