/*
 * digitosDirecto.cpp
 *
 *  Created on: 26 jun. 2023
 *      Author: chor
 */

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


//Asumo catodo comun
// Apago o enciendo todos los displays a traves de sus pines gpio_out de habilitacion colocados todos en el bus_habilitciones
// Si es catodo comun --> 1 apaga.   Si es anodo comun --> 0 apaga
//Si es  catodo comun --> 0 enciend. Si es anodo comun --> 1 enciende
void bus_habilitaciones::setValor(bool val)
{
	for(uint8_t i = 0; i < cantidad; i++)
		habilitaciones[i].setValor(val);
}


//Asumo catodo comun
void bus_habilitaciones::encenderSiguiente(uint8_t digito_actual)
{
	//1. Guardo el valor del iterador digito_actual que recibo como parametro en una variable iterador del mismo nombre y tipo que es private
	//de la class bus_habilitaciones y que existe para cada objeto de este tipo
	this->digito_actual = digito_actual;

	//2. Apago el display correspondinte actual. Si es catodo comun --> 1 apaga. Si es anodo comun --> 0 apaga
	habilitaciones[this->digito_actual].setValor(1);

	//3. Incremento el iterador digito_actual propio del objeto bus_habilitaiones
	this->digito_actual++;

	//4. Pregunto si digito_actual alcanza las iteraciones totales y lo reseteo
	//Opcion 1
	this->digito_actual %= cantidad;
	//Opcion 2
	//if(this->digito_actual == cantidad)
	//	this->digito_actual = 0;

	//5. Enciendo el display siguiente dado por el iterador incremendado digito_actual. Si es catodo comun --> 0 enciende. Si es anodo comun --> 1 apaga
	habilitaciones[this->digito_actual].setValor(0);

}
