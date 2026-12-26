/*
 * MdeAlarma.cpp
 *
 *  Created on: 3 dic. 2024
 *      Author: Facun
 */
/* [ESP] Máquina de estados de la alarma: buzzer intermitente y continuo.
 * [ENG] Alarm state machine: intermittent and continuous buzzer. */

#include "MdeAlarma.h"

extern gpio_out *ptr_buzzer;
extern PinInt *ptr_pulsador;
extern Timer *ptr_t_periodo_inicial;
extern Timer *ptr_t_periodo_final;
extern Timer*ptr_t_periodo_encendido;
extern Timer *ptr_t_periodo_apagado;


// [ESP] NO IRIA LA PALABRA PERIODO DADO QUE TENGO TIEMPOS DE ENCENDIDO Y APAGADO QUE NO SE REPITEN CON FRENCUNCIA INDIVIDUAL CADA UNO
//SINO QUE COMBINO LAS DEMORAS DE ENCENDIDO Y APAGADO PARA FORMA UN "DUTY CYCLE". LO MISMO OCURRE CON EL PERIODO DE 10 SEG DE TRABAJO Y DE 5 SEGUNDOS
//DE CICLO EN ALTO. COMBINADOS FORMAN EL PERIODO DE TRABAJO
// [ENG] "PERIODO" (PERIOD) IS NOT THE RIGHT WORD: THE ON AND OFF TIMES DO NOT REPEAT ON THEIR OWN,
// THEY COMBINE TO FORM A DUTY CYCLE. THE 10 S INTERMITTENT AND 5 S CONTINUOUS TIMES ALSO COMBINE TO FORM THE WORKING PERIOD
bool flag_pulsador = false;
bool flag_t_periodo_inicial = false;
bool flag_t_periodo_final = false;
bool flag_t_periodo_encendido = false;
bool flag_t_periodo_apagado = false;

void Mde_Alarma()
{
	static uint8_t estado = ESPERAR_PULSADOR;

	switch(estado)
	{
		case ESPERAR_PULSADOR:
			if(flag_pulsador == true)
			{
				flag_pulsador = false;
				ptr_buzzer->setValor(true);
				ptr_t_periodo_inicial->start();
				ptr_t_periodo_encendido->start();

				estado = PRIMER_CICLO;
			}
			break;
		case PRIMER_CICLO:

			if(flag_t_periodo_encendido == true)
			{
				flag_t_periodo_encendido = false;
				ptr_buzzer->setValor(false);
				ptr_t_periodo_encendido->stop();
				ptr_t_periodo_apagado->start();
			}

			if(flag_t_periodo_apagado == true)
			{
				flag_t_periodo_apagado = false;
				ptr_buzzer->setValor(true);
				ptr_t_periodo_apagado->stop();
				ptr_t_periodo_encendido->start();
			}

			if(flag_t_periodo_inicial == true && flag_pulsador == false)
			{
				flag_t_periodo_inicial = false;
				ptr_buzzer->setValor(true);
				ptr_t_periodo_apagado->stop();
				ptr_t_periodo_inicial->stop();
				ptr_t_periodo_encendido->stop();
				ptr_t_periodo_final->start();
				estado = SEGUNDO_CICLO;
			}


			// [ESP] El pulsador tiene prioridad, aunque justo hayan vencido los 10 s
			// [ENG] The button has priority, even if the 10 s have just expired
			if(flag_pulsador == true)
			{
				flag_pulsador = false;
				ptr_buzzer->setValor(false);
				ptr_t_periodo_inicial->stop();
				flag_t_periodo_inicial = false;
				ptr_t_periodo_encendido->stop();
				ptr_t_periodo_apagado->stop();
				estado = ESPERAR_PULSADOR;
			}

			break;

		case SEGUNDO_CICLO:

			if(flag_t_periodo_final == true)
			{
				flag_t_periodo_final = false;
				ptr_buzzer->setValor(false);
				// [ESP] Se recarga solo: si no se detiene, vence durante el ciclo siguiente
				// [ENG] It reloads itself: if not stopped, it expires during the next cycle
				ptr_t_periodo_final->stop();
				ptr_t_periodo_inicial->start();
				ptr_t_periodo_encendido->start();
				ptr_buzzer->setValor(true);
				estado = PRIMER_CICLO;
			}

			if(flag_t_periodo_final == false && flag_pulsador == true)
			{
				flag_pulsador = false;
				ptr_buzzer->setValor(false);
				ptr_t_periodo_inicial->stop();
				ptr_t_periodo_final->stop();
				ptr_t_periodo_encendido->stop();
				ptr_t_periodo_apagado->stop();
				estado = ESPERAR_PULSADOR;
			}

			break;
	}

}

// [ESP] FUNCIONES AUXILIARES / [ENG] AUXILIARY FUNCTIONS
//ptr_buzzer->setValor(false);//[ESP] apagar / [ENG] turn off
//ptr_buzzer->setValor(true);//[ESP] encender / [ENG] turn on
void Init_Mde_Alarma()
{
	ptr_buzzer->setValor(false);
	ptr_t_periodo_inicial->stop();
	ptr_t_periodo_final->stop();
	ptr_t_periodo_encendido->stop();
	ptr_t_periodo_apagado->stop();
}

void func_pulsador()
{
	flag_pulsador = true;
}

void func_t_periodo_inicial()
{
	flag_t_periodo_inicial = true;
}
void func_t_periodo_final()
{
	flag_t_periodo_final = true;
}
void func_t_periodo_encendido()
{
	flag_t_periodo_encendido = true;
}
void func_t_periodo_apagado()
{
	flag_t_periodo_apagado = true;
}
