/*
Realizar una aplicación que genere una señal cuadrada de período 1seg, cuyo
tiempo de actividad (tiempo durante el cual la señal está en estado ALTO) pueda ir
variando, desde un 10% del período hasta un 90% del período, con la opresión del
pulsador ISR conectado a la placa. Por cada opresión del pulsador, se incrementará
el tiempo de actividad en un 10%. Al llegar al 100% de la señal, se vuelve a
comenzar. Se puede probar este programa seleccionando como salida de esta señal
uno de los leds RGB de la placa (P1.0, P1.1 o P1.2)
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

	//Apago todos los leds:
	led_azul.setValor(LED_OFF);
	led_verde.setValor(LED_OFF);
	led_rojo.setValor(LED_OFF);

	//Configuro pulsador isr para interrupcion por flanco descendente
	//A 3,3V(high) es sin apretar y a 0v(low) es apretado
	//Cuando apretas, pasamos de 3,3v a 0v, --> flanco descendente --> setflanco(0,1)
	//Cuando soltas, pasamos de 0v a 3,3v --> flanco ascendente--> setflanco(1,0)
	PinInt pulsador_isr_interrupt(PULSADOR_ISR,Funcion1,1,0);

	float periodo = 10000;
	float porcentaje = 0;
	float tiempo_alto = 1000;
	float N = 0;
	//Creo un timer que ejecuta un encendido o apagado de un led cada "periodo" segundos:
	Timer timer_led ( tiempo_alto , encender_led , true );
	//Prendo el timer:
	timer_led.start();
	uint32_t cont_pasos_tiempo = 0;
	//uint32_t cant_total_pasos = (periodo/1000)/paso;
	//Timer timer_alto_bajo( , apagar_led, true );
	//timer_alto_bajo.start();

/*
 * 1.Realizar un programa que haga titilar un led. El mismo deberá encenderse y
apagarse a una frecuencia de 0,25Hz, luego 0,5Hz, luego a 1Hz, luego a 2Hz. Las
transiciones de una frecuencia a la siguiente se darán cada 10 segundos

    while(1) {
    			//Cada pulsacion cambio el tiempo_alto y tiempo_bajo del led rojo:
    			if ( flag_segundo )//flag_segundo deberia comenzar en false pero por algun problema en placa/rebote comienza en true
    			{
    				flag_segundo = false;
    				porcentaje += 0.1;

    				/////poner N///como contador que cuenta cantidad de veces que entramos en este bloque
   					if(porcentaje >= 1.0)
    					porcentaje = 0.1;

   					tiempo_alto = periodo * porcentaje;
   					timer_led.stop();
   					timer_led.setTiempo(tiempo_alto);
   					timer_led.start();

   					//flag_segs deberia comenzar en true pero por algun problema en placa/rebote comienza en false.
   					//Explicitamente lo coloco en true
   					flag_segs = true;

   					//timer_led.stop();
   					//Timer timer_led_aux(tiempo_alto, encender_led, true);
   					//timer_led_aux.start();
   					//flag_segs = true;
    			}

    			//Cada tiempo_alto y tiempo_bajo segundos cambio de estado el led rojo:
    			if ( flag_segs )
    			{
    				flag_segs = false;
    				if( cont_pasos_tiempo == 0 )
    			 		led_rojo.toggleValor();
    			 	if( cont_pasos_tiempo == 1 )
    			 		led_rojo.toggleValor();

    			 	cont_pasos_tiempo++;

    			 	if(cont_pasos_tiempo == (periodo/1000) )//habría que hacer (periodo/1000)/N con N cmabiando en el bloque if(flag_segundo)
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

