/**
 * ==========================================================================
 * matrix_ops.c — Dynamic Matrix Operations Program
 * ==========================================================================
 * [ESP] Programa completo de operaciones matriciales con memoria dinámica.
 *       Permite crear matrices dinámicamente, almacenarlas en un vector de
 *       punteros triples, y realizar sumas, restas y multiplicaciones.
 *       Incluye un menú interactivo con las siguientes opciones:
 *       1) Crear una matriz   2) Sumar matrices   3) Restar matrices
 *       4) Multiplicar matrices   5) Reemplazar matrices   6) Salir
 *       Todas las matrices se crean y liberan usando memoria dinámica.
 *
 * [ENG] Full matrix operations program using dynamic memory allocation.
 *       Allows creating matrices dynamically, storing them in a triple
 *       pointer vector, and performing additions, subtractions and
 *       multiplications. Includes an interactive menu with options:
 *       1) Create matrix   2) Add matrices   3) Subtract matrices
 *       4) Multiply matrices   5) Replace matrices   6) Exit
 *       All matrices are created and freed using dynamic memory.
 *
 * [ESP] Compilación / [ENG] Build:
 *       Biblioteca con ejemplo / Library with example:
 *           gcc main.c matrix_ops.c -o matrix
 *       Menú interactivo / Interactive menu:
 *           gcc -DMATRIX_MENU matrix_ops.c -o matrix_menu
 *
 * Materia / Subject: Informática 1 — UTNBA (2022)
 * Autor / Author:    Facundo Costarelli
 * ==========================================================================
 */

#include "matrix_ops.h"

#ifdef MATRIX_MENU
#include <string.h>

// [ESP] Este programa permite crear matrices dinamicamente, con datos predeterminados, y guardarlas en un vector dinamico que se recorre con un puntero triple. Las matrices son punteros dobles tal que apuntan y permiten recorrer un array dinamico que almacena las filas. Estas filas a su vez son punteros simples tal que apuntan y permiten recorrer un array dinamico que almacena los datos guardados de cada posicion de la matriz
// [ENG] This program dynamically creates matrices with predefined data and stores them in a dynamic vector, accessed through a triple pointer. Each matrix is a double pointer to a dynamic array of rows, and each row is a single pointer to a dynamic array with the values

// [ESP] Se usan 2 vectores de matrices: el de matrices ingresadas y el de matrices resultantes de las operaciones. Se puede operar con matrices de cualquiera de los dos. Ambos se liberan recien al finalizar el programa
// [ENG] Two vectors of matrices are used: entered matrices and operation results. Matrices from either one can be operated on. Both are freed only when the program ends

// [ESP] Las cantidades de filas y columnas se guardan en datos char, por eso se limita el tamanio de las matrices
// [ENG] Row and column counts are stored as char, so the matrix size is limited
#define DIMENSION_MAXIMA 100
#define LARGO_LINEA 64

typedef struct
{
    const char *nombre;// [ESP] texto que identifica al vector en pantalla / [ENG] text that identifies the vector on screen
    double ***matrices;// [ESP] vector dinamico de matrices, se recorre con un puntero triple porque cada elemento es un puntero doble / [ENG] dynamic vector of matrices, accessed through a triple pointer because each item is a double pointer
    char *filas;// [ESP] vector dinamico con la cantidad de filas de cada matriz / [ENG] dynamic vector with the number of rows of each matrix
    char *columnas;// [ESP] vector dinamico con la cantidad de columnas de cada matriz / [ENG] dynamic vector with the number of columns of each matrix
    int cantidad;// [ESP] cantidad de matrices guardadas / [ENG] number of stored matrices
} VectorMatrices_t;

// [ESP] Lee una linea completa del teclado y descarta lo que no entra en el buffer. Devuelve 0 si se ingreso EOF
// [ENG] Reads a full line from the keyboard and discards what does not fit in the buffer. Returns 0 on EOF
static int leerlinea( char *linea, int largo )
{
    int c;
    
    if( fgets( linea, largo, stdin ) == NULL )
        return 0;
    
    if( strchr( linea, '\n' ) == NULL )
    {
        while( ( c = getchar() ) != '\n' && c != EOF );
    }
    return 1;
}

