#include "Functions.h"

// [ESP] EJERCICIO 2
//Asumo que los ultimos 4 bits del codigo del cliente se refieren a los 4 bits del nibble LSB
// [ENG] EXERCISE 2
// The last 4 bits of the client code are assumed to be the least significant nibble
int obtenerBarrio(unsigned int codigoCliente, unsigned int *barriocliente)
{
    unsigned int Mask = 0x0000000F;
    unsigned int aux = 0;
    if( (aux = Mask & codigoCliente) < 0 )
        return ERROR;
    else
        *barriocliente = aux;

    //printf("Codigo de cliente: base 10 [%u], base 16 [0x%0X]\n",codigoCliente,codigoCliente);
    //printf("Barrio cliente: base 10 [%u], base 16 [0x%0X]\n", *barriocliente, *barriocliente);

    return EXITO;
}

// [ESP] EJERCICIO 3 / [ENG] EXERCISE 3
int crearListado(LISTAENERGIA **listadoClientesBarrio, FILE *idEnergia, unsigned int barrio)
{
    unsigned int barriocliente = 0;
    int CantidadEstructuras_FileIn = 0;
    long tamanio_archivo = 0;
    int i = 0;
    ENERGIA *Buffer_Read_in = NULL;

    // [ESP] Posiciono el "file position indicator" al final del archivo de entrada
    // [ENG] Move the file position indicator to the end of the input file
    fseek(idEnergia,0,SEEK_END);
    // [ESP] Averiguo el tamanio del archivo / [ENG] Get the file size
    tamanio_archivo = ftell(idEnergia);
    // [ESP] Averiguo la cantidad de estructuras del archivo de entrada
    // [ENG] Get the number of structs in the input file
    CantidadEstructuras_FileIn =  ( (int)tamanio_archivo ) / ( (int)sizeof(ENERGIA) );
    printf("La cantidad de estructuras tipo ENERGIA son: %d\n", CantidadEstructuras_FileIn);
    // [ESP] Posiciono el "file position indicator" al comienzo del arhcivo de entrada
    // [ENG] Move the file position indicator to the beginning of the input file
    fseek(idEnergia,0,SEEK_SET);

    // [ESP] Pido memoria dinamica para almacenar la info del archivo in en memoria
    // [ENG] Allocate memory to hold the file contents
    Buffer_Read_in = (ENERGIA *)malloc( CantidadEstructuras_FileIn * sizeof(ENERGIA));
    // [ESP] Proteccion contra NULL de malloc / [ENG] Guard against a NULL return from malloc
    if( Buffer_Read_in == NULL )
    {
        printf("Erropr en la asignacion de memoria dinamica para buffer de informacion read in\n");
        return ERROR;
    }

    for( i = 0; i < CantidadEstructuras_FileIn; i++ )
    {
        if( buscarRegistro(idEnergia,&Buffer_Read_in[i]) == EXITO )
            continue;
        else
            return ERROR;
    }

    /*
    // [ESP] Leo del arhcivo de entrada las estructuras y las guardo en memoria
    // [ENG] Read the structs from the input file and store them in memory
    if ( fread(Buffer_Read_in, CantidadEstructuras_FileIn * sizeof(ENERGIA), 1, idEnergia) < 1 )
    {
        printf("Hubo un error con la lectura en memoria de las estructuras de entrada\n");
        return ERROR;
    }
    */

    // [ESP] Evaluo cada estructura con su informacion la cual se encuentra en el buffer en memoria heap
    // [ENG] Evaluate each struct held in the heap buffer
    for( i = 0; i < CantidadEstructuras_FileIn; i++ )
    {
        if( obtenerBarrio(Buffer_Read_in[i].codigoCliente,&barriocliente) == EXITO)
        {
            printf("El dato a comparar barriocliente[0x%0X] VS barrio indicado de filtrado[0x%0X]\n", barriocliente,barrio);
            //continue;
        }
        else
            return ERROR;
        // [ESP] Habiendo logrado obtener exitosamente el dato a comparar, entonces comparo con lainformacion propuesta de filtro
        // [ENG] Once the data to compare is obtained, compare it with the filter value

        if( barriocliente == barrio )
        {
            // [ESP] En caso de coincidir la informacion del cliente vs la de filtrado, entonces creo y armo una
            //Lista simplemente enlazada que puede ser tipo:
            // - COLA, es decir, con formato FIFO
            // - PILA, es decir, con formato LIFO
            //Esto depende del algoritmo de enlazamiento
            //Elijo formato PILA en este caso por gusto propio
            // [ENG] If the client's data matches the filter, create and build a
            // singly linked list, which can be:
            // - a QUEUE, that is, FIFO
            // - a STACK, that is, LIFO
            // This depends on the linking algorithm.
            // A STACK is used here by personal choice
            if( Lista_Simplemente_Enlazada_PILA( listadoClientesBarrio,Buffer_Read_in[i]) == EXITO )
                printf("Se creo crrectamente un nuevo nodo\n");
            else
            {
                printf("NO se creo correctamente un nodo;\n");
                return ERROR;
            }
        }

    }

    // [ESP] Cierro arhcivo de entrada / [ENG] Close the input file
    fclose(idEnergia);
    // [ESP] Libero recursos de memoria dinamica usada / [ENG] Free the dynamic memory used
    free(Buffer_Read_in);

    return EXITO;
}

