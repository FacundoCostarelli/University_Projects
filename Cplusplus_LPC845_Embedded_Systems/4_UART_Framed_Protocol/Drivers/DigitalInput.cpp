/*
 * entradaFiltrada.cpp
 *
 *  Created on: 28 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación de la entrada digital con antirrebote.
 * [ENG] Debounced digital input implementation. */

#include <DigitalInput.h>


DigitalInput::DigitalInput(uint8_t port , uint8_t _pin , uint8_t actividad):gpio_in(port,_pin)
{
	// [ESP] Empiezo con el buffer indicando que esta desactivada:
	// [ENG] Start with the buffer marked as inactive:
	buffer_key = (actividad^1);
	activa = actividad;
}

uint8_t DigitalInput::getInput()
{
	uint8_t retorno = buffer_key;
	// [ESP] Pongo la variable en estado "desactivado":
	// [ENG] Set the variable to the "inactive" state:
	buffer_key = (activa ^ 1);
	return retorno;
}

void DigitalInput::callback ()
{
	static uint8_t contador = 0;
	static uint8_t valor_anterior = (activa ^ 1);

	uint8_t valor_actual = getValor();

	if ( (valor_actual == valor_anterior) && (contador < cant_rebotes) )
	{
		contador++;
		if ( contador == cant_rebotes )
			buffer_key = valor_actual;
	}
	else if (valor_actual != valor_anterior)
		contador = 0;

	valor_anterior = valor_actual;
}
