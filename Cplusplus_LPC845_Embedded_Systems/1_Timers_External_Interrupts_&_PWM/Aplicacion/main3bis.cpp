/*
 * [ESP] 3. Modificar el programa anterior de manera de que el sistema se apague o se
 * prenda cuando el interruptor del stick (el mismo que se utiliza para cambiar de color)
 * se mantenga presionado por 5 segundos. Para contar el tiempo usar las
 * interrupciones por flanco ascendente y descendente que genera el pulsador. Activar
 * la cuenta de tiempo con el flanco descendente, y si cuando llega el flanco
 * ascendente no pasaron 5 segundos, detener la cuenta de tiempo y cambiar el color
 * del led.
 * [ENG] 3. Modify the previous program so that the system turns off or on
 * when the stick switch (the one that changes the color) is held for 5 seconds.
 * Use the rising- and falling-edge interrupts of the push button to measure time.
 * Start timing on the falling edge; if the rising edge arrives before
 * 5 seconds, stop timing and change the LED color.
 */

/*
#include <cr_section_macros.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <Timer.h>
#include <LPC845.h>
#include <PinInt.h>

#define	LED_ON			0
#define LED_OFF			1
#define	PULSADOR_USR	0,4
#define	PULSADOR_ISR	0,12
#define COLOR_ROJO  	0
#define COLOR_AZUL  	1
#define COLOR_VERDE 	2

void apagar_sistema (void);
void control_sistema (void);
void cambio_periodo (void);
void encender_led (void);

bool flag_periodo = false, flag_led = false, flag_sistema = true, flag_contar_segs = false, flag_encendido = true;
uint8_t flag_color = 0;

// [ESP] Creo un timer que cuenta 5 segundos y si sigue en flanco descendente apaga el sistema
// [ENG] Create a timer that counts 5 seconds and turns off the system if the button is still pressed
Timer timer_sistema(5000, apagar_sistema, false);


int main(void)
{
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
	// [ESP] Cuando apretas, pasamos de 3,3v a 0v, --> flanco descendente --> setflanco(1,0)
	// [ENG] On press: from 3.3 V to 0 V --> falling edge --> setflanco(1,0)
	// [ESP] Cuando soltas, pasamos de 0v a 3,3v --> flanco ascendente--> setflanco(0,1)
	// [ENG] On release: from 0 V to 3.3 V --> rising edge --> setflanco(0,1)
	PinInt pulsador_isr_interrupt(PULSADOR_ISR, cambio_periodo, 0, 1);
	PinInt pulsador_usr_interrupt(PULSADOR_USR, control_sistema, 1, 1);

	// [ESP] Creo una variable para controlar el periodo de encendido y apagado del led
	// [ENG] Variable that controls the LED on/off period
	uint32_t periodo = 4000;

	// [ESP] Creo un timer que ejecuta un encendido o apagado de un led cada "periodo" segundos:
	// [ENG] Create a timer that turns an LED on or off every "periodo":
	Timer timer_led (periodo, encender_led, true);

	// [ESP] Prendo el timer / [ENG] Start the timer:
	timer_led.start();

    while(1)
    {
    	if(flag_sistema == true)
    	{
    		switch(flag_color)
			{
    			case COLOR_ROJO:
    				led_azul.setValor(LED_OFF);
    				led_verde.setValor(LED_OFF);
    				// [ESP] Cada pulsacion cambio la frecuencia del led rojo / [ENG] Each press changes the red LED frequency:
    				if (flag_periodo)
    				{
    					flag_periodo = false;
    					periodo /= 2;
   						if(periodo <= 250)
							periodo = 4000;

    					timer_led.setTiempo(periodo);
    					led_rojo.setValor(LED_OFF);
    				}
    				// [ESP] Cada periodo segundos cambio de estado el led rojo / [ENG] Toggle the red LED every period:
  					if (flag_led)
  					{
  						flag_led = false;
   						led_rojo.toggleValor();
   					}
    				break;
    			case COLOR_AZUL:
    				led_rojo.setValor(LED_OFF);
    				led_verde.setValor(LED_OFF);
    				// [ESP] Cada pulsacion cambio la frecuencia del led azul / [ENG] Each press changes the blue LED frequency:
    				if (flag_periodo)
    				{
    					flag_periodo = false;
    				 	periodo /= 2;
    		 			if(periodo <= 250)
    		 				periodo = 4000;

    				    timer_led.setTiempo(periodo);
    				    led_azul.setValor(LED_OFF);
    				}
    				// [ESP] Cada periodo segundos cambio de estado el led azul / [ENG] Toggle the blue LED every period:
    				if (flag_led)
    				{
    					flag_led = false;
    				   	led_azul.toggleValor();
    				}
    				break;
    			case COLOR_VERDE:
    				led_azul.setValor(LED_OFF);
    				led_rojo.setValor(LED_OFF);
    				// [ESP] Cada pulsacion cambio la frecuencia del led verde / [ENG] Each press changes the green LED frequency:
    				if (flag_periodo)
    				{
    					flag_periodo = false;
    				    periodo /= 2;
    				   	if(periodo <= 250)
    				    	periodo = 4000;

    				   	timer_led.setTiempo(periodo);
    				    led_verde.setValor(LED_OFF);
    				 }
    				 // [ESP] Cada periodo segundos cambio de estado el led verde / [ENG] Toggle the green LED every period:
    				 if (flag_led)
    				 {
    					 flag_led = false;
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


void control_sistema (void)
{
	// [ESP] Sistema encendido / [ENG] System on
	if(flag_sistema == true)
	{
		// [ESP] Cuando usr esta en flanco descendente, se activa el timer
		// [ENG] Start the timer on the USR falling edge
		if(flag_contar_segs == false)
		{
			timer_sistema.start();
			flag_contar_segs = true;
		}
		// [ESP] Si cuando usr esta en flanco ascendente no pasaron 5 segundos, para el timer y cambia el color del led
		// [ENG] If the USR rising edge comes before 5 seconds, stop the timer and change the LED color
		else if(flag_contar_segs == true)
		{
			timer_sistema.stop();
			flag_contar_segs = false;
			// [ESP] Evita que se cambie el color del led cuando se enciende el sistema:
			// [ENG] Avoid changing the LED color when the system is turned on:
			if(flag_encendido == true)
			{
				if(flag_color < 2)
					flag_color++;
				else
					flag_color = 0;
			}
			flag_encendido = true;
		}
	}
	// [ESP] Sistema apagado / [ENG] System off
	else if (flag_sistema == false)
	{
		// [ESP] Si usr esta en flanco descendente, se activa el timer / [ENG] Start the timer on the USR falling edge
		if(flag_contar_segs == false)
		{
			timer_sistema.start();
			flag_contar_segs = true;
		}
		// [ESP] Si usr esta en flanco ascendente y no pasaron 5 segundos, se detiene el timer
		// [ENG] If the USR rising edge comes before 5 seconds, stop the timer
		else if(flag_contar_segs == true)
		{
			timer_sistema.stop();
			flag_contar_segs = false;
		}
	}
}

void apagar_sistema(void)
{
	if(flag_sistema == true)
		flag_sistema = false;
	else if( flag_sistema == false)
	{
		flag_sistema = true;
		flag_encendido = false;
	}
}

void cambio_periodo (void)
{
	flag_periodo = true;
}

void encender_led (void)
{
	flag_led = true;
}

*/

