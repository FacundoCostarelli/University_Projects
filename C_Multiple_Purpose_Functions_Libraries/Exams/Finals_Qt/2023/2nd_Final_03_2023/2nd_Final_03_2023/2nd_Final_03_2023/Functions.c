#include "Functions.h"

int obtenerBariio(unsigned int codigoCliente, unsigned int *barrioCliente)
{
    unsigned int mascara = 0x0000000F;
    printf("El codigo del cliente es %u\n", codigoCliente);
    if( (*barrioCliente = codigoCliente & mascara) >= 0 )
    {
        printf("El barrio del cliente en decimal es %u\n", *barrioCliente);
        printf("El barrio del cliente en bits es: \n");
        PrintBits(*barrioCliente, 8 * sizeof(unsigned int));
        return EXITO;
    }
    printf("No se pudo obtener el barrio del cliente\n");
    return ERROR;
}

int crearListado(LISTAENERGIA **listadoClientesBarrio,LISTAENERGIA **ptrAux, FILE *idEnergia, unsigned int barrio)
{
    unsigned int barrioCLiente = 0;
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

    // [ESP] Leo del arhcivo de entrada las estructuras y las guardo en memoria
    // [ENG] Read the structs from the input file and store them in memory
    if ( fread(Buffer_Read_in, CantidadEstructuras_FileIn * sizeof(ENERGIA), 1, idEnergia) < 1 )
    {
        printf("Hubo un error con la lectura en memoria de las estructuras de entrada\n");
        return ERROR;
    }

    // [ESP] Evaluo cada estructura con su informacion la cual se encuentra en el buffer en memoria heap
    // [ENG] Evaluate each struct held in the heap buffer
    for( i = 0; i < CantidadEstructuras_FileIn; i++ )
    {
        printf("El codigo del cliente es%u\n", Buffer_Read_in[i].codigoCliente);
        // [ESP] Obtengo el barrio de cada estructura asociada a cada cliente y actuo en consecuencia
        // [ENG] Get the neighborhood of each client's struct and act accordingly
        if( obtenerBariio(Buffer_Read_in[i].codigoCliente,&barrioCLiente) == EXITO )
        {
            // [ESP] Habiendo logrado obtener exitosamente el barrio del cliente, entonces comparo con el barrio
            //propuesto de filtro
            // [ENG] Once the client's neighborhood is obtained, compare it with
            // the one used as filter
            if( barrioCLiente == barrio )
            {
                // [ESP] En caso de coincidir los barrios del cliente vs el barrio de filtro, entonces creo y armo una
                //Lista simplemente enlazada tipo COLA, es decir, con formato FIFO
                // [ENG] If the client's neighborhood matches the filter, create and build a
                // singly linked list as a QUEUE, that is, FIFO
                if ( Lista_Simplemente_Enlazada_COLA(listadoClientesBarrio,ptrAux,Buffer_Read_in[i]) == EXITO )
                    printf("Se creo crrectamente un nuevo nodo\n");
                else
                {
                    printf("NO se creo correctamente un nodo;\n");
                    return ERROR;
                }
            }
        }
        else
        {
            printf("Hubo un problema con la obtencion del barrio del cliente\n");
            return ERROR;
        }
    }
    // [ESP] Libero los recursos del buffer dinamico de estructuras provenientes del archivo de entrada
    // [ENG] Free the dynamic buffer of structs read from the input file
    free(Buffer_Read_in);

    return EXITO;
}

/*
int buscarRegistro(id *idEnergia, ENERGIA *cliente)
{
    return EXITO;
}
*/

