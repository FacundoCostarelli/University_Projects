/* [ESP] Examen: alarma con buzzer que se activa y se detiene con un pulsador.
 * [ENG] Exam: buzzer alarm started and stopped with a push button. */
/*
 * Copyright 2022 NXP
 * NXP confidential.
 * This software is owned or controlled by NXP and may only be used strictly
 * in accordance with the applicable license terms.  By expressly accepting
 * such terms or by downloading, installing, activating and/or otherwise using
 * the software, you are agreeing that you have read, and that you agree to
 * comply with and are bound by, such license terms.  If you do not agree to
 * be bound by the applicable license terms, then you may not retain, install,
 * activate or otherwise use the software.
 */

#include "../src/MdeAlarma.h"

#define PORT 0
#define PIN 1

gpio_out *ptr_buzzer = nullptr;
PinInt *ptr_pulsador = nullptr;
Timer *ptr_t_periodo_inicial = nullptr;
Timer *ptr_t_periodo_final = nullptr;
Timer*ptr_t_periodo_encendido = nullptr;
Timer *ptr_t_periodo_apagado =nullptr;


int main(void)
{

	// [ESP] Inicializo PLL y Systick (base de tiempo de los Timers)
	// [ENG] Initialize the PLL and SysTick (time base of the timers)
	InicializarHW();

	// [ESP] Instancio pulsador de interrupcion externo / [ENG] Create the external interrupt push button
	// [ESP] 1er opcion (requiere un PinInt con enum de flancos, no incluido en estos drivers)
	// [ENG] 1st option (needs a PinInt with an edge enum, not included in these drivers)
	//ptr_pulsador = new PinInt(PORT,PIN,func_pulsador,PinInt::falling_edge);
	// [ESP] 2do opcion: flanco descendente / [ENG] 2nd option: falling edge
	ptr_pulsador = new PinInt(PORT,PIN,func_pulsador,0,1);

	// [ESP] Instancio gpio_out para el buzzer / [ENG] Create the gpio_out for the buzzer
	ptr_buzzer= new gpio_out(0,4);

	// [ESP] Instancio Timers correspondientes al manejo de la alarma
	// [ENG] Create the timers that control the alarm
	ptr_t_periodo_inicial = new Timer(10000,func_t_periodo_inicial,true);
	ptr_t_periodo_final = new Timer(5000,func_t_periodo_final,true);
	ptr_t_periodo_encendido = new Timer(500,func_t_periodo_encendido,true);
	ptr_t_periodo_apagado = new Timer(1000,func_t_periodo_apagado,true);

	Init_Mde_Alarma();
    while(1)
    {
    	Mde_Alarma();
    }
    return 0 ;
}
