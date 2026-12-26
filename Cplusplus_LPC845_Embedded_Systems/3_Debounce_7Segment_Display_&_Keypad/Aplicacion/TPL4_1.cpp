/*
 * [ESP] Realizar un programa que detecte la opresión de la tecla conectada al pin P0.4. Ante la
 * opresión de dicha tecla se deberá incrementar un contador. La lectura de la tecla deberá
 * hacerse mediante el método uint8_t GetKey() de la clase DigitalInput, que se encuentra
 * en el proyecto del TPL4. Para la utilización del mismo, se deberá completar el constructor
 * de la clase PerifericoTemporizado, y la función callback de la clase DigitalInput, que se
 * encarga de leer la tecla y hacer el anitrrebote de la misma. Verificar el funcionamiento
 * mediante la colocación de un breakpoint en la suma de la variable.
 * [ENG] Write a program that detects presses of the key on pin P0.4 and increments
 * a counter on each press. Read the key with uint8_t GetKey() of the DigitalInput
 * class, found in the TPL4 project. To use it, complete the constructor of
 * PerifericoTemporizado and the callback of DigitalInput, which reads and
 * debounces the key. Check it works by placing a breakpoint on the line that
 * increments the variable.
 */
/*
#include <cr_section_macros.h>
#include <DR_Init.h>
#include <DigitalInput.h>

#define	PORT_PULS		0,4

int main(void)
{
	InicializarHW();
	InicializarPLL();

	ledR->setValor(1);
	ledG->setValor(1);
	ledB->setValor(1);

	uint32_t contador = 0;
	uint8_t tecla_leida = 0xFF;
	DigitalInput pulsUsr(PORT_PULS);

    while(1)
    {
        tecla_leida = pulsUsr.getKey();
        if(!tecla_leida)
        	contador++;
    }
    return 0 ;
}
*/
