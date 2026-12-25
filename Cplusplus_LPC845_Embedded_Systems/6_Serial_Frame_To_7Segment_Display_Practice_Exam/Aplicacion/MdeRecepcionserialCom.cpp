/*
 * MdeRecepcionserialCom.cpp
 *
 *  Created on: 13 nov. 2024
 *      Author: Facun
 */

#include "MdeRecepcionserialCom.h"

//INICIALIZACIONES, FLAGS Y VARIABLES GLOBALES AL ARCHIVO
extern serialCom* ptrSerialCom;


//MDE
int16_t MdeRecepcion( )
{
	static uint8_t estado = ESPERAR_ENCABEZADOR;
	static uint8_t indice = 0;
	static uint8_t data_array[CANT_DATA_TRAMA];

	uint8_t factor_decimal = 1;
	//Ver si conviene uint8_t processed_data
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
					//Con todos los digitos guardados solo queda esperar el fin de trama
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

					//Opcion alternativa processed_data = data_array[0] + data_array[1] * 10 + data_array[2] * 100; /*Procesar la información según necesario*/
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


//IMPLEMENTACION DE FUNCIONES AUXILIARES
