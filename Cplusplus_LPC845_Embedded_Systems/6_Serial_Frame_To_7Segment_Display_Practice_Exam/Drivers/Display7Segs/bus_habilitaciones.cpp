/*
 * digitosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */
/* [ESP] Implementación del encendido de cada dígito.
 * [ENG] Digit enable implementation. */

#include <bus_habilitaciones.h>

bus_habilitaciones::bus_habilitaciones( uint8_t cant_digitos , gpio_out * vec_habilitaciones )
{
	digito_actual = 0;
	cantidad = cant_digitos;
	habilitaciones = vec_habilitaciones;
}


void bus_habilitaciones::encenderSiguiente()
{
}


// [ESP] Asumo catodo comun
// Apago o enciendo todos los displays a traves de sus pines gpio_out de habilitacion colocados todos en el bus_habilitciones
// Si es catodo comun --> 1 apaga.   Si es anodo comun --> 0 apaga
//Si es  catodo comun --> 0 enciend. Si es anodo comun --> 1 enciende
// [ENG] Common cathode is assumed.
// Turn all the displays on or off through the enable gpio_out pins grouped in bus_habilitaciones.
// Common cathode --> 1 turns off. Common anode --> 0 turns off
// Common cathode --> 0 turns on. Common anode --> 1 turns on
void bus_habilitaciones::setValor(bool val)
{
	for(uint8_t i = 0; i < cantidad; i++)
		habilitaciones[i].setValor(val);
}


// [ESP] Asumo catodo comun / [ENG] Common cathode is assumed
void bus_habilitaciones::encenderSiguiente(uint8_t digito_actual)
{
	// [ESP] 1. Guardo el valor del iterador digito_actual que recibo como parametro en una variable iterador del mismo nombre y tipo que es private
	//de la class bus_habilitaciones y que existe para cada objeto de este tipo
	// [ENG] 1. Store the received iterator digito_actual in the private variable of the same name and type
	// that each bus_habilitaciones object has
	this->digito_actual = digito_actual;

	// [ESP] 2. Apago el display correspondinte actual. Si es catodo comun --> 1 apaga. Si es anodo comun --> 0 apaga
	// [ENG] 2. Turn off the current display. Common cathode --> 1 turns off. Common anode --> 0 turns off
	habilitaciones[this->digito_actual].setValor(1);

	// [ESP] 3. Incremento el iterador digito_actual propio del objeto bus_habilitaiones
	// [ENG] 3. Increment the object's own iterator digito_actual
	this->digito_actual++;

	// [ESP] 4. Pregunto si digito_actual alcanza las iteraciones totales y lo reseteo
	//Opcion 1
	// [ENG] 4. If digito_actual reached the total, reset it
	// Option 1
	this->digito_actual %= cantidad;
	// [ESP] Opcion 2 / [ENG] Option 2
	//if(this->digito_actual == cantidad)
	//	this->digito_actual = 0;

	// [ESP] 5. Enciendo el display siguiente dado por el iterador incremendado digito_actual. Si es catodo comun --> 0 enciende. Si es anodo comun --> 1 enciende
	// [ENG] 5. Turn on the next display, given by the incremented digito_actual. Common cathode --> 0 turns on. Common anode --> 1 turns on
	habilitaciones[this->digito_actual].setValor(0);

}
