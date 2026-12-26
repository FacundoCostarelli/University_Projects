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

void Func_Timer_Tx(void);
bool flag_Timer_Tx = false;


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

    // [ESP] Variables para el timer que controla los intervalos de transmision
    // [ENG] Variables for the timer that sets the transmission intervals
    uint32_t Tiempo_Timer_Tx = 1000;
    Timer Timer_Tx(Tiempo_Timer_Tx,Func_Timer_Tx,true);

    Timer_Tx.start();

    comPC.Transmitir(cadenaTx, long_cadena);

    while(1)
    {


    	if(flag_Timer_Tx == true)
    	{
    		flag_Timer_Tx = false;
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

void Func_Timer_Tx(void)
{
	flag_Timer_Tx = true;
}


*/
/* [ESP] Transmite un caracter creciente cada 1 segundo.
 * [ENG] Sends an increasing character every second. */
