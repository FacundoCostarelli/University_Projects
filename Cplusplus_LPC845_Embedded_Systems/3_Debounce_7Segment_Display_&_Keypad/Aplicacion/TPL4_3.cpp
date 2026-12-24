/*
 * Modificar el ejemplo anterior de manera de poder incrementar el tiempo entre llamados a la
 * función callback de la clase Display7Segmentos. El objetivo de aumentar dicho tiempo es
 * encontrar la menor frecuencia con la que se puede invocar a la función callback() dentro
 * del Systick, sin notar que los dígitos parpadeen. Dicha modificación no debe modificar el
 * tiempo que se tarda en invocar otras funciones callback, como la del antirrebote de la tecla.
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

	//Declaraciones necesarias para el pulsador
	uint32_t contador = 0;
	uint8_t tecla_leida = 0xFF;
	DigitalInput pulsUsr(PORT_PULS);

	//Declaraciones necesarias para el bus de habilitaciones
	gpio_out clock(PORT_CLK);
	gpio_out reset(PORT_RST);

	bus_habilitaciones ptr_habilitaciones(CANT_DIGITOS, clock, reset);

	//Declaraciones necesarias para el bus de segmentos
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

	//Creo un display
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
