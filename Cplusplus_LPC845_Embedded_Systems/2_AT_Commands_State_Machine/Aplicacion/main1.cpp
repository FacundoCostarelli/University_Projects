/*
 * [ESP] 1. Diseñar un sistema que permita comunicar el microcontrolador con otro dispositivo mediante
 * comandos AT.
 * [ENG] 1. Design a system that lets the microcontroller communicate with another device through
 * AT commands.
 */

#include <cr_section_macros.h>
#include <DR_Init.h>
#include <serialCom.h>
#include <bufferCirc.h>
#include <mde1.h>
#include <PinInt.h>

extern gpio_out * ledR;
extern gpio_out * ledG;
extern gpio_out * ledB;

extern gpio_in * swUsr;

Timer * timer_5seg = nullptr;

bool flag_timer_5seg = false;
bool flag_cadena = false;

int main(void) {

	InicializarPLL ();
	InicializarHW ();

	PinInt swUsr(0, 4, enviar_cadena, 1, 0);
	timer_5seg = new Timer (5000, contar_segundos);

	// [ESP] Inicializar mde_maquina_datos / [ENG] Initialize mde_maquina_datos
	ledG->setValor(LED_OFF);
	ledR->setValor(LED_OFF);
	ledB->setValor(LED_OFF);

    while(1)
    {
    	mde_transmision_recepcion();
    }

    return 0 ;
}

void contar_segundos(void)
{
	flag_timer_5seg = true;
}

void enviar_cadena(void)
{
	flag_cadena = true;
}
