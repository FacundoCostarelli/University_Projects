# Texto traducido - Difference_between_Structure_and_Union_in_C.pdf

**Diferencia entre estructura y unión en C**

Dificultad: fácil. Última actualización: 25 de mayo de 2022.
Fuente: GeeksforGeeks, https://www.geeksforgeeks.org/difference-structure-union-c/ (consultada el 6/8/2022). Artículo de Harish Kumar.

## Estructura

Una estructura en C es un tipo de dato definido por el usuario que permite combinar elementos de distintos tipos. Las estructuras se usan para representar un registro.

**Definición de una estructura:** se usa la sentencia `struct`, que define un nuevo tipo de dato con uno o más miembros. Su formato es el siguiente:

```c
struct [nombre de la estructura]
{
    definición de miembro;
    definición de miembro;
    ...
    definición de miembro;
};
```

O bien:

```c
struct [nombre de la estructura]
{
    definición de miembro;
    definición de miembro;
    ...
    definición de miembro;
} declaración de la variable de estructura;
```

## Unión

Una unión en C es un tipo de dato especial que permite guardar distintos tipos de datos en la misma posición de memoria. Se puede definir una unión con muchos miembros, pero solo uno puede contener un valor en un momento dado. Las uniones son una forma eficiente de usar la misma posición de memoria para varios fines.

**Definición de una unión:** se usa la sentencia `union`, de la misma manera que `struct` al definir una estructura. Define un nuevo tipo de dato con más de un miembro para el programa. Su formato es el siguiente:

```c
union [nombre de la unión]
{
    definición de miembro;
    definición de miembro;
    ...
    definición de miembro;
};
```

O bien:

```c
union [nombre de la unión]
{
    definición de miembro;
    definición de miembro;
    ...
    definición de miembro;
} declaración de la variable de unión;
```

## Similitudes entre estructura y unión

1. Ambas son tipos de datos definidos por el usuario que sirven para guardar datos de distintos tipos como una sola unidad.
2. Sus miembros pueden ser objetos de cualquier tipo, incluso otras estructuras, uniones o arreglos. Un miembro también puede ser un campo de bits.
3. Ambas admiten solo los operadores de asignación `=` y `sizeof`. Las dos estructuras o uniones de la asignación deben tener los mismos miembros y los mismos tipos de miembros.
4. Una estructura o una unión se puede pasar por valor a una función, y una función la puede devolver por valor. El argumento debe ser del mismo tipo que el parámetro de la función. Se pasa por valor igual que una variable escalar.
5. El operador `.`, u operador de selección, que tiene una de las precedencias más altas, se usa para acceder a los miembros en ambos tipos de datos.

## Diferencias entre estructura y unión

El artículo original muestra las diferencias en una tabla, que es una imagen. El siguiente programa las ilustra:

```c
// Programa en C que muestra las diferencias
// entre una estructura y una unión
#include <stdio.h>
#include <string.h>

// declaración de la estructura
struct struct_example
{
    int integer;
    float decimal;
    char name[20];
};

// declaración de la unión
union union_example
{
    int integer;
    float decimal;
    char name[20];
};

void main()
{
    // se crea la variable de la estructura
    // y se inicializan sus valores: diferencia seis
    struct struct_example s = {18, 38, "geeksforgeeks"};

    // se crea la variable de la unión
    // y se inicializan sus valores
    union union_example u = {18, 38, "geeksforgeeks"};

    printf("structure data:\n integer: %d\n"
           "decimal: %.2f\n name: %s\n",
           s.integer, s.decimal, s.name);
    printf("\nunion data:\n integer: %d\n"
           "decimal: %.2f\n name: %s\n",
           u.integer, u.decimal, u.name);

    // diferencias dos y tres
    printf("\nsizeof structure : %d\n", sizeof(s));
    printf("sizeof union : %d\n", sizeof(u));

    // diferencia cinco
    printf("\n Accessing all members at a time:");
    s.integer = 183;
    s.decimal = 90;
    strcpy(s.name, "geeksforgeeks");

    printf("structure data:\n integer: %d\n "
           "decimal: %.2f\n name: %s\n",
           s.integer, s.decimal, s.name);

    u.integer = 183;
    u.decimal = 90;
    strcpy(u.name, "geeksforgeeks");

    printf("\nunion data:\n integer: %d\n "
           "decimal: %.2f\n name: %s\n",
           u.integer, u.decimal, u.name);

    printf("\n Accessing one member at time:");

    printf("\nstructure data:");
    s.integer = 240;
    printf("\ninteger: %d", s.integer);

    s.decimal = 120;
    printf("\ndecimal: %f", s.decimal);

    strcpy(s.name, "C programming");
    printf("\nname: %s\n", s.name);

    printf("\n union data:");
    u.integer = 240;
    printf("\ninteger: %d", u.integer);

    u.decimal = 120;
    printf("\ndecimal: %f", u.decimal);

    strcpy(u.name, "C programming");
    printf("\nname: %s\n", u.name);

    // diferencia cuatro
    printf("\nAltering a member value:\n");
    s.integer = 1218;
    printf("structure data:\n integer: %d\n "
           " decimal: %.2f\n name: %s\n",
           s.integer, s.decimal, s.name);

    u.integer = 1218;
    printf("union data:\n integer: %d\n"
           " decimal: %.2f\n name: %s\n",
           u.integer, u.decimal, u.name);
}
```

**Salida:**

```text
structure data:
 integer: 18
 decimal: 38.00
 name: geeksforgeeks

union data:
 integer: 18
 decimal: 0.00
 name: ?

sizeof structure: 28
sizeof union: 20

 Accessing all members at a time: structure data:
 integer: 183
 decimal: 90.00
 name: geeksforgeeks

union data:
 integer: 1801807207
 decimal: 277322871721159510000000000.00
 name: geeksforgeeks

 Accessing one member at a time:
structure data:
integer: 240
decimal: 120.000000
name: C programming

 union data:
integer: 240
decimal: 120.000000
name: C programming

Altering a member value:
structure data:
 integer: 1218
 decimal: 120.00
 name: C programming
union data:
 integer: 1218
 decimal: 0.00
 name: ?
```

**Nota:** las estructuras son mejores que las uniones, porque en una unión la memoria se comparte y eso produce cierta ambigüedad. Pero, desde el punto de vista técnico, las uniones ayudan a ahorrar mucha memoria, lo que a la larga les da una ventaja general sobre las estructuras.
