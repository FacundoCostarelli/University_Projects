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

/* 3. Modificar el programa anterior de manera de que el sistema se apague o se
prenda cuando el interruptor del stick (el mismo que se utiliza para cambiar de color)
se mantenga presionado por 5 segundos. Para contar el tiempo usar las
interrupciones por flanco ascendente y descendente que genera el pulsador. Activar
la cuenta de tiempo con el flanco descendente, y si cuando llega el flanco
ascendente no pasaron 5 segundos, detener la cuenta de tiempo y cambiar el color
del led.*/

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
#define	PULSADOR_USR	0,4
#define	PULSADOR_ISR	0,12
#define COLOR_ROJO  0
#define COLOR_AZUL  1
#define COLOR_VERDE 2

//Prototipos de funciones de interrupcion
void do_nothing(void);
void Funcion1 ( void );
void control_sistema(void);
void Funcion2 ( void );
void encender_led ( void );

//Flags globales para funciones de interrupcion
bool flag_segundo = false, flag_segs = false, flag_sistema = true, timer_system_running = false;

//Variable contador global que cuenta cambios de color
uint8_t flag_cambio_color = 0;
//Variable global que tiene el tiempo de demora de encendido o apagado del sistema
uint32_t t_sistema = 5000;

//Creo un objeto global del tipo timer que cuenta 5 segundos y no dispara ninguna funcion de interrupcion una vez pasado ese tiempo
//solo recarga y repite temporizacion
Timer timer_sistema(t_sistema, do_nothing, false);

//Variable global que cuenta ticks mientras el sistema está corriendo o encendido
//Es declarado como extern en Timer.cpp en linea 14 y utilizada en linea 73 del metodo callback
//Descomentar dichas lineas para que funcione correctamente
uint32_t t_ticks_running = 0;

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

	//Configuro pulsador isr para interrupcion por flanco descendente y pulsador usr pero por ambos flancos
	//A 3,3V(high) es sin apretar y a 0v(low) es apretado
	//Cuando apretas, pasamos de 3,3v a 0v, --> flanco descendente --> setflanco(0,1)
	//Cuando soltas, pasamos de 0v a 3,3v --> flanco ascendente--> setflanco(1,0)
	//Pulsador isr cambia frecuencia de trabajo del led
	//Pulsador usr cambia color de led si tiempo presionado < 5 seg, sino si es > 5 seg, apaga o enciende el sistema
	PinInt pulsador_isr_interrupt(PULSADOR_ISR,Funcion2,0,1);
	PinInt pulsador_usr_interrupt(PULSADOR_USR,Funcion1,1,1);

	//Variable periodo de actividad de un led que refiere a una frecuencia por default de 1/4 seg = 0.25Hz
	uint32_t periodo = 4000;
	//Contador que cuenta cantidad de ciclos o veces que se aprieta pulsado isr. Cuenta cantidad de veces que se cambia la frecuencia de trabajo del led
	uint8_t cont_ciclos = 0;
	//Creo un timer que ejecuta un encendido o apagado de un led cada "periodo" segundos con valor por default de 4000, es decir, f = 0.25Hz:
	Timer timer_led ( periodo , encender_led , true );
	//Prendo el timer del led:
	timer_led.start();

    while(1) {

    	//Pregunto si se habiendo presionado 5 seg o más, que se le ordenó al sistema con flag_sistema. Por default sin presionar nada, comienza encendido
    	//Si es true, se ordenó encendido --> entra y ejecuta el bloque switch case de cambio de colores y de cambio de frecuencia de trabajo
    	//Si es false, se ordenó apagado --> entra en else y apaga todos los leds
    	if(flag_sistema == true)
    	{
    		//Pregunto que color de led se elegío segun flag_cambio_color: 0-->ROJO, 1-->AZUL, 2-->VERDE. Case default no hace nada
    		//Luego apago leds de colores no elegidos y hago para el led elegido, toggle de encendido/apagado segun la frecuencia elegida del timer_led
    		switch(flag_cambio_color)
			{
    			case COLOR_ROJO:

    				//Apago leds de colores no elegidos
    				led_azul.setValor(LED_OFF);
    				led_verde.setValor(LED_OFF);

    				//Pregunto si se presionó el pulsador isr. Por cada pulsacion cambio la frecuencia del led rojo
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

    				//Cada periodo segundos de timer_led cambio el estado del led rojo de ON a OFF o de OFF a ON
    				//Periodo definido por el pulsador isr o por default de variable "periodo"
  					if ( flag_segs )
  					{
    					flag_segs = false;
   						led_rojo.toggleValor();
   					}

    				break;
    			case COLOR_AZUL:

    				//Apago leds de colores no elegidos
    				led_rojo.setValor(LED_OFF);
    				led_verde.setValor(LED_OFF);

    				//Pregunto si se presionó el pulsador isr. Por cada pulsacion cambio la frecuencia del led azul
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
    				    led_azul.setValor(LED_OFF);
    				}

    				//Cada periodo segundos de timer_led cambio el estado del led azul de ON a OFF o de OFF a ON
    				//Periodo definido por el pulsador isr o por default de variable "periodo"
    				if ( flag_segs )
    				{
    				    flag_segs = false;
    				   	led_azul.toggleValor();
    				}

    				break;
    			case COLOR_VERDE:

    				//Apago leds de colores no elegidos
    				led_azul.setValor(LED_OFF);
    				led_rojo.setValor(LED_OFF);

    				//Pregunto si se presionó el pulsador isr. Por cada pulsacion cambio la frecuencia del led verde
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
    				    led_verde.setValor(LED_OFF);
    				 }

    				 //Cada periodo segundos de timer_led cambio el estado del led verde de ON a OFF o de OFF a ON
    				 //Periodo definido por el pulsador isr o por default de variable "periodo"
    				 if ( flag_segs )
    				 {
    				    flag_segs = false;
    				   	led_verde.toggleValor();
    				 }

    				break;
    			default:

    	    		break;
			}

    	}
    	else if(flag_sistema == false)
		{
    		//Apago todos los leds:
    		led_azul.setValor(LED_OFF);
    		led_verde.setValor(LED_OFF);
    		led_rojo.setValor(LED_OFF);
		}

    }
    return 0 ;
}


