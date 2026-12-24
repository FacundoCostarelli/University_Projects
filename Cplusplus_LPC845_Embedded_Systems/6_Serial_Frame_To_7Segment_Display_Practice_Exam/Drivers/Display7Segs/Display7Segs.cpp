/*
 * Display7Segs.cpp
 *
 *  Created on: 25 jun. 2023
 *      Author: chor
 */

#include <Display7Segs.h>

//extern bool flag_encender = true;

//Catodo comun es la pata negativa
//Anodo comun es la pata positiva

Display7Segs::Display7Segs( uint8_t cant_digs, bus_segmentos *_segs , bus_habilitaciones *digs , uint32_t val_inicial )
{
	//Creo un vector dinámico para guardar el valor del display convertido a un vector:
	vector_digitos = new uint8_t[cant_digs];

	cant_digitos = cant_digs;

	segmentos = _segs;
	digitos = digs;

	valor = val_inicial;

	//Almacena el valor de un codigo digito a mostrar en un display
	digito_actual = 0;
}

void Display7Segs::setValor ( uint32_t val )
{
	valor = val;

	//Descompongo el valor en un vector de digitos individuales a cargar en cada display:
	for ( int i = 0 ; i < cant_digitos ; i++ )
	{
		vector_digitos[cant_digitos - 1 -i] = val%10;
		val/=10;
	}
}

//Asumo catodo comun
uint32_t Display7Segs::getValor ( void )
{
	return valor;
}


//Asumo catodo comun
void Display7Segs::callback ( void )
{
	//1. Apago todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 1 apaga. Si es anodo comun --> 0 apaga
	digitos->setValor(1);

	//2. y 3. Descompongo en codigo segmentos binario, el codigo de un digito_actual asociado a su display correspondiente y cargo cada segmento con 1 o 0 para formar el digito
	segmentos->setValor(vector_digitos[digito_actual]);

	////////////////////////////////////////////////
	//2. Conversion de codigo de un display, almacenado en un vector, a codigo en segmentos binario en una sola variable tipo uint8_t
	//uint8_t pines = Tabla7Segs[vector_digitos[digito_actual]];

	//3. Opcion1 Conversion de codigo de un display en segmentos binario hacia formato encendido o apagadp de los segmentos de forma individual
	//segmentos->setValor(pines);

	//3. Opcion2 Conversion de codigo de un display en segmentos binario hacia formato encendido o apagado de los segmentos de forma individual. Aplico operadores de bits
	//for( uint8_t i = 0; i < 7; i++)// 7 = cantidad de segmentos
		//segmentos[i].setValor( (pines>>i) & 1 );//asumo carga de bits en los segmentos en forma ascendent
	/////////////////////////////////////////////////
	//4. Enciendo el display correspondiente con su valor de digito actual
	digitos->encenderSiguiente(digito_actual);


	///REVISAR, NO SE SI SE ENCIENDEN TODOS LOS DISPLAYS DE UNA///
	//4. Enciendo todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 0 enciende. Si es anodo comun --> 1 enciende
	//Es decir, aplico un barrido tal que el display con su digito actual se encieda
	//for(uint8_t i = 0; i < cant_digitos; i++)
	//	digitos[i].setValor(0);


	//5. Itero el digito actual para la proxima llamada a la funcion callback:
	digito_actual++;
	if(digito_actual==cant_digitos)
		digito_actual = 0;

}




void Display7Segs::setValor(const uint8_t* digits)
{
	//De un array de uint8_t extraigo dato a dato y lo coloco cada uno en el vector_digitos para trabajarlos posteriormente
    for (int i = 0; i < cant_digitos; i++) {
        vector_digitos[i] = digits[i];
    }
}


//Asumo que cada fila posee 3 columnas nada mas.
//Conocer previamente desde el usuario en el main la cantidad de filas y columnas de los displays
void Display7Segs::setValorEnFila(uint8_t fila, uint32_t val)
{
	//Descompongo el valor tipo uint32_t en digitos individuales y lo guardo en un array auxiliar de digitos
    uint8_t digits[cant_digitos];
    for (int i = cant_digitos-1; i >= 0; i--) {
        digits[i] = val % 10;
        val /= 10;
    }

    // Coloco cada digito en cada display de la fila especificada
    if (fila == 0)
    {
        // Primera fila muestra en (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    }
    //else if (fila == 1)
    //{
    //    // Segunda fila muestra en (Disp4, Disp5, Disp6)
    //    for (int i = 0; i < 3; i++) {
    //        vector_digitos[i + 3] = digits[i];
    //    }
    //}
}

//Asumo que cada fila posee 3 columnas nada mas.
//Conocer previamente desde el usuario en el main la cantidad de filas y columnas de los displays
void Display7Segs::setValorEnFila(uint8_t fila, const uint8_t* digits)
{
	 // Coloco cada digito en cada display de la fila especificada
    if (fila == 0) {
    	// Primera fila muestra en (Disp1, Disp2, Disp3)
        for (int i = 0; i < 3; i++) {
            vector_digitos[i] = digits[i];
        }
    }
    //else if (fila == 1)
    //{
    //	// Segunda fila muestra en (Disp4, Disp5, Disp6)
    //    for (int i = 0; i < 3; i++) {
    //        vector_digitos[i + 3] = digits[i];
    //    }
    //}
}

void Display7Segs::setValorEnColumna(uint8_t columna, uint32_t val)
{
    // Descompongo el valor en dígitos individuales y los guardo en un vector auxiliar
	uint8_t digits[cant_digitos];
	for (int i = cant_digitos-1; i >= 0; i--) {
		digits[i] = val % 10;
		val /= 10;
	}

	// Coloco los dígitos en la columna especificada
	for (int i = 0; i < 3; i++) {
		vector_digitos[i * 3 + columna] = digits[i];
	}
}

void Display7Segs::setValorEnColumna(uint8_t columna, const uint8_t* digits)
{
	// Coloco los dígitos en la columna especificada
    for (int i = 0; i < cant_digitos; i++) {
        vector_digitos[i * 3 + columna] = digits[i];
    }
}

//Asumo que me pasan un unico valor por paremtro a mostrar en un solo display ubicado en una fila y columna
void Display7Segs::setValorEnFilaColumna(uint8_t fila, uint8_t columna, uint8_t val)
{
	// Calcular la posición correspondiente a la fila y columna, y asignar el valor
	uint8_t index = fila * 3 + columna;//asusmo matrix 3x3
	vector_digitos[index] = val;
}


void Display7Segs::apagar(void)
{
	//El 17 hay que ponerlo con la mano ya que es el que se busca en la tabla
	//para luego convertir ese valor de tabla hacia codigo 7 segmentos y mostrar en display
	segmentos->setValor(17);
	//Apago todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 1 apaga. Si es anodo comun --> 0 apaga
	digitos->setValor(1);

	//flag_encender = false;
}

void Display7Segs::encender(void)
{
	segmentos->setValor(CERO);
	//Enciendo todos los displays desde objeto bus_habilitaciones llamado "digitos". Si es catodo comun --> 0 enciende. Si es catodo comun --> 1 enciende
	digitos->setValor(0);
	//flag_encender = true;
}




