/*
 * main1.cpp
 *
 *  Created on: 3 oct. 2024
 *      Author: Facun
 */
/* [ESP] Cada pulsación envía por UART un caracter, del '1' al '3'.
 * [ENG] Each press sends a character through the UART, from '1' to '3'. */

/*
 * Copyright 2022 NXP
 * NXP confidential.
 * This software is owned or controlled by NXP and may only be used strictly
 * in accordance with the applicable license terms.  By expressly accepting
 * such terms or by downloading, installing, activating and/or otherwise using
 * the software, you are agreeing that you have read, and that you agree to
 * comply with and are bound by, such license terms.  If you do not agree to
 * be bound by the applicable license terms, then you may not retain, install,
 * activate or otherwise use the software.
 */
/*
#include <cr_section_macros.h>
#include <serialCom.h>
#include <gpio_out.h>
#include <gpio_in.h>
#include <DR_Init.h>
#include <PinInt.h>

void pulsador(void);
bool flag_pulsador = false;

int main(void)
{
	InicializarPLL();
	InicializarHW();

	char caracter_enviado = '1';
	PinInt pulsUsr(0, 4, pulsador, 0 ,1);
	serialCom comTP(115200, 16, 17);

    while(1)
    {
        if(flag_pulsador == true)
        {
        	flag_pulsador = false;
        	comTP.Transmitir_polling(caracter_enviado);
        	caracter_enviado++;
        	if(caracter_enviado == '4')
        		caracter_enviado = '1';
        }
    }
    return 0 ;
}


void pulsador(void)
{
	flag_pulsador = true;
}
*/



