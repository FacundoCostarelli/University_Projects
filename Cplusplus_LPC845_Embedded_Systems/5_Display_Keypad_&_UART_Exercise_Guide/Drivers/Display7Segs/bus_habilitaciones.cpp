/*
 * digitos4017.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación del encendido de cada dígito.
 * [ENG] Digit enable implementation. */

#include <bus_habilitaciones.h>

bus_habilitaciones::bus_habilitaciones( uint8_t cant_digitos , gpio_out &_clk , gpio_out &_rst)
{
	clk = _clk;
	rst = _rst;
	cantidad = cant_digitos;
	digito_actual = 0;
}

void bus_habilitaciones::encenderSiguiente()
{

	if ( digito_actual == cantidad )
		digito_actual = 0;

	if ( digito_actual == 0 )
	{
		rst.setValor(1);
		rst.setValor(0);
	}
	else
	{
		clk.setValor(1);
		clk.setValor(0);
	}
	digito_actual++;
}

