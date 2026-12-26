/*
 * main3.cpp
 *
 *  Created on: 3 oct. 2024
 *      Author: Facun
 */
/* [ESP] Envía y recibe tramas #dato$ para elegir el led encendido.
 * [ENG] Sends and receives #data$ frames to choose which LED is on. */

#include <cr_section_macros.h>
#include <serialCom.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <PinInt.h>

#define ENCABEZADOR 0
#define CARACTER 	1
#define FIN_TRAMA 	2


void pulsador(void);
char MdE(char dato);
bool flag_pulsador = false;
extern gpio_out *ledR;
extern gpio_out *ledG;
extern gpio_out *ledB;

int main(void)
{
	InicializarPLL();
	InicializarHW();

	char caracter_enviado = '1';
	char caracter_recibido = '\0';
	int16_t dato = -1;	// [ESP] int16_t para distinguir el -1 (sin datos) de un caracter / [ENG] int16_t to tell -1 (no data) apart from a character
	PinInt pulsUsr(0, 4, pulsador, 0 ,1);
	serialCom comTP(115200, 16, 17);

	ledR->setValor(1);
	ledG->setValor(1);
	ledB->setValor(1);

    while(1)
    {
        if(flag_pulsador == true)
        {
        	flag_pulsador = false;
        	comTP.Transmitir_interrupcion('#');
        	comTP.Transmitir_interrupcion(caracter_enviado);
        	comTP.Transmitir_interrupcion('$');
        	caracter_enviado++;
        	if(caracter_enviado == '4')
        		caracter_enviado = '1';
        }

        // [ESP] Cambiar esto / [ENG] Change this
        dato = comTP.Recibir();
		if(dato != -1)
		{
			caracter_recibido = MdE((char)dato);
			switch (caracter_recibido)
			{
				case '1':
					ledR->setValor(0);
					ledG->setValor(1);
					ledB->setValor(1);
					break;

				case '2':
					ledR->setValor(1);
					ledG->setValor(0);
					ledB->setValor(1);
					break;

				case '3':
					ledR->setValor(1);
					ledG->setValor(1);
					ledB->setValor(0);
					break;
			}
		}
    }
    return 0 ;
}


void pulsador(void)
{
	flag_pulsador = true;
}

char MdE(char dato)
{
	static uint8_t estado = ENCABEZADOR;
	static char caracter = 0;
	char trama_completa = -1;

	switch(estado)
	{
		case ENCABEZADOR:
			if(dato == '#')
				estado = CARACTER;
			break;

		case CARACTER:
			if(dato != '#')
			{
				caracter = dato;
				estado = FIN_TRAMA;
			}
			else
				estado = ENCABEZADOR;
			break;

		case FIN_TRAMA:
			if(dato == '#')
				estado = ENCABEZADOR;

			if(dato == '$')
			{
				estado = ENCABEZADOR;
				trama_completa = caracter;
			}
	}

	return trama_completa;
}

