# Texto traducido - Signals in C language - GeeksforGeeks.pdf

**Señales en lenguaje C**

Última actualización: 8 de febrero de 2018.
Fuente: GeeksforGeeks, https://www.geeksforgeeks.org/signals-c-language/ (consultada el 13/5/2023).

El PDF guardado conserva las definiciones y los programas de ejemplo, pero no las explicaciones de la página.

## Definición de las señales

```c
#define SIGHUP  1   /* Cuelga el proceso (se perdió la terminal) */
#define SIGINT  2   /* Interrumpe el proceso */
#define SIGQUIT 3   /* Sale del proceso */
#define SIGILL  4   /* Instrucción ilegal */
#define SIGTRAP 5   /* Trampa de seguimiento */
#define SIGABRT 6   /* Aborta */
```

## Manejador predeterminado

```c
// Programa que muestra el manejador
// de señales predeterminado
#include <stdio.h>
#include <signal.h>

int main()
{
    signal(SIGINT, handle_sigint);
    while (1)
    {
        printf("hello world\n");
        sleep(1);
    }
    return 0;
}
```

**Salida** (al presionar Ctrl+C, el proceso termina):

```text
hello world
hello world
hello world
terminated
```

El prototipo de un manejador de señales es, por ejemplo:

```c
void sigchld_handler(int sig);
```

## Manejador definido por el usuario

```c
// Programa que muestra un manejador
// de señales definido por el usuario
#include <stdio.h>
#include <signal.h>

// Manejador de SIGINT, que se produce
// al presionar Ctrl+C en el teclado
void handle_sigint(int sig)
{
    printf("Caught signal %d\n", sig);
}

int main()
{
    signal(SIGINT, handle_sigint);
    while (1) ;
    return 0;
}
```

**Salida** (cuando el usuario presiona Ctrl+C):

```text
^CCaught signal 2
^CCaught signal 2
```

## Envío de señales con kill()

```c
int kill(pid_t pid, int signal);
```

- `pid`: identificador del proceso de destino.
- `signal`: tipo de señal que se envía.
- Valor de retorno: 0 si la señal se envió correctamente.

```c
pid_t iPid = getpid(); /* El proceso obtiene su identificador. */
kill(iPid, SIGINT);    /* El proceso se envía a sí mismo la señal SIGINT
                          y termina, porque el manejador predeterminado
                          de SIGINT es terminar el proceso. */
```

## Ejemplo 1: el padre termina al hijo

```c
#include <stdio.h>
#include <wait.h>
#include <signal.h>

int main()
{
    int stat;
    pid_t pid;
    if ((pid = fork()) == 0)
        while (1) ;
    else
    {
        kill(pid, SIGINT);
        wait(&stat);
        if (WIFSIGNALED(stat))
            psignal(WTERMSIG(stat), "Child term due to");
    }
}
```

**Salida** (el proceso hijo terminó por una interrupción):

```text
Child term due to: Interrupt
```

## Ejemplo 2: señal SIGCHLD

```c
#include <stdio.h>
#include <signal.h>
#include <wait.h>

int val = 10;

void handler(int sig)
{
    val += 5;
}

int main()
{
    pid_t pid;
    signal(SIGCHLD, handler);
    if ((pid = fork()) == 0)
    {
        val -= 3;
        exit(0);
    }
    waitpid(pid, NULL, 0);
    printf("val = %d\n", val);
    exit(0);
}
```

**Salida:**

```text
val = 15
```

## Ejemplo 3: comunicación entre padre e hijo

```c
#include <stdio.h>
#include <wait.h>
#include <signal.h>

pid_t pid;
int counter = 0;

void handler1(int sig)
{
    counter++;
    printf("counter = %d\n", counter);
    /* Vacía el búfer: escribe en stdout el texto pendiente */
    fflush(stdout);
    kill(pid, SIGUSR1);
}

void handler2(int sig)
{
    counter += 3;
    printf("counter = %d\n", counter);
    exit(0);
}

int main()
{
    pid_t p;
    int status;
    signal(SIGUSR1, handler1);
    if ((pid = fork()) == 0)
    {
        signal(SIGUSR1, handler2);
        kill(getppid(), SIGUSR1);
        while (1) ;
    }
    if ((p = wait(&status)) > 0)
    {
        counter += 4;
        printf("counter = %d\n", counter);
    }
}
```

**Salida:**

```text
counter = 1         // manejador del padre
counter = 3         // manejador del hijo
counter = 5         // función main del padre
```

## Lecturas relacionadas en el sitio

1. Señales de error de programa
2. Señales de control en el microprocesador 8155
3. Comunicación entre dos procesos con señales en C
4. Diferencia entre los lenguajes C y LISP
5. Un acertijo del lenguaje de programación C
6. Convertir código C/C++ a lenguaje ensamblador
7. Diferencia entre los especificadores de formato %d y %i en C
8. lvalue y rvalue en lenguaje C
9. Diferencia entre while(1) y while(0) en lenguaje C
10. kbhit en lenguaje C
