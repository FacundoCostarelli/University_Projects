/*
 * Timer.h
 *
 *  Created on: 11 jun. 2023
 *      Author: chor
 */

#ifndef TIMER_H_
#define TIMER_H_

#include "LPC845.h"

class Timer {

	private:
		uint32_t tiempo, recarga;
		bool recargar;
		void (*Handler) (void);

	public:
		Timer ( uint32_t _tiempo , void (*_Handler) (void) , bool _recargar = false );

		~Timer();

		void start ();

		void stop ();

		void callback ( void );

		static uint8_t cant_timers;

		void setTiempo(uint32_t tiempo_t) { tiempo = tiempo_t, recarga = tiempo_t; }
		uint32_t getTiempo(void) { return tiempo; }
		uint32_t getRecarga(void) { return recarga; }



};

extern Timer **timers;

#endif /* TIMER_H_ */
