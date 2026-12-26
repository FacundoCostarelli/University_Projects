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

#define MINUSCULA_INICIAL 97
#define MINUSCULA_FINAL   122
#define MAYUSCULA_INICIAL 65
#define MAYUSCULA_FINAL   90


int main(void) {

	InicializarHW ();
    InicializarPLL ();

    // [ESP] Objeto para modelizar la comunicación serie / [ENG] Object that models the serial communication:
	// [ESP] Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	// [ENG] By default the transmission pin is P0.25 and the reception pin is P0.24:
	serialCom comPC(9600);

	int16_t dato = 0;

    while(1)
    {
    	// [ESP] Cuando recibe cualquier cosa responde con la cadenaTx
    	// [ENG] Reply with cadenaTx whenever anything is received
		//if ( comPC.Recibir() != (bufferCirc::NO_DATA) )
			//transmitir = true;
    	dato = comPC.Recibir();
    	switch(dato)//[ESP] forma 1 de iterar casos / [ENG] way 1 to go through the cases
    	{
			case 48://'0'
			case 49://'1'
			case 50://'2'
			case 51://'3'
			case 52://'4'
			case 53://'5'
			case 54://'6'
			case 55://'7'
			case 56://'8'
			case 57://'9'
				comPC.Transmitir((uint8_t)dato);
				break;
    	}

    	if( dato >= MINUSCULA_INICIAL && dato <= MINUSCULA_FINAL)//[ESP] forma 2 de iterar casos / [ENG] way 2 to go through the cases
    	{
    		dato = toupper((int)dato);
    		comPC.Transmitir((uint8_t)dato);
    	}


    }

    return 0 ;
}

*/
/* [ESP] Devuelve los números recibidos y pasa las minúsculas a mayúsculas.
 * [ENG] Echoes received numbers and turns lowercase letters into uppercase. */
