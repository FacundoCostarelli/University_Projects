/*
 * Display7Segs.h
 *
 *  Created on: 25 jun. 2023
 *      Author: chor
 */
/* [ESP] Display de 7 segmentos multiplexado.
 * [ENG] Multiplexed 7-segment display. */

#ifndef DISPLAY7SEGS_H_
#define DISPLAY7SEGS_H_

#include <LPC845.h>
#include <bus_segmentos.h>
#include <bus_habilitaciones.h>
#include <PerifericoTemporizado.h>


class Display7Segs : public PerifericoTemporizado {

private:

	bus_segmentos *segmentos;
	bus_habilitaciones *digitos;

	uint32_t valor;
	uint8_t cant_digitos;
	uint8_t frec_barrido;

public:

	static uint8_t cant_displays;

	Display7Segs(uint8_t cant_digs, bus_segmentos *_segs , bus_habilitaciones *digs , uint32_t val_inicial = 0, uint8_t _frecuencia = 0);

	void setValor(uint32_t);
	void setValor(const uint8_t* digits);

	void setValorInRow(uint8_t row, uint32_t val);
	void setValorInRow(uint8_t row, const uint8_t* digits);


	uint32_t getValor(void);
	void barridoDisplay(uint8_t);
	void apagar(void);
	void encender(void);

	void callback(void);

};

extern Display7Segs **displays;

#endif /* DISPLAY7SEGS_H_ */