// [ESP] Pide un numero entero entre minimo y maximo hasta que sea valido. Devuelve 0 si se ingreso EOF
// [ENG] Asks for an integer between minimo and maximo until it is valid. Returns 0 on EOF
static int leerentero( const char *mensaje, int minimo, int maximo, int *valor )
{
    char linea[LARGO_LINEA];
    char *fin;
    long numero;
    
    while( 1 )
    {
        printf("%s (%d a %d): ", mensaje, minimo, maximo);
        if( !leerlinea( linea, LARGO_LINEA ) )
            return 0;
        
        numero = strtol( linea, &fin, 10 );
        if( fin != linea && strspn( fin, " \t\r\n" ) == strlen(fin) && numero >= minimo && numero <= maximo )
        {
            *valor = (int)numero;
            return 1;
        }
        printf("El valor ingresado no es valido\n");
    }
}

// [ESP] Pide un unico caracter que pertenezca a "opciones" hasta que sea valido. Ignora las lineas vacias. Devuelve 0 si se ingreso EOF
// [ENG] Asks for a single character found in "opciones" until it is valid. Ignores empty lines. Returns 0 on EOF
static int leeropcion( const char *mensaje, const char *opciones, char *opcion )
{
    char linea[LARGO_LINEA];
    char ingresado, sobrante;
    int cantidad;
    
    while( 1 )
    {
        printf("%s", mensaje);
        do
        {
            if( !leerlinea( linea, LARGO_LINEA ) )
                return 0;
            cantidad = sscanf( linea, " %c %c", &ingresado, &sobrante );
        }while( cantidad < 1 );
        
        if( cantidad == 1 && strchr( opciones, ingresado ) != NULL )
        {
            *opcion = ingresado;
            return 1;
        }
        printf("La opcion ingresada no es valida\n");
    }
}

// [ESP] Redimensiona los 3 vectores dinamicos para que entre una matriz mas. Devuelve 0 si no hay memoria, en ese caso lo ya guardado no se pierde
// [ENG] Resizes the 3 dynamic vectors to fit one more matrix. Returns 0 if out of memory; stored data is not lost in that case
static int reservarlugar( VectorMatrices_t *V )
{
    double ***Punterotemporal;// [ESP] utilizo punteros temporales para analizar si realloc devuelve NULL antes de asignar / [ENG] temporary pointers are used to check for a NULL return from realloc before assigning
    char *Punterotemporal1;
    char *Punterotemporal2;
    
    Punterotemporal = (double ***)realloc( V->matrices, (V->cantidad + 1) * sizeof(double **) );
    if( Punterotemporal != NULL )
        V->matrices = Punterotemporal;
    
    Punterotemporal1 = (char *)realloc( V->filas, (V->cantidad + 1) * sizeof(char) );
    if( Punterotemporal1 != NULL )
        V->filas = Punterotemporal1;
    
    Punterotemporal2 = (char *)realloc( V->columnas, (V->cantidad + 1) * sizeof(char) );
    if( Punterotemporal2 != NULL )
        V->columnas = Punterotemporal2;
    
    if( Punterotemporal == NULL || Punterotemporal1 == NULL || Punterotemporal2 == NULL )
    {
        printf("Ha ocurrido un error con la asignacion de memoria\n");
        return 0;
    }
    return 1;
}

// [ESP] Libera todas las matrices de un vector y luego los vectores en si mismos
// [ENG] Frees every matrix of a vector and then the vectors themselves
static void liberarvector( VectorMatrices_t *V )
{
    int cont;
    
    for( cont = 0; cont < V->cantidad; cont++ )
    {
        liberarmatriz( V->matrices + cont, V->filas[cont] );
    }
    free(V->matrices);
    free(V->filas);
    free(V->columnas);
}

