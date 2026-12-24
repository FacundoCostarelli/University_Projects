/*
 * DigitalInput.cpp
 *
 *  Created on: 11 nov. 2024
 *      Author: Facun
 */

#include "DigitalInput.h"

Digital_Input::Digital_Input(uint8_t _puerto, uint8_t _pin) : gpio_in (_puerto,_pin)
{
	buffer_key = SUELTO;
	//Por cada entrada digital input objeto, deben tener contador y valor anterior, sin ser static
	contador = 0;
	valor_anterior = SUELTO;
	cant_rebotes = 5;
}
void Digital_Input::callback(void)
{
	//Leemos entrada digital
	uint8_t valor_actual = getValor();

	//Verificamos si el valor de la tecla actual es igual al valor de la tecla del ciclo de systick anterior
	//Cada ciclo de systick se ejecuta cada 1 ms, lo mismo el callback de cada periferico temporizado
	//Reset de contador
	if (valor_actual == valor_anterior && contador < cant_rebotes)
	{
		contador++;
		if(contador >= cant_rebotes)
			buffer_key = valor_anterior;
	}
	else if( valor_actual != valor_anterior)
	{
		contador = 0;
		buffer_key = SUELTO; //util para getFlanco(). Se limpia el buffer_key por si se detecta un estado intermedio
	}

	valor_anterior = valor_actual;

}
uint8_t Digital_Input::getEstado()//Devuelve el nivel y no el flanco
{
	return buffer_key;
}

uint8_t Digital_Input::getFlanco()//Devuelve el flanco y no el nivel
{
	uint8_t auxiliar = buffer_key;
	buffer_key = SUELTO;
	return auxiliar;
}



