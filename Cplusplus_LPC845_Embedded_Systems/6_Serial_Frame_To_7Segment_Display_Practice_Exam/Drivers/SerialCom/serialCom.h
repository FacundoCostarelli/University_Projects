/*
 * serialCom.h
 *
 *  Created on: 10 sep. 2023
 *      Author: chor
 */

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

	//Uso este puntero para apuntar a la uart que voy a configurar:
	USARTs * dir_uart;

public:
	//Uso esta variable para ir creando una nueva uart por cada instancia, podría pasar el nro de uart al constructor
	static uint8_t cant_uarts;

	//Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	serialCom( uint32_t baudR = 9600 , uint8_t pinTx = 25 , uint8_t pinRx = 24 );

	//Leer y configurar la velocidad de comunicacion:
	uint32_t getBaudR();
	void setBaudR ( uint32_t );

	//Transmitir o recibir un byte por el puerto
	void Transmitir ( uint8_t );
	void Transmitir ( uint8_t *, uint8_t );
	int16_t Recibir ();

	//Son funciones amigas para poder acceder a los metodos setRxData y getTxData
	friend void UART0_IRQHandler (void);
	friend void UART1_IRQHandler (void);
	friend void UART2_IRQHandler (void);
	friend void UART3_IRQHandler (void);


	////////////////////Variables agregadas por mí durante la evaluación//////////////////
	static const uint8_t NO_DATA = -1;
	/////////////////////////////////////////////////////////////////////////////////////

};

#endif /* SERIALCOM_H_ */
