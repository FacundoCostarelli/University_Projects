/*
 * Display7Segs.cpp
 *
 *  Created on: 25 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación del display de 7 segmentos multiplexado.
 * [ENG] Multiplexed 7-segment display implementation. */

#include <Display7Segs.h>

//extern bool flag_encender = true;

// [ESP] Catodo comun es la pata negativa
//Anodo comun es la pata positiva
// [ENG] Common cathode is the negative pin
// Common anode is the positive pin

Display7Segs::Display7Segs( uint8_t cant_digs, bus_segmentos *_segs , bus_habilitaciones *digs , uint32_t val_inicial )
{
	// [ESP] Creo un vector dinámico para guardar el valor del display convertido a un vector:
	// [ENG] Create a dynamic vector to hold the display value split into digits:
	vector_digitos = new uint8_t[cant_digs];

	cant_digitos = cant_digs;

	segmentos = _segs;
	digitos = digs;

	valor = val_inicial;

	// [ESP] Almacena el valor de un codigo digito a mostrar en un display
	// [ENG] Stores the code of a digit to show on a display
	digito_actual = 0;
}

void Display7Segs::setValor ( uint32_t val )
{
	valor = val;

	// [ESP] Descompongo el valor en un vector de digitos individuales a cargar en cada display:
	// [ENG] Split the value into a vector of digits, one per display:
	for ( int i = 0 ; i < cant_digitos ; i++ )
	{
		vector_digitos[cant_digitos - 1 -i] = val%10;
		val/=10;
	}
}

// [ESP] Asumo catodo comun / [ENG] Common cathode is assumed
uint32_t Display7Segs::getValor ( void )
{
	return valor;
}


// [ESP] Asumo catodo comun / [ENG] Common cathode is assumed
void Display7Segs::callback ( void )
{
	// [ESP] 1. Apago todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 1 apaga. Si es anodo comun --> 0 apaga
	// [ENG] 1. Turn off all displays through the bus_habilitaciones object "digitos". Common cathode --> 1 turns off. Common anode --> 0 turns off
	digitos->setValor(1);

	// [ESP] 2. y 3. Descompongo en codigo segmentos binario, el codigo de un digito_actual asociado a su display correspondiente y cargo cada segmento con 1 o 0 para formar el digito
	// [ENG] 2. and 3. Convert the code of digito_actual into binary segments and load each segment with 1 or 0 to form the digit
	segmentos->setValor(vector_digitos[digito_actual]);

	////////////////////////////////////////////////
	// [ESP] 2. Conversion de codigo de un display, almacenado en un vector, a codigo en segmentos binario en una sola variable tipo uint8_t
	// [ENG] 2. Convert the display code stored in a vector into binary segments in a single uint8_t variable
	//uint8_t pines = Tabla7Segs[vector_digitos[digito_actual]];

	// [ESP] 3. Opcion1 Conversion de codigo de un display en segmentos binario hacia formato encendido o apagadp de los segmentos de forma individual
// [ENG] 3. Option 1: turn each segment on or off from the binary segment code
	//segmentos->setValor(pines);

	// [ESP] 3. Opcion2 Conversion de codigo de un display en segmentos binario hacia formato encendido o apagado de los segmentos de forma individual. Aplico operadores de bits
// [ENG] 3. Option 2: turn each segment on or off from the binary segment code, using bitwise operators
	//for( uint8_t i = 0; i < 7; i++)// 7 = cantidad de segmentos
		//segmentos[i].setValor( (pines>>i) & 1 );//asumo carga de bits en los segmentos en forma ascendent
	/////////////////////////////////////////////////
	// [ESP] 4. Enciendo el display correspondiente con su valor de digito actual
	// [ENG] 4. Turn on the matching display with its current digit
	digitos->encenderSiguiente(digito_actual);


	/// [ESP] REVISAR, NO SE SI SE ENCIENDEN TODOS LOS DISPLAYS DE UNA / [ENG] TO REVIEW: not sure whether all the displays turn on at once///
	// [ESP] 4. Enciendo todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 0 enciende. Si es anodo comun --> 1 enciende
	// [ENG] 4. Turn on all displays through the bus_habilitaciones object "digitos". Common cathode --> 0 turns on. Common anode --> 1 turns on
	// [ESP] Es decir, aplico un barrido tal que el display con su digito actual se encieda
	// [ENG] That is, scan so that the display with the current digit turns on
	//for(uint8_t i = 0; i < cant_digitos; i++)
	//	digitos[i].setValor(0);


	// [ESP] 5. Itero el digito actual para la proxima llamada a la funcion callback:
	// [ENG] 5. Advance the current digit for the next callback:
	digito_actual++;
	if(digito_actual==cant_digitos)
		digito_actual = 0;

}




void Display7Segs::setValor(const uint8_t* digits)
{
	// [ESP] De un array de uint8_t extraigo dato a dato y lo coloco cada uno en el vector_digitos para trabajarlos posteriormente
	// [ENG] Take each value from a uint8_t array and place it in vector_digitos for later use
    for (int i = 0; i < cant_digitos; i++) {
        vector_digitos[i] = digits[i];
    }
}