// [ESP] FUNCION ADICIONAL PARA EJERCICO 3
//Funcion que crea una Lista Simplemtente Enlazada tipo PILA. Devuelve ERROR en caso de alguna falla o EXITO
// [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
// Creates a singly linked list as a STACK. Returns ERROR on failure or EXITO on success
int Lista_Simplemente_Enlazada_PILA(LISTAENERGIA **ptr1erElemento,ENERGIA data)
{
    LISTAENERGIA *Nuevo_Nodo = NULL;

    // [ESP] Verifico si la lista esta vacia y en tal caso creo, cargo y agrego el 1er nodo de la lista
    // [ENG] Check whether the list is empty; if so, create, load and add the first node
    if(*ptr1erElemento == NULL)
    {
        printf("La lista se encuentra vacia\nSe creara el 1er nodo\n");

        // [ESP] Llamo a funcion que crea dinamicamente un nuevo nodo
        // [ENG] Call the function that dynamically creates a new node
        if ( Allocalizar_Nuevo_Nodo(&Nuevo_Nodo) == ERROR )
            return ERROR;

        // [ESP] Cargar 1er nodo / [ENG] Load the first node
        Nuevo_Nodo->cliente = data;
        // [ESP] Enlazamiento del 1er nodo / [ENG] Link the first node
        Nuevo_Nodo->siguiente= NULL;

        // [ESP] Retorno, por referencia, del puntero al nuevo nodo creado
        // [ENG] Return the pointer to the new node by reference
        *ptr1erElemento = Nuevo_Nodo;
    }
    else
    {
        // [ESP] Si la lista no esta vacia, entonces creo un nuevo nodo, lo cargo y lo enlazo a la lista actual
        //Por ser pila es con enlazamiento al principio
        // [ENG] If the list is not empty, create a new node, load it and link it to the current list.
        // Since it is a stack, it is linked at the beginning

        /* [ESP] ENLAZAMIENTO AL PRINCIPIO(PILA) / [ENG] LINK AT THE BEGINNING (STACK)*/
        if( Enlazar_Al_Principio_Y_Cargar(ptr1erElemento,data,&Nuevo_Nodo) == ERROR )
            return ERROR;
    }

    return EXITO;
}
// [ESP] FUNCION ADICIONAL PARA EJERCICIO 3
//Funcion que allocaliza dinamicamente un nuevo nodo.
//Retorna ERROR en caso de error y EXITO en caso de exito
// [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
// Dynamically allocates a new node.
// Returns ERROR on failure and EXITO on success
int Allocalizar_Nuevo_Nodo( LISTAENERGIA **Nuevo_Nodo)
{
    // [ESP] Allocacion de memoria dinamica para un nuevo nodo y verificacion de error de malloc
    // [ENG] Allocate memory for a new node and check for malloc errors
    *Nuevo_Nodo = (LISTAENERGIA *)malloc(sizeof(LISTAENERGIA));
    if(*Nuevo_Nodo == NULL)
    {
        printf("Hubo un error con la creacion y asignacion de memoria dinamica para un nuevo nodo\n");
        return ERROR;
    }
    else
        printf("Se creo exitosamente y dinamicamente un nuevo nodo\n");

    return EXITO;
}

