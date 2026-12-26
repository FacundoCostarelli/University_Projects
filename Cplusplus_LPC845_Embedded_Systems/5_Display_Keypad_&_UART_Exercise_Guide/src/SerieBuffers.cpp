/*
===============================================================================
 Name        : main.c
 Author      : $(author)
 Version     :
 Copyright   : $(copyright)
 Description : main definition
===============================================================================
*/
/* [ESP] Responde "HOLA MUNDO" cuando recibe un dato por puerto serie.
 * [ENG] Replies "HOLA MUNDO" when data arrives through the serial port. */
/*
#include <cr_section_macros.h>
#include <DR_Init.h>
#include <serialCom.h>

int main(void) {

    InicializarPLL ();

    // [ESP] Objeto para modelizar la comunicación serie / [ENG] Object that models the serial communication:
    serialCom comPC(9600);

    // [ESP] Variables para la aplicacion / [ENG] Application variables:
    bool transmitir = false;
    uint8_t cadenaTx[] = "HOLA MUNDO";
    uint8_t long_cadena = 10;

    comPC.Transmitir(cadenaTx, long_cadena);

    while(1) {

    	// [ESP] Cuando recibe cualquier cosa responde con la cadenaTx
    	// [ENG] Reply with cadenaTx whenever anything is received
    	if ( comPC.Recibir() != (bufferCirc::NO_DATA) )
    		transmitir = true;

    	if ( transmitir )
    	{
    		transmitir = false;
    		comPC.Transmitir(cadenaTx, long_cadena);
    	}

    }
    return 0 ;
}
*/

