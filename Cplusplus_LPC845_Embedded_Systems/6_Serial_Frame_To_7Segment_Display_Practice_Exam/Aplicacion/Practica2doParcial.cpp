/*
===============================================================================
 Name        : main.c
 Author      : $(author)
 Version     :
 Copyright   : $(copyright)
 Description : main definition
===============================================================================
*/

#include <cr_section_macros.h>
#include "../Drivers/DigitalInput.h"
#include "../Drivers/gpio/gpio_in.h"
#include "../Drivers/gpio/gpio_out.h"
#include "../Drivers/LPC845.h"
#include "../Drivers/PerifericoTemporizado.h"
#include "../Drivers/PinInt.h"
#include "../Drivers/Systick.h"
#include "../Drivers/Timer.h"
#include "../Drivers/SerialCom/serialCom.h"
#include "../Drivers/DR_Init.h"
#include "../Drivers/Display7Segs/bus_segmentos.h"
#include "../Drivers/Display7Segs/bus_habilitaciones.h"
#include "../Drivers/Display7Segs/Display7Segs.h"
#include "../Aplicacion/MdeRecepcionserialCom.h"

#define CANT_DIGITOS	3

#define SEG_A	0,0
#define SEG_B	0,1
#define SEG_C	0,2
#define SEG_D	0,3
#define SEG_E	0,4
#define SEG_F	0,5
#define SEG_G	0,6

#define DIG_0	0,7
#define DIG_1	0,8
#define DIG_2	0,9


serialCom* ptrSerialCom = nullptr;
//bool flag_encender = true;
bool flag_timer_out_display = false;
void func_control_display();

int main(void) {

	InicializarHW();
	InicializarPLL ();
	//1. Creo individualmente los objetos gpio_out asociados a cada segmento. Puesto que hay conocer pin y puerto asociado antes de operar.
	//Declaro los gpio que voy a usar para los segmentos:
	gpio_out seg_a(SEG_A);
	gpio_out seg_b(SEG_B);
	gpio_out seg_c(SEG_C);
	gpio_out seg_d(SEG_D);
	gpio_out seg_e(SEG_E);
	gpio_out seg_f(SEG_F);
	gpio_out seg_g(SEG_G);

	//2. Coloco todos los objetos gpio_out de segmentos en un array de gpio_out
	gpio_out *segs = new gpio_out[7];
	segs[0] = seg_a;
	segs[1] = seg_b;
	segs[2] = seg_c;
	segs[3] = seg_d;
	segs[4] = seg_e;
	segs[5] = seg_f;
	segs[6] = seg_g;

	//3. Unifico el array de objetos gpio_out de segmentos en un unico objeto de bus de segmentos
	bus_segmentos segmentos( segs );

	//4. Creo los objetos gpio_out asociados a los pines de habilitacion de digitos
	//Declaro los gpio que voy a usar para los digitos:
	gpio_out dig0(DIG_0);
	gpio_out dig1(DIG_1);
	gpio_out dig2(DIG_2);

	//5. Coloco todos los objetos gpio_out de habilitacion de digitos en un array de gpio_out
	gpio_out *digs = new gpio_out[CANT_DIGITOS];
	digs[0] = dig0;
	digs[1] = dig1;
	digs[2] = dig2;

	//6. Unifico el array de objetos de gpio_out de habilitaciones de digitos en un unico objeto de bus de habilitaciones
	bus_habilitaciones digitos ( CANT_DIGITOS , digs );

	//7. Genero un nuevo objeto display el cual se forma de un objeto bus_segmentos, un objeto bus_habilitaciones y la cantidad de digitos
	Display7Segs display ( CANT_DIGITOS , &segmentos , &digitos);

	//8. Creo variables, objetos e ejecuto inicilizaciones necesarias por mi durante el examen
	int16_t data = serialCom::NO_DATA;
	int16_t ultimo_dato = serialCom::NO_DATA;
	const uint8_t display_apagado[CANT_DIGITOS] = {17,17,17};//17 es el codigo APAGADO de la tabla de segmentos
	display.setValor(display_apagado);
	DigitalInput pulsador_mostrar_data(0,4);
	serialCom comPC(9600,25,24);//Asumo Tx P0.25 y Rx P0.24
	ptrSerialCom = &comPC;

	uint32_t tiempo_display = 5000;
	Timer Timer_Display(tiempo_display, func_control_display,true);
	//Timer ( uint32_t _tiempo , void (*_Handler) (void) , bool _recargar = false );

    while(1)
    {

    	data = MdeRecepcion();

    	//Guardo el ultimo dato recibido, ya que el pulsador se puede presionar en cualquier momento
    	if(data != serialCom::NO_DATA)
    		ultimo_dato = data;

    	if(pulsador_mostrar_data.getFlanco() == DigitalInput::PRESIONADO && ultimo_dato != serialCom::NO_DATA)
    	{
    		display.setValor((uint32_t)ultimo_dato);
    		flag_timer_out_display = false;
    		Timer_Display.start();
    	}
    	else if(flag_timer_out_display == true)
    	{
    		Timer_Display.stop();
    		//El barrido del display redibuja cada digito, por eso cargo el codigo de apagado en todos
    		display.setValor(display_apagado);
    		flag_timer_out_display = false;
    	}

    }
    return 0 ;
}

void func_control_display()
{
	flag_timer_out_display = true;
}
