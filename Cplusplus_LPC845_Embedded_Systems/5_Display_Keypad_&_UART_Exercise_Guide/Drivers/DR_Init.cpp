/*
 * DR_Init.c
 *
 *  Created on: 8 ago. 2021
 *      Author: chor
 */
/* [ESP] Inicialización del reloj y del hardware de la placa.
 * [ENG] Clock and board hardware initialization. */

#include <DR_Init.h>


// [ESP] Genero una funcion a partir de un puntero a función que llame a esa posición de memoria:
// [ENG] Build a function from a function pointer that calls that memory address:
void (*fro_set_frec) (int ) = FRO_SET_FRECUENCY_FUNC;

gpio_out *ledR;
gpio_out *ledG;
gpio_out *ledB;

gpio_in *swUsr;
gpio_in *swIsp;

void InicializarHW()
{
	InicializarPLL();
	// [ESP] Inicializo el Systick para que interrumpa cada 1mseg:
	// [ENG] Initialize the SysTick to interrupt every 1 ms:
	SYSTICK->CSR=6;				// [ESP] Habilito la interrupción del systick y selecciono como fuente del systick el fro / [ENG] Enable the SysTick interrupt and select the FRO as its source
	SYSTICK->RVR=30000-1;		// [ESP] Configuro el systick cada 1ms, le pongo -1 porque el micro tarda un tick mas en hacer el reload / [ENG] Set the SysTick to 1 ms; -1 because the micro takes one extra tick to reload
	SYSTICK->CVR=SYSTICK->RVR;	// [ESP] Hago que la primer interrupción dure lo mismo que el resto / [ENG] Make the first interrupt last as long as the rest
	SYSTICK->CSR |= 1;			// [ESP] Habilito el systick / [ENG] Enable the SysTick

	// [ESP] Pongo la recorrida de los perifericosTemporizados en el systick:
	// [ENG] Walk through the timed peripherals in the SysTick:
	InstallSystick (recorridoPTs);

	// [ESP] Inicializo las E/S de mi HW: / [ENG] Initialize my hardware's I/O:
	ledR = new gpio_out (1,2);
	ledG = new gpio_out (1,0);
	ledB = new gpio_out (1,1);

	swUsr = new gpio_in (0,4);
	swIsp = new gpio_in (0,12);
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

void recorridoPTs (void)
{
	for (int i = 0 ; i < PerifericoTemporizado::cant_pt ; i++)
		perifericosTemp[i]->callback();
}
