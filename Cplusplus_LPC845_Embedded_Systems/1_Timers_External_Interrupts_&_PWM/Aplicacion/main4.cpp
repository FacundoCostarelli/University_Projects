/*
[ESP] Realizar una aplicación que genere una señal cuadrada de período 1seg, cuyo
tiempo de actividad (tiempo durante el cual la señal está en estado ALTO) pueda ir
variando, desde un 10% del período hasta un 90% del período, con la opresión del
pulsador ISR conectado a la placa. Por cada opresión del pulsador, se incrementará
el tiempo de actividad en un 10%. Al llegar al 100% de la señal, se vuelve a
comenzar. Se puede probar este programa seleccionando como salida de esta señal
uno de los leds RGB de la placa (P1.0, P1.1 o P1.2)
   [ENG] Write an application that generates a square wave with a 1 s period, whose
   active time (time in the HIGH state) goes from 10% to 90% of the period
   by pressing the ISR button on the board. Each press adds 10% to the active
   time; on reaching 100% it starts over. The program can be tested using one
   of the board's RGB LEDs as the output (P1.0, P1.1 or P1.2)
*/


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

/*

#include <cr_section_macros.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <Timer.h>
#include <LPC845.h>
#include <PinInt.h>

#define	LED_ON	0
#define LED_OFF	1
#define	PULSADOR_USR	0,4
#define	PULSADOR_ISR	0,12



void Funcion1 ( void );
void encender_led ( void );


bool flag_segundo = false, flag_segs = false;


int main(void) {

	Inicializar();

	gpio_in pulsador_usr(0,4);
	gpio_in pulsador_isr(0,12);

	gpio_out led_azul(1,1);
	gpio_out led_verde(1,0);
	gpio_out led_rojo(1,2);

	// [ESP] Apago todos los leds / [ENG] Turn off all the LEDs:
	led_azul.setValor(LED_OFF);
	led_verde.setValor(LED_OFF);
	led_rojo.setValor(LED_OFF);

	// [ESP] Configuro pulsador isr para interrupcion por flanco descendente
	// [ENG] Set the ISR button to interrupt on the falling edge
	// [ESP] A 3,3V(high) es sin apretar y a 0v(low) es apretado
	// [ENG] 3.3 V (high) means released and 0 V (low) means pressed
	// [ESP] Cuando apretas, pasamos de 3,3v a 0v, --> flanco descendente --> setflanco(0,1)
	// [ENG] On press: from 3.3 V to 0 V --> falling edge --> setflanco(0,1)
	// [ESP] Cuando soltas, pasamos de 0v a 3,3v --> flanco ascendente--> setflanco(1,0)
	// [ENG] On release: from 0 V to 3.3 V --> rising edge --> setflanco(1,0)
	PinInt pulsador_isr_interrupt(PULSADOR_ISR,Funcion1,1,0);

	float periodo = 10000;
	float porcentaje = 0;
	float tiempo_alto = 1000;
	float N = 0;
	// [ESP] Creo un timer que ejecuta un encendido o apagado de un led cada "periodo" segundos:
	// [ENG] Create a timer that turns an LED on or off every "periodo":
	Timer timer_led ( tiempo_alto , encender_led , true );
	// [ESP] Prendo el timer / [ENG] Start the timer:
	timer_led.start();
	uint32_t cont_pasos_tiempo = 0;
	//uint32_t cant_total_pasos = (periodo/1000)/paso;
	//Timer timer_alto_bajo( , apagar_led, true );
	//timer_alto_bajo.start();

/*
 * [ESP] 1.Realizar un programa que haga titilar un led. El mismo deberá encenderse y
 * [ENG] 1. Write a program that blinks an LED. It must turn on and
[ESP] apagarse a una frecuencia de 0,25Hz, luego 0,5Hz, luego a 1Hz, luego a 2Hz. Las
[ENG] off at 0.25 Hz, then 0.5 Hz, then 1 Hz, then 2 Hz. The
[ESP] transiciones de una frecuencia a la siguiente se darán cada 10 segundos
[ENG] change from one frequency to the next happens every 10 seconds

    while(1) {
    			// [ESP] Cada pulsacion cambio el tiempo_alto y tiempo_bajo del led rojo:
    			// [ENG] Each press changes the high and low times of the red LED:
    			if ( flag_segundo )//[ESP] flag_segundo deberia comenzar en false pero por algun problema en placa/rebote comienza en true / [ENG] flag_segundo should start as false, but it starts as true due to some board/bounce issue
    			{
    				flag_segundo = false;
    				porcentaje += 0.1;

    				///// [ESP] poner N///como contador que cuenta cantidad de veces que entramos en este bloque
    				///// [ENG] use N as a counter of how many times this block runs
   					if(porcentaje >= 1.0)
    					porcentaje = 0.1;

   					tiempo_alto = periodo * porcentaje;
   					timer_led.stop();
   					timer_led.setTiempo(tiempo_alto);
   					timer_led.start();

   					// [ESP] flag_segs deberia comenzar en true pero por algun problema en placa/rebote comienza en false.
   					// [ENG] flag_segs should start as true, but it starts as false due to some board/bounce issue.
   					// [ESP] Explicitamente lo coloco en true / [ENG] Set it to true explicitly
   					flag_segs = true;

   					//timer_led.stop();
   					//Timer timer_led_aux(tiempo_alto, encender_led, true);
   					//timer_led_aux.start();
   					//flag_segs = true;
    			}

    			// [ESP] Cada tiempo_alto y tiempo_bajo segundos cambio de estado el led rojo:
    			// [ENG] Toggle the red LED after each high and low time:
    			if ( flag_segs )
    			{
    				flag_segs = false;
    				if( cont_pasos_tiempo == 0 )
    			 		led_rojo.toggleValor();
    			 	if( cont_pasos_tiempo == 1 )
    			 		led_rojo.toggleValor();

    			 	cont_pasos_tiempo++;

    			 	if(cont_pasos_tiempo == (periodo/1000) )//[ESP] habría que hacer (periodo/1000)/N con N cmabiando en el bloque if(flag_segundo) / [ENG] it should be (periodo/1000)/N, with N changing in the if(flag_segundo) block
    			 		cont_pasos_tiempo = 0;
    			}
    }
    return 0 ;
}




void Funcion1 (void)
{
	flag_segundo = true;
}

void encender_led (void)
{
	flag_segs = true;
}

*/

