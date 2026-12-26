/*
 * main7.cpp
 *
 *  Created on: 27 oct. 2024
 *      Author: Facun
 */
/* [ESP] Carga un código por teclado, lo muestra y lo envía por puerto serie.
 * [ENG] Reads a code from the keypad, shows it and sends it through the serial port. */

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
// [ESP] Teclas teclado matricial / [ENG] Matrix keypad keys:
// [ESP] FILAS (ENTRADAS) / [ENG] ROWS (INPUTS):
#define	FILA0	0,26
#define	FILA1	0,15
#define	FILA2	0,8


// [ESP] COLUMNAS (SALIDAS) / [ENG] COLUMNS (OUTPUTS):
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
// [ESP] Declaro los gpio que voy a usar para filas y columnas:
// [ENG] Declare the GPIOs used for rows and columns:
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

	PinInt pulsador_borrar(0,12, func_pulsador_borrar,0,1);//[ESP] Tecla para borrar / [ENG] Delete key
	PinInt pulsador_enviar_datos(0,4, func_pulsador_enviar,0,1);//[ESP] Tecla para enviar dato por puerto serie / [ENG] Key that sends the data through the serial port

	// [ESP] Declaro los gpio que voy a usar para el counter / [ENG] Declare the GPIOs used for the counter:
	gpio_out rst(RST);
	gpio_out clk(CLK);

    bus_habilitaciones ptr_habilitaciones(CANT_DIGITOS, clk, rst);

	// [ESP] Declaro los gpio que voy a usar para los segmentos / [ENG] Declare the GPIOs used for the segments:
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

	// [ESP] Genero un nuevo display / [ENG] Create a new display:
	uint8_t frecuencia = 0;
	uint32_t valor_inicial = 0;
	Display7Segs disp1 ( CANT_DIGITOS , &segmentos , &ptr_habilitaciones );
	disp1.barridoDisplay(frecuencia);
	disp1.setValor(valor_inicial);//[ESP] Comienza todo en 0 / [ENG] Everything starts at 0


	uint8_t codigo_teclas[3] = {0,0,0};
	uint8_t ascii_teclas[3];
	uint8_t ultimo_lugar = 2;
	int8_t cont_recepcion_teclas = 2;
	//USAR EN OPCION ALTERNATIVAuint32_t valor_codigo = 0;

	// [ESP] Objeto para modelizar la comunicación serie / [ENG] Object that models the serial communication:
	// [ESP] Por defecto el pin para transmision es el P025 y el de recepcion P0.24:
	// [ENG] By default the transmission pin is P0.25 and the reception pin is P0.24:
	serialCom comPC(9600);

	while(1)
	{
		disp1.setValor(codigo_teclas);//[ESP] OPCION ALTERNATIVA disp1.setValor(valor_codigo) con uint32_t el parámetro / [ENG] ALTERNATIVE: disp1.setValor(valor_codigo) with a uint32_t parameter
		tecla = teclado1.getKey();
		//disp1.setValor((uint32_t)tecla);
		if(tecla != Teclado::NO_KEY && cont_recepcion_teclas > 0)
		{
			codigo_teclas[ultimo_lugar-2] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar];
			codigo_teclas[ultimo_lugar] = tecla;
			cont_recepcion_teclas--;
			// [ESP] OPCION ALTERNATIVA valor_codigo = convertArrayToUint32(codigo_teclas,3); con uint32_t el parámetro
			// [ENG] ALTERNATIVE: valor_codigo = convertArrayToUint32(codigo_teclas,3); with a uint32_t parameter

		}

		if(flag_borrar == true && cont_recepcion_teclas <= 2)
		{
			flag_borrar = false;
			// [ESP] 1er i = 2, 2do i = 1, 3ero i = 0 / [ENG] 1st i = 2, 2nd i = 1, 3rd i = 0
			codigo_teclas[ultimo_lugar] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar-2];
			codigo_teclas[ultimo_lugar-2] = 0;
			// [ESP] ultimo_lugar = posicion 2 en vector codigo_teclas
			// [ENG] ultimo_lugar = position 2 in the codigo_teclas vector
			// [ESP] Ej / [ENG] Example
			// [ESP] Pre-ciclo 753 / [ENG] Before the cycle 753
			// [ESP] 1er ciclo 075 / [ENG] 1st cycle 075
			// [ESP] 2do ciclo 007 / [ENG] 2nd cycle 007
			// [ESP] 3er ciclo 000 / [ENG] 3rd cycle 000
			//OPCION ALTERNATIVA valor_codigo = convertArrayToUint32(codigo_teclas,cont_recepcion_teclas);

			cont_recepcion_teclas++;

		}

		if( flag_enviar == true)
		{
			flag_enviar = false;

			for (uint8_t i = 0; i < 3; i++)
			{
				ascii_teclas[i] = codigo_teclas[i] + '0';  // [ESP] Conversión a ASCII / [ENG] Conversion to ASCII
			}

			comPC.Transmitir(ascii_teclas, 3);

		}

	}
	return 0 ;
}
// [ESP] USAR EN OPCION ALTERNATIVA / [ENG] USED IN THE ALTERNATIVE OPTION
uint32_t convertArrayToUint32(const uint8_t* arr, uint8_t length) {
    uint32_t result = 0;
    // [ESP] Limita la longitud a 3, porque solo hay tres dígitos
    // [ENG] Ensure length doesn't exceed 3, as you only have three digits
    length = (length > 3) ? 3 : length;

    for (uint8_t i = 0; i < length; i++) {
        result = result * 10 + arr[i]; // [ESP] Asume que arr[i] contiene un solo dígito (0-9) / [ENG] Assuming arr[i] contains single digits (0-9)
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
