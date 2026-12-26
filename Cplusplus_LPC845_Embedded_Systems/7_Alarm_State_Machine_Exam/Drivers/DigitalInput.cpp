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
	buffer_key = (actividad^1);// [ESP] otra forma es buffer_key = SUELTO; / [ENG] another way is buffer_key = SUELTO;
	activa = actividad;
	contador = 0;
	valor_ciclo_anterior = SUELTO;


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
	// [ESP] Leemos entrada digital / [ENG] Read the digital input
	uint8_t valor_ciclo_actual = getValor();

	// [ESP] Verificamos si el valor de la tecla en el ciclo de systick actual es igual al valor de la tecla del ciclo de systick anterior y
	//si se alcanzaron la cantidad de rebotes esperados antes de confirmar el valor efectivo de la tecla
	//Cada ciclo de systick se ejecuta cada 1 ms, lo mismo ocurre con el callback de cada periferico temporizado
	//En caso de verificarse se incrementa un contador de rebotes
	// [ENG] Check whether the key value in the current SysTick cycle equals the previous one and
	// whether the expected number of bounces was reached before confirming the key value.
	// The SysTick runs every 1 ms, and so does the callback of each timed peripheral.
	// When they match, a bounce counter is incremented
	if(valor_ciclo_actual == valor_ciclo_anterior && contador < cant_rebotes )
	{
		contador++;
		if(contador >= cant_rebotes)
		{
			contador = 0;
			buffer_key = valor_ciclo_anterior;// [ESP] Podría ser tambien buffer_key = valor_ciclo_actual / [ENG] It could also be buffer_key = valor_ciclo_actual
		}
	}
	else if(valor_ciclo_actual != valor_ciclo_anterior)
		contador = 0;

	valor_ciclo_anterior = valor_ciclo_actual;
}

// [ESP] Devuelve el nivel / [ENG] Return the level
bool DigitalInput::getEstado()
{
	return buffer_key;
}

// [ESP] Devuelve el flanco / [ENG] Return the edge
bool DigitalInput::getFlanco()
{
	uint8_t aux = buffer_key;
	buffer_key = SUELTO;
	return aux;
}
