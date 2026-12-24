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


//Prototipos de funciones de interrupcion
void iniciar_cronometro (void);
void cambio_t_actividad (void);
void encender_led ( void );
void apagar_led (void);
void do_nothing (void);
//Flags globales para funciones de interrupcion
bool flag_actividad = false, flag_periodo = false, flag_encendido = true, flag_t_alto = false;
bool flag_chequeo = false;
bool flag_cronometro = false;
bool flag_contando = false;

//uint32_t tiempo_transcurrido = 0;

int main(void)
{
    //Inicializo la placa y configuro clock para perifericos
	Inicializar();

    //Configuro los pulsadores como entradas gpio
	gpio_in pulsador_usr(0,4);
	gpio_in pulsador_isr(0,12);

    //Configuro los leds como salidas gpio
	gpio_out led_azul(1,1);
	gpio_out led_verde(1,0);
	gpio_out led_rojo(1,2);

	//Apago los leds rojo y verde, y prendo el led azul:
	led_azul.setValor(LED_ON);
	led_verde.setValor(LED_OFF);
	led_rojo.setValor(LED_OFF);

	//Creo la variable que voy a usar para controlar el tiempo de actividad:
	uint32_t tiempo_alto = 100;

	//Configuro pulsador isr para cambiar el tiempo de actividad por flanco ascendente
	PinInt pulsador_isr_interrupt(PULSADOR_ISR , cambio_t_actividad , 0 , 1);

	//Creo un timer que prende el led cada periodo segundos:
	Timer timer_led (PERIODO, encender_led, true);

	//Creo un timer que apaga el led cada x tiempo de actividad:
	Timer timer_alto_bajo (tiempo_alto, apagar_led, true);

	//Creo un cronometro que cuenta tiempo en alto de led
	Cronometro mi_chrono(PERIODO, do_nothing);
	//Creo un objeto gpio_in asociando Pin 1 de puerto 0
	gpio_in P0_pin1(0,1);//estado bajo led apagado
	//Creo un objeto gpio_out asociado a Pin 6 de puerto 0
	gpio_out P0_pin6(0,6);//estado alto led encendido
	P0_pin6.setValor(OFF);

	PinInt INT_P0_pin1(0,1, iniciar_cronometro,1,1);

    while(1)
    {
    	//Enciendo los timers cada vez que se enciende el led
		if(flag_encendido)
		{
			flag_encendido = false;
			timer_alto_bajo.setTiempo(tiempo_alto);
			timer_led.start();
			timer_alto_bajo.start();
			//mi_chrono.startCronometro();
			P0_pin6.setValor(ON);

		}

		//Apaga el led despues de x tiempo de actividad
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
		//Cada periodo segundos prende el led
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

		//Cambia el tiempo de actividad del led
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

//Funciones de los timers e interrupcion, solamente cambian el valor de su respectiva flag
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
