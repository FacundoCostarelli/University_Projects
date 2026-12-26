/*
 * main6.cpp
 *
 *  Created on: 27 oct. 2024
 *      Author: Facun
 */
/* [ESP] Configuración inicial del teclado, los pulsadores y los leds.
 * [ENG] Initial setup of the keypad, buttons and LEDs. */
/*
#include <cr_section_macros.h>
#include <DigitalInput.h>
#include "gpio_in.h"
#include "gpio_out.h"
#include "DR_Init.h"
#include "PinInt.h"
#include "Timer.h"
#include "LPC845.h"
#include "Teclado.h"
#include <serialCom.h>

uint8_t strlen_uint8_t(const uint8_t * ptr_str);

// [ESP] Teclas teclado matricial / [ENG] Matrix keypad keys:
// [ESP] FILAS (ENTRADAS): P0.8, P0.30 y P0.31 / [ENG] ROWS (INPUTS): P0.8, P0.30 and P0.31
#define	FILA0	0,8
#define	FILA1	0,31
#define	FILA2	0,30
#define FILA3   0,29

// [ESP] COLUMNAS (SALIDAS): P0.27 y P0.28 / [ENG] COLUMNS (OUTPUTS): P0.27 and P0.28
#define	COL0	0,27
#define	COL1	0,28
#define COL2    0,26
// [ESP] SALIDAS / [ENG] OUTPUTS:
#define	LED0	1,0
#define	LED1	1,1
#define	LED2	1,2
#define	LED3	0,1

int main(void) {

	uint8_t tecla;
	InicializarHW ();
    //InicializarPLL ();
// [ESP] Declaro los gpio que voy a usar para filas y columnas:
// [ENG] Declare the GPIOs used for rows and columns:
	gpio_in fila0 ( FILA0 );
	gpio_in fila1 ( FILA1 );
	gpio_in fila2 ( FILA2 );
	gpio_in fila3 ( FILA3 );
	fila0.setMODE(gpio_in::MODE_PULLUP);
	fila1.setMODE(gpio_in::MODE_PULLUP);
	fila2.setMODE(gpio_in::MODE_PULLUP);
	fila3.setMODE(gpio_in::MODE_PULLUP);

	gpio_in* filas = new gpio_in[4];
	filas[0] = fila0;
	filas[1] = fila1;
	filas[2] = fila2;
	filas[3] = fila3;

	gpio_out col0 ( COL0 );
	gpio_out col1 ( COL1 );
	gpio_out col2 ( COL2 );
	gpio_out* columnas = new gpio_out[3];
	columnas[0] = col0;
	columnas[1] = col1;
	columnas[2] = col2;

	Teclado teclado1 ( filas , 4 , columnas , 3 );

	DigitalInput pulsador1 (0,12);
	DigitalInput pulsador2 (0,4);

	gpio_out led0( LED0 );
	gpio_out led1( LED1 );
	gpio_out led2( LED2 );
	gpio_out led3( LED3 );

	while(1)
	{

	}
	return 0 ;
}


uint8_t strlen_uint8_t(const uint8_t * ptr_str)
{
	uint8_t cont = 0;
	while(ptr_str[cont] != 0)
		cont++;

	return cont;

}

*/
