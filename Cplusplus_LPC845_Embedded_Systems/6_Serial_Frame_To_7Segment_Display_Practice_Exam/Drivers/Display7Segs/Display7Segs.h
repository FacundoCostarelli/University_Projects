/*
 * Display7Segs.h
 *
 *  Created on: 25 jun. 2023
 *      Author: chor
 */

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

	////////////////////Variables agregadas por mí durante la evaluación//////////////////
	uint8_t *vector_digitos;
	uint8_t digito_actual;//Podria ser static de la funcion callback. Se usa solo en callback

	/////////////////////////////////////////////////////////////////////////////////
public:

	static uint8_t cant_displays;

	Display7Segs(uint8_t cant_digs, bus_segmentos *_segs , bus_habilitaciones *digs , uint32_t val_inicial = 0);




	/////////////Metodos agregados por mi durante la evaluación/////////////
	void setValor ( uint32_t val );
	uint32_t getValor ( void );
	void callback ( void );

	void setValor(const uint8_t* digits);
	void setValorEnFila(uint8_t row, uint32_t val);
	void setValorEnFila(uint8_t row, const uint8_t* digits);
	void setValorEnColumna(uint8_t columna, uint32_t val);
	void setValorEnColumna(uint8_t columna, const uint8_t* digits);
	void setValorEnFilaColumna(uint8_t fila, uint8_t columna, uint8_t val);
	void apagar(void);
	void encender(void);
	//////////////////////////////////////////////////////////////////////
};


#endif /* DISPLAY7SEGS_H_ */