// [ESP] Muestra las matrices de un vector y pide la posicion de una de ellas. Devuelve 0 si se ingreso EOF
// [ENG] Shows the matrices of a vector and asks for the position of one. Returns 0 on EOF
static int elegirmatriz( VectorMatrices_t *V, const char *mensaje, int *posicion )
{
    int cont;
    
    printf("Matrices %s:\n", V->nombre);
    for( cont = 0; cont < V->cantidad; cont++ )
    {
        printf("Posicion %d, de %dx%d:\n", cont, V->filas[cont], V->columnas[cont]);
        mostrarmatriz( V->matrices + cont, V->filas[cont], V->columnas[cont] );
    }
    return leerentero( mensaje, 0, V->cantidad - 1, posicion );
}

// [ESP] Opcion 1: crea una matriz con datos predeterminados y la agrega a las ingresadas. Devuelve 0 si hay que finalizar el programa
// [ENG] Option 1: creates a matrix with predefined data and adds it to the entered ones. Returns 0 if the program must end
static int crearmatriz( VectorMatrices_t *ingresadas )
{
    int filas, columnas;
    
    if( !leerentero( "Ingrese la cantidad de filas", 1, DIMENSION_MAXIMA, &filas ) )
        return 0;
    if( !leerentero( "Ingrese la cantidad de columnas", 1, DIMENSION_MAXIMA, &columnas ) )
        return 0;
    if( !reservarlugar( ingresadas ) )
        return 0;
    
    crearmatrizcondatos( ingresadas->matrices + ingresadas->cantidad, filas, columnas );
    ingresadas->filas[ingresadas->cantidad] = filas;
    ingresadas->columnas[ingresadas->cantidad] = columnas;
    ingresadas->cantidad++;
    return 1;
}

// [ESP] Opciones 2, 3 y 4: suma, resta o multiplica 2 matrices elegidas y agrega el resultado a las resultantes. Devuelve 0 si hay que finalizar el programa
// [ENG] Options 2, 3 and 4: add, subtract or multiply 2 chosen matrices and store the result. Returns 0 if the program must end
static int operarmatrices( char operacion, VectorMatrices_t *ingresadas, VectorMatrices_t *resultantes )
{
    VectorMatrices_t *V1, *V2;// [ESP] vectores de los que salen la 1era y la 2da matriz / [ENG] vectors that the 1st and 2nd matrices come from
    int posicion1, posicion2, filas1, columnas1, filas2, columnas2, sepuede;
    int nueva = resultantes->cantidad;
    char origen, orden, decision;
    
    if( ingresadas->cantidad < 2 )
    {
        printf("Para operar debe ingresar minimamente 2 matrices con la opcion 1\n");
        return 1;
    }
    
    do
    {
        printf("Cuales matrices va a operar?\n");
        printf("a) Matrices ingresadas\n");
        printf("b) Matrices resultantes\n");
        printf("c) Matrices ingresadas con resultantes\n");
        if( !leeropcion( "Su opcion es: ", "abc", &origen ) )
            return 0;
        
        if( origen != 'a' && resultantes->cantidad == 0 )
        {
            printf("Todavia no se creo ninguna matriz resultante, por lo que esta opcion aun no esta disponible\n");
            return 1;
        }
        
        V1 = V2 = ( origen == 'b' ) ? resultantes : ingresadas;
        if( origen == 'c' )
        {
            // [ESP] el orden importa en la resta y en la multiplicacion
            // [ENG] order matters in subtraction and multiplication
            if( !leeropcion( "Cual va primero? i) ingresada r) resultante: ", "ir", &orden ) )
                return 0;
            if( orden == 'i' )
                V2 = resultantes;
            else
                V1 = resultantes;
        }
        
        // [ESP] se puede elegir 2 veces la misma matriz / [ENG] the same matrix can be chosen twice
        if( !elegirmatriz( V1, "Posicion de la 1era matriz", &posicion1 ) )
            return 0;
        if( !elegirmatriz( V2, "Posicion de la 2da matriz", &posicion2 ) )
            return 0;
        
        filas1 = V1->filas[posicion1];
        columnas1 = V1->columnas[posicion1];
        filas2 = V2->filas[posicion2];
        columnas2 = V2->columnas[posicion2];
        
        decision = 'S';
        if( operacion == '4' )
        {
            // [ESP] regla del producto: A(mxn) . B(nxp) = C(mxp)
            // [ENG] product rule: A(mxn) . B(nxp) = C(mxp)
            sepuede = ( columnas1 == filas2 );
            if( !sepuede )
                printf("Este producto matricial no se puede hacer. Recuerde la regla \"A(mxn) . B(nxp) = C(mxp)\", las columnas de A deben ser iguales a las filas de B\n");
        }
        else
        {
            // [ESP] regla de la suma y de la resta: A(mxn) +- B(mxn) = C(mxn)
            // [ENG] addition and subtraction rule: A(mxn) +- B(mxn) = C(mxn)
            sepuede = ( filas1 == filas2 && columnas1 == columnas2 );
            if( !sepuede )
                printf("Esta operacion no se puede hacer. Recuerde que ambas matrices deben tener la misma cantidad de filas y de columnas\n");
        }
        
        if( !sepuede && !leeropcion( "Ingrese \"R\" para re-elegir las matrices o \"S\" para volver al menu: ", "RS", &decision ) )
            return 0;
        
    }while( !sepuede && decision == 'R' );
    
    if( !sepuede )
        return 1;
    
    // [ESP] reservo el lugar antes de calcular las direcciones de las matrices, porque realloc puede mover el vector de resultantes
    // [ENG] reserve the slot before computing the matrix addresses, because realloc may move the results vector
    if( !reservarlugar( resultantes ) )
        return 0;
    
    switch(operacion)
    {
        case '2':
            sumarmatrices( resultantes->matrices + nueva, V1->matrices + posicion1, V2->matrices + posicion2, filas1, columnas1, filas2, columnas2, resultantes->filas + nueva );
            break;
        case '3':
            restarmatrices( resultantes->matrices + nueva, V1->matrices + posicion1, V2->matrices + posicion2, filas1, columnas1, filas2, columnas2, resultantes->filas + nueva );
            break;
        default:
            multiplicarmatrizes( resultantes->matrices + nueva, V1->matrices + posicion1, V2->matrices + posicion2, filas1, columnas1, filas2, columnas2, resultantes->filas + nueva );
            break;
    }
    resultantes->columnas[nueva] = columnas2;
    resultantes->cantidad++;
    printf("Se guardo en la posicion %d de las matrices resultantes\n", nueva);
    return 1;
}