// [ESP] Funcion generica que crea,cargar y enlaza un nodo donde alguno de los campos internos es una variable asociada a una estructura y NO un puntero a estructura, Esta funcion esta pensada para poder utilizar un nodo cuya "struct" es presentada de la siguiente manera
// [ENG] Generic function that creates, loads and links a node whose inner field is a struct variable and NOT a pointer to a struct. The node is expected to look like this
/*
    typedef struct nodo
    {
        Producto_t data;
        Nodo_t *sig;
    }Nodo_t;
 */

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
        Nuevo_Nodo->sig = NULL;

        // [ESP] Retorno, por referencia, del puntero al nuevo nodo creado
        // [ENG] Return the pointer to the new node by reference
        *ptr1erElemento = Nuevo_Nodo;
    }
    else
    {
        // [ESP] Si la lista no esta vacia, entonces creo un nuevo nodo, lo cargo y lo enlazo a la lista actual
        // [ENG] If the list is not empty, create a new node, load it and link it to the current list
        if ( Enlazar_Al_Principio_Y_Cargar(ptr1erElemento,data,&Nuevo_Nodo) == ERROR )
            return ERROR;
    }

    return EXITO;
}

int Lista_Simplemente_Enlazada_COLA(LISTAENERGIA **ptr1erElemento,LISTAENERGIA **ptrAux,ENERGIA data)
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
        Nuevo_Nodo->sig = NULL;

        // [ESP] Retorno, por referencia, del puntero al nuevo nodo creado
        // [ENG] Return the pointer to the new node by reference
        *ptr1erElemento = Nuevo_Nodo;
        // [ESP] Hago que un puntero auxiliar comienze apuntando al nodo nuevo creado por 1era vez
        // [ENG] Make an auxiliary pointer start at the newly created node
        *ptrAux = Nuevo_Nodo;

    }
    else
    {
        if ( Enlazar_Al_Final_Y_Cargar(ptr1erElemento,ptrAux,data,&Nuevo_Nodo) == ERROR )
            return ERROR;
    }

    return EXITO;
}

// [ESP] Funcion que allocaliza dinamicamente un nuevo nodo.
//Retorna -1 en caso de error y 0 en caso de exito
// [ENG] Dynamically allocates a new node.
// Returns -1 on error and 0 on success
int Allocalizar_Nuevo_Nodo(LISTAENERGIA **Nuevo_Nodo)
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

// [ESP] Funcion que elaza al principio y carga el nodo.
//ESTO ES FORMATO PILA para una LISTA_SL
// [ENG] Links the node at the beginning and loads it.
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
    (*Nuevo_Nodo)->sig = *ptr1erElemento;
    // [ESP] Cargo el nuevo nodo / [ENG] Load the new node
    (*Nuevo_Nodo)->cliente = data;
    // [ESP] Retorno, por referencia, del puntero al nuevo nodo creado
    // [ENG] Return the pointer to the new node by reference
    *ptr1erElemento= *Nuevo_Nodo;

    return EXITO;
}

// [ESP] Funcion que elaza al final y carga el nodo.
//ESTO ES FORMATO COLA para una LISTA_SL
// [ENG] Links the node at the end and loads it.
// THIS IS A QUEUE FOR A SINGLY LINKED LIST
int Enlazar_Al_Final_Y_Cargar(LISTAENERGIA **ptr1erElemento,LISTAENERGIA **ptrAux,ENERGIA data,LISTAENERGIA**Nuevo_Nodo)
{

    printf("Se creara, cargara y agregara un nuevo nodo al final de la lista\n");

    // [ESP] Llamo a funcion que crea dinamicamente un nuevo nodo
    // [ENG] Call the function that dynamically creates a new node
    if( Allocalizar_Nuevo_Nodo(Nuevo_Nodo) == ERROR )
        return ERROR;

    // [ESP] No busco ultimo nodo del final de lista ya que solo necesito el nodo inicial de la lista
    // [ENG] No need to look for the last node: only the first node of the list is needed
    printf("Se llego a la linea 189\n");

    // [ESP] Enlazo nodo al final de la lista / [ENG] Link the node at the end of the list


    // [ESP] Pregunto si el puntero sig del 1er nodo apunta a NULL. En tal caso enlazo al final respecto del 1er nodo y cargo el nuevo nodo
    // [ENG] Check whether the first node's sig pointer is NULL. If so, link after the first node and load the new one
    if ( (*ptr1erElemento)->sig == NULL )
    {
        (*ptr1erElemento)->sig = *Nuevo_Nodo;
        *ptrAux = *Nuevo_Nodo;
        (*Nuevo_Nodo)->sig = NULL;
        // [ESP] Cargo el nuevo nodo / [ENG] Load the new node
        (*Nuevo_Nodo)->cliente = data;
    }
    // [ESP] Si el puntero sig del 1er nodo NO apunta a NULL, significa que ya tenemos al menos 2 nodos. En tal caso enlazo al final desde el ultimo nodo
    // [ENG] If the first node's sig pointer is NOT NULL, there are at least 2 nodes, so link after the last one
    else
    {
        (*ptrAux)->sig = *Nuevo_Nodo;
        *ptrAux = *Nuevo_Nodo;
        (*Nuevo_Nodo)->sig = NULL;
        // [ESP] Cargo el nuevo nodo / [ENG] Load the new node
        (*Nuevo_Nodo)->cliente = data;
    }
    return EXITO;
}

