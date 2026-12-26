/*
 * Timer.h
 *
 *  Created on: 11 jun. 2023
 *      Author: chor
 */
/* [ESP] Temporizador por software que llama a una función al terminar.
 * [ENG] Software timer that calls a function when it ends. */

#ifndef TIMER_H_
#define TIMER_H_

#include <LPC845.h>
#include <PerifericoTemporizado.h>

class Timer : public PerifericoTemporizado {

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


};

extern Timer **timers;

#endif /* TIMER_H_ */
