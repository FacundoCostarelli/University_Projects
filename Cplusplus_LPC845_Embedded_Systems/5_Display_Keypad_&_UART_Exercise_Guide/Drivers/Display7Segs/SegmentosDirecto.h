/*
 * segmentosDirecto.h
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Segmentos conectados directamente, un pin por segmento.
 * [ENG] Directly connected segments, one pin per segment. */

#ifndef SEGMENTOS_H_
#define SEGMENTOS_H_

#include <LPC845.h>
#include <gpio_out.h>
#include <Segmentos.h>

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

class SegmentosDirecto : public Segmentos {

private:

	const uint8_t TablaConversion[10] = {CERO,UNO,DOS,TRES,CUATRO,CINCO,SEIS,SIETE,OCHO,NUEVE};

public:

	SegmentosDirecto ( gpio_out * vec_segs ):Segmentos(vec_segs){}
	void setValor( uint8_t val);

};

#endif /* SEGMENTOS_H_ */
