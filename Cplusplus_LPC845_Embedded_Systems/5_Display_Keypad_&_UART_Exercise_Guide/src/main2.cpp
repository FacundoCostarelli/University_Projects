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


int main(void) {

	InicializarHW ();
    InicializarPLL ();

    // [ESP] Objeto para modelizar la comunicación serie / [ENG] Object that models the serial communication:
	// [ESP] Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	// [ENG] By default the transmission pin is P0.25 and the reception pin is P0.24:
	serialCom comPC(9600);


	// [ESP] Variables para la aplicacion / [ENG] Application variables:
	uint8_t cadenaTx[] = "0";
	uint8_t long_cadena = 1;
	bool transmitir = false;

    comPC.Transmitir(cadenaTx, long_cadena);

    while(1)
    {
    	// [ESP] Cuando recibe cualquier cosa responde con la cadenaTx
    	// [ENG] Reply with cadenaTx whenever anything is received
		//if ( comPC.Recibir() != (bufferCirc::NO_DATA) )
			//transmitir = true;

		if( comPC.Recibir() == 13)//[ESP] Con tecla enter = 13 se recibe la cadena en consola / [ENG] The string is received on the console with the enter key (13)
			transmitir = true;

		if ( transmitir )
		{
			transmitir = false;
			comPC.Transmitir(cadenaTx, long_cadena);
			cadenaTx[0] += 1;
		}


    	// [ESP] Reiniciar el valor si excede el rango ASCII imprimible
    	// [ENG] Reset the value if it goes beyond the printable ASCII range
		if (cadenaTx[0] > 126)
		{
			cadenaTx[0] = 48; // [ESP] Reiniciar a '0' / [ENG] Reset to '0'

		}


    }

    return 0 ;
}
*/
/* [ESP] Transmite el caracter siguiente cada vez que recibe un enter.
 * [ENG] Sends the next character each time it receives an enter. */