//Funcion de interrupcion que apaga o enciende el sistema al mantener presionado y soltar el pulsador usr, si dicha accion ejecutada
//por flanco asc y desc respectivamente, sucede durante un t >= 5 seg. Sino si t < 5 seg, entonces cambia el color del led
void Funcion1 (void)
{
	//Por default inicialmente el flag esta en false. Siempre entra al menos 1 vez al pulsar el boton usr
	//Pregunta si el flag está en false --> timer_sistema apagado. Lo enciende el timer_sistema, comienza a correr y cambia a true el flag
	//Si flag en true, el timer_sistema está actualmente corriendo y ejecuta el else if
	if(timer_system_running == false)
	{
		timer_system_running = true;
		timer_sistema.start();
	}
	//Si el timer_sistema está corriendo, obtiene un tiempo_ref = t_sistema - t_ticks_running
	//donde t_sistema = 5000 ticks y t_ticks_running cuenta ticks o veces de ejecucion de metodo callback de Timer.cpp. Puede ser mayor, igual o menor a t_sistema
	//t_ticks_running comienza conteo una vez que se presiona pulsador por flanco ascendente y frena el conteo por flanco descendendte con ademas reinicio su valor en 0
	//Si 0 <= tiempo_ref <= 5, cambia valor de flag_cambio_color para los leds. Pulsador se presiona y suelta en un bloque de tiempo menor o igual a 5seg
	//Si tiempo_ref < 0, apaga/enciende el sistema. Pulsador se presiona y suelta en un bloque de tiempo mayor a 5 seg
	//Si sistema encendido(flag_sistema = true) lo apaga al sistema. Si sistema apagado(flag_sistema = false) lo enciende al sistema
	else if(timer_system_running == true)
	{

		uint32_t tiempo_ref = t_sistema - t_ticks_running;
		t_ticks_running = 0;
		timer_sistema.stop();
		timer_system_running = false;
		if( tiempo_ref >= 0 && tiempo_ref <= t_sistema)
		{
			flag_cambio_color++;
			if (flag_cambio_color >= 3)
			{
				flag_cambio_color = 0;
			}

		}
		else
		{
			if(flag_sistema == true)
				flag_sistema = false;
			else if( flag_sistema == false)
				flag_sistema = true;
		}

	}

}

//Funcion de interrupcion que no hace nada
void do_nothing(void) {}

//Funcion de interrupcion que cambia el flag_segundo segun pulsador isr
void Funcion2 (void)
{
	flag_segundo = true;
}

//Funcion de interrupcion que cambia flag_segs toggleando led segun timer_led
void encender_led (void)
{
	flag_segs = true;
}

*/


