/*
 * Display7Segs.cpp
 *
 *  Created on: 25 jun. 2023
 *      Author: chor
 */

#include <Display7Segs.h>
#include <gpio_in.h>

#define APAGAR 10

gpio_in pulsador(0,12);
uint8_t *vector_digitos = nullptr;
bool flag_encender = true;

Display7Segs::Display7Segs( uint8_t cant_digs, bus_segmentos *_segs , bus_habilitaciones *digs , uint32_t val_inicial, uint8_t _frecuencia )
{
	//Creo un vector dinámico para guardar el valor del display convertido a un vector:
	vector_digitos = new uint8_t[cant_digs];

	cant_digitos = cant_digs;

	segmentos = _segs;
	digitos = digs;

	valor = val_inicial;
	frec_barrido = _frecuencia;
}

void Display7Segs::setValor ( uint32_t val )
{
	valor = val;

	//Cargo el vector de atras para adelante asi queda ordenado
	for(int i=0; i<cant_digitos; i++)
	{
		vector_digitos[cant_digitos-1-i] = val%10;
		val /= 10;
	}
}

void Display7Segs::setValor(const uint8_t* digits)
{
    for (int i = 0; i < cant_digitos; i++) {
        vector_digitos[i] = digits[i];
    }
}

void Display7Segs::setValorInRow(uint8_t row, uint32_t val) {
    // Extract individual digits from the uint32_t value
    uint8_t digits[3];
    for (int i = 2; i >= 0; i--) {
        digits[i] = val % 10;
        val /= 10;
    }

    // Set the digits for the specified row
    if (row == 0) {
        // First row displays (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    } else if (row == 1) {
        // Second row displays (Disp4, Disp5, Disp6)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i + 3] = digits[i];
        }
    }
}

void Display7Segs::setValorInRow(uint8_t row, const uint8_t* digits) {
    // Set the provided digits for the specified row
    if (row == 0) {
        // First row displays (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    } else if (row == 1) {
        // Second row displays (Disp4, Disp5, Disp6)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i + 3] = digits[i];
        }
    }
}


uint32_t Display7Segs::getValor ( void )
{
	return valor;
}

void Display7Segs::callback ( void )
{
	static uint8_t contador = 0;
	static uint8_t frecuencia = 0;

	if(flag_encender == true)
	{
		if(frecuencia < frec_barrido)
			frecuencia++;

		if(frecuencia >= frec_barrido)
		{
			segmentos->setValor(vector_digitos[contador]);
			digitos->encenderSiguiente();

			contador++;
			if(contador == cant_digitos)
				contador = 0;

			frecuencia = 0;
		}
	}
}

void Display7Segs::barridoDisplay(uint8_t nueva_frec)
{
	frec_barrido = nueva_frec;
}

void Display7Segs::apagar(void)
{
	segmentos->setValor(APAGAR);
	flag_encender = false;
}

void Display7Segs::encender(void)
{
	flag_encender = true;
}







