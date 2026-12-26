/*
 * Systick.cpp
 *
 *  Created on: 29 jul. 2024
 *      Author: chor
 */
/* [ESP] Instala y llama a la función que atiende el SysTick.
 * [ENG] Installs and calls the function that serves the SysTick. */

#include <Systick.h>

void (*funcSystick) (void) = nullptr;

void SysTick_Handler (void)
{
	if ( funcSystick != nullptr )
		funcSystick();
}

void InstallSystick ( void ( *func ) (void) )
{
	funcSystick = func;
}
