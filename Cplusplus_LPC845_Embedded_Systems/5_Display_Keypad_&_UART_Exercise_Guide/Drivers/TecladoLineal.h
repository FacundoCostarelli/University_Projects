/*
 * TecladoLineal.h
 *
 *  Created on: 19 oct. 2024
 *      Author: Facun
 */
/* [ESP] Teclado de una tecla por pin, informa si se presiona o suelta.
 * [ENG] One-key-per-pin keypad that reports press and release. */

#ifndef TECLADOLINEAL_H_
#define TECLADOLINEAL_H_

#include <LPC845.h>
#include <DigitalInput.h>
#include <PerifericoTemporizado.h>

enum estado{PRESIONADO,SUELTO};

class TecladoLineal: public PerifericoTemporizado {
private:

	gpio_in ** Teclas;
	uint8_t buffer_key;
	const uint8_t cant_rebotes = 5;
	uint8_t Cant_teclas;
	//static uint8_t tecla_anterior;
	//static uint8_t contador;
	estado *estado_teclas;

	uint8_t tecladoHw();
public:

	static const uint8_t NO_KEY = 0xff;

	TecladoLineal(uint8_t cant_teclas, uint8_t * nros_pines);
	~TecladoLineal();
	uint8_t getKey();
	bool get_estado_tecla(uint8_t nro_tecla);
	void callback();

};


#endif /* TECLADOLINEAL_H_ */
