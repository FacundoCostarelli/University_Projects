/*
 * DigitalInput.h
 *
 *  Created on: 11 nov. 2024
 *      Author: Facun
 */

#ifndef DIGITALINPUT_H_
#define DIGITALINPUT_H_


#include <gpio_in.h>
#include <LPC845.h>
#include <PerifericoTemporizado.h>

class Digital_Input: public gpio_in, public PerifericoTemporizado
{
private:
	uint8_t buffer_key;
	//Por cada entrada digital input objeto, deben tener contador y valor anterior, sin ser static
	uint8_t contador;
	uint8_t valor_anterior;
	uint8_t cant_rebotes;


public:

	static const bool PRESIONADO = false;
	static const bool SUELTO = true;

	Digital_Input(uint8_t _puerto, uint8_t _pin);
	void callback(void);
	uint8_t getEstado();
	uint8_t getFlanco();
};


extern Digital_Input **entradas;

#endif /* DIGITALINPUT_H_ */
