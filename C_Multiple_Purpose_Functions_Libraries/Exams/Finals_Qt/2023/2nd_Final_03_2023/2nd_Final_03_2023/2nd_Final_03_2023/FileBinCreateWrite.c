#include<stdio.h>

typedef struct consumo
{
    char nombreyapellido[80];
    unsigned int codigoCliente;
    float kws;
}ENERGIA;

int main(void)
{
    // [ESP] Declaro un puntero a file del archivo binario de salida
    // [ENG] Declare a file pointer for the binary output file
    FILE *File_out = NULL;

    // [ESP] Creo la informacion que contendra el archivo de salida a partir de crear varias variables struct producto y cargarlas con datos predeterminados
    // [ENG] Create the data for the output file: several product structs loaded with predefined values
    struct consumo var1 = { "Facundo Costarelli", 30, 90};
    struct consumo var2 = { "Juan Costarelli", 20, 150.5};
    struct consumo var3 = { "Silvia Bruno", 30, 180.9};
    struct consumo var4 = { "Jorge Costarelli", 15, 135};
    struct consumo var5 = { "Mariano Gonzales", 40, 200.50};
    struct consumo var6 = { "Marcelo Trujillo", 100, 3000.500};
    struct consumo var7 = { "Misael Cudeck", 80, 2000.435};
    struct consumo var8 = { "Federico Boa", 30, 1500.536};

    // [ESP] Creo y abro el arhcivo de salida / [ENG] Create and open the output file
    File_out = fopen("informacion.dat", "wb");
    // [ESP] Proteccion contra NULL / [ENG] Guard against NULL
    if(File_out == NULL)
    {
        printf("Hubo un error durante la apertura del arhcivo de salida binario\n");
        return -1;
    }

    // [ESP] Escribo la informacion creada en el archivo de salida.
    //Por cada fwrite habria que escribir una proteccion
    // [ENG] Write the created data to the output file.
    // Each fwrite should have its own check
    fwrite(&var1, sizeof(struct consumo), 1, File_out);
    fwrite(&var2, sizeof(struct consumo), 1, File_out);
    fwrite(&var3, sizeof(struct consumo), 1, File_out);
    fwrite(&var4, sizeof(struct consumo), 1, File_out);
    fwrite(&var5, sizeof(struct consumo), 1, File_out);
    fwrite(&var6, sizeof(struct consumo), 1, File_out);
    fwrite(&var7, sizeof(struct consumo), 1, File_out);
    fwrite(&var8, sizeof(struct consumo), 1, File_out);

    // [ESP] Cierro el archivo de salida / [ENG] Close the output file
    fclose(File_out);
    
    return 0;
}
