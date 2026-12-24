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

/* 2. Modificar el programa anterior de manera de ir cambiando el led que titila con la
opresión del interruptor del stick.
 */

/*
#include <cr_section_macros.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <Timer.h>
#include <LPC845.h>
#include <PinInt.h>

//Macros
#define	LED_ON	0
#define LED_OFF	1
#define		PULSADOR_USR	0,4
#define		PULSADOR_ISR	0,12

//Prototipos de funciones de interrupcion
void Funcion2 ( void );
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

	//Configuro pulsador isr para interrupcion por flanco ascendente
	PinInt pulsador_isr_interrupt(PULSADOR_ISR,Funcion2,0,1);

	//Variable periodo de actividad de un led que refiere a una frecuencia por default de 1/4 seg = 0.25Hz
	uint32_t periodo = 4000;
	//Contador que cuenta cantidad de ciclos o veces que se aprieta pulsado isr. Cuenta cantidad de veces que se cambia la frecuencia de trabajo del led
	uint8_t cont_ciclos = 0;
	//Creo un timer que ejecuta un encendido o apagado de un led cada "periodo" segundos con valor por default de 4000, es decir, f = 0.25Hz:
	Timer timer_led ( periodo , encender_led , true );
	//Prendo el timer del led
	timer_led.start();

    while(1) {

    	//Por cada pulsacion del boton isr, cambio la frecuencia de trabajo del led rojo:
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
    return 0;
}


//Funcion de interrupcion que cambia el valor de flag_segundo al presionar el pulsador isr
void Funcion2 ( void )
{
	flag_segundo = true;
}

//Funcion de interrupcion que cambia el valor del flag_segs para togglear el led
void encender_led ( void )
{
	flag_segs = true;
}

*/