// [ESP] Opcion 5: reemplaza la 1era matriz ingresada por una copia de una resultante. Devuelve 0 si hay que finalizar el programa
// [ENG] Option 5: replaces the 1st entered matrix with a copy of a result. Returns 0 if the program must end
static int reemplazarmatriz( VectorMatrices_t *ingresadas, VectorMatrices_t *resultantes )
{
    double **copia;
    int posicion, i, j, filas, columnas;
    
    if( resultantes->cantidad == 0 )
    {
        printf("Todavia no se creo ninguna matriz resultante, por lo que esta opcion aun no esta disponible\n");
        return 1;
    }
    if( !elegirmatriz( resultantes, "Posicion de la matriz resultante", &posicion ) )
        return 0;
    
    filas = resultantes->filas[posicion];
    columnas = resultantes->columnas[posicion];
    
    // [ESP] creo la copia antes de liberar la matriz anterior. La resultante original se conserva
    // [ENG] make the copy before freeing the previous matrix. The original result is kept
    copia = (double **)malloc( filas * sizeof(double *) );
    if( copia == NULL )
    {
        printf("Ha ocurrido un error con la asignacion de memoria\n");
        return 0;
    }
    cargamatrizconnumerosdouble( &copia, filas, columnas );
    for( i = 0; i < filas; i++ )
    {
        for( j = 0; j < columnas; j++ )
        {
            copia[i][j] = resultantes->matrices[posicion][i][j];
        }
    }
    
    liberarmatriz( ingresadas->matrices, ingresadas->filas[0] );
    ingresadas->matrices[0] = copia;
    ingresadas->filas[0] = filas;
    ingresadas->columnas[0] = columnas;
    
    printf("La 1era matriz ingresada ahora es:\n");
    mostrarmatriz( ingresadas->matrices, filas, columnas );
    return 1;
}

