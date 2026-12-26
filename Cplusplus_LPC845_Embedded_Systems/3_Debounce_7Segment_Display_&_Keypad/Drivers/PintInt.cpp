/*
 * PinInt.cpp
 *
 *  Created on: 5 jun. 2023
 *      Author: chor
 */
/* [ESP] Configuración y handlers de las interrupciones de pin.
 * [ENG] Setup and handlers of the pin interrupts. */

#include <PinInt.h>

void (*PinInt::handlers[8]) (void) = {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr};

uint8_t PinInt::cant_ints = 0;

void PININT0_IRQHandler (void)
{
	INT_EXT->IST |= 1;
	if ( PinInt::handlers[0] != nullptr )
		PinInt::handlers[0]();
}

void PININT1_IRQHandler ( void )
{
	INT_EXT->IST |= 2;
	if ( PinInt::handlers[1] != nullptr )
		PinInt::handlers[1]();

}

void PININT2_IRQHandler ( void )
{
	INT_EXT->IST |= 4;
	if ( PinInt::handlers[2] != nullptr )
		PinInt::handlers[2]();

}

void PININT3_IRQHandler ( void )
{
	INT_EXT->IST |= 8;
	if ( PinInt::handlers[3] != nullptr )
		PinInt::handlers[3]();

}

void PININT4_IRQHandler ( void )
{
	INT_EXT->IST |= 0x10;
	if ( PinInt::handlers[4] != nullptr )
		PinInt::handlers[4]();

}

void PININT5_IRQHandler ( void )
{
	INT_EXT->IST |= 0x20;
	if ( PinInt::handlers[5] != nullptr )
		PinInt::handlers[5]();

}

void PININT6_IRQHandler ( void )
{
	INT_EXT->IST |= 0x40;
	if ( PinInt::handlers[6] != nullptr )
		PinInt::handlers[6]();

}

void PININT7_IRQHandler ( void )
{
	INT_EXT->IST |= 0x80;
	if ( PinInt::handlers[7] != nullptr )
		PinInt::handlers[7]();

}

PinInt::PinInt( uint8_t port , uint8_t pin , void (*handler) (void) , uint8_t asc_on , uint8_t desc_on , uint8_t alto_on , uint8_t bajo_on )
{
	if ( cant_ints > 7 )
		cant_ints = 0;

	fuente = cant_ints;
	cant_ints++;

	// [ESP] Pongo la función de interrupción en el vector:
	// [ENG] Store the interrupt function in the vector:
	handlers[fuente] = handler;

	// [ESP] Habilito el clk del perisferico PIN INTERRUPT
	// [ENG] Enable the PIN INTERRUPT peripheral clock
	SYSCON->SYSAHBCLKCTRL0 |= 1 << 28;

	// [ESP] Fuente de interrupcion indicada por int_src
	//Tengo que poner el nro de pin que generará la interrupción:
	//P0.0 a P0.31 se los indica con los números 0 a 31
	//P1.0 a P1.31 se los indica con los números 32 a 63
	// [ENG] Interrupt source given by int_src.
	// Set the number of the pin that generates the interrupt:
	// P0.0 to P0.31 use numbers 0 to 31
	// P1.0 to P1.31 use numbers 32 to 63
	SYSCON->PINTSEL[ fuente ] = port*32 + pin;

	// [ESP] Deshabilito las interrupciones hasta que el usuario las configure:
	// [ENG] Disable the interrupts until the user configures them:
	set_flanco(asc_on,desc_on);
	set_nivel(alto_on,bajo_on);

}

PinInt::~PinInt()
{
	// [ESP] Deshabilito la interrupción en el NVIC: / [ENG] Disable the interrupt in the NVIC:
	ICER0 |= (0x01 << (24 + fuente));

	// [ESP] Deshabilito flanco y nivel de esta fuente de interrupcion:
	// [ENG] Disable edge and level detection for this interrupt source:
	set_flanco(0,0);
	set_nivel(0,0);

	handlers[fuente] = nullptr;
}

void PinInt::set_flanco (uint8_t asc_on , uint8_t desc_on )
{
	// [ESP] Si quiero habilitar alguno de los flancos lo selecciono en el registro ISEL:
	// [ENG] To enable one of the edges, select it in the ISEL register:
	if ( asc_on || desc_on )
		INT_EXT->ISEL &= ~(1<<fuente);

	// [ESP] Si el flanco ascendente está habilitado lo reflejo en el registro IENR:
	// [ENG] If the rising edge is enabled, set it in the IENR register:
	if ( asc_on )
		INT_EXT->IENR |= 1<<fuente;

	// [ESP] Si el flanco descendente está habilitado lo reflejo en el registro IENF:
	// [ENG] If the falling edge is enabled, set it in the IENF register:
	if ( desc_on )
		INT_EXT->IENF |= 1<<fuente;

	// [ESP] Por las dudas limpio el flag de estado: / [ENG] Clear the status flag just in case:
	INT_EXT->IST |= 1<<fuente;

	// [ESP] Habilito NVIC / [ENG] Enable the NVIC
	if ( asc_on || desc_on)
		ISER0 |= (1 << (24 + fuente));
}

void PinInt::set_nivel ( uint8_t alto_on , uint8_t bajo_on )
{
	// [ESP] Si quiero configurar alguno de los niveles lo selecciono en el registro ISEL:
	// [ENG] To configure one of the levels, select it in the ISEL register:
	if ( alto_on || bajo_on)
		INT_EXT->ISEL |= 1<<fuente;

	// [ESP] Si se habilita la interrupcion por nivel alto:
	// [ENG] If the high-level interrupt is enabled:
	if ( alto_on )
	{
		INT_EXT->IENR &= ~(1<<fuente);
		INT_EXT->IENF |= 1<<fuente;
	}

	// [ESP] Si se habilita la interrupcion por nivel bajo:
	// [ENG] If the low-level interrupt is enabled:
	if ( bajo_on)
	{
		INT_EXT->IENR &= ~(1<<fuente);
		INT_EXT->IENF &= ~(1<<fuente);
	}

	// [ESP] Por las dudas limpio el flag de estado: / [ENG] Clear the status flag just in case:
	INT_EXT->IST |= 1<<fuente;

	// [ESP] Habilito NVIC / [ENG] Enable the NVIC
	if ( alto_on || bajo_on)
		ISER0 |= (0x01 << (24 + fuente));
}
