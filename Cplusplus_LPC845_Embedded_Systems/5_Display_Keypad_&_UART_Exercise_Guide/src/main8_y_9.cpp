/*
 * main8.cpp
 *
 *  Created on: 6 nov. 2024
 *      Author: Facun
 */
/* [ESP] Envía el código del teclado en una trama y muestra la trama recibida.
 * [ENG] Sends the keypad code in a frame and shows the received frame. */


/*
 * main7.cpp
 *
 *  Created on: 27 oct. 2024
 *      Author: Facun
 */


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
#include <MdeRecepcionserialCom.h>


uint8_t strlen_uint8_t(const uint8_t * ptr_str);
uint32_t convertArrayToUint32(const uint8_t* arr, uint8_t length);
// [ESP] Teclas teclado matricial:
//FILAS (ENTRADAS):
// [ENG] Matrix keypad keys:
// ROWS (INPUTS):
#define	FILA0	0,26
#define	FILA1	0,15
#define	FILA2	0,8


// [ESP] COLUMNAS (SALIDAS): / [ENG] COLUMNS (OUTPUTS):
#define	COL0	0,28
#define	COL1	0,27

// [ESP] SEGMENTOS BCD para el integrado 4511 / [ENG] BCD SEGMENTS for the 4511 chip
#define BCD_A	0,23
#define BCD_B	0,22
#define BCD_C	0,21
#define BCD_D	0,20

// [ESP] PINES DE RST Y CLK para el integrado 4017 / [ENG] RST AND CLK PINS for the 4017 chip
#define RST		0,18
#define CLK		0,19


#define CANT_DIGITOS	6

void func_pulsador_borrar();
void func_pulsador_enviar();

bool flag_pulsador_borrar = false;
bool flag_pulsador_enviar = false;

#define BEGIN_HEADER '#'
#define END_HEADER	 '$'
#define CHARACTER    1
#define LARGO_TRAMA  3// [ESP] debo conocerla de ante mano si o si / [ENG] it must be known in advance


//int32_t MdE_Recepcion_Dato(uint8_t dato);
serialCom* ptrSerialCom = nullptr;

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

	//PinInt pulsador_borrar(0,12, func_pulsador_borrar,0,1);//[ESP] Tecla para borrar / [ENG] Delete key
	//PinInt pulsador_enviar_datos(0,4, func_pulsador_enviar,0,1);//[ESP] Tecla para enviar dato por puerto serie / [ENG] Key that sends the data through the serial port
	//(pulsador.getEstado() == DigitalInput::PRESIONADO
	/////////////////////////////
	Digital_Input pulsador_borrar(0,12);
	Digital_Input pulsador_enviar_datos(0,4);

	// [ESP] Declaro los gpio que voy a usar para el counter:
	// [ENG] Declare the GPIOs used for the counter:
	gpio_out rst(RST);
	gpio_out clk(CLK);

    bus_habilitaciones ptr_habilitaciones(CANT_DIGITOS, clk, rst);

	// [ESP] Declaro los gpio que voy a usar para los segmentos:
	// [ENG] Declare the GPIOs used for the segments:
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

	// [ESP] Genero un nuevo display: / [ENG] Create a new display:
	uint8_t frecuencia = 0;
	uint32_t valor_inicial = 0;
	Display7Segs disp1 ( CANT_DIGITOS , &segmentos , &ptr_habilitaciones );
	disp1.barridoDisplay(frecuencia);
	disp1.setValor(valor_inicial);// [ESP] Comienza todo en 0 / [ENG] Everything starts at 0


	uint8_t codigo_teclas[3] = {0,0,0};
	uint8_t ascii_teclas[3];
	uint8_t trama_enviar[6]  = {'#','0','0','0','$','\0'};
	int32_t dato_decimal_trama_recibir = 0;
	uint32_t dato_total = 0;
	uint8_t ultimo_lugar = 2;
	int8_t cont_recepcion_teclas = 2;

	// [ESP] Objeto para modelizar la comunicación serie:
	// [ENG] Object that models the serial communication:

	serialCom comPC(9600,25,24);
	//serialCom comPC(9600,16,17); //[ESP] PROBAR ESTO / [ENG] TRY THIS
	ptrSerialCom = &comPC;
	int16_t dato_entrante = 0;

	while(1)
	{
		disp1.setValorInRow(0,codigo_teclas);// [ESP] codigo_teclas de trama a enviar en fila 0 / [ENG] key codes of the frame to send, on row 0
		disp1.setValorInRow(1,dato_total);
		//disp1.setValorInRow(1,dato_decimal_trama_recibir);//[ESP] codigo teclas de trama recibida en fila 1 / [ENG] key codes of the received frame, on row 1

		tecla = teclado1.getKey();

		if(tecla != Teclado::NO_KEY && cont_recepcion_teclas >= 0)
		{
			codigo_teclas[ultimo_lugar-2] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar];
			codigo_teclas[ultimo_lugar] = tecla;
			cont_recepcion_teclas--;

		}

		if(pulsador_borrar.getFlanco() == Digital_Input::PRESIONADO && cont_recepcion_teclas <=2 )
		{
			// [ESP] 1er i = 2, 2do i = 1, 3ero i = 0 / [ENG] 1st i = 2, 2nd i = 1, 3rd i = 0
			codigo_teclas[ultimo_lugar] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar-2];
			codigo_teclas[ultimo_lugar-2] = 0;
			cont_recepcion_teclas++;
		}

