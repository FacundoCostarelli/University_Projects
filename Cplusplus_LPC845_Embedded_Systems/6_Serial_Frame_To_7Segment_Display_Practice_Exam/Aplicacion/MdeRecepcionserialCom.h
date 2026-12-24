/*
 * MdeRecepcionserialCom.h
 *
 *  Created on: 13 nov. 2024
 *      Author: Facun
 */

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
//PROTOTIPOS DE FUNCIONES AUXILIARES

int16_t MdeRecepcion();
//DEFINES
#define ESPERAR_ENCABEZADOR 0
#define ESPERAR_DATA        1
#define ESPERAR_FIN_TRAMA   2

#define ENCABEZADOR 0xEE /*dato en hexa o asccii*/
#define FIN_TRAMA   0xAA/*dato en hexa o asccii*/

#define CANT_DATA_TRAMA  3/*La cantidad de data propiamente dicha hay que saberlo si o si de antemano. Depende de cada proyecto*/



#endif /* MDERECEPCIONSERIALCOM_H_ */
