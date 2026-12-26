/*
 * MdeRecepcionserialCom.h
 *
 *  Created on: 13 nov. 2024
 *      Author: Facun
 */
/* [ESP] Declaraciones de la máquina de recepción serie.
 * [ENG] Declarations of the serial reception state machine. */

#ifndef MDERECEPCIONSERIALCOM_H_
#define MDERECEPCIONSERIALCOM_H_


//INCLUDES
#include <cr_section_macros.h>
#include <DigitalInput.h>
#include <gpio_in.h>
#include <gpio_out.h>
#include <DR_Init.h>
#include <PinInt.h>
#include <Timer.h>
#include <LPC845.h>
#include <Teclado.h>
#include <serialCom.h>
#include <Display7Segs.h>
// [ESP] PROTOTIPOS DE FUNCIONES AUXILIARES / [ENG] AUXILIARY FUNCTION PROTOTYPES

int16_t MdeRecepcion();
//DEFINES
#define ESPERAR_ENCABEZADOR 0
#define ESPERAR_DATA        1
#define ESPERAR_FIN_TRAMA   2

#define ENCABEZADOR 0xEE /* [ESP] dato en hexa o asccii / [ENG] data in hex or ASCII*/
#define FIN_TRAMA   0xAA/* [ESP] dato en hexa o asccii / [ENG] data in hex or ASCII*/

#define CANT_DATA_TRAMA  3/* [ESP] La cantidad de data propiamente dicha hay que saberlo si o si de antemano. Depende de cada proyecto / [ENG] The amount of data must be known in advance. It depends on each project*/



#endif /* MDERECEPCIONSERIALCOM_H_ */
