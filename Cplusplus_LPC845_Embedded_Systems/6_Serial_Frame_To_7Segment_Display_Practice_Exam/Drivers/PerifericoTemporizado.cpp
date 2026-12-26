/*
 * PerifericoTemporizado.cpp
 *
 *  Created on: 29 jul. 2024
 *      Author: chor
 */
/* [ESP] Alta y baja de los periféricos temporizados.
 * [ENG] Adds and removes timed peripherals. */

#include "PerifericoTemporizado.h"

uint8_t PerifericoTemporizado::cant_pt = 0;
PerifericoTemporizado **perifericosTemp = nullptr;

PerifericoTemporizado::PerifericoTemporizado() {

	// [ESP] Actualizo la lista de perifericos temporizados agregando el nuevo:
	// [ENG] Update the list of timed peripherals by adding the new one:
	PerifericoTemporizado **aux = new PerifericoTemporizado*[cant_pt+1];
	for ( int i = 0 ; i < cant_pt ; i++ )
		aux[i] = perifericosTemp[i];

	aux[cant_pt] = this;
	cant_pt++;

	// [ESP] Borro la lista vieja y hago que la lista apunte al nuevo vector dinámico:
	// [ENG] Delete the old list and point the list to the new dynamic vector:
	delete[] perifericosTemp;
	perifericosTemp = aux;

}

PerifericoTemporizado::~PerifericoTemporizado() {

	// [ESP] Borro de la lista de perifericos temporizados el que se acaba de destruir:
	// [ENG] Remove the peripheral that was just destroyed from the list of timed peripherals:
	int posicion;

	for ( posicion = 0 ; posicion < cant_pt ; posicion++ )
		if ( perifericosTemp[posicion] == this )
			break;

	// [ESP] Saco a "this" de la lista de perifericos: / [ENG] Remove "this" from the peripheral list:
	PerifericoTemporizado **aux = new PerifericoTemporizado*[cant_pt-1];
	for ( int i = 0 ; i < posicion; i++ )
		aux[i] = perifericosTemp[i];
	for ( int i = posicion + 1 ; i < cant_pt ; i++ )
		aux[i-1] = perifericosTemp[i];

	delete[] perifericosTemp;
	cant_pt--;

	perifericosTemp = aux;

}

