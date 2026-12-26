/*
 * Teclado.cpp
 *
 *  Created on: 27 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación del barrido y antirrebote del teclado matricial.
 * [ENG] Matrix keypad scan and debounce implementation. */

#include "Teclado.h"

Teclado::Teclado ( gpio_in * f , uint8_t n_filas , gpio_out * c , uint8_t n_cols )
{
	filas = f;
	cant_filas = n_filas;

	columnas = c;
	cant_columnas = n_cols;

	buffer_key = NO_KEY;
}

uint8_t Teclado::getKey()
{
	uint8_t retorno = buffer_key;
	// [ESP] Pongo la variable en estado "desactivado":
	// [ENG] Set the variable to the "inactive" state:
	buffer_key = NO_KEY;
	return retorno;

}

uint8_t Teclado::tecladoHw()
{
	uint8_t retorno = NO_KEY;

	for(int i=0; i<cant_columnas; i++)
		columnas[i].setValor(1);

	for(int i=0; i<cant_columnas; i++)
	{
		columnas[i].setValor(0);

		for(int j=0; j<cant_filas; j++)
		{
			if(filas[j].getValor() == 0)
			{
				retorno = j + (i*cant_filas);
				break;
			}
		}
		columnas[i].setValor(1);
	}

	return retorno;
}

void Teclado::callback( void )
{
	static uint8_t contador_rebotes = 0;
	static uint8_t tecla_anterior = buffer_key;

	uint8_t tecla_actual = tecladoHw();

	if((tecla_actual == tecla_anterior) && (contador_rebotes < cant_rebotes))
	{
		contador_rebotes++;
		if(contador_rebotes == cant_rebotes)
		{
			buffer_key = tecla_actual;
		}
	}
	else if(tecla_actual != tecla_anterior)
		contador_rebotes = 0;

	tecla_anterior = tecla_actual;
}

