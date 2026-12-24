/*
 * entradaFiltrada.cpp
 *
 *  Created on: 28 jun. 2023
 *      Author: chor
 */

#include <DigitalInput.h>


DigitalInput::DigitalInput(uint8_t port , uint8_t _pin , uint8_t actividad):gpio_in(port,_pin)
{
	//Empiezo con el buffer indicando que esta desactivada:
	buffer_key = (actividad^1);
	activa = actividad;
}

uint8_t DigitalInput::getKey()
{
	uint8_t retorno = buffer_key;
	//Pongo la variable en estado "desactivado":
	buffer_key = (activa ^ 1);
	return retorno;
}

void DigitalInput::callback()
{
	static uint8_t contador_rebotes = 0;
	static uint8_t tecla_anterior = buffer_key;

	uint8_t tecla_actual = getValor();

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
