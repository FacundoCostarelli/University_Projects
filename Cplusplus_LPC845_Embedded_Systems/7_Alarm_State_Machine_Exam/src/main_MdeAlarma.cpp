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

	//Inicializo PLL y Systick (base de tiempo de los Timers)
	InicializarHW();

	//Instancio pulsador de interrupcion externo
	//1er opcion (requiere un PinInt con enum de flancos, no incluido en estos drivers)
	//ptr_pulsador = new PinInt(PORT,PIN,func_pulsador,PinInt::falling_edge);
	//2do opcion: flanco descendente
	ptr_pulsador = new PinInt(PORT,PIN,func_pulsador,0,1);

	//Instancio gpio_out para el buzzer
	ptr_buzzer= new gpio_out(0,4);

	//Instancio Timers correspondientes al manejo de la alarma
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