/*
		if(flag_pulsador_borrar == true && cont_recepcion_teclas <= 2)
		{
			flag_pulsador_borrar = false;
			// [ESP] 1er i = 2, 2do i = 1, 3ero i = 0 / [ENG] 1st i = 2, 2nd i = 1, 3rd i = 0
			codigo_teclas[ultimo_lugar] = codigo_teclas[ultimo_lugar-1];
			codigo_teclas[ultimo_lugar-1] = codigo_teclas[ultimo_lugar-2];
			codigo_teclas[ultimo_lugar-2] = 0;
			cont_recepcion_teclas++;
		}
*/
		// [ESP] HACER OTRO ALGORITMO QUE TRANSMITA EL CODIGO_TECLAS CONVIRTIENDO DE UN VECTOR A UN UNICO NUMERO DECIMAL Y TRANSMITIRLO
		// [ENG] WRITE ANOTHER ALGORITHM THAT CONVERTS CODIGO_TECLAS FROM A VECTOR INTO A SINGLE DECIMAL NUMBER AND TRANSMITS IT


		if(pulsador_enviar_datos.getFlanco() == Digital_Input::PRESIONADO)
		{
			for (uint8_t i = 0; i < 3; i++)
			{
				ascii_teclas[i] = codigo_teclas[i] + '0';  // [ESP] Conversión a ASCII / [ENG] Conversion to ASCII
			}
			trama_enviar[1] = codigo_teclas[0] + '0';
			trama_enviar[2] = codigo_teclas[1] + '0';
			trama_enviar[3] = codigo_teclas[2] + '0';
			comPC.Transmitir(trama_enviar, strlen_uint8_t(trama_enviar));
			// [ESP] Para la transmision no hace falta una máquina de estados
			// [ENG] No state machine is needed to transmit
		}

/*
		if( flag_pulsador_enviar == true)
		{
			flag_pulsador_enviar = false;
			for (uint8_t i = 0; i < 3; i++)
			{
				ascii_teclas[i] = codigo_teclas[i] + '0';  // [ESP] Conversión a ASCII / [ENG] Conversion to ASCII
			}
			trama_enviar[1] = codigo_teclas[0] + '0';
			trama_enviar[2] = codigo_teclas[1] + '0';
			trama_enviar[3] = codigo_teclas[2] + '0';
			comPC.Transmitir(trama_enviar, strlen_uint8_t(trama_enviar));
			// [ESP] Para la transmision no hace falta una máquina de estados / [ENG] No state machine is needed to transmit
		}
*/
		dato_entrante = MdeRecepcion();
		if(dato_entrante != -1)
		{
			dato_total = dato_entrante;
			//disp1.setValorInRow(1,dato_total);
		}

		//if( ( dato_entrante = comPC.Recibir() ) != -1 )
		//{
		//	dato_total = MdE_Recepcion_Dato((uint8_t)dato_entrante);//, ((strlen_uint8_t(trama_enviar))-2) );
		//	if(dato_total != -1)
		//		dato_decimal_trama_recibir = dato_total;
			//disp1.setValor(dato_decimal_trama_recibir);

		//}
	}
	return 0 ;
}
// [ESP] USAR EN OPCION ALTERNATIVA
// Convert `caracter` array to integer
// [ENG] USED IN THE ALTERNATIVE OPTION
// Converts the `caracter` array to an integer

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

uint8_t strlen_uint8_t(const uint8_t * ptr_str)
{
	uint8_t cont = 0;
	while(ptr_str[cont] != 0)
		cont++;

	return cont;

}

void func_pulsador_borrar()
{
	flag_pulsador_borrar = true;
}
void func_pulsador_enviar()
{
	flag_pulsador_enviar = true;
}

