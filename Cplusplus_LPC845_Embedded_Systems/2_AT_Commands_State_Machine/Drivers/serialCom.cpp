/*
 * serialCom.cpp
 *
 *  Created on: 10 sep. 2023
 *      Author: chor
 */
/* [ESP] Implementación de la comunicación serie por UART.
 * [ENG] UART serial communication implementation. */

#include "serialCom.h"

uint8_t serialCom::cant_uarts = 0;


extern serialCom *uart0;
extern serialCom *uart1;
extern serialCom *uart2;
extern serialCom *uart3;


serialCom::serialCom( uint32_t baudR , uint8_t pinTx , uint8_t pinRx ):bufTx(30),bufRx(30)
{
	n_uart = cant_uarts;
	cant_uarts++;
	baudrate = baudR;

	// [ESP] HABILITO LA UART: / [ENG] ENABLE THE UART:
	uint8_t shift = 14 + n_uart;
	SYSCON->SYSAHBCLKCTRL0 |= (1 << shift);

	// [ESP] Reseteo la UART: / [ENG] Reset the UART:
	SYSCON->PRESETCTRL0 &= ~(1<<shift);
	SYSCON->PRESETCTRL0 |= (1<<shift);

	// [ESP] Habilito el CLK a la SWM: / [ENG] Enable the SWM CLK:
	SYSCON->SYSAHBCLKCTRL0 |= (1<<7);

	switch ( n_uart)
	{
		case 0:
			// [ESP] CONFIGURO LA SWITCH MATRIX / [ENG] CONFIGURE THE SWITCH MATRIX
			PINASSIGN0 &= ~(0x0000FFFF);
			PINASSIGN0 |= (pinTx << 0) | (pinRx << 8);
			// [ESP] Seteo la direccion de la uart a configurar
			// [ENG] Set the address of the UART to configure
			dir_uart = USART0;
			break;
		case 1:
			// [ESP] CONFIGURO LA SWITCH MATRIX / [ENG] CONFIGURE THE SWITCH MATRIX
			PINASSIGN1 &= ~(0x00FFFF00);
			PINASSIGN1 |= (pinTx << 8) | (pinRx << 16);
			// [ESP] Seteo la direccion de la uart a configurar
			// [ENG] Set the address of the UART to configure
			dir_uart = USART1;
			break;
		case 2:
			// [ESP] CONFIGURO LA SWITCH MATRIX / [ENG] CONFIGURE THE SWITCH MATRIX
			PINASSIGN2 &= ~(0xFFFF0000);
			PINASSIGN2 |= (pinTx << 16) | (pinRx << 24);
			// [ESP] Seteo la direccion de la uart a configurar
			// [ENG] Set the address of the UART to configure
			dir_uart = USART2;
			break;

		case 3:
			// [ESP] CONFIGURO LA SWITCH MATRIX / [ENG] CONFIGURE THE SWITCH MATRIX
			PINASSIGN11 &= ~(0xFF000000);
			PINASSIGN12 &= ~(0x000000FF);
			PINASSIGN11 |= (pinTx << 24);
			PINASSIGN12 |= pinRx;
			// [ESP] Seteo la direccion de la uart a configurar
			// [ENG] Set the address of the UART to configure
			dir_uart = USART3;
			break;
	}

	// [ESP] CONFIGURACION GENERAL / [ENG] GENERAL CONFIGURATION
	dir_uart->CFG = 	(0 << 0)		// 0=DISABLE 1=ENABLE
						| (1 << 2)		// 0=7BITS 1=8BITS 2=9BITS
						| (0 << 4)		// [ESP] 0=NOPARITY 2=PAR 3=IMPAR / [ENG] 0=NO PARITY 2=EVEN 3=ODD
						| (0 << 6)		// 0=1BITSTOP 1=2BITSTOP
						| (0 << 9)		// 0=NOFLOWCONTROL 1=FLOWCONTROL
						| (0 << 11);	// [ESP] 0=ASINCRONICA 1=SINCRONICA / [ENG] 0=ASYNCHRONOUS 1=SYNCHRONOUS

	// [ESP] CONFIGURACION INTERRUPCIONES / [ENG] INTERRUPT CONFIGURATION
	dir_uart->INTENSET = (1 << 0);	//RX

	// [ESP] CONFIGURACION DEL BAUDRATE
	//CLK = FRO = 30MHz
	// [ENG] BAUD RATE CONFIGURATION
	// CLK = FRO = 30MHz
	if ( n_uart == 0 )
		UART0CLKSEL = 0;
	else if ( n_uart == 1 )
		UART1CLKSEL = 0;
	else if ( n_uart == 2 )
		UART2CLKSEL = 0;
	else if ( n_uart == 3 )
		UART3CLKSEL = 0;

	dir_uart->BRG = (30000000 / (baudrate* 16));

	// [ESP] Habilito interrupcion USART0 en el NVIC / [ENG] Enable the USART0 interrupt in the NVIC
	shift = 3 + n_uart;
	ISER0 |= (1 << shift);

	// [ESP] ENABLE LA UART / [ENG] ENABLE THE UART
	dir_uart->CFG |= 1;
}

