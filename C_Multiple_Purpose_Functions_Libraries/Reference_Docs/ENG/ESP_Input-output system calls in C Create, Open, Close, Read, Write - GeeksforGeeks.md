# Texto traducido - Input-output system calls in C Create, Open, Close, Read, Write - GeeksforGeeks.pdf

**Llamadas al sistema de entrada y salida en C: crear, abrir, cerrar, leer y escribir**

Dificultad: media. Última actualización: 28 de octubre de 2021.
Fuente: GeeksforGeeks, "Input-output system calls in C | Create, Open, Close, Read, Write" (consultada el 14/8/2022). Artículo de Kadam Patel.

## Terminología importante

**¿Qué es un descriptor de archivo?** Es un entero que identifica de forma única un archivo abierto por el proceso.

**Tabla de descriptores de archivo:** es el conjunto de índices enteros de un arreglo, que son los descriptores, cuyos elementos son punteros a las entradas de la tabla de archivos. El sistema operativo le da una tabla de descriptores propia a cada proceso.

**Entrada de la tabla de archivos:** es una estructura en memoria que representa un archivo abierto. Se crea cuando el proceso pide abrir un archivo, y guarda la posición dentro de él.

**Descriptores de archivo estándar:** cuando un proceso comienza, los descriptores (fd) 0, 1 y 2 de su tabla se abren automáticamente. De forma predeterminada, los tres hacen referencia a la entrada de un archivo llamado `/dev/tty`.

- `/dev/tty`: representación en memoria de la terminal.
- Terminal: combinación de teclado y pantalla.

**Leer de stdin => leer del fd 0:** cuando escribimos un carácter en el teclado, se lee de stdin a través del fd 0 y se guarda en el archivo `/dev/tty`.

**Escribir en stdout => escribir en el fd 1:** cuando vemos una salida en la pantalla, proviene del archivo `/dev/tty` y se escribe en stdout a través del fd 1.

**Escribir en stderr => escribir en el fd 2:** cuando vemos un error en la pantalla, también proviene de ese archivo y se escribe en stderr a través del fd 2.

## Llamadas al sistema de entrada y salida

Hay cinco tipos básicos.

### 1. create: crea un archivo nuevo y vacío

Sintaxis en C:

```c
int create(char *filename, mode_t mode)
```

*Nota de la traducción: en los sistemas POSIX, el nombre real de la función es `creat`.*

Parámetros:

- `filename`: nombre del archivo que se quiere crear.
- `mode`: permisos del archivo nuevo.

Valor de retorno:

- El primer descriptor sin usar (en general 3 en la primera llamada del proceso, porque 0, 1 y 2 están reservados).
- -1 si hay un error.

Cómo funciona en el sistema operativo:

- Crea un archivo vacío en el disco.
- Crea una entrada en la tabla de archivos.
- Hace que el primer descriptor sin usar apunte a esa entrada.
- Devuelve el descriptor usado, o -1 si falla.

### 2. open: abre un archivo para leer, escribir o ambas cosas

Sintaxis en C:

```c
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
int open (const char* Path, int flags [, int mode ]);
```

Parámetros:

- `Path`: ruta del archivo que se quiere usar.
  - Usar una ruta absoluta, que comienza con "/", cuando no se trabaja en el mismo directorio que el archivo.
  - Usar una ruta relativa, que es solo el nombre con su extensión, cuando se trabaja en el mismo directorio.
- `flags`: cómo se quiere usar el archivo.
  - `O_RDONLY`: solo lectura.
  - `O_WRONLY`: solo escritura.
  - `O_RDWR`: lectura y escritura.
  - `O_CREAT`: crea el archivo si no existe.
  - `O_EXCL`: impide crearlo si ya existe.

Cómo funciona en el sistema operativo:

- Busca el archivo existente en el disco.
- Crea una entrada en la tabla de archivos.
- Hace que el primer descriptor sin usar apunte a esa entrada.
- Devuelve el descriptor usado, o -1 si falla.

