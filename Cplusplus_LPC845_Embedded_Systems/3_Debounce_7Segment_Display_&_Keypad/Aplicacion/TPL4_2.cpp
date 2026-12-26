/*
 * [ESP] A partir del programa anterior, utilizar 3 dígitos del display 7 segmentos de la placa para
 * mostrar dicho valor (La misma posee un solo display de 6 dígitos, pero barriendo solo 3
 * podremos dejar 3 encendidos y el resto apagados). La escritura en el display debe hacerse
 * a partir de la clase Display7Segmentos que se encuentra en el TPL. Completar la misma
 * con un método setValor( uint32_t nro ), que reciba el número que se quiere mostrar y lo
 * convierta en un array global, en donde cada posición del array contendrá un dígito de dicho
 * número. Luego realizar el método callback(), de la clase, que será invocada cíclicamente
 * en el systick, mostrando en cada uno de los displays el dígito correspondiente. Hacer un
 * main() que instancie los objetos gpio necesarios para la utilización de la clase, e instancie
 * también el objeto Display7Segmentos. Modificar la cantidad de rebotes en el pulsador y
 * observar si se detectan rebotes en el contador.
 * [ENG] Starting from the previous program, use 3 digits of the board's 7-segment display to
 * show the value (the board has a single 6-digit display; scanning only 3 keeps 3 on and
 * the rest off). Write to the display through the Display7Segmentos class of the TPL. Complete
 * it with setValor( uint32_t nro ), which splits the number into a global array with one digit
 * per position. Then write callback(), called cyclically from the SysTick, which shows the
 * matching digit on each display. Write a main() that creates the required gpio objects and
 * the Display7Segmentos object. Change the number of bounces of the button and check whether
 * the counter detects bounces.
 */
/*
#include <cr_section_macros.h>
#include <DR_Init.h>
#include <DigitalInput.h>
#include <Display7Segs.h>
#include <gpio_in.h>
#include <gpio_out.h>

#define	PORT_PULS		0,4
#define	CANT_DIGITOS	3
#define	PORT_CLK		0,19
#define	PORT_RST		0,18
#define	PORT_SEG_A		0,23
#define	PORT_SEG_B		0,22
#define	PORT_SEG_C		0,21
#define	PORT_SEG_D		0,20


int main(void)
{
	InicializarHW();
	InicializarPLL();

	ledR->setValor(1);
	ledG->setValor(1);
	ledB->setValor(1);

	// [ESP] Declaraciones necesarias para el pulsador / [ENG] Declarations for the push button
	uint32_t contador = 0;
	uint8_t tecla_leida = 0xFF;
	DigitalInput pulsUsr(PORT_PULS);

	// [ESP] Declaraciones necesarias para el bus de habilitaciones / [ENG] Declarations for the enable bus
	gpio_out clock(PORT_CLK);
	gpio_out reset(PORT_RST);

	bus_habilitaciones ptr_habilitaciones(CANT_DIGITOS, clock, reset);

	// [ESP] Declaraciones necesarias para el bus de segmentos / [ENG] Declarations for the segment bus
	gpio_out segmentoA(PORT_SEG_A);
	gpio_out segmentoB(PORT_SEG_B);
	gpio_out segmentoC(PORT_SEG_C);
	gpio_out segmentoD(PORT_SEG_D);

	gpio_out * ptr_segmentos = new gpio_out[4];
	ptr_segmentos[0] = segmentoA;
	ptr_segmentos[1] = segmentoB;
	ptr_segmentos[2] = segmentoC;
	ptr_segmentos[3] = segmentoD;

	bus_segmentos segmentos(ptr_segmentos);

	// [ESP] Creo un display / [ENG] Create a display
	Display7Segs display(CANT_DIGITOS, &segmentos, &ptr_habilitaciones);

    while(1)
    {
    	display.setValor(contador);

        tecla_leida = pulsUsr.getKey();
        if(!tecla_leida)
        	contador++;

        if(contador > 999)
        	contador = 0;
    }

    return 0 ;
}
*/
