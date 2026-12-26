/*
 * [ESP] Agregar además la funcionalidad de que si no se presiona una tecla en 10 segundos el
 * display se apague. Para esto generar un método apagar() y encender() en la clase
 * Display7Segmentos, modificando el callback para que las mismas funcionen. Se puede
 * agregar también el método apagarDígitos en la clase bus_segmentos, de considerarlo
 * necesario.
 * [ENG] Also turn the display off if no key is pressed for 10 seconds. To do this, create
 * apagar() and encender() methods in the Display7Segmentos class and modify the
 * callback to support them. An apagarDígitos method can also be added to the
 * bus_segmentos class if needed.
 */
/*
#include <cr_section_macros.h>
#include <DR_Init.h>
#include <DigitalInput.h>
#include <Display7Segs.h>
#include <gpio_in.h>
#include <gpio_out.h>
#include <Timer.h>

#define	PORT_PULS		0,4
#define	CANT_DIGITOS	3
#define	FRECUENCIA		5
#define	PORT_CLK		0,19
#define	PORT_RST		0,18
#define	PORT_SEG_A		0,23
#define	PORT_SEG_B		0,22
#define	PORT_SEG_C		0,21
#define	PORT_SEG_D		0,20

void apagar_display(void);

bool flag_display_off = false;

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

	// [ESP] Creo un timer para apagar el display despues de 10 segundos
	// [ENG] Create a timer that turns off the display after 10 seconds
	Timer timer_display(10000, apagar_display, false);
	timer_display.start();

    while(1)
    {
    	display.setValor(contador);

    	tecla_leida = pulsUsr.getKey();

        if(!tecla_leida)
        {
        	timer_display.stop();

        	contador++;
        	if(contador > 999)
        		contador = 0;

        	display.encender();

        	timer_display.start();
        }

        if(flag_display_off == true)
        {
        	display.apagar();
        	flag_display_off = false;
        }
    }

    return 0 ;
}

void apagar_display(void)
{
	flag_display_off = true;
}
*/
