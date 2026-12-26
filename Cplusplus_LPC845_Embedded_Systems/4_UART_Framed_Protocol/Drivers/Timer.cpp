/*
 * Timer.cpp
 *
 *  Created on: 11 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación del temporizador por software.
 * [ENG] Software timer implementation. */

#include "Timer.h"


Timer::Timer ( uint32_t _tiempo , void (*_Handler) (void), bool _recargar)
{
	// [ESP] Configuro el nuevo timer: / [ENG] Configure the new timer:
	recarga = _tiempo;
	Handler = _Handler;
	recargar = _recargar;

	// [ESP] NO lo agrego a la lista de timers (porque lo hace PerifericoTemporizado):
	// [ENG] It is NOT added to the timer list (PerifericoTemporizado does it):
	/*Timer **aux = new Timer*[cant_timers+1];
	for ( int i = 0 ; i < cant_timers ; i++ )
		aux[i] = timers[i];

	aux[cant_timers] = this;
	cant_timers++;

	// [ESP] Borro la lista vieja y hago que la lista apunte al nuevo vector dinámico:
	// [ENG] Delete the old list and point the list to the new dynamic vector:
	delete[] timers;
	timers = aux;
	 */
}

Timer::~Timer()
{
	// [ESP] No hace nada (porque lo hace PerifericoTemporizado)
	// [ENG] Does nothing (PerifericoTemporizado does it)
	/*
	// [ESP] Busco la posicion del timer en el listado de timers / [ENG] Find the timer position in the timer list:
	int posicion;

	for ( posicion = 0 ; posicion < cant_timers ; posicion++ )
		if ( timers[posicion] == this )
			break;

	// [ESP] Saco el timer de la lista de timers activos / [ENG] Remove the timer from the active timer list:
	Timer **aux = new Timer*[cant_timers-1];
	for ( int i = 0 ; i < posicion; i++ )
		aux[i] = timers[i];
	for ( int i = posicion + 1 ; i < cant_timers ; i++ )
		aux[i-1] = timers[i];

	delete[] timers;
	cant_timers--;
	*/
}

void Timer::start ()
{
	if ( recarga != 0 && Handler != nullptr )
		tiempo = recarga;
}

void Timer::stop ()
{
	tiempo = 0;
}

void Timer::callback ( void )
{
	if ( tiempo != 0)
	{
		tiempo--;
		if ( !tiempo )
		{
			Handler();
			if (recargar)
				tiempo = recarga;
		}
	}
}
