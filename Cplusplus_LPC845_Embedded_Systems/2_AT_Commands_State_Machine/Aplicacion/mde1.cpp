/*
 * mde_datos.cpp
 *
 *  Created on: 11 jul. 2024
 *      Author: Facun
 */
/* [ESP] Máquina de estados: envía "AT" y espera "OK" durante 5 segundos.
 * [ENG] State machine: sends "AT" and waits 5 seconds for "OK". */


#include <cr_section_macros.h>
#include <DR_Init.h>
#include <serialCom.h>
#include <bufferCirc.h>
#include <mde1.h>
#include <PinInt.h>

extern serialCom * puerto;

extern gpio_out * ledR;
extern gpio_out * ledG;
extern gpio_out * ledB;

extern Timer * timer_5seg;

extern bool flag_timer_5seg;
extern bool flag_cadena;

void mde_transmision_recepcion(void)
{
	int16_t datoserie;
	uint8_t cadena[3] = "AT";
	static unsigned char estado = ENVIAR;
	static bool flag_O = false;
	static bool flag_K = false;

	switch(estado)
	{
	case ENVIAR:
		if(flag_cadena == true)
		{
			puerto->Transmitir(cadena,3);
			ledG->setValor(LED_OFF);
			ledR->setValor(LED_OFF);
			timer_5seg->start();

			flag_cadena = false;
			estado = RECIBIR;
		}
		break;

	case RECIBIR:
		datoserie = puerto->Recibir();

		if(datoserie != -1)
		{
			if(datoserie == 'O' && flag_O == false )
				flag_O = true;
			if(datoserie == 'K' && flag_O == true && flag_K == false )
				flag_K = true;
		}

		if((flag_O == true) && (flag_K == true))
		{
			ledG->setValor(LED_ON);
			timer_5seg->stop();

			flag_O = false;
			flag_K = false;
			estado = ENVIAR;
		}

		if(flag_timer_5seg == true)
		{
			ledR->setValor(LED_ON);
			timer_5seg->stop();

			flag_timer_5seg = false;
			estado = ENVIAR;
		}
		break;

	default:
		estado = ENVIAR;
		break;
	}
}