```c
// Programa en C que muestra
// la llamada al sistema open
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
extern int errno;

int main()
{
    // si el archivo foo.txt no está
    // en el directorio, se crea
    int fd = open("foo.txt", O_RDONLY | O_CREAT);

    printf("fd = %d/n", fd);

    if (fd == -1)
    {
        // muestra qué tipo de error ocurrió
        printf("Error Number % d\n", errno);

        // muestra el detalle del programa: "Success or failure"
        perror("Program");
    }
    return 0;
}
```

**Salida:**

```text
fd = 3
```

### 3. close: cierra un descriptor

Le indica al sistema operativo que ya no se usará un descriptor, y cierra el archivo al que apunta `fd`.

Sintaxis en C:

```c
#include <fcntl.h>
int close(int fd);
```

Parámetro:

- `fd`: descriptor de archivo.

Valor de retorno:

- 0 si tuvo éxito.
- -1 si hubo un error.

Cómo funciona en el sistema operativo:

- Destruye la entrada de la tabla de archivos a la que hace referencia el elemento `fd` de la tabla de descriptores, siempre que ningún otro proceso apunte a ella.
- Pone en NULL el elemento `fd` de la tabla de descriptores.

```c
// Programa en C que muestra la llamada al sistema close
#include <stdio.h>
#include <fcntl.h>

int main()
{
    int fd1 = open("foo.txt", O_RDONLY);
    if (fd1 < 0)
    {
        perror("c1");
        exit(1);
    }
    printf("opened the fd = % d\n", fd1);

    // uso de la llamada al sistema close
    if (close(fd1) < 0)
    {
        perror("c1");
        exit(1);
    }
    printf("closed the fd.\n");
}
```

**Salida:**

```text
opened the fd = 3
closed the fd.
```

```c
// Programa en C que muestra la llamada al sistema close
#include <stdio.h>
#include <fcntl.h>

int main()
{
    // se supone que foo.txt ya existe
    int fd1 = open("foo.txt", O_RDONLY, 0);
    close(fd1);

    // se supone que baz.txt ya existe
    int fd2 = open("baz.txt", O_RDONLY, 0);

    printf("fd2 = % d\n", fd2);
    exit(0);
}
```

**Salida:**

```text
fd2 = 3
```

En este código, el primer `open()` devuelve 3 porque, cuando se crea el proceso principal, los descriptores 0, 1 y 2 ya están ocupados por stdin, stdout y stderr. El primer descriptor libre de la tabla es, entonces, el 3. Después, `close()` libera ese descriptor y lo pone en NULL. Por eso, en el segundo `open()`, el primer descriptor libre vuelve a ser el 3, y ese es el resultado del programa.

### 4. read: lee de un archivo

La función `read()` lee `cnt` bytes del archivo indicado por el descriptor `fd` y los guarda en la zona de memoria indicada por `buf`. Si tiene éxito, actualiza la hora de acceso del archivo.

Sintaxis en C:

```c
size_t read (int fd, void* buf, size_t cnt);
```

Parámetros:

- `fd`: descriptor de archivo.
- `buf`: búfer donde se guardan los datos leídos.
- `cnt`: longitud del búfer.

Valor de retorno, la cantidad de bytes leídos realmente:

- La cantidad de bytes leídos, si tuvo éxito.
- 0 al llegar al final del archivo.
- -1 si hubo un error.
- -1 si una señal interrumpió la lectura.

Puntos importantes:

- `buf` debe apuntar a una zona de memoria válida, con una longitud no menor que el tamaño indicado, para evitar un desbordamiento.
- `fd` debe ser un descriptor válido devuelto por `open()`. Si es NULL, la lectura debería dar error.
- `cnt` es la cantidad de bytes que se pide leer, y el valor de retorno es la cantidad leída realmente. A veces `read` lee menos bytes que `cnt`.

```c
// Programa en C que muestra
// la llamada al sistema read
#include <stdio.h>
#include <fcntl.h>

int main()
{
    int fd, sz;
    char* c = (char*) calloc(100, sizeof(char));

    fd = open("foo.txt", O_RDONLY);
    if (fd < 0) { perror("r1"); exit(1); }

    sz = read(fd, c, 10);
    printf("called read(% d, c, 10). returned that"
           " %d bytes were read.\n", fd, sz);
    c[sz] = '\0';
    printf("Those bytes are as follows: % s\n", c);
}
```

