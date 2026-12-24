/*
 * MdeAlarma.h
 *
 *  Created on: 3 dic. 2024
 *      Author: Facun
 */

#ifndef MDEALARMA_H_
#define MDEALARMA_H_

//INCLUDES
#include <cr_section_macros.h>
#include "../Drivers/gpio/gpio_in.h"
#include "../Drivers/gpio/gpio_out.h"
#include "../Drivers/LPC845.h"
#include "../Drivers/PerifericoTemporizado.h"
#include "../Drivers/PinInt.h"
#include "../Drivers/Systick.h"
#include "../Drivers/Timer.h"
#include "../Drivers/DR_Init.h"

//PROTOTIPOS DE FUNCIONES AUXILIARES
void Mde_Alarma();
void Init_Mde_Alarma();
void func_pulsador();
void func_t_periodo_inicial();
void func_t_periodo_final();
void func_t_periodo_encendido();
void func_t_periodo_apagado();

//DEFINES

#define ESPERAR_PULSADOR 0
#define PRIMER_CICLO 	 1
#define SEGUNDO_CICLO	 2



#endif /* MDEALARMA_H_ */
