/*
 * DR_Init.c
 *
 *  Created on: 8 ago. 2021
 *      Author: chor
 */
/* [ESP] Inicialización del reloj y del hardware de la placa.
 * [ENG] Clock and board hardware initialization. */

#include <LPC845.h>
#include <DR_Init.h>
#include <Timer.h>
#include <serialCom.h>

// [ESP] Genero una funcion a partir de un puntero a función que llame a esa posición de memoria:
// [ENG] Build a function from a function pointer that calls that memory address:
void (*fro_set_frec) (int ) = FRO_SET_FRECUENCY_FUNC;

gpio_out *ledR = nullptr;
gpio_out *ledG = nullptr;
gpio_out *ledB = nullptr;

gpio_in *swUsr = nullptr;
gpio_in *swIsp = nullptr;

// [ESP] Defino las 4 UARTs que tiene el LPC: / [ENG] Define the LPC's 4 UARTs:
serialCom *uart0 = nullptr ;
serialCom *uart1 = nullptr;
serialCom *uart2 = nullptr;
serialCom *uart3 = nullptr;

serialCom *puerto = nullptr;

void InicializarHW()
{
	// [ESP] Inicializo el Systick para que interrumpa cada 1mseg:
	// [ENG] Initialize the SysTick to interrupt every 1 ms:
	SYSTICK->CSR=6;				// [ESP] Habilito la interrupción del systick y selecciono como fuente del systick el fro / [ENG] Enable the SysTick interrupt and select the FRO as its source
	SYSTICK->RVR=30000-1;		// [ESP] Configuro el systick cada 1ms, le pongo -1 porque el micro tarda un tick mas en hacer el reload / [ENG] Set the SysTick to 1 ms; -1 because the micro takes one extra tick to reload
	SYSTICK->CVR=SYSTICK->RVR;	// [ESP] Hago que la primer interrupción dure lo mismo que el resto / [ENG] Make the first interrupt last as long as the rest
	SYSTICK->CSR |= 1;			// [ESP] Habilito el systick / [ENG] Enable the SysTick

	// [ESP] Inicializo las E/S de mi HW: / [ENG] Initialize my hardware's I/O:
	ledR = new gpio_out (1,2);
	ledG = new gpio_out (1,0);
	ledB = new gpio_out (1,1);

	swUsr = new gpio_in (0,4);
	swIsp = new gpio_in (0,12);

	uart0 = new serialCom(9600);
	puerto = uart0;
}

void InicializarPLL(void)
{
	// [ESP] Seteo la frecuencia del fro a 30MHz, llamando a la funcion de ROM:
	// [ENG] Set the FRO frequency to 30 MHz by calling the ROM function:
	fro_set_frec(30000);

	// [ESP] Selecciono la salida del FRO como el clk principal del sistema:
	// [ENG] Select the FRO output as the main system clock:

	SYSCON->FROOSCCTRL |= 1<<17;

	// [ESP] Refresco el registro para habilitar el clk de 30MHz:
	// [ENG] Refresh the register to enable the 30 MHz clock:
	SYSCON->FRODIRECTCLKUEN &= ~1;
	SYSCON->FRODIRECTCLKUEN |= 1;

	// [ESP] Seteo FRO como el clkSrc del PLL: / [ENG] Set the FRO as the PLL clkSrc:
	SYSCON->MAINCLKPLLSEL = 0;

	SYSCON->MAINCLKPLLUEN &= ~1;
	SYSCON->MAINCLKPLLUEN |= 1;

	// [ESP] Seteo FRO como el clkSrc del PLL: / [ENG] Set the FRO as the PLL clkSrc:
	SYSCON->SYSPLLCLKSEL = 0;

	SYSCON->SYSPLLCLKUEN &= ~1;
	SYSCON->SYSPLLCLKUEN |= 1;

	SYSCON->SYSAHBCLKDIV = 1;
}

void SysTick_Handler (void)
{
	for (int i = 0 ; i < Timer::cant_timers ; i++)
		timers[i]->callback();
}