**Salida:**

```text
called read(3, c, 10).  returned that 10 bytes  were read.
Those bytes are as follows: 0 0 0 foo.
```

Supongamos que `foobar.txt` contiene los 6 caracteres ASCII "foobar". ¿Cuál es la salida del siguiente programa?

```c
// Programa en C que muestra
// la llamada al sistema read
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>

int main()
{
    char c;
    int fd1 = open("sample.txt", O_RDONLY, 0);
    int fd2 = open("sample.txt", O_RDONLY, 0);
    read(fd1, &c, 1);
    read(fd2, &c, 1);
    printf("c = %c\n", c);
    exit(0);
}
```

**Salida:**

```text
c = f
```

Los descriptores `fd1` y `fd2` tienen cada uno su propia entrada en la tabla de archivos, así que cada uno tiene su propia posición dentro de `foobar.txt`. Por eso, la lectura desde `fd2` lee el primer byte del archivo, y la salida es `c = f`, no `c = o`.

### 5. write: escribe en un archivo

Escribe `cnt` bytes de `buf` en el archivo o socket asociado a `fd`. `cnt` no debe ser mayor que `INT_MAX`, definido en el archivo de cabecera `limits.h`. Si `cnt` es cero, `write()` devuelve 0 sin hacer nada más.

```c
#include <fcntl.h>
size_t write (int fd, void* buf, size_t cnt);
```

Parámetros:

- `fd`: descriptor de archivo.
- `buf`: búfer con los datos que se van a escribir.
- `cnt`: longitud del búfer.

Valor de retorno, la cantidad de bytes escritos realmente:

- La cantidad de bytes escritos, si tuvo éxito.
- 0 al llegar al final del archivo.
- -1 si hubo un error.
- -1 si una señal interrumpió la escritura.

Puntos importantes:

- El archivo debe estar abierto para escritura.
- `buf` debe tener al menos la longitud indicada por `cnt`. Si es menor, se produce un desbordamiento.
- `cnt` es la cantidad de bytes que se pide escribir, y el valor de retorno es la cantidad escrita realmente. Pueden ser distintos cuando `fd` tiene menos bytes para escribir que `cnt`.
- Si una señal interrumpe `write()`, ocurre una de estas dos cosas:
  - Si todavía no escribió ningún dato, devuelve -1 y asigna `EINTR` a `errno`.
  - Si ya escribió algunos datos, devuelve la cantidad de bytes escritos antes de la interrupción.

```c
// Programa en C que muestra
// la llamada al sistema write
#include <stdio.h>
#include <fcntl.h>

main()
{
    int sz;

    int fd = open("foo.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
    {
        perror("r1");
        exit(1);
    }

    sz = write(fd, "hello geeks\n", strlen("hello geeks\n"));

    printf("called write(% d, \"hello geeks\\n\", %d)."
           " It returned %d\n", fd, strlen("hello geeks\n"), sz);

    close(fd);
}
```

**Salida:**

```text
called write(3, "hello geeks\n", 12).  it returned 11
```

Después de ejecutar el código, el archivo `foo.txt` contiene "hello geeks". Si ya tenía contenido, la llamada lo reemplaza: se borra todo lo anterior y solo queda "hello geeks".

### Ejemplo: mostrar "hello world" sin usar printf ni cout

```c
// Programa en C que muestra
// las llamadas al sistema de entrada y salida
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

int main (void)
{
    int fd[2];
    char buf1[12] = "hello world";
    char buf2[12];

    // se supone que foobar.txt ya existe
    fd[0] = open("foobar.txt", O_RDWR);
    fd[1] = open("foobar.txt", O_RDWR);

    write(fd[0], buf1, strlen(buf1));
    write(1, buf2, read(fd[1], buf2, 12));

    close(fd[0]);
    close(fd[1]);

    return 0;
}
```

**Salida:**

```text
hello world
```

En este código, primero se escribe la cadena "hello world" del arreglo `buf1` en `fd[0]`. Después se lee esa cadena y se guarda en el arreglo `buf2`. Por último, se escribe `buf2` en stdout, y se ve "hello world" en la pantalla.