int main()
{
    VectorMatrices_t ingresadas = { "ingresadas", NULL, NULL, NULL, 0 };
    VectorMatrices_t resultantes = { "resultantes", NULL, NULL, NULL, 0 };
    char decision;
    int continuar = 1;
    
    printf("**** Bienvenido al siguiente programa en cual va a poder realizar distintas operaciones matriciales elegiendo cualquiera de las siguientes opciones ****\n\n");
    printf("**** Para finalizar el programa, usted puede ingresar el comando EOF = End of File (Ctrl+D) cuando lo desee ****\n");
    
    while( continuar )
    {
        printf("\nOpcion \"1\": crear una matriz\nOpcion \"2\": sumar dos matrices\nOpcion \"3\": restar dos matrices\nOpcion \"4\": multiplicar dos matrices\nOpcion \"5\": cambiar la 1er matriz ingresada por la resultante de alguna de las operaciones anteriores\nOpcion \"6\": salir del programa\n");
        
        if( !leeropcion( "Su opcion es: ", "123456", &decision ) )
            break;
        
        switch(decision)
        {
            case '1':
                continuar = crearmatriz( &ingresadas );
                break;
                
            case '2':
            case '3':
            case '4':
                continuar = operarmatrices( decision, &ingresadas, &resultantes );
                break;
                
            case '5':
                continuar = reemplazarmatriz( &ingresadas, &resultantes );
                break;
                
            default:
                continuar = 0;
                break;
        }
    }
    
    liberarvector( &ingresadas );
    liberarvector( &resultantes );
    
    printf("\nToda la memoria dinamica usada y solicitada, se ha liberado correctamente\n");
    printf("Gracias por utilizar este software\n");
    return 0;
}

#endif /* MATRIX_MENU */




double ** crearmatrizcondatos( double ***P, int filas, int columnas)
{
    // [ESP] char ***P es quien recibe las direcciones &M, &N, que estan dadas por malloc y realloc en el main
    //*P debera ser = M, N, etc osea las matrices/punteros dobles;
    // [ENG] char ***P receives the addresses &M, &N, given by malloc and realloc in main.
    // *P will be M, N, etc., that is, the matrices (double pointers)
    *(P) = (double **)malloc( (double)filas * sizeof(double **) );
    
    // [ESP] cargo la matriz a traves de una funcion, envio la direccion donde se almacena cada matriz, es decir &M,&N, etc. Esto a traves de P ya que es puntero triple y contiene estas direcciones &M, &N, etc dadas por malloc y realloc
    // [ENG] load the matrix through a function, passing the address where each matrix is stored (&M, &N, etc.) through the triple pointer P
    cargamatrizconnumerosdouble( P, filas, columnas );
    // [ESP] printeo la matriz  a traves de una funcion / [ENG] print the matrix through a function
    mostrarmatriz( P, filas, columnas );
    
    return *(P);
    
}

void mostrarmatriz( double ***P, int filas, int columnas )
{
    int i, j;
    // [ESP] muestro la matriz a traves de mostrar cada dato de cada posicion fila-columna
    // [ENG] show the matrix by printing the value at each row-column position
    for( i = 0; i < filas; i++ )
    {
        for( j = 0; j < columnas; j++ )
        {
            //printf("| %c | \t", *(*((*P)+i)+j)  );
            printf("| %lf |\t", (*(*((*P)+ i)+j)) );
        }
        printf("\n");
    }
}

void cargamatrizconnumerosdouble( double ***P, int filas, int columnas )
{
    // [ESP] este algoritmo carga con numeros del tipo dato double
    // [ENG] this algorithm loads values of type double
    int i, j;
    double numero = 1;
    // [ESP] cargo el vector de punteros simples, es decir, cada elemento sera un puntero simple que apunta a la direccion de comienzo de una fila, la longitud de la fila depende de la cantidad de columnas.
    // [ENG] load the vector of single pointers: each item points to the start of a row, whose length depends on the number of columns
    for( i = 0; i < filas; i++ )
    {
        /* [ESP] a la izquierda son los punteros simples de filas y a la derecha lo que da malloc de direccion de comienzo de cada fila, el largo de las filas depende de cant de columnas
           [ENG] left: the row pointers; right: the start address of each row given by malloc. Row length depends on the number of columns
         */
        *((*P) + i) = (double *)malloc( (double)columnas * sizeof(double *) ); 
    }
    // [ESP] cargo la matriz a traves de cargar cada fila con sus respectivas columnas
    // [ENG] load the matrix row by row with its columns
    for( i = 0; i < filas; i++ )
    {
        for( j = 0; j < columnas; j++ )
        {
            *(*((*P)+ i)+j) = numero;
            numero++;
        }
    }
}