void Liberar_Lista_Simplemente_Enlazada_PILA_O_COLA(LISTAENERGIA **ptr1erElemento)
{
    LISTAENERGIA *Nodo_Actual = *ptr1erElemento;

    while(*ptr1erElemento != NULL)
    {
        *ptr1erElemento = Nodo_Actual->sig;
        free(Nodo_Actual);
        Nodo_Actual = *ptr1erElemento;
    }

    return;
}

// [ESP] Funcion que imprime la informacion de cada nodo de una lista simplemente enlazada siempre y cuando cada nodo tenga una variable del tipo "struct" con sus respectivos campos
// [ENG] Prints the data of each node of a singly linked list, as long as each node holds a struct variable with its fields
void Imprimir_Lista_Simplemente_Enlazada_PILA_O_COLA(LISTAENERGIA **ptr1erElemento)
{
    LISTAENERGIA *Nodo_Actual = *ptr1erElemento;
    // [ESP] Se imprime comenzando por el PRINCIPIO de la COLA hasta el FINAL de la misma.
    //Deberia ser al reves pero se necesita una COLA DOBLEMENTE ENLAZADA
    // [ENG] Printing goes from the BEGINNING to the END of the QUEUE.
    // It should be the other way round, but that requires a DOUBLY LINKED QUEUE
    while(Nodo_Actual != NULL)
    {
        printf("Nombre y apellido del cliente: %s\n", Nodo_Actual->cliente.nombreyapellido);
        printf("Codigo del cliente: %ud\n", Nodo_Actual->cliente.codigoCliente);
        printf("Consumo en kws: %.2f\n", Nodo_Actual->cliente.kws);
        Nodo_Actual = Nodo_Actual->sig;
    }

    return;
}




void PrintBits( unsigned int dato, char nro_de_bit )
{
    nro_de_bit--;

    printf("b:");
    for( ; nro_de_bit >= 0; nro_de_bit-- )
        printf("%d", GetBit(dato, nro_de_bit));

    printf("\nEn hexadecima: (0x%02X) \n", dato);

    return;
}

unsigned char GetBit(unsigned int dato, char bit)
{
    unsigned char resultado, mascara = 1;

    resultado = ( dato >> bit ) & mascara;

    return resultado;
}

unsigned int SetBit( unsigned int dato, char bit, char estado )
{
    unsigned int resultado, mascara = 1;

    mascara = mascara << bit;

    if( estado == OFF)
    {
        mascara = ~mascara;
        resultado = dato & mascara;
    }
    else
        resultado = dato | mascara;

    return resultado;
}

unsigned int SetToggle( unsigned int dato, char bit )
{
    unsigned int resultado, mascara = 1;

    mascara = mascara << bit;
    resultado = dato ^ mascara;

    return resultado;
}

