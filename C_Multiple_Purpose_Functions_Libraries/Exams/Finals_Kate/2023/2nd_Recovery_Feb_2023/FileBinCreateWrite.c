#include<stdio.h>

struct alumno
{
    int legajo;
    int DNI;
    char nombre[20];
    char apellido[20];
    int repartido;
    int banned;
};

int main(void)
{
    // [ESP] Declaro un puntero a file del archivo binario de salida
    // [ENG] Declare a file pointer for the binary output file
    FILE *File_out = NULL;

    // [ESP] Creo la informacion que contendra el archivo de salida a partir de crear varias variables struct producto y cargarlas con datos predeterminados
    // [ENG] Create the data for the output file: several product structs loaded with predefined values
    struct alumno var1 = { 1000001, 10000001, "Facundo", "Costarelli", 0, 0};
    struct alumno var2 = { 1000002, 10000002, "Juan", "Costarelli", 0, 0};
    struct alumno var3 = { 1567345, 41356278, "Federico", "Lacroze", 0, 0};
    struct alumno var4 = { 1742663, 43485823, "Mariano", "Gonzales", 0, 0};
    struct alumno var5 = { 1345483, 42448256, "Emilia", "Benitez", 0, 0};
    struct alumno var6 = { 1807421, 44532567, "Marcelo", "Trujillo", 0, 0};
    struct alumno var7 = { 1190452, 45028384, "Lautaro","Martinez", 0, 0};
    struct alumno var8 = { 1734023, 39867546, "Federico", "Boa", 0, 0};

    // [ESP] Creo y abro el arhcivo de salida / [ENG] Create and open the output file
    File_out = fopen("alumnos.dat", "wb");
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
    fwrite(&var1, sizeof(struct alumno), 1, File_out);
    fwrite(&var2, sizeof(struct alumno), 1, File_out);
    fwrite(&var3, sizeof(struct alumno), 1, File_out);
    fwrite(&var4, sizeof(struct alumno), 1, File_out);
    fwrite(&var5, sizeof(struct alumno), 1, File_out);
    fwrite(&var6, sizeof(struct alumno), 1, File_out);
    fwrite(&var7, sizeof(struct alumno), 1, File_out);
    fwrite(&var8, sizeof(struct alumno), 1, File_out);

    // [ESP] Cierro el archivo de salida / [ENG] Close the output file
    fclose(File_out);
    
    return 0;
}