void multiplicarmatrizes( double ***P, double ***P1, double ***P2, int filas1, int columnas1, int filas2, int columnas2, char *PunteroaCantidadefilasmatricesresultantes )
{
    int i, j, n, k;
    
    int filasmatrizresultante, columnasmatrizresultante;
  
        filasmatrizresultante = filas1;
        columnasmatrizresultante = columnas2;
        n = columnas1;
        // [ESP] cargo el vector dinamico de cant de filas de la matriz resultante de multiplicar
        // [ENG] load the dynamic vector with the row count of the product matrix
        *(PunteroaCantidadefilasmatricesresultantes) = filasmatrizresultante;
        // [ESP] creo la matriz resultante primero cargandola con datos de numeros char y mostrandola para verificar que se crea adecuadamente
        // [ENG] create the result matrix first, loading it with char numbers and printing it to check that it was created properly
       printf("Su matriz resultante se creo en primera instancia correctamente, para ello se cargo con numeros predeterminados: \n");
       *(P) = crearmatrizcondatos( P, filasmatrizresultante, columnasmatrizresultante);
       printf("\n");
       // [ESP] Cargo a la matriz creada ahora con la nueva informacion siguiendo la siguiente regla o cuenta: A.B = C perteneciente a R^mxp tal que csub: ij = Sumatoria(desde k=1 a n) de "asub: ik . bsub: kj" con A perteneciente a R^mxn y B perteneciente a R^nxp
       // [ENG] Load the result: A.B = C in R^mxp, where c_ij = sum (k=1 to n) of a_ik . b_kj, with A in R^mxn and B in R^nxp
       for( i = 0; i < filasmatrizresultante; i++ )
       {
        
           for( j = 0; j < columnasmatrizresultante; j++ )
           {
                (*(*((*P) + i) +j )) = 0;
                
               for( k = 0; k < n; k++ )
               {
                    (*(*((*P) + i) + j)) = ((*(*((*P1) + i) + k)) * (*(*((*P2) + k) + j))) + (*(*((*P) + i) + j));
                   // printf(" |%i| \t", (int)(*(*((*P) + i) + j))  );
               }
           }
       }
    // [ESP] muestro la matriz resultante de la multiplicacion a traves de una funcion
    // [ENG] show the product matrix through a function
    printf("Su matriz resultante luego de los calculos correspondientes es: \n");
    mostrarmatriz( P, filasmatrizresultante, columnasmatrizresultante );
    
}

