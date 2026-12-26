/*
 * DigitalInput.cpp
 *
 *  Created on: 11 nov. 2024
 *      Author: Facun
 */
/* [ESP] Implementación de la entrada digital con antirrebote.
 * [ENG] Debounced digital input implementation. */

#include "DigitalInput.h"

Digital_Input::Digital_Input(uint8_t _puerto, uint8_t _pin) : gpio_in (_puerto,_pin)
{
	buffer_key = SUELTO;
	// [ESP] Por cada entrada digital input objeto, deben tener contador y valor anterior, sin ser static
	// [ENG] Each DigitalInput object must have its own counter and previous value, not static ones
	contador = 0;
	valor_anterior = SUELTO;
	cant_rebotes = 5;
}
void Digital_Input::callback(void)
{
	// [ESP] Leemos entrada digital / [ENG] Read the digital input
	uint8_t valor_actual = getValor();

	// [ESP] Verificamos si el valor de la tecla actual es igual al valor de la tecla del ciclo de systick anterior
	//Cada ciclo de systick se ejecuta cada 1 ms, lo mismo el callback de cada periferico temporizado
	//Reset de contador
	// [ENG] Check whether the current key value equals the one from the previous SysTick cycle.
	// The SysTick runs every 1 ms, and so does the callback of each timed peripheral.
	// Reset the counter
	if (valor_actual == valor_anterior && contador < cant_rebotes)
	{
		contador++;
		if(contador >= cant_rebotes)
			buffer_key = valor_anterior;
	}
	else if( valor_actual != valor_anterior)
	{
		contador = 0;
		buffer_key = SUELTO; // [ESP] util para getFlanco(). Se limpia el buffer_key por si se detecta un estado intermedio / [ENG] useful for getFlanco(). buffer_key is cleared in case an intermediate state is detected
	}

	valor_anterior = valor_actual;

}
uint8_t Digital_Input::getEstado()// [ESP] Devuelve el nivel y no el flanco / [ENG] Return the level, not the edge
{
	return buffer_key;
}

uint8_t Digital_Input::getFlanco()// [ESP] Devuelve el flanco y no el nivel / [ENG] Return the edge, not the level
{
	uint8_t auxiliar = buffer_key;
	buffer_key = SUELTO;
	return auxiliar;
}



