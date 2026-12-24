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

    //Objeto para modelizar la comunicación serie:
	//Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	serialCom comPC(9600);


	//Variables para la aplicacion:
	uint8_t cadenaTx[] = "0";
	uint8_t long_cadena = 1;
	bool transmitir = false;

    comPC.Transmitir(cadenaTx, long_cadena);

    while(1)
    {
    	//Cuando recibe cualquier cosa responde con la cadenaTx
		//if ( comPC.Recibir() != (bufferCirc::NO_DATA) )
			//transmitir = true;

		if( comPC.Recibir() == 13)//Con tecla enter = 13 se recibe la cadena en consola
			transmitir = true;

		if ( transmitir )
		{
			transmitir = false;
			comPC.Transmitir(cadenaTx, long_cadena);
			cadenaTx[0] += 1;
		}


    	// Reiniciar el valor si excede el rango ASCII imprimible
		if (cadenaTx[0] > 126)
		{
			cadenaTx[0] = 48; // Reiniciar a '0'

		}


    }

    return 0 ;
}
*/
