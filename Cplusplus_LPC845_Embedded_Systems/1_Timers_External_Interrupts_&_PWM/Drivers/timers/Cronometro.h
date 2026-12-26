/* [ESP] Cronómetro basado en la clase Timer.
 * [ENG] Stopwatch built on the Timer class. */
#ifndef CRONOMETRO_H_
#define CRONOMETRO_H_

#include "Timer.h"
//extern uint32_t tiempo_transcurrido;
class Cronometro : public Timer {
    private:
        uint32_t startTime;
        uint32_t tiempo_transcurrido;
        bool running;

    public:
        Cronometro(uint32_t _tiempo, void (*_Handler)(void))
            : Timer(_tiempo, _Handler, true), startTime(_tiempo), running(false) {}

        void startCronometro() {
            startTime = getRecarga();
            running = true;
            start();
        }

        void stopCronometro() {
            running = false;
            tiempo_transcurrido = startTime - getTiempo();
            stop();
        }

        void resetCronometro() {
            stopCronometro();
            setTiempo(0);
            startTime = 0;
        }

        uint32_t getTiempoTranscurrido()
        {
        	return tiempo_transcurrido;
        }


};


#endif /* CRONOMETRO_H_ */
