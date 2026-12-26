/*
 * MdeRecepcionserialCom.cpp
 *
 *  Created on: 13 nov. 2024
 *      Author: Facun
 */
/* [ESP] Máquina de estados que recibe una trama por puerto serie.
 * [ENG] State machine that receives a frame through the serial port. */

#include "MdeRecepcionserialCom.h"

// [ESP] INICIALIZACIONES, FLAGS Y VARIABLES GLOBALES AL ARCHIVO
// [ENG] INITIALIZATIONS, FLAGS AND FILE-SCOPE VARIABLES
extern serialCom* ptrSerialCom;


// [ESP] MDE / [ENG] STATE MACHINE
int16_t MdeRecepcion( )
{
	static uint8_t estado = ESPERAR_ENCABEZADOR;
	static uint8_t indice = 0;
	static uint8_t data_array[CANT_DATA_TRAMA];

	uint8_t factor_decimal = 1;
	// [ESP] Ver si conviene uint8_t processed_data / [ENG] Consider using uint8_t processed_data
	int16_t processed_data = 0;
	int16_t returned_value = -1;
	int16_t data = ptrSerialCom->Recibir();

	if( data != serialCom::NO_DATA )
	{
		switch(estado)
		{
			case ESPERAR_ENCABEZADOR:

				if(data == ENCABEZADOR)
				{
					estado = ESPERAR_DATA;
				    indice = 0;
				}
					break;
			case ESPERAR_DATA:

				if(data >= '0' && data <= '9' )
				{
					data_array[indice] = data;
					indice++;
					// [ESP] Con todos los digitos guardados solo queda esperar el fin de trama
					// [ENG] Once all the digits are stored, only the end of the frame is left to wait for
					if(indice == CANT_DATA_TRAMA)
						estado = ESPERAR_FIN_TRAMA;
				}
				else
				{
					estado = ESPERAR_ENCABEZADOR;
					indice = 0;
				}

				break;

			case ESPERAR_FIN_TRAMA:

				if(data == FIN_TRAMA)
				{

					for (int i = 0; i < CANT_DATA_TRAMA; i++)
					{
						processed_data += (data_array[i] - '0') * factor_decimal;
						factor_decimal *= 10;
					}

					// [ESP] Opcion alternativa processed_data = data_array[0] + data_array[1] * 10 + data_array[2] * 100; /*Procesar la información según necesario*/
					// [ENG] Alternative option: processed_data = data_array[0] + data_array[1] * 10 + data_array[2] * 100; Process the data as needed
					returned_value = processed_data;
					estado = ESPERAR_ENCABEZADOR;
					indice = 0;
					//if( !puerto->TransmisionEnCurso() )
						//puerto->Transmitir("LLEGO OK",8);
				}
				else
				{
					estado = ESPERAR_ENCABEZADOR;
				    indice = 0;
				}
				break;
		}
	}

	return returned_value;
}


// [ESP] IMPLEMENTACION DE FUNCIONES AUXILIARES / [ENG] AUXILIARY FUNCTIONS
