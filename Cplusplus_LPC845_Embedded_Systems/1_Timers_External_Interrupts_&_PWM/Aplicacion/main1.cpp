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

/* 1.Realizar un programa que haga titilar un led. El mismo deberá encenderse y
apagarse a una frecuencia de 0,25Hz, luego 0,5Hz, luego a 1Hz, luego a 2Hz. Las
transiciones de una frecuencia a la siguiente se darán cada 10 segundos
*/

/*
#include <cr_section_macros.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <Timer.h>
#include <LPC845.h>

//Macros
#define	LED_ON	0
#define LED_OFF	1

//Prototipos funciones de interrupcion
void Segundero ( void );
void encender_led ( void );

//Flags globales para funciones de interrupcion
bool flag_segundo = false, flag_segs = false;

int main(void) {

	//Inicializo la placa y configuro clock para perifericos
	Inicializar();

	//Configuro los pulsadores como entradas gpio
	gpio_in pulsador_usr(0,4);
	gpio_in pulsador_isr(0,12);

	//Configuro los leds como salidas gpio
	gpio_out led_azul(1,1);
	gpio_out led_verde(1,0);
	gpio_out led_rojo(1,2);

	//Apago todos los leds:
	led_azul.setValor(LED_OFF);
	led_verde.setValor(LED_OFF);
	led_rojo.setValor(LED_OFF);

	//Creo un timer que se ejecuta cada 10 segundos:
	Timer timer_control_10seg ( 10000 , Segundero , true );
	//Prendo el timer
	timer_control_10seg.start();

	//Variable periodo de actividad de un led que refiere a una frecuencia por default de 1/4 seg = 0.25Hz
	uint32_t periodo = 4000;
	//Contador que cuenta cantidad de ciclos o veces que se aprieta pulsado isr. Cuenta cantidad de veces que se cambia la frecuencia de trabajo del led
	uint8_t cont_ciclos = 0;

	//Creo un timer que se ejecute cada periodo segundos:
	Timer timer_led ( periodo , encender_led , true );
	//Prendo el timer del led
	timer_led.start();


    while(1) {

    	//Cada 10 segundos cambio la frecuencia de trabajo del led rojo:
    	if ( flag_segundo )
    	{
    		flag_segundo = false;
    		periodo /= 2;
    		cont_ciclos++;

    		if(cont_ciclos == 4)
    		{
    			periodo = 4000;
    			cont_ciclos = 0;
    		}
    		timer_led.setTiempo(periodo);
    		led_rojo.setValor(LED_OFF);
    	}

    	//Cada periodo segundos cambio de estado de ON a OFF y de OFF a ON del led rojo
    	if ( flag_segs )
    	{
    		flag_segs = false;
    		led_rojo.toggleValor();
    	}

    }
    return 0 ;
}


//Funcion de interrupcion que cambia el valor de flag_segundo al presionar el pulsador isr
void Segundero ( void )
{
	flag_segundo = true;
}

//Funcion de interrupcion que cambia el valor del flag_segs para togglear el led
void encender_led ( void )
{
	flag_segs = true;
}

*/
