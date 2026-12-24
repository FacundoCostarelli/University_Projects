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

    //Objeto para modelizar la comunicación serie:
	//Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	serialCom comPC(9600);


	//Variables para la aplicacion:
	uint8_t cadenaTx[] = "0";
	uint8_t long_cadena = 1;

    //Variables para el timer que controla los intervalos de transmision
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

    	// Reiniciar el valor si excede el rango ASCII imprimible
		if (cadenaTx[0] > 126)
		{
			cadenaTx[0] = 48; // Reiniciar a '0'

		}


    }

    return 0 ;
}

void Func_Timer_Tx(void)
{
	flag_Timer_Tx = true;
}


*/
