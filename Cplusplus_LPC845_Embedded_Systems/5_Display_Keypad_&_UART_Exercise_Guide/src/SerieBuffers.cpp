/*
===============================================================================
 Name        : main.c
 Author      : $(author)
 Version     :
 Copyright   : $(copyright)
 Description : main definition
===============================================================================
*/
/*
#include <cr_section_macros.h>
#include <DR_Init.h>
#include <serialCom.h>

int main(void) {

    InicializarPLL ();

    //Objeto para modelizar la comunicación serie:
    serialCom comPC(9600);

    //Variables para la aplicacion:
    bool transmitir = false;
    uint8_t cadenaTx[] = "HOLA MUNDO";
    uint8_t long_cadena = 10;

    comPC.Transmitir(cadenaTx, long_cadena);

    while(1) {

    	//Cuando recibe cualquier cosa responde con la cadenaTx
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

