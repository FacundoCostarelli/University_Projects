/*
 * Timer.cpp
 *
 *  Created on: 11 jun. 2023
 *      Author: chor
 */

#include "Timer.h"



uint8_t Timer::cant_timers = 0;
Timer **timers = nullptr;
//extern uint32_t t_ticks_running;
Timer::Timer ( uint32_t _tiempo , void (*_Handler) (void), bool _recargar)
{
	//Configuro el nuevo timer:
	recarga = _tiempo;
	Handler = _Handler;
	recargar = _recargar;

	//Lo agrego a la lista de timers:
	Timer **aux = new Timer*[cant_timers+1];
	for ( int i = 0 ; i < cant_timers ; i++ )
		aux[i] = timers[i];

	aux[cant_timers] = this;
	cant_timers++;

	//Borro la lista vieja y hago que la lista apunte al nuevo vector dinámico:
	delete[] timers;
	timers = aux;

}

Timer::~Timer()
{
	//Busco la posicion del timer en el listado de timers:
	int posicion;

	for ( posicion = 0 ; posicion < cant_timers ; posicion++ )
		if ( timers[posicion] == this )
			break;

	//Saco el timer de la lista de timers activos:
	Timer **aux = new Timer*[cant_timers-1];
	for ( int i = 0 ; i < posicion; i++ )
		aux[i] = timers[i];
	for ( int i = posicion + 1 ; i < cant_timers ; i++ )
		aux[i-1] = timers[i];

	delete[] timers;
	cant_timers--;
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
		//La variable t_ticks_running solo sirve para main3.cpp. Si se comenta ese archivo, esta se debe comentar
		//t_ticks_running++;
		/////////////////
		if ( !tiempo )
		{
			Handler();
			if (recargar)
				tiempo = recarga;
		}
	}
}
