/*
 * Modificar el ejemplo anterior de manera de que la lectura de la tecla se haga ahora desde
 * el teclado matricial. Para lo mismo utilizar la clase Teclado que se encuentra en el
 * proyecto, y copiar la función callback de DigitalInput, modificando la lectura del pin por un
 * método uint8_t TecladoHw(), que haga el barrido del teclado. En la aplicación se deberán
 * instanciar los vectores de gpios para instanciar el objeto teclado. Se le pueden asignar
 * diferentes funcionalidades a cada tecla. Por nombrar algunas, podrían ser: incrementar el
 * valor de la variable en 1, en 10, en 100, decrementarla en la misma cantidad, resetear el
 * contador, modificar la frecuencia en el llamado a la función BarridoDisplay, etc. Elegir las
 *  funcionalidades que se consideren para cada botón.
 */

#include <cr_section_macros.h>
#include <DR_Init.h>
#include <DigitalInput.h>
#include <Display7Segs.h>
#include <gpio_in.h>
#include <gpio_out.h>
#include <Timer.h>
#include <Teclado.h>

#define	CANT_DIGITOS	3
#define	PORT_CLK		0,19
#define	PORT_RST		0,18
#define	PORT_SEG_A		0,23
#define	PORT_SEG_B		0,22
#define	PORT_SEG_C		0,21
#define	PORT_SEG_D		0,20
#define CANT_FILAS		3
#define PORT_FILA_0		0,26
#define PORT_FILA_1		0,15
#define PORT_FILA_2		0,8
#define CANT_COLUMNAS	2
#define PORT_COL_0		0,28
#define PORT_COL_1		0,27


bool flag_display_off = false;


int main(void)
{
	InicializarHW();
	InicializarPLL();

	ledR->setValor(1);
	ledG->setValor(1);
	ledB->setValor(1);

	uint32_t contador = 0;
	uint8_t aumento = 1;
	uint8_t tecla_leida = Teclado::NO_KEY;
	uint8_t frecuencia = 0;

	//Declaraciones necesarias para el teclado
	gpio_in fila0(PORT_FILA_0);
	gpio_in fila1(PORT_FILA_1);
	gpio_in fila2(PORT_FILA_2);

	gpio_in * ptr_filas = new gpio_in[3];
	ptr_filas[0] = fila0;
	ptr_filas[1] = fila1;
	ptr_filas[2] = fila2;

	gpio_out col0(PORT_COL_0);
	gpio_out col1(PORT_COL_1);

	gpio_out * ptr_columnas = new gpio_out[2];
	ptr_columnas[0] = col0;
	ptr_columnas[1] = col1;

	Teclado teclado1(ptr_filas, CANT_FILAS, ptr_columnas, CANT_COLUMNAS);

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
	display.barridoDisplay(frecuencia);

    while(1)
    {
    	display.setValor(contador);
    	tecla_leida = teclado1.getKey();

        if(tecla_leida != Teclado::NO_KEY)
        {
        	switch (tecla_leida)
        	{
        	case 0:							//Aumenta de 1 en 1, de 10 en 10 o de 100 en 100
        		contador += (1*aumento);
        		if(contador > 999)
					contador -= 1000;
        		break;

        	case 1:							//Decrementa de 1 en 1, de 10 en 10 o de 100 en 100
        		if(contador < aumento)
        			contador += 1000;
        		contador -= (1*aumento);
        		break;

        	case 2:							//Cambia el valor de aumento o decremento
        		aumento *= 10;
				if(aumento > 100)
					aumento = 1;
        		break;

        	case 3: 						//Resetea el contador y la frecuencia
        		contador = 0;
        		frecuencia = 0;
        		display.barridoDisplay(frecuencia);
        		break;

        	case 4:
        		frecuencia += 20;			//Cambia la frecuencia de barrido del display
        		if(frecuencia > 100)
        			frecuencia = 0;
        		display.barridoDisplay(frecuencia);
        		break;

        	case 5:							//Apaga o enciende el display
        		if(flag_display_off == true)
        		{
        			display.encender();
        			flag_display_off = false;
        		}
        		else if(flag_display_off == false)
        		{
        			display.apagar();
        			flag_display_off = true;
        		}
        		break;
        	}
        }
    }

    return 0 ;
}

