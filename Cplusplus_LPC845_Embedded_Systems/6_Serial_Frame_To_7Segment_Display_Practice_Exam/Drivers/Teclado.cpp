/*
 * Teclado.cpp
 *
 *  Created on: 27 jun. 2023
 *      Author: chor
 */

#include "Teclado.h"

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
	for ( int i = 0 ;  i < cant_columnas ; i++ )
	{
		//Desactivo TODAS las columnas:
		for ( int j = 0 ; j < cant_columnas ; j++ )
			columnas[j].setValor(1);

		//Activo la columna i-esima:
		columnas[i].setValor(0);

		//Me fijo si alguna de las filas se encuentra activada:
		int k = 0;
		for ( ; k < cant_filas ; k++ )
			if ( filas[k].getValor() == 0 )
				break;

		//Si encontre una fila activada, le asigno un valor de retorno:
		if ( k != cant_filas )
			retorno = ( i * cant_filas ) + k;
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

