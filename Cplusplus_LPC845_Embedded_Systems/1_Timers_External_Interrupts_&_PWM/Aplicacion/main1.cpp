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

/* [ESP] 1.Realizar un programa que haga titilar un led. El mismo deberá encenderse y
apagarse a una frecuencia de 0,25Hz, luego 0,5Hz, luego a 1Hz, luego a 2Hz. Las
transiciones de una frecuencia a la siguiente se darán cada 10 segundos
   [ENG] 1. Write a program that blinks an LED. It must turn on and off at 0.25 Hz,
   then 0.5 Hz, then 1 Hz, then 2 Hz, changing from one frequency
   to the next every 10 seconds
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

// [ESP] Prototipos funciones de interrupcion / [ENG] Interrupt function prototypes
void Segundero ( void );
void encender_led ( void );

// [ESP] Flags globales para funciones de interrupcion / [ENG] Global flags for the interrupt functions
bool flag_segundo = false, flag_segs = false;

int main(void) {

	// [ESP] Inicializo la placa y configuro clock para perifericos
	// [ENG] Initialize the board and set the peripheral clock
	Inicializar();

	// [ESP] Configuro los pulsadores como entradas gpio / [ENG] Set the push buttons as GPIO inputs
	gpio_in pulsador_usr(0,4);
	gpio_in pulsador_isr(0,12);

	// [ESP] Configuro los leds como salidas gpio / [ENG] Set the LEDs as GPIO outputs
	gpio_out led_azul(1,1);
	gpio_out led_verde(1,0);
	gpio_out led_rojo(1,2);

	// [ESP] Apago todos los leds / [ENG] Turn off all the LEDs:
	led_azul.setValor(LED_OFF);
	led_verde.setValor(LED_OFF);
	led_rojo.setValor(LED_OFF);

	// [ESP] Creo un timer que se ejecuta cada 10 segundos / [ENG] Create a timer that runs every 10 seconds:
	Timer timer_control_10seg ( 10000 , Segundero , true );
	// [ESP] Prendo el timer / [ENG] Start the timer
	timer_control_10seg.start();

	// [ESP] Variable periodo de actividad de un led que refiere a una frecuencia por default de 1/4 seg = 0.25Hz
	// [ENG] LED period variable; the default frequency is 1/4 s = 0.25 Hz
	uint32_t periodo = 4000;
	// [ESP] Contador que cuenta cantidad de ciclos o veces que se aprieta pulsado isr. Cuenta cantidad de veces que se cambia la frecuencia de trabajo del led
	// [ENG] Counts cycles or ISR button presses, that is, how many times the LED frequency changes
	uint8_t cont_ciclos = 0;

	// [ESP] Creo un timer que se ejecute cada periodo segundos / [ENG] Create a timer that runs every period:
	Timer timer_led ( periodo , encender_led , true );
	// [ESP] Prendo el timer del led / [ENG] Start the LED timer
	timer_led.start();


    while(1) {

    	// [ESP] Cada 10 segundos cambio la frecuencia de trabajo del led rojo:
    	// [ENG] Change the red LED frequency every 10 seconds:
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

    	// [ESP] Cada periodo segundos cambio de estado de ON a OFF y de OFF a ON del led rojo
    	// [ENG] Toggle the red LED every period
    	if ( flag_segs )
    	{
    		flag_segs = false;
    		led_rojo.toggleValor();
    	}

    }
    return 0 ;
}


// [ESP] Funcion de interrupcion que cambia el valor de flag_segundo al presionar el pulsador isr
// [ENG] Interrupt function that changes flag_segundo when the ISR button is pressed
void Segundero ( void )
{
	flag_segundo = true;
}

// [ESP] Funcion de interrupcion que cambia el valor del flag_segs para togglear el led
// [ENG] Interrupt function that changes flag_segs to toggle the LED
void encender_led ( void )
{
	flag_segs = true;
}

*/
