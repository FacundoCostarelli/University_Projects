/* [ESP] Envía un caracter por pulsación y enciende un led según el recibido.
 * [ENG] Sends a character per press and lights an LED based on the received one. */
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
extern gpio_out *ledR;
extern gpio_out *ledG;
extern gpio_out *ledB;

int main(void)
{
	InicializarPLL();
	InicializarHW();

	char caracter_enviado = '1';
	int16_t caracter_recibido = -1;	//[ESP] int16_t para distinguir el -1 (sin datos) de un caracter / [ENG] int16_t to tell -1 (no data) apart from a character
	PinInt pulsUsr(0, 4, pulsador, 0 ,1);
	serialCom comTP(115200, 16, 17);


	ledR->setValor(1);
	ledG->setValor(1);
	ledB->setValor(1);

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

        caracter_recibido = comTP.Recibir();
		if(caracter_recibido != -1)
		{
			switch (caracter_recibido)
			{
				case '1':
					ledR->setValor(0);
					ledG->setValor(1);
					ledB->setValor(1);
					break;

				case '2':
					ledR->setValor(1);
					ledG->setValor(0);
					ledB->setValor(1);
					break;

				case '3':
					ledR->setValor(1);
					ledG->setValor(1);
					ledB->setValor(0);
					break;
			}
		}
    }
    return 0 ;
}


void pulsador(void)
{
	flag_pulsador = true;
}
*/
