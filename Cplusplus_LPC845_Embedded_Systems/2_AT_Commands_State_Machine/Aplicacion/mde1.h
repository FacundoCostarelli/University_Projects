/*
 * mde_transmision_recepcion.h
 */
/* [ESP] Declaraciones de la máquina de estados de comandos AT.
 * [ENG] Declarations of the AT command state machine. */

#define LED_ON 0
#define LED_OFF 1
#define ENVIAR 0
#define RECIBIR 1

#ifndef MDE_TRANSMISION_RECEPCION_H_
#define MDE_TRANSMISION_RECEPCION_H_

void mde_transmision_recepcion(void);
void contar_segundos(void);
void enviar_cadena(void);

#endif /* MDE_TRANSMISION_RECEPCION_H_ */
