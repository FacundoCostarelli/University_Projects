/*
 * Teclado.h
 *
 *  Created on: 27 jun. 2023
 *      Author: chor
 */
/* [ESP] Teclado matricial con antirrebote.
 * [ENG] Debounced matrix keypad. */

#ifndef TECLADO_H_
#define TECLADO_H_

#include <LPC845.h>
#include <gpio_in.h>
#include <gpio_out.h>
#include <PerifericoTemporizado.h>

class Teclado : public PerifericoTemporizado {
	gpio_in *filas;
	uint8_t cant_filas;
	gpio_out *columnas;
	uint8_t cant_columnas;

	const uint8_t cant_rebotes = 5;

	uint8_t buffer_key;



public:

	//static uint8_t tecla_anterior;
	//static uint8_t contador;
	static const uint8_t NO_KEY = 0xff;

	Teclado ( gpio_in * f , uint8_t n_filas , gpio_out * c , uint8_t n_cols );
	uint8_t getKey();
	void callback ( void );

private:
	uint8_t tecladoHw();
};

#endif /* TECLADO_H_ */
