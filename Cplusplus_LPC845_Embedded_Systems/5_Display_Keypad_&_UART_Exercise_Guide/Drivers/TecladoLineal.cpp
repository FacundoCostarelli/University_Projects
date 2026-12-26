/*
 * TecladoLineal.cpp
 *
 *  Created on: 19 oct. 2024
 *      Author: Facun
 */
/* [ESP] Implementación del teclado de una tecla por pin.
 * [ENG] One-key-per-pin keypad implementation. */




#include <TecladoLineal.h>

//uint8_t TecladoLineal::tecla_anterior = NO_KEY;
//uint8_t TecladoLineal::contador = 0;

TecladoLineal::TecladoLineal(uint8_t cant_teclas, uint8_t * nros_pines)
{
	Cant_teclas = cant_teclas;
	buffer_key = NO_KEY;

	Teclas = new gpio_in *[cant_teclas];
	estado_teclas = new estado[cant_teclas];

	for( uint8_t i = 0; i < cant_teclas; i++ )
	{
		Teclas[i] = new gpio_in (0, nros_pines[i]);
		estado_teclas[i] = SUELTO;
	}
}


TecladoLineal::~TecladoLineal()
{
	for (uint8_t i = 0; i < Cant_teclas; i++) {
		//Teclas[i]->~DigitalInput();
		delete Teclas[i];  // [ESP] Libera la memoria de cada objeto DigitalInput / [ENG] Free the memory of each DigitalInput object
	}
	delete[] Teclas;  // [ESP] Libera el array de punteros / [ENG] Free the array of pointers
	delete[] estado_teclas;
}
/*
uint8_t TecladoLineal::tecladoHw()
{
	// [ESP] Asumo que nunca se van a presionar 2 teclas en simultaneo
	// [ENG] Assume that 2 keys are never pressed at the same time
	uint8_t nro_tecla = NO_KEY;
	for(uint8_t i = 0; i < Cant_teclas; i++)
	{
		if(Teclas[i]->getValor() == 0)
		{
			nro_tecla = i;

			estado_teclas[i] = PRESIONADO;
			break;
		}
		else
		{
			nro_tecla = i;
			estado_teclas[i] = SUELTO;
			//break;
		}
	}

	return nro_tecla;
}
*/

uint8_t TecladoLineal::tecladoHw()
{
    uint8_t nro_tecla = NO_KEY;
    for (uint8_t i = 0; i < Cant_teclas; i++)
    {
        if (Teclas[i]->getValor() == 0)  // [ESP] Detecta si la tecla está presionada / [ENG] Detect whether the key is pressed
        {
            nro_tecla = i;
            estado_teclas[i] = PRESIONADO;
        }
        else
        {
            estado_teclas[i] = SUELTO;
        }
    }

    return nro_tecla;
}

bool TecladoLineal::get_estado_tecla(uint8_t nro_tecla)
{
	return estado_teclas[nro_tecla] == PRESIONADO;
}


uint8_t TecladoLineal::getKey()
{
	uint8_t retorno = buffer_key;
	buffer_key = NO_KEY;
	return retorno;
}


/*
void TecladoLineal::callback ()

{
	static uint8_t tecla_anterior = NO_KEY;
	static uint8_t contador = 0;

	//tecla_anterior = NO_KEY;
	//contador = 0;

	uint8_t nueva_tecla = tecladoHw();

	if ( (nueva_tecla == tecla_anterior) && (contador < cant_rebotes))
	{
		contador++;
		if ( contador == cant_rebotes )
			{
				buffer_key = nueva_tecla;
			}
	}
	else if ( nueva_tecla != tecla_anterior )
		contador = 0;

	tecla_anterior = nueva_tecla;
}

*/

void TecladoLineal::callback()
{
    static uint8_t tecla_anterior = NO_KEY;
    static uint8_t contador = 0;
    static bool tecla_confirmada_presionada = false;

    uint8_t nueva_tecla = tecladoHw();

    // [ESP] Detección de antirrebote para evento de tecla presionada
    // [ENG] Debounce for the key-pressed event
    if (nueva_tecla == tecla_anterior && contador < cant_rebotes)
    {
        contador++;
        if (contador == cant_rebotes)
        {
            if (!tecla_confirmada_presionada && estado_teclas[nueva_tecla] == PRESIONADO)
            {
                buffer_key = nueva_tecla;  // [ESP] Registra evento de tecla presionada / [ENG] Register the key-pressed event
                tecla_confirmada_presionada = true;
            }
        }
    }
    else if (nueva_tecla != tecla_anterior)
    {
        contador = 0;
    }

    // [ESP] Detección de evento de tecla soltada / [ENG] Detect the key-released event
    if (tecla_confirmada_presionada && estado_teclas[tecla_anterior] == SUELTO)
    {
        buffer_key = tecla_anterior;  // [ESP] Registra evento de tecla soltada / [ENG] Register the key-released event
        tecla_confirmada_presionada = false;
    }

    tecla_anterior = nueva_tecla;
}
