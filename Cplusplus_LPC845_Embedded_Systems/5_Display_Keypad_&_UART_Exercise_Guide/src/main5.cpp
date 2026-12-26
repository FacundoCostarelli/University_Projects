/*
#include <cr_section_macros.h>
#include <DigitalInput.h>
#include "gpio_in.h"
#include "gpio_out.h"
#include "DR_Init.h"
#include "PinInt.h"
#include "Timer.h"
#include "LPC845.h"
#include "Teclado.h"
#include <serialCom.h>
#include "TecladoLineal.h"

#include <ctype.h>
#include <string.h>
#include <stdlib.h>
//#include <stdio.h>
uint8_t strlen_uint8_t(const uint8_t * ptr_str);

int main(void) {

	uint8_t tecla;
	InicializarHW ();
    InicializarPLL ();

    uint8_t cantidad_teclas = 4;
    uint8_t array_nro_pines[] = {16,17,18,19};

    TecladoLineal Teclado(cantidad_teclas, array_nro_pines);

	// [ESP] Declaro los gpio que voy a usar para filas y columnas:
	// [ENG] Declare the GPIOs used for rows and columns:

    // [ESP] Objeto para modelizar la comunicación serie / [ENG] Object that models the serial communication:
	// [ESP] Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	// [ENG] By default the transmission pin is P0.25 and the reception pin is P0.24:
	serialCom comPC(9600);
	char cadenaTX[30] = "PULSADOR ";
	char str_tecla[2];
	//uint8_t cadenaTX4[30];

	//for(uint8_t i = 0; i < 4; i++)
	//{

	//}

    while(1)
    {

    	tecla = Teclado.getKey();


		if( tecla != TecladoLineal::NO_KEY)
		{
			//char *  itoa ( int value, char * str, int base );
			strcat(cadenaTX,itoa((int)tecla,str_tecla,10));

			if(Teclado.get_estado_tecla(tecla) == true)
				strcat(cadenaTX," PRESIONADO");

			//for(int i = 0; i < 1000; i++);

			if(Teclado.get_estado_tecla(tecla) == false)
				strcat(cadenaTX," SUELTO");

			comPC.Transmitir((uint8_t*)cadenaTX, strlen_uint8_t((uint8_t *)cadenaTX));

			for(uint8_t i = 0; i < 30; i++)
				cadenaTX[i] = '\0';

			strcpy(cadenaTX,"PULSADOR ");
		}


    }

    return 0 ;
}

uint8_t strlen_uint8_t(const uint8_t * ptr_str)
{
	uint8_t cont = 0;
	while(ptr_str[cont] != 0)
		cont++;

	return cont;

}


*/
/* [ESP] Informa por puerto serie las teclas de un teclado lineal.
 * [ENG] Reports the keys of a linear keypad through the serial port. */

