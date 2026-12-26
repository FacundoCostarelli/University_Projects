/*
 * Display7Segs.cpp
 *
 *  Created on: 25 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación del display de 7 segmentos multiplexado.
 * [ENG] Multiplexed 7-segment display implementation. */

#include <Display7Segs.h>
#include <gpio_in.h>

#define APAGAR 10

gpio_in pulsador(0,12);
uint8_t *vector_digitos = nullptr;
bool flag_encender = true;

Display7Segs::Display7Segs( uint8_t cant_digs, bus_segmentos *_segs , bus_habilitaciones *digs , uint32_t val_inicial, uint8_t _frecuencia )
{
	// [ESP] Creo un vector dinámico para guardar el valor del display convertido a un vector:
	// [ENG] Create a dynamic vector to hold the display value split into digits:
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

	// [ESP] Cargo el vector de atras para adelante asi queda ordenado
	// [ENG] Fill the vector from back to front so it ends up in order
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
    // [ESP] Extrae cada dígito del valor uint32_t
    // [ENG] Extract individual digits from the uint32_t value
    uint8_t digits[3];
    for (int i = 2; i >= 0; i--) {
        digits[i] = val % 10;
        val /= 10;
    }

    // [ESP] Carga los dígitos de la fila indicada / [ENG] Set the digits for the specified row
    if (row == 0) {
        // [ESP] Displays de la primera fila (Disp1, Disp2, Disp3)
        // [ENG] First row displays (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    } else if (row == 1) {
        // [ESP] Displays de la segunda fila (Disp4, Disp5, Disp6)
        // [ENG] Second row displays (Disp4, Disp5, Disp6)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i + 3] = digits[i];
        }
    }
}

void Display7Segs::setValorInRow(uint8_t row, const uint8_t* digits) {
    // [ESP] Carga los dígitos recibidos en la fila indicada
    // [ENG] Set the provided digits for the specified row
    if (row == 0) {
        // [ESP] Displays de la primera fila (Disp1, Disp2, Disp3)
        // [ENG] First row displays (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    } else if (row == 1) {
        // [ESP] Displays de la segunda fila (Disp4, Disp5, Disp6)
        // [ENG] Second row displays (Disp4, Disp5, Disp6)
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







