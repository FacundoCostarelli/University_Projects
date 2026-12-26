# Translated Text - 2ndFinal-Feb-Marzo-2023.pdf

**Computer Science I (Informática I) — Final #2 — February 2023**
Duration: 7:00 pm to 8:30 pm

*Remember that reading and understanding the statement is part of the evaluation.*

## Theory

1. What are the differences between a library and a header? What information does each one contain?
2. What is a process? Characterize it, stating the states it can take.
3. Draw a block diagram that makes it possible to understand the interaction between a client process and a server. The diagram must be able to describe how the system works. Detail the function or behaviour of each block.

## Practice

Given the following data structure:

```c
typedef struct producto
{
    int codigo_Producto;      // product code
    char proveedor[20];       // supplier
    int cantidad_stock;       // quantity in stock
} Producto_t;

typedef struct nodo
{
    Producto_t p;
    struct nodo *sig;         // next node
} Nodo_t;
```

1. Develop a function that reads from a **binary file** the data of a list of **Products**. That information will be stored in an array (dynamic memory) of the STACK type, following this prototype:

   ```c
   int CargarProductos (const char *nombreArchivo, Producto_t **listado);
   ```

   The function returns the number of structures read; in case of error it returns (-1).

2. Develop a function that receives the list from the previous item and generates a (self-referential) QUEUE with the data that match the **supplier name** (no matter how it is written, upper or lower case). The function must follow this prototype:

   ```c
   int FiltrarProductos(const Producto_t *listado, Nodo_t **listadoFiltrado, char *proveedor);
   ```

   Returns: the number of products of that supplier; 0 if there are none, and (-1) in case of error.

3. Develop a program that validates the behaviour of the functions developed above. The program receives the following information from the command line:

   ```
   ./programa nombreArchivoBinario proveedorAFiltrar
   ```

   The main program will read from the keyboard a series of product data, and the input ends with a code value equal to 0. It will then generate the file given as an argument of `main` and call the functions of items (1) and (2) to demonstrate that they work.

Make sure you perform all the validations and release all the resources.
