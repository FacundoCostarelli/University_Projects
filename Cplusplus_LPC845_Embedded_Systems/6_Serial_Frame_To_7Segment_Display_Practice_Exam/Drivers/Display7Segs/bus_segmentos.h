/*
 * segmentosDirecto.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Carga los segmentos de un dígito del display.
 * [ENG] Sets the segments of a display digit. */

#ifndef SEGMENTOS_H_
#define SEGMENTOS_H_

#include <LPC845.h>
#include <gpio_out.h>


//////////////////// [ESP] Defines agregados por mi durante el examen / [ENG] Defines I added during the exam////////////////////
#define		CERO	0x3f
#define		UNO		0x06
#define		DOS		0x5b
#define		TRES	0x4f
#define		CUATRO	0x66
#define		CINCO	0x6d
#define		SEIS	0x7d
#define		SIETE	0x07
#define		OCHO	0x7f
#define		NUEVE	0x67

#define     A       0x77
#define     B       0x1F
#define     C       0x4E
#define     D       0x3D
#define     E		0x4F
#define     F		0x47
#define     G       0x7B
#define     H       0x37
#define     I       0x06
#define     J       0x3C
//#define     K
#define     L       0x0E
//#define     M
#define     N       0x15
#define     Ñ       0x55
#define     O       0x7E
#define     P       0x67
#define     Q       0x73
#define     R       0x05
#define     S       0x5B
//#define     T
#define     U       0x3B
//#define     V
//#define     W
//#define     X
#define     Y       0x3B
//#define     Z
#define     APAGADO 0x00
/////////////////////////////////////////////////////////////////////////////////


class bus_segmentos{

private:
	gpio_out * segs;
	//const uint8_t TablaConversion[10] = {0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x67};

	//////////////////// [ESP] Variables agregadas por mí durante la evaluación//////////////////
	//Asumo que el vector de gpio segmentos tiene 7 posiciones que están ordenados de la "a" a la "g"
	//Segmento "a" es el LSB y segmento "g" el MSB
	//Asumo que trabajo con cátado común
	//Tabla expandida para utilizar numeros y letras
	//NO PUEDE SER STATIC
	// [ENG] Variables I added during the exam.
	// The segment GPIO vector is assumed to have 7 positions, ordered from "a" to "g".
	// Segment "a" is the LSB and segment "g" the MSB.
	// Common cathode is assumed.
	// The table is extended to support numbers and letters.
	// IT CANNOT BE STATIC
	const uint8_t TablaConversion[18] = {CERO,UNO,DOS,TRES,CUATRO,CINCO,SEIS,SIETE,OCHO,NUEVE,A,B,C,D,E,F,G,APAGADO};

	//
public:

	bus_segmentos ( gpio_out * vec_segs = nullptr );
	void setValor( uint8_t val);

};

#endif /* SEGMENTOS_H_ */
