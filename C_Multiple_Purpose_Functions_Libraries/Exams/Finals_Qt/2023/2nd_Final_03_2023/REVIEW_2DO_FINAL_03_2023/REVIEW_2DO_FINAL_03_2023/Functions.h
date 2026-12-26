#ifndef FUNCIONES_H
#define FUNCIONES_H

#include<stdio.h>
#include<stdlib.h>
#define ERROR 1
#define EXITO 0

typedef struct consumo
{
    char nombreyapellido[80];
    unsigned int codigoCliente;
    float kws;
}ENERGIA;

typedef struct listado
{
    ENERGIA cliente;
    struct listado *siguiente;
}LISTAENERGIA;

// [ESP] EJERCICIO 2
//Asumo que los ultimos 4 bits del codigo del cliente se refieren a los 4 bits del nibble LSB
// [ENG] EXERCISE 2
// The last 4 bits of the client code are assumed to be the least significant nibble
int obtenerBarrio(unsigned int codigoCliente, unsigned int *barriocliente);
// [ESP] EJERCICIO 3 / [ENG] EXERCISE 3
int crearListado(LISTAENERGIA **listadoClientesBarrio, FILE *idEnergia, unsigned int barrio);
// [ESP] FUNCION ADICIONAL PARA EJERCICO 3 / [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
int Lista_Simplemente_Enlazada_PILA(LISTAENERGIA **ptr1erElemento,ENERGIA data);
// [ESP] FUNCION ADICIONAL PARA EJERCICIO 3 / [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
int Allocalizar_Nuevo_Nodo( LISTAENERGIA **Nuevo_Nodo);
// [ESP] FUNCION ADICIONAL PARA EJERCICIO 3 / [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
int Enlazar_Al_Principio_Y_Cargar(LISTAENERGIA **ptr1erElemento,ENERGIA data,LISTAENERGIA **Nuevo_Nodo);
// [ESP] FUNCION ADICIONAL EJERCICIO 3 / [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
void Liberar_Lista_Simplemente_Enlazada_TIPO_PILA_O_COLA(LISTAENERGIA **ptr1erElemento);
// [ESP] Funcion que imprime la informacion de cada nodo de una lista simplemente enlazada siempre y cuando cada nodo tenga una variable del tipo "struct" con sus respectivos campos
// [ENG] Prints the data of each node of a singly linked list, as long as each node holds a struct variable with its fields
void Imprimir_Lista_Simplemente_Enlazada_TIPO_PILA_O_COLA(LISTAENERGIA **ptr1erElemento);
// [ESP] EJERCICIO 4 / [ENG] EXERCISE 4
int buscarRegistro(FILE *idEnergia,ENERGIA *cliente);
#endif // FUNCIONES_H