// [ESP] Asumo que cada fila posee 3 columnas nada mas.
//Conocer previamente desde el usuario en el main la cantidad de filas y columnas de los displays
// [ENG] Each row is assumed to have only 3 columns.
// The user must know the number of display rows and columns beforehand, in main
void Display7Segs::setValorEnFila(uint8_t fila, uint32_t val)
{
	// [ESP] Descompongo el valor tipo uint32_t en digitos individuales y lo guardo en un array auxiliar de digitos
	// [ENG] Split the uint32_t value into digits and store them in an auxiliary array
    uint8_t digits[cant_digitos];
    for (int i = cant_digitos-1; i >= 0; i--) {
        digits[i] = val % 10;
        val /= 10;
    }

    // [ESP] Coloco cada digito en cada display de la fila especificada
    // [ENG] Place each digit on its display in the given row
    if (fila == 0)
    {
        // [ESP] Primera fila muestra en (Disp1, Disp2, Disp3)
        // [ENG] The first row shows on (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    }
    //else if (fila == 1)
    //{
    //    // [ESP] Segunda fila muestra en (Disp4, Disp5, Disp6) / [ENG] The second row shows on (Disp4, Disp5, Disp6)
    //    for (int i = 0; i < 3; i++) {
    //        vector_digitos[i + 3] = digits[i];
    //    }
    //}
}

// [ESP] Asumo que cada fila posee 3 columnas nada mas.
//Conocer previamente desde el usuario en el main la cantidad de filas y columnas de los displays
// [ENG] Each row is assumed to have only 3 columns.
// The user must know the number of display rows and columns beforehand, in main
void Display7Segs::setValorEnFila(uint8_t fila, const uint8_t* digits)
{
	 // [ESP] Coloco cada digito en cada display de la fila especificada
	 // [ENG] Place each digit on its display in the given row
    if (fila == 0) {
    	// [ESP] Primera fila muestra en (Disp1, Disp2, Disp3)
    	// [ENG] The first row shows on (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    }
    //else if (fila == 1)
    //{
    //	// [ESP] Segunda fila muestra en (Disp4, Disp5, Disp6) / [ENG] The second row shows on (Disp4, Disp5, Disp6)
    //    for (int i = 0; i < 3; i++) {
    //        vector_digitos[i + 3] = digits[i];
    //    }
    //}
}

void Display7Segs::setValorEnColumna(uint8_t columna, uint32_t val)
{
    // [ESP] Descompongo el valor en dígitos individuales y los guardo en un vector auxiliar
    // [ENG] Split the value into digits and store them in an auxiliary vector
	uint8_t digits[cant_digitos];
	for (int i = cant_digitos-1; i >= 0; i--) {
		digits[i] = val % 10;
		val /= 10;
	}

	// [ESP] Coloco los dígitos en la columna especificada / [ENG] Place the digits in the given column
	for (int i = 0; i < 3; i++) {
		vector_digitos[i * 3 + columna] = digits[i];
	}
}

void Display7Segs::setValorEnColumna(uint8_t columna, const uint8_t* digits)
{
	// [ESP] Coloco los dígitos en la columna especificada / [ENG] Place the digits in the given column
    for (int i = 0; i < cant_digitos; i++) {
        vector_digitos[i * 3 + columna] = digits[i];
    }
}

// [ESP] Asumo que me pasan un unico valor por paremtro a mostrar en un solo display ubicado en una fila y columna
// [ENG] A single value is received, to be shown on one display at a given row and column
void Display7Segs::setValorEnFilaColumna(uint8_t fila, uint8_t columna, uint8_t val)
{
	// [ESP] Calcular la posición correspondiente a la fila y columna, y asignar el valor
	// [ENG] Compute the position for the row and column, and assign the value
	uint8_t index = fila * 3 + columna;// [ESP] asusmo matrix 3x3 / [ENG] a 3x3 matrix is assumed
	vector_digitos[index] = val;
}


void Display7Segs::apagar(void)
{
	// [ESP] El 17 hay que ponerlo con la mano ya que es el que se busca en la tabla
	//para luego convertir ese valor de tabla hacia codigo 7 segmentos y mostrar en display
	// [ENG] 17 must be set by hand, since it is the index looked up in the table
	// to get the 7-segment code shown on the display
	segmentos->setValor(17);
	// [ESP] Apago todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 1 apaga. Si es anodo comun --> 0 apaga
	// [ENG] Turn off all displays through the bus_habilitaciones object "digitos". Common cathode --> 1 turns off. Common anode --> 0 turns off
	digitos->setValor(1);

	//flag_encender = false;
}

void Display7Segs::encender(void)
{
	segmentos->setValor(CERO);
	// [ESP] Enciendo todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 0 enciende. Si es anodo comun --> 1 enciende
	// [ENG] Turn on all displays through the bus_habilitaciones object "digitos". Common cathode --> 0 turns on. Common anode --> 1 turns on
	digitos->setValor(0);
	//flag_encender = true;
}




