/*
 * serialCom.h
 *
 *  Created on: 10 sep. 2023
 *      Author: chor
 */
/* [ESP] Comunicación serie por UART con buffers circulares.
 * [ENG] UART serial communication with circular buffers. */

#ifndef SERIALCOM_H_
#define SERIALCOM_H_

#include <LPC845.h>
#include <bufferCirc.h>

#if defined (__cplusplus)
extern "C" {

void UART0_IRQHandler (void);
void UART1_IRQHandler (void);
void UART2_IRQHandler (void);
void UART3_IRQHandler (void);

}
#endif


class serialCom {

	bufferCirc bufTx;
	bufferCirc bufRx;

	uint32_t baudrate;
	uint8_t n_uart;

	// [ESP] Uso este puntero para apuntar a la uart que voy a configurar:
	// [ENG] This pointer points to the UART being configured:
	USARTs * dir_uart;

public:
	// [ESP] Uso esta variable para ir creando una nueva uart por cada instancia, podría pasar el nro de uart al constructor
	// [ENG] This variable creates a new UART for each instance; the UART number could be passed to the constructor instead
	static uint8_t cant_uarts;

	// [ESP] Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	// [ENG] By default the transmission pin is P0.25 and the reception pin is P0.24:
	serialCom( uint32_t baudR = 9600 , uint8_t pinTx = 25 , uint8_t pinRx = 24 );

	// [ESP] Leer y configurar la velocidad de comunicacion:
	// [ENG] Read and set the communication speed:
	uint32_t getBaudR();
	void setBaudR ( uint32_t );

	// [ESP] Transmitir o recibir un byte por el puerto
	// [ENG] Transmit or receive one byte through the port
	void Transmitir ( uint8_t );
	void Transmitir ( uint8_t *, uint8_t );
	int16_t Recibir ();

	// [ESP] Son funciones amigas para poder acceder a los metodos setRxData y getTxData
	// [ENG] These are friend functions so they can access setRxData and getTxData
	friend void UART0_IRQHandler (void);
	friend void UART1_IRQHandler (void);
	friend void UART2_IRQHandler (void);
	friend void UART3_IRQHandler (void);


	//////////////////// [ESP] Variables agregadas por mí durante la evaluación / [ENG] Variables I added during the exam//////////////////
	static const int16_t NO_DATA = -1;
	/////////////////////////////////////////////////////////////////////////////////////

};

#endif /* SERIALCOM_H_ */