// [ESP] FUNCION ADICIONAL PARA EJERCICIO 3
//Funcion que elaza al principio y carga el nodo.
//ESTO ES FORMATO PILA para una LISTA_SL
// [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
// Links the node at the beginning and loads it.
// THIS IS A STACK FOR A SINGLY LINKED LIST
int Enlazar_Al_Principio_Y_Cargar(LISTAENERGIA **ptr1erElemento,ENERGIA data,LISTAENERGIA **Nuevo_Nodo)
{
    printf("Se creara, cargara y agregara un nuevo nodo al principio de la lista\n");

    // [ESP] Llamo a funcion que crea dinamicamente un nuevo nodo
    // [ENG] Call the function that dynamically creates a new node
    if( Allocalizar_Nuevo_Nodo(Nuevo_Nodo) == ERROR )
        return ERROR;

    // [ESP] No busco ultimo nodo del final de lista ya que solo necesito el nodo inicial de la lista
    // [ENG] No need to look for the last node: only the first node of the list is needed

    // [ESP] Enlazo nodo al princpio de la lista / [ENG] Link the node at the beginning of the list
    (*Nuevo_Nodo)->siguiente = *ptr1erElemento;
    // [ESP] Cargo el nuevo nodo / [ENG] Load the new node
    (*Nuevo_Nodo)->cliente = data;
    // [ESP] Retorno, por referencia, del puntero al nuevo nodo creado
    // [ENG] Return the pointer to the new node by reference
    *ptr1erElemento= *Nuevo_Nodo;

    return EXITO;
}

// [ESP] FUNCION ADICIONAL EJERCICIO 3 / [ENG] ADDITIONAL FUNCTION FOR EXERCISE 3
void Liberar_Lista_Simplemente_Enlazada_TIPO_PILA_O_COLA(LISTAENERGIA **ptr1erElemento)
{
    LISTAENERGIA *Nodo_Actual = *ptr1erElemento;

    while(*ptr1erElemento != NULL)
    {
        *ptr1erElemento = Nodo_Actual->siguiente;
        free(Nodo_Actual);
        Nodo_Actual = *ptr1erElemento;
    }

    return;
}

// [ESP] Funcion que imprime la informacion de cada nodo de una lista simplemente enlazada siempre y cuando cada nodo tenga una variable del tipo "struct" con sus respectivos campos
// [ENG] Prints the data of each node of a singly linked list, as long as each node holds a struct variable with its fields
void Imprimir_Lista_Simplemente_Enlazada_TIPO_PILA_O_COLA(LISTAENERGIA **ptr1erElemento)
{
    LISTAENERGIA *Nodo_Actual = *ptr1erElemento;
    // [ESP] Se imprime comenzando por el PRINCIPIO de la COLA hasta el FINAL de la misma.
    //Deberia ser al reves pero se necesita una COLA DOBLEMENTE ENLAZADA
    // [ENG] Printing goes from the BEGINNING to the END of the QUEUE.
    // It should be the other way round, but that requires a DOUBLY LINKED QUEUE
    while(Nodo_Actual != NULL)
    {
        printf("nomnreyapellido: %s\n", Nodo_Actual->cliente.nombreyapellido);
        printf("codigoCliente 2: %u\n", Nodo_Actual->cliente.codigoCliente);
        printf("kws: %.2f\n", Nodo_Actual->cliente.kws);
        Nodo_Actual = Nodo_Actual->siguiente;
    }

    return;
}



// [ESP] EJERCICIO 4 / [ENG] EXERCISE 4
int buscarRegistro(FILE *idEnergia,ENERGIA *cliente)
{
    if( fread((ENERGIA *)cliente,sizeof(ENERGIA),1,idEnergia) < 1 )
    {
        printf("Error en la lectura de una unidad de registro tipo ENERGIA\n");
        return ERROR;
    }

    return EXITO;
}

