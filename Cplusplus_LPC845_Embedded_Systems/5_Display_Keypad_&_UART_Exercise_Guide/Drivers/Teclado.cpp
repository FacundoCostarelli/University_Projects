/*
 * Teclado.cpp
 *
 *  Created on: 27 jun. 2023
 *      Author: chor
 */

#include "Teclado.h"

//uint8_t tecla_anterior = Teclado::NO_KEY;
//uint8_t contador = 0;


Teclado::Teclado ( gpio_in * f , uint8_t n_filas , gpio_out * c , uint8_t n_cols )
{
	//Cargo los valores en los atributos de la clase:
	filas = f;
	columnas = c;
	cant_filas = n_filas;
	cant_columnas = n_cols;

	buffer_key = NO_KEY;
}

uint8_t Teclado::getKey()
{
	uint8_t retorno = buffer_key;
	buffer_key = NO_KEY;
	return retorno;
}

uint8_t Teclado::tecladoHw()
{
	uint8_t retorno = NO_KEY;

	//Desactivo TODAS las columnas:
	for(int i=0; i<cant_columnas; i++)
		columnas[i].setValor(1);

	for(int i=0; i<cant_columnas; i++)
	{
		//Activo la columna i-esima:
		columnas[i].setValor(0);

		//Me fijo si alguna de las filas se encuentra activada:
		for(int j=0; j<cant_filas; j++)
		{
			//Si encontre una fila activada, le asigno un valor de retorno:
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
	static uint8_t tecla_anterior = NO_KEY;
	static uint8_t contador = 0;

	uint8_t nueva_tecla = tecladoHw();

	if ( (nueva_tecla == tecla_anterior) && (contador < cant_rebotes))
	{
		contador++;
		if ( contador == cant_rebotes )
			buffer_key = nueva_tecla;
	}
	else if ( nueva_tecla != tecla_anterior )
		contador = 0;

	tecla_anterior = nueva_tecla;
}

