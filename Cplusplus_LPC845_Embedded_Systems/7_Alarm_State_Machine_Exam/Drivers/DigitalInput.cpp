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
	buffer_key = (actividad^1);//otra forma es buffer_key = SUELTO;
	activa = actividad;
	contador = 0;
	valor_ciclo_anterior = SUELTO;


}

uint8_t DigitalInput::getInput()
{
	uint8_t retorno = buffer_key;
	//Pongo la variable en estado "desactivado":
	buffer_key = (activa ^ 1);
	return retorno;
}

void DigitalInput::callback ()
{
	//Leemos entrada digital
	uint8_t valor_ciclo_actual = getValor();

	//Verificamos si el valor de la tecla en el ciclo de systick actual es igual al valor de la tecla del ciclo de systick anterior y
	//si se alcanzaron la cantidad de rebotes esperados antes de confirmar el valor efectivo de la tecla
	//Cada ciclo de systick se ejecuta cada 1 ms, lo mismo ocurre con el callback de cada periferico temporizado
	//En caso de verificarse se incrementa un contador de rebotes
	if(valor_ciclo_actual == valor_ciclo_anterior && contador < cant_rebotes )
	{
		contador++;
		if(contador >= cant_rebotes)
		{
			contador = 0;
			buffer_key = valor_ciclo_anterior;//Podría ser tambien buffer_key = valor_ciclo_actual
		}
	}
	else if(valor_ciclo_actual != valor_ciclo_anterior)
		contador = 0;

	valor_ciclo_anterior = valor_ciclo_actual;
}

//Devuelve el nivel
bool DigitalInput::getEstado()
{
	return buffer_key;
}

//Devuelve el flanco
bool DigitalInput::getFlanco()
{
	uint8_t aux = buffer_key;
	buffer_key = SUELTO;
	return aux;
}
