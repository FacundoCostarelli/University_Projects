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

/* [ESP] 3. Modificar el programa anterior de manera de que el sistema se apague o se
prenda cuando el interruptor del stick (el mismo que se utiliza para cambiar de color)
se mantenga presionado por 5 segundos. Para contar el tiempo usar las
interrupciones por flanco ascendente y descendente que genera el pulsador. Activar
la cuenta de tiempo con el flanco descendente, y si cuando llega el flanco
ascendente no pasaron 5 segundos, detener la cuenta de tiempo y cambiar el color
del led.
   [ENG] 3. Modify the previous program so that the system turns off or on
   when the stick switch (the one that changes the color) is held for 5 seconds.
   Use the rising- and falling-edge interrupts of the push button to measure time.
   Start timing on the falling edge; if the rising edge arrives before
   5 seconds, stop timing and change the LED color.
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
#define	PULSADOR_USR	0,4
#define	PULSADOR_ISR	0,12
#define COLOR_ROJO  0
#define COLOR_AZUL  1
#define COLOR_VERDE 2

// [ESP] Prototipos de funciones de interrupcion / [ENG] Interrupt function prototypes
void do_nothing(void);
void Funcion1 ( void );
void control_sistema(void);
void Funcion2 ( void );
void encender_led ( void );

// [ESP] Flags globales para funciones de interrupcion / [ENG] Global flags for the interrupt functions
bool flag_segundo = false, flag_segs = false, flag_sistema = true, timer_system_running = false;

// [ESP] Variable contador global que cuenta cambios de color / [ENG] Global variable that counts color changes
uint8_t flag_cambio_color = 0;
// [ESP] Variable global que tiene el tiempo de demora de encendido o apagado del sistema
// [ENG] Global variable with the time needed to turn the system on or off
uint32_t t_sistema = 5000;

// [ESP] Creo un objeto global del tipo timer que cuenta 5 segundos y no dispara ninguna funcion de interrupcion una vez pasado ese tiempo
// [ENG] Global timer that counts 5 seconds and triggers no interrupt function when it ends;
// [ESP] solo recarga y repite temporizacion / [ENG] it only reloads and repeats
Timer timer_sistema(t_sistema, do_nothing, false);

// [ESP] Variable global que cuenta ticks mientras el sistema está corriendo o encendido
// [ENG] Global variable that counts ticks while the system is running
// [ESP] Es declarado como extern en Timer.cpp en linea 14 y utilizada en linea 73 del metodo callback
// [ENG] It is declared extern in Timer.cpp and used in its callback method
// [ESP] Descomentar dichas lineas para que funcione correctamente / [ENG] Uncomment those lines for this to work
uint32_t t_ticks_running = 0;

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

	// [ESP] Configuro pulsador isr para interrupcion por flanco descendente y pulsador usr pero por ambos flancos
	// [ENG] Set the ISR button to interrupt on the falling edge, and the USR button on both edges
	// [ESP] A 3,3V(high) es sin apretar y a 0v(low) es apretado
	// [ENG] 3.3 V (high) means released and 0 V (low) means pressed
	// [ESP] Cuando apretas, pasamos de 3,3v a 0v, --> flanco descendente --> setflanco(0,1)
	// [ENG] On press: from 3.3 V to 0 V --> falling edge --> setflanco(0,1)
	// [ESP] Cuando soltas, pasamos de 0v a 3,3v --> flanco ascendente--> setflanco(1,0)
	// [ENG] On release: from 0 V to 3.3 V --> rising edge --> setflanco(1,0)
	// [ESP] Pulsador isr cambia frecuencia de trabajo del led / [ENG] The ISR button changes the LED frequency
	// [ESP] Pulsador usr cambia color de led si tiempo presionado < 5 seg, sino si es > 5 seg, apaga o enciende el sistema
	// [ENG] The USR button changes the LED color if held < 5 s; if held > 5 s, it turns the system off or on
	PinInt pulsador_isr_interrupt(PULSADOR_ISR,Funcion2,0,1);
	PinInt pulsador_usr_interrupt(PULSADOR_USR,Funcion1,1,1);

	// [ESP] Variable periodo de actividad de un led que refiere a una frecuencia por default de 1/4 seg = 0.25Hz
	// [ENG] LED period variable; the default frequency is 1/4 s = 0.25 Hz
	uint32_t periodo = 4000;
	// [ESP] Contador que cuenta cantidad de ciclos o veces que se aprieta pulsado isr. Cuenta cantidad de veces que se cambia la frecuencia de trabajo del led
	// [ENG] Counts cycles or ISR button presses, that is, how many times the LED frequency changes
	uint8_t cont_ciclos = 0;
	// [ESP] Creo un timer que ejecuta un encendido o apagado de un led cada "periodo" segundos con valor por default de 4000, es decir, f = 0.25Hz:
	// [ENG] Create a timer that turns an LED on or off every "periodo", 4000 by default, that is, f = 0.25 Hz:
	Timer timer_led ( periodo , encender_led , true );
	// [ESP] Prendo el timer del led / [ENG] Start the LED timer:
	timer_led.start();

    while(1) {

    	// [ESP] Pregunto si se habiendo presionado 5 seg o más, que se le ordenó al sistema con flag_sistema. Por default sin presionar nada, comienza encendido
    	// [ENG] Check what flag_sistema ordered after a press of 5 s or more. By default the system starts on
    	// [ESP] Si es true, se ordenó encendido --> entra y ejecuta el bloque switch case de cambio de colores y de cambio de frecuencia de trabajo
    	// [ENG] If true, it was turned on --> run the switch block that changes color and frequency
    	// [ESP] Si es false, se ordenó apagado --> entra en else y apaga todos los leds
    	// [ENG] If false, it was turned off --> go to the else branch and turn off all the LEDs
    	if(flag_sistema == true)
    	{
    		// [ESP] Pregunto que color de led se elegío segun flag_cambio_color: 0-->ROJO, 1-->AZUL, 2-->VERDE. Case default no hace nada
    		// [ENG] Check the color chosen by flag_cambio_color: 0-->RED, 1-->BLUE, 2-->GREEN. The default case does nothing
    		// [ESP] Luego apago leds de colores no elegidos y hago para el led elegido, toggle de encendido/apagado segun la frecuencia elegida del timer_led
    		// [ENG] Then turn off the other LEDs and toggle the chosen one at the timer_led frequency
    		switch(flag_cambio_color)
			{
    			case COLOR_ROJO:

    				// [ESP] Apago leds de colores no elegidos / [ENG] Turn off the LEDs that were not chosen
    				led_azul.setValor(LED_OFF);
    				led_verde.setValor(LED_OFF);

    				// [ESP] Pregunto si se presionó el pulsador isr. Por cada pulsacion cambio la frecuencia del led rojo
    				// [ENG] Check the ISR button. Each press changes the red LED frequency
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

    				// [ESP] Cada periodo segundos de timer_led cambio el estado del led rojo de ON a OFF o de OFF a ON
    				// [ENG] Toggle the red LED every timer_led period
    				// [ESP] Periodo definido por el pulsador isr o por default de variable "periodo"
    				// [ENG] The period is set by the ISR button or by the default value of "periodo"
  					if ( flag_segs )
  					{
    					flag_segs = false;
   						led_rojo.toggleValor();
   					}

    				break;
    			case COLOR_AZUL:

    				// [ESP] Apago leds de colores no elegidos / [ENG] Turn off the LEDs that were not chosen
    				led_rojo.setValor(LED_OFF);
    				led_verde.setValor(LED_OFF);

    				// [ESP] Pregunto si se presionó el pulsador isr. Por cada pulsacion cambio la frecuencia del led azul
    				// [ENG] Check the ISR button. Each press changes the blue LED frequency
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

    				// [ESP] Cada periodo segundos de timer_led cambio el estado del led azul de ON a OFF o de OFF a ON
    				// [ENG] Toggle the blue LED every timer_led period
    				// [ESP] Periodo definido por el pulsador isr o por default de variable "periodo"
    				// [ENG] The period is set by the ISR button or by the default value of "periodo"
    				if ( flag_segs )
    				{
    				    flag_segs = false;
    				   	led_azul.toggleValor();
    				}

    				break;
    			case COLOR_VERDE:

    				// [ESP] Apago leds de colores no elegidos / [ENG] Turn off the LEDs that were not chosen
    				led_azul.setValor(LED_OFF);
    				led_rojo.setValor(LED_OFF);

    				// [ESP] Pregunto si se presionó el pulsador isr. Por cada pulsacion cambio la frecuencia del led verde
    				// [ENG] Check the ISR button. Each press changes the green LED frequency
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

    				 // [ESP] Cada periodo segundos de timer_led cambio el estado del led verde de ON a OFF o de OFF a ON
    				 // [ENG] Toggle the green LED every timer_led period
    				 // [ESP] Periodo definido por el pulsador isr o por default de variable "periodo"
    				 // [ENG] The period is set by the ISR button or by the default value of "periodo"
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
    		// [ESP] Apago todos los leds / [ENG] Turn off all the LEDs:
    		led_azul.setValor(LED_OFF);
    		led_verde.setValor(LED_OFF);
    		led_rojo.setValor(LED_OFF);
		}

    }
    return 0 ;
}


// [ESP] Funcion de interrupcion que apaga o enciende el sistema al mantener presionado y soltar el pulsador usr, si dicha accion ejecutada
// [ENG] Interrupt function that turns the system off or on when the USR button is held and released
// [ESP] por flanco asc y desc respectivamente, sucede durante un t >= 5 seg. Sino si t < 5 seg, entonces cambia el color del led
// [ENG] for t >= 5 s. If t < 5 s, it changes the LED color
void Funcion1 (void)
{
	// [ESP] Por default inicialmente el flag esta en false. Siempre entra al menos 1 vez al pulsar el boton usr
	// [ENG] The flag starts as false, so this always runs at least once when the USR button is pressed
	// [ESP] Pregunta si el flag está en false --> timer_sistema apagado. Lo enciende el timer_sistema, comienza a correr y cambia a true el flag
	// [ENG] If the flag is false, timer_sistema is off: start it and set the flag to true
	// [ESP] Si flag en true, el timer_sistema está actualmente corriendo y ejecuta el else if
	// [ENG] If the flag is true, timer_sistema is running and the else if is executed
	if(timer_system_running == false)
	{
		timer_system_running = true;
		timer_sistema.start();
	}
	// [ESP] Si el timer_sistema está corriendo, obtiene un tiempo_ref = t_sistema - t_ticks_running
	// [ENG] If timer_sistema is running, compute tiempo_ref = t_sistema - t_ticks_running
	// [ESP] donde t_sistema = 5000 ticks y t_ticks_running cuenta ticks o veces de ejecucion de metodo callback de Timer.cpp. Puede ser mayor, igual o menor a t_sistema
	// [ENG] where t_sistema = 5000 ticks and t_ticks_running counts the calls to the Timer.cpp callback. It can be above, equal to or below t_sistema
	// [ESP] t_ticks_running comienza conteo una vez que se presiona pulsador por flanco ascendente y frena el conteo por flanco descendendte con ademas reinicio su valor en 0
	// [ENG] t_ticks_running starts on one button edge, stops on the other one and is then reset to 0
	// [ESP] Si 0 <= tiempo_ref <= 5, cambia valor de flag_cambio_color para los leds. Pulsador se presiona y suelta en un bloque de tiempo menor o igual a 5seg
	// [ENG] If 0 <= tiempo_ref <= 5, change flag_cambio_color: the button was held for 5 s or less
	// [ESP] Si tiempo_ref < 0, apaga/enciende el sistema. Pulsador se presiona y suelta en un bloque de tiempo mayor a 5 seg
	// [ENG] If tiempo_ref < 0, turn the system off or on: the button was held for more than 5 s
	// [ESP] Si sistema encendido(flag_sistema = true) lo apaga al sistema. Si sistema apagado(flag_sistema = false) lo enciende al sistema
	// [ENG] If the system is on (flag_sistema = true), turn it off; if it is off (flag_sistema = false), turn it on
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

// [ESP] Funcion de interrupcion que no hace nada / [ENG] Interrupt function that does nothing
void do_nothing(void) {}

// [ESP] Funcion de interrupcion que cambia el flag_segundo segun pulsador isr
// [ENG] Interrupt function that changes flag_segundo when the ISR button is pressed
void Funcion2 (void)
{
	flag_segundo = true;
}

// [ESP] Funcion de interrupcion que cambia flag_segs toggleando led segun timer_led
// [ENG] Interrupt function that changes flag_segs to toggle the LED with timer_led
void encender_led (void)
{
	flag_segs = true;
}

*/