uint32_t serialCom::getBaudR()
{
	return baudrate;

}

void serialCom::setBaudR ( uint32_t br)
{
	baudrate = br;
	// [ESP] Reconfiguro Baudrate / [ENG] Reconfigure the baud rate
	dir_uart->BRG = (30000000 / (baudrate* 16));
}

void serialCom::Transmitir ( uint8_t dato )
{

	// [ESP] Agrego el dato al buffer circular: / [ENG] Add the data to the circular buffer:
	bufTx.push(dato);
	// [ESP] Transmito el dato por interrupción / [ENG] Transmit the data by interrupt
	dir_uart->INTENSET |= 1<<2;
}

void serialCom::Transmitir ( uint8_t *buf , uint8_t cant )
{

	for ( int i = 0 ; i < cant ; i++ )
		// [ESP] Agrego el dato al buffer circular: / [ENG] Add the data to the circular buffer:
		bufTx.push(buf[i]);

	// [ESP] Transmito el dato por interrupción / [ENG] Transmit the data by interrupt
	dir_uart->INTENSET |= 1<<2;
}


int16_t serialCom::Recibir ()
{
		return ( bufRx.pop() );
}



// [ESP] Funciones de interrupcion: / [ENG] Interrupt functions:
void UART0_IRQHandler (void)
{
	uint32_t stat = USART0->STAT;
	int16_t dato;

    // [ESP] CASO RECEPCION / [ENG] RECEPTION CASE
	if(stat & (1 << 0))
	{
		uart0->bufRx.push(USART0->RXDAT);
	}

	// [ESP] CASO TRANSMISION / [ENG] TRANSMISSION CASE
	if(stat & (1 << 2))
	{
		dato = uart0->bufTx.pop();

		if ( dato != (bufferCirc::NO_DATA) )
			USART0->TXDAT = dato;
		else
			USART0->INTENCLR |= 1<<2;
	}

	// [ESP] CASO ERRORES / [ENG] ERROR CASE
	else
	{

	}

}

void UART1_IRQHandler (void)
{
	uint32_t stat = USART1->STAT;
	int16_t dato;

    // [ESP] CASO RECEPCION / [ENG] RECEPTION CASE
	if(stat & (1 << 0))
	{
		uart1->bufRx.push(USART1->RXDAT);
	}

	// [ESP] CASO TRANSMISION / [ENG] TRANSMISSION CASE
	if(stat & (1 << 2))
	{
		dato = uart1->bufTx.pop();
		if ( dato != (bufferCirc::NO_DATA) )
			USART1->TXDAT = dato;
		else
			USART1->INTENCLR |= 1<<2;
	}

	// [ESP] CASO ERRORES / [ENG] ERROR CASE
	else
	{

	}

}

void UART2_IRQHandler (void)
{
	uint32_t stat = USART2->STAT;
	int16_t dato;

    // [ESP] CASO RECEPCION / [ENG] RECEPTION CASE
	if(stat & (1 << 0))
	{
		uart2->bufRx.push(USART2->RXDAT);
	}

	// [ESP] CASO TRANSMISION / [ENG] TRANSMISSION CASE
	if(stat & (1 << 2))
	{
		dato = uart2->bufTx.pop();
		if ( dato != (bufferCirc::NO_DATA) )
			USART2->TXDAT = dato;
		else
			USART2->INTENCLR |= 1<<2;
	}

	// [ESP] CASO ERRORES / [ENG] ERROR CASE
	else
	{

	}

}

void UART3_IRQHandler (void)
{
	uint32_t stat = USART3->STAT;
	int16_t dato;

    // [ESP] CASO RECEPCION / [ENG] RECEPTION CASE
	if(stat & (1 << 0))
	{
		uart3->bufRx.push(USART3->RXDAT);
	}

	// [ESP] CASO TRANSMISION / [ENG] TRANSMISSION CASE
	if(stat & (1 << 2))
	{
		dato = uart3->bufTx.pop();
		if ( dato != (bufferCirc::NO_DATA) )
			USART3->TXDAT = dato;
		else
			USART3->INTENCLR |= 1<<2;
	}

	// [ESP] CASO ERRORES / [ENG] ERROR CASE
	else
	{

	}

}
