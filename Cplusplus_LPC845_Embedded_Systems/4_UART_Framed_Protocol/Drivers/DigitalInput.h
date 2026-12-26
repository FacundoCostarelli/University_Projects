/*
 * entradaFiltrada.h
 *
 *  Created on: 28 jun. 2023
 *      Author: chor
 */
/* [ESP] Entrada digital con antirrebote.
 * [ENG] Debounced digital input. */

#ifndef DIGITALINPUT_H_
#define DIGITALINPUT_H_

#include <gpio_in.h>
#include <LPC845.h>
#include <PerifericoTemporizado.h>

class DigitalInput  : public gpio_in, public PerifericoTemporizado{

	uint8_t buffer_key;
	uint8_t activa;
	const uint8_t cant_rebotes = 5;

public:

	static uint8_t cant_entradas;

	DigitalInput(uint8_t port , uint8_t _pin , uint8_t actividad_on = 0 );
	~DigitalInput();

	uint8_t getInput();
	void callback ();
};

extern DigitalInput **entradas;


#endif /* DIGITALINPUT_H_ */
