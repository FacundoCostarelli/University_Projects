/*
#include <DigitalInput.h>
#include "gpio_in.h"
#include "gpio_out.h"
#include "DR_Init.h"
#include "PinInt.h"
#include "Timer.h"
#include "LPC845.h"
#include "Teclado.h"
#include <serialCom.h>
#include <ctype.h>
#include <string.h>

uint8_t strlen_uint8_t(const uint8_t * ptr_str);
void func_pulsador(void);
bool flag_pulsador = false;
uint8_t cont = 0;
int main(void) {

	InicializarHW ();
    InicializarPLL ();

    // [ESP] Objeto para modelizar la comunicación serie / [ENG] Object that models the serial communication:
	// [ESP] Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	// [ENG] By default the transmission pin is P0.25 and the reception pin is P0.24:
	serialCom comPC(9600);

	PinInt pulsador_P0_4(0,4,func_pulsador,1,1,0,0);
	uint8_t cadenaTX1[] = "PULSADOR 0 PRESIONADO";
	uint8_t cadenaTX2[] = "PULSADOR 0 SUELTO";

    while(1)
    {

    	if(flag_pulsador == true && cont == 2)
    	{
    		flag_pulsador = false;
    		comPC.Transmitir(cadenaTX1, strlen_uint8_t(cadenaTX1) );
    		cont = 0;
    	}
    	else if(flag_pulsador == true && cont == 1)
    	{
    		flag_pulsador = false;
    		comPC.Transmitir(cadenaTX2, strlen_uint8_t(cadenaTX2) );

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

void func_pulsador(void)
{
	flag_pulsador = true;
	cont++;
}

*/
/* [ESP] Informa por puerto serie si se presionó o soltó el pulsador.
 * [ENG] Reports through the serial port when the button is pressed or released. */
