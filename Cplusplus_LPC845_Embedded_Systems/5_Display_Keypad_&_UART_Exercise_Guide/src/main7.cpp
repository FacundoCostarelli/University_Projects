/*
 * main7.cpp
 *
 *  Created on: 27 oct. 2024
 *      Author: Facun
 */

/*
#include <cr_section_macros.h>
#include <DigitalInput.h>
#include <gpio_in.h>
#include <gpio_out.h>
#include <DR_Init.h>
#include <PinInt.h>
#include <Timer.h>
#include <LPC845.h>
#include <Teclado.h>
#include <serialCom.h>
#include <Display7Segs.h>




uint8_t strlen_uint8_t(const uint8_t * ptr_str);
uint32_t convertArrayToUint32(const uint8_t* arr, uint8_t length);
//Teclas teclado matricial:
//FILAS (ENTRADAS):
#define	FILA0	0,26
#define	FILA1	0,15
#define	FILA2	0,8


//COLUMNAS (SALIDAS):
#define	COL0	0,28
#define	COL1	0,27


#define BCD_A	0,23
#define BCD_B	0,22
#define BCD_C	0,21
#define BCD_D	0,20

#define RST		0,18
#define CLK		0,19


#define CANT_DIGITOS	3

void func_pulsador_borrar();
void func_pulsador_enviar();

bool flag_borrar = false;
bool flag_enviar = false;
int main(void) {


	InicializarHW ();
    InicializarPLL ();
//Declaro los gpio que voy a usar para filas y columnas:
	gpio_in fila0 ( FILA0 );
	gpio_in fila1 ( FILA1 );
	gpio_in fila2 ( FILA2 );

	gpio_in* filas = new gpio_in[3];
	filas[0] = fila0;
	filas[1] = fila1;
	filas[2] = fila2;


	gpio_out col0 ( COL0 );
	gpio_out col1 ( COL1 );
	gpio_out* columnas = new gpio_out[2];
	columnas[0] = col0;
	columnas[1] = col1;


	Teclado teclado1 ( filas , 3 , columnas , 2 );
	uint8_t tecla = Teclado::NO_KEY;

	PinInt pulsador_borrar(0,12, func_pulsador_borrar,0,1);//Tecla para borrar
	PinInt pulsador_enviar_datos(0,4, func_pulsador_enviar,0,1);//Tecla para enviar dato por puerto serie

	//Declaro los gpio que voy a usar para el counter:
	gpio_out rst(RST);
	gpio_out clk(CLK);

    bus_habilitaciones ptr_habilitaciones(CANT_DIGITOS, clk, rst);

	//Declaro los gpio que voy a usar para los segmentos:
	gpio_out seg_a(BCD_A);
	gpio_out seg_b(BCD_B);
	gpio_out seg_c(BCD_C);
	gpio_out seg_d(BCD_D);

	gpio_out *bcd = new gpio_out[4];
	bcd[0] = seg_a;
	bcd[1] = seg_b;
	bcd[2] = seg_c;
	bcd[3] = seg_d;

	bus_segmentos segmentos(bcd);

	//Genero un nuevo display:
	uint8_t frecuencia = 0;
	uint32_t valor_inicial = 0;
	Display7Segs disp1 ( CANT_DIGITOS , &segmentos , &ptr_habilitaciones );
	disp1.barridoDisplay(frecuencia);
	disp1.setValor(valor_inicial);//Comienza todo en 0


	uint8_t codigo_teclas[3] = {0,0,0};
	uint8_t ascii_teclas[3];
	uint8_t ultimo_lugar = 2;
	int8_t cont_recepcion_teclas = 2;
	//USAR EN OPCION ALTERNATIVAuint32_t valor_codigo = 0;

	//Objeto para modelizar la comunicación serie:
	//Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	serialCom comPC(9600);

	while(1)
	{
		disp1.setValor(codigo_teclas);//OPCION ALTERNATIVA disp1.setValor(valor_codigo) con uint32_t el parámetro
		tecla = teclado1.getKey();
		//disp1.setValor((uint32_t)tecla);
		if(tecla != Teclado::NO_KEY && cont_recepcion_teclas > 0)
		{
			codigo_teclas[ultimo_lugar-2] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar];
			codigo_teclas[ultimo_lugar] = tecla;
			cont_recepcion_teclas--;
			// OPCION ALTERNATIVA valor_codigo = convertArrayToUint32(codigo_teclas,3); con uint32_t el parámetro

		}

		if(flag_borrar == true && cont_recepcion_teclas <= 2)
		{
			flag_borrar = false;
			//1er i = 2, 2do i = 1, 3ero i = 0
			codigo_teclas[ultimo_lugar] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar-2];
			codigo_teclas[ultimo_lugar-2] = 0;
			//ultimo_lugar = posicion 2 en vector codigo_teclas
			//Ej
			//Pre-ciclo 753
			//1er ciclo 075
			//2do ciclo 007
			//3er ciclo 000
			//OPCION ALTERNATIVA valor_codigo = convertArrayToUint32(codigo_teclas,cont_recepcion_teclas);

			cont_recepcion_teclas++;

		}

		if( flag_enviar == true)
		{
			flag_enviar = false;

			for (uint8_t i = 0; i < 3; i++)
			{
				ascii_teclas[i] = codigo_teclas[i] + '0';  // Conversión a ASCII
			}

			comPC.Transmitir(ascii_teclas, 3);

		}

	}
	return 0 ;
}
//USAR EN OPCION ALTERNATIVA
uint32_t convertArrayToUint32(const uint8_t* arr, uint8_t length) {
    uint32_t result = 0;
    // Ensure length doesn't exceed 3, as you only have three digits
    length = (length > 3) ? 3 : length;

    for (uint8_t i = 0; i < length; i++) {
        result = result * 10 + arr[i]; // Assuming arr[i] contains single digits (0-9)
    }

    return result;
}

void func_pulsador_borrar()
{
	flag_borrar = true;
}
void func_pulsador_enviar()
{
	flag_enviar = true;
}
*/