void sumarmatrices( double ***P, double ***P1, double ***P2, int filas1, int columnas1, int filas2, int columnas2, char *PunteroaCantidadefilasmatricessumadas )
{
     int i, j;
    
    int filasmatrizresultante, columnasmatrizresultante;
  
        filasmatrizresultante = filas1;
        columnasmatrizresultante = columnas2;
        // [ESP] cargo el vector dinamico de cant de filas de la matriz resultante de sumar
        // [ENG] load the dynamic vector with the row count of the sum matrix
        *(PunteroaCantidadefilasmatricessumadas) = filasmatrizresultante;
        // [ESP] creo la matriz resultante primero cargandola con datos de numeros char y mostrandola para verificar que se crea adecuadamente
        // [ENG] create the result matrix first, loading it with char numbers and printing it to check that it was created properly
       printf("Su matriz resultante se creo en primera instancia correctamente, para ello se cargo con numeros predeterminados: \n");
       *(P) = crearmatrizcondatos( P, filasmatrizresultante, columnasmatrizresultante);
       printf("\n");
       // [ESP] Cargo a la matriz creada ahora con la nueva informacion siguiendo la siguiente regla o cuenta: A+B = C perteneciente a R^mxn tal que csub: ij = asub: ij + bsub: ij para todo i,j con A y B pertenecientes a R^mxn
       // [ENG] Load the result: A+B = C in R^mxn, where c_ij = a_ij + b_ij for every i,j, with A and B in R^mxn
       for( i = 0; i < filasmatrizresultante; i++ )
       {
        
           for( j = 0; j < columnasmatrizresultante; j++ )
           {
                (*(*((*P) + i) + j)) = ((*(*((*P1) + i) + j)) + (*(*((*P2) + i) + j)));
                // printf(" |%i| \t", (*(*((*P) + i) + j))  );
           }
       }
    // [ESP] muestro la matriz resultante de la suma a traves de una funcion
    // [ENG] show the sum matrix through a function
    printf("Su matriz resultante luego de los calculos correspondientes es: \n");
    mostrarmatriz( P, filasmatrizresultante, columnasmatrizresultante );

}

void restarmatrices( double ***P, double ***P1, double ***P2, int filas1, int columnas1, int filas2, int columnas2, char *PunteroaCantidadefilasmatricesrestadas )
{
     int i, j;
    
    int filasmatrizresultante, columnasmatrizresultante;
  
        filasmatrizresultante = filas1;
        columnasmatrizresultante = columnas2;
        // [ESP] cargo el vector dinamico de cant de filas de la matriz resultante de restar
        // [ENG] load the dynamic vector with the row count of the difference matrix
        *(PunteroaCantidadefilasmatricesrestadas) = filasmatrizresultante;
        // [ESP] creo la matriz resultante primero cargandola con datos de numeros char y mostrandola para verificar que se crea adecuadamente
        // [ENG] create the result matrix first, loading it with char numbers and printing it to check that it was created properly
       printf("Su matriz resultante se creo en primera instancia correctamente, para ello se cargo con numeros predeterminados: \n");
       *(P) = crearmatrizcondatos( P, filasmatrizresultante, columnasmatrizresultante);
       printf("\n");
       // [ESP] Cargo a la matriz creada ahora con la nueva informacion siguiendo la siguiente regla o cuenta: A-B = C perteneciente a R^mxn tal que csub: ij = asub: ij - bsub: ij para todo i,j con A y B pertenecientes a R^mxn
       // [ENG] Load the result: A-B = C in R^mxn, where c_ij = a_ij - b_ij for every i,j, with A and B in R^mxn
       for( i = 0; i < filasmatrizresultante; i++ )
       {
        
           for( j = 0; j < columnasmatrizresultante; j++ )
           {
                (*(*((*P) + i) + j)) = ((*(*((*P1) + i) + j)) - (*(*((*P2) + i) + j)));
                // printf(" |%i| \t", (*(*((*P) + i) + j))  );
           }
       }
    // [ESP] muestro la matriz resultante de la resta a traves de una funcion
    // [ENG] show the difference matrix through a function
    printf("Su matriz resultante luego de los calculos correspondientes es: \n");
    mostrarmatriz( P, filasmatrizresultante, columnasmatrizresultante );

}

void liberarmatriz( double ***P, int filas ) 
{
    /*
    printf("Direccion de la matriz a liberar en la funcion \"liberarmatriz\" es = %p\n", P);
    
    printf("La matriz a liberar es \"matriz\": %p\n", *P);
    printf("La cantidad de filas de esta matriz es: %d\n", filas);
    */
    
    int i;
    // [ESP] libero cada fila con sus columnas de la matriz recibida
    // [ENG] free each row, with its columns, of the received matrix
    for( i = 0; i < filas; i++ )
    {
        free((*((*P) + i)));
    }
    
    //printf("Se liberaron correctamente las columnas y  filas\n");
    
    // [ESP] libero el vector de filas, osea libero el vector de punteros simples
    // [ENG] free the vector of rows, that is, the vector of single pointers
    free((*P));
    
    //printf("Se libero la memoria correctamente\n");
    
}
