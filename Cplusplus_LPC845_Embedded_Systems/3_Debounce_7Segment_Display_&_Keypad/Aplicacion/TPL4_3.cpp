/*
 * [ESP] Modificar el ejemplo anterior de manera de poder incrementar el tiempo entre llamados a la
 * función callback de la clase Display7Segmentos. El objetivo de aumentar dicho tiempo es
 * encontrar la menor frecuencia con la que se puede invocar a la función callback() dentro
 * del Systick, sin notar que los dígitos parpadeen. Dicha modificación no debe modificar el
 * tiempo que se tarda en invocar otras funciones callback, como la del antirrebote de la tecla.
 * [ENG] Modify the previous example so that the time between calls to the Display7Segmentos callback
 * can be increased. The goal is to find the lowest frequency at which callback() can be called
 * from the SysTick without visible flicker. This change must not affect the timing of
 * other callbacks, such as the key debounce.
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
#define	FRECUENCIA		5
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
	display.barridoDisplay(FRECUENCIA);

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
