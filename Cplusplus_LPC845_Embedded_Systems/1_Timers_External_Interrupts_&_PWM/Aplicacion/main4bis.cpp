/*
 * [ESP] 4.Realizar una aplicación que genere una señal cuadrada de período 1seg, cuyo
 * tiempo de actividad (tiempo durante el cual la señal está en estado ALTO) pueda ir
 * variando, desde un 10% del período hasta un 90% del período, con la opresión del
 * pulsador ISR conectado a la placa. Por cada opresión del pulsador, se incrementará
 * el tiempo de actividad en un 10%. Al llegar al 100% de la señal, se vuelve a
 * comenzar. Se puede probar este programa seleccionando como salida de esta señal
 * uno de los leds RGB de la placa (P1.0, P1.1 o P1.2)
 * [ENG] 4. Write an application that generates a square wave with a 1 s period, whose
 * active time (time in the HIGH state) goes from 10% to 90% of the period
 * by pressing the ISR button on the board. Each press adds 10% to the active
 * time; on reaching 100% it starts over. The program can be tested using one
 * of the board's RGB LEDs as the output (P1.0, P1.1 or P1.2)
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
#define	LED_ON			0
#define LED_OFF			1
#define	PULSADOR_USR	0,4
#define	PULSADOR_ISR	0,12
#define PERIODO 		1000

// [ESP] Prototipos de funciones de interrupcion / [ENG] Interrupt function prototypes
void cambio_t_actividad (void);
void encender_led ( void );
void apagar_led (void);

// [ESP] Flags globales para funciones de interrupcion / [ENG] Global flags for the interrupt functions
bool flag_actividad = false, flag_periodo = false, flag_encendido = true, flag_t_alto = false;


int main(void)
{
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

	// [ESP] Apago los leds rojo y verde, y prendo el led azul:
	// [ENG] Turn off the red and green LEDs and turn on the blue one:
	led_azul.setValor(LED_ON);
	led_verde.setValor(LED_OFF);
	led_rojo.setValor(LED_OFF);

	// [ESP] Creo la variable que voy a usar para controlar el tiempo de actividad:
	// [ENG] Variable that controls the active time:
	uint32_t tiempo_alto = 100;

	// [ESP] Configuro pulsador isr para cambiar el tiempo de actividad por flanco ascendente
	// [ENG] Set the ISR button to change the active time on the rising edge
	PinInt pulsador_isr_interrupt(PULSADOR_ISR , cambio_t_actividad , 0 , 1);

	// [ESP] Creo un timer que prende el led cada periodo segundos:
	// [ENG] Create a timer that turns on the LED every period:
	Timer timer_led (PERIODO, encender_led, true);

	// [ESP] Creo un timer que apaga el led cada x tiempo de actividad:
	// [ENG] Create a timer that turns off the LED after the active time:
	Timer timer_alto_bajo (tiempo_alto, apagar_led, true);

    while(1)
    {
    	// [ESP] Enciendo los timers cada vez que se enciende el led / [ENG] Start the timers each time the LED turns on
		if(flag_encendido)
		{
			flag_encendido = false;
			timer_alto_bajo.setTiempo(tiempo_alto);
			timer_led.start();
			timer_alto_bajo.start();
		}

		// [ESP] Apaga el led despues de x tiempo de actividad / [ENG] Turn off the LED after the active time
		if(flag_t_alto)
		{
			led_azul.setValor(LED_OFF);
			timer_alto_bajo.stop();
			flag_t_alto = false;
		}

		// [ESP] Cada periodo segundos prende el led / [ENG] Turn on the LED every period
		if(flag_periodo)
		{
			if(!flag_encendido)
			{
				flag_encendido = true;
				flag_periodo = false;
				led_azul.setValor(LED_ON);
				timer_led.stop();
			}
		}

		// [ESP] Cambia el tiempo de actividad del led / [ENG] Change the LED active time
		if(flag_actividad)
		{
			flag_actividad = false;
			tiempo_alto += 100;
			if(tiempo_alto == PERIODO)
				tiempo_alto = 100;
		}
    }

    return 0 ;
}


// [ESP] Funciones de los timers e interrupcion, solamente cambian el valor de su respectiva flag
// [ENG] Timer and interrupt functions: they only change their own flag
void cambio_t_actividad (void)
{
	flag_actividad = true;
}

void encender_led (void)
{
	flag_periodo = true;
}

void apagar_led (void)
{
	flag_t_alto = true;
}
*/
