/* [ESP] Señal con tiempo de actividad variable, medida con un cronómetro.
 * [ENG] Signal with a variable active time, measured with a stopwatch. */
/*
 * 5.
 */

#include <cr_section_macros.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <Timer.h>
#include <LPC845.h>
#include <PinInt.h>
#include <Cronometro.h>
//#include <iostream>
//using namespace std;

//Macros
#define ON 				1
#define OFF				0
#define	LED_ON			0
#define LED_OFF			1
#define	PULSADOR_USR	0,4
#define	PULSADOR_ISR	0,12
#define PERIODO 		1000


// [ESP] Prototipos de funciones de interrupcion / [ENG] Interrupt function prototypes
void iniciar_cronometro (void);
void cambio_t_actividad (void);
void encender_led ( void );
void apagar_led (void);
void do_nothing (void);
// [ESP] Flags globales para funciones de interrupcion
// [ENG] Global flags for the interrupt functions
bool flag_actividad = false, flag_periodo = false, flag_encendido = true, flag_t_alto = false;
bool flag_chequeo = false;
bool flag_cronometro = false;
bool flag_contando = false;

//uint32_t tiempo_transcurrido = 0;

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

	// [ESP] Creo un cronometro que cuenta tiempo en alto de led
	// [ENG] Create a stopwatch that measures the LED high time
	Cronometro mi_chrono(PERIODO, do_nothing);
	// [ESP] Creo un objeto gpio_in asociando Pin 1 de puerto 0
	// [ENG] Create a gpio_in object for port 0, pin 1
	gpio_in P0_pin1(0,1);// [ESP] estado bajo led apagado / [ENG] low state: LED off
	// [ESP] Creo un objeto gpio_out asociado a Pin 6 de puerto 0
	// [ENG] Create a gpio_out object for port 0, pin 6
	gpio_out P0_pin6(0,6);// [ESP] estado alto led encendido / [ENG] high state: LED on
	P0_pin6.setValor(OFF);

	PinInt INT_P0_pin1(0,1, iniciar_cronometro,1,1);

    while(1)
    {
    	// [ESP] Enciendo los timers cada vez que se enciende el led
    	// [ENG] Start the timers each time the LED turns on
		if(flag_encendido)
		{
			flag_encendido = false;
			timer_alto_bajo.setTiempo(tiempo_alto);
			timer_led.start();
			timer_alto_bajo.start();
			//mi_chrono.startCronometro();
			P0_pin6.setValor(ON);

		}

		// [ESP] Apaga el led despues de x tiempo de actividad
		// [ENG] Turn off the LED after the active time
		if(flag_t_alto)
		{
			led_azul.setValor(LED_OFF);
			timer_alto_bajo.stop();
			flag_t_alto = false;
			//mi_chrono.stopCronometro();
			P0_pin6.setValor(OFF);

			/*if( mi_chrono.getTiempoTranscurrido() == tiempo_alto )
			{
				flag_chequeo = true;
			}
			*/

		}

		if(flag_cronometro == true)
		{
			mi_chrono.stopCronometro();
			flag_contando = false;
			if( mi_chrono.getTiempoTranscurrido() == tiempo_alto )
			{
				flag_chequeo = true;
			}
		}
		else if(flag_cronometro == false && flag_contando == false)
		{
				mi_chrono.startCronometro();
				flag_contando = true;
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


void iniciar_cronometro (void)
{
	if( flag_cronometro == false )
		flag_cronometro = true;
	else
		flag_cronometro = false;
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

void do_nothing (void) {}
