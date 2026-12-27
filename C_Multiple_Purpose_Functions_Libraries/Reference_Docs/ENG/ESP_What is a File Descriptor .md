# Texto traducido - What is a File Descriptor .pdf

**Descriptor de archivo**

Actualizado el 13/3/2021 por Computer Hope.
Fuente: https://www.computerhope.com/jargon/f/file-descriptor.htm (consultada el 14/8/2022).

Un descriptor de archivo es un número que identifica de forma única un archivo abierto en el sistema operativo de una computadora. Describe un recurso de datos y cómo se puede acceder a él.

Cuando un programa pide abrir un archivo, u otro recurso de datos como un socket de red, el kernel:

1. Concede el acceso.
2. Crea una entrada en la tabla global de archivos.
3. Le da al programa la ubicación de esa entrada.

El descriptor se identifica con un entero único no negativo, como 0, 12 o 567. Existe al menos un descriptor por cada archivo abierto en el sistema.

Los descriptores de archivo se usaron por primera vez en Unix, y hoy los usan sistemas operativos modernos como Linux, macOS y BSD. En Microsoft Windows se llaman identificadores de archivo (*file handles*).

## Descripción general

Cuando un proceso logra abrir un archivo, el kernel devuelve un descriptor que apunta a una entrada de su tabla global de archivos. Esa entrada contiene información como el inodo del archivo, el desplazamiento en bytes y las restricciones de acceso a ese flujo de datos (solo lectura, solo escritura, etc.).

## Stdin, stdout y stderr

En un sistema operativo de tipo Unix, los tres primeros descriptores son, de forma predeterminada, STDIN (entrada estándar), STDOUT (salida estándar) y STDERR (error estándar).

| Nombre | Descriptor | Descripción | Abreviatura |
| :--- | :---: | :--- | :---: |
| Entrada estándar | 0 | Flujo de datos predeterminado de entrada, por ejemplo en una tubería de comandos. En la terminal es, de forma predeterminada, lo que el usuario escribe en el teclado. | stdin |
| Salida estándar | 1 | Flujo de datos predeterminado de salida, por ejemplo cuando un comando imprime texto. En la terminal es, de forma predeterminada, la pantalla del usuario. | stdout |
| Error estándar | 2 | Flujo de datos predeterminado de salida para los errores. En la terminal es, de forma predeterminada, la pantalla del usuario. | stderr |

## Redirección de descriptores de archivo

Se puede acceder directamente a los descriptores de archivo con bash, el intérprete de comandos predeterminado de Linux, macOS X y el Subsistema de Windows para Linux.

Por ejemplo, con el comando `find`, los resultados correctos van a stdout (descriptor 1) y los mensajes de error, a stderr (descriptor 2). Ambos flujos se ven en la terminal:

```bash
find / -name '*something*'
```

```text
/usr/share/doc/something
/usr/share/doc/something/examples/something_random
find: `/run/udisks2': Permission denied
find: `/run/wpa_supplicant': Permission denied
/usr/share/something
/usr/games/something
```

Aparecen errores porque `find` intenta buscar en algunos directorios del sistema para los que no tenemos permiso de lectura. Las líneas que dicen "Permission denied" (permiso denegado) se escribieron en stderr, y las demás, en stdout.

Se puede ocultar stderr redirigiendo el descriptor 2 a `/dev/null`, el dispositivo especial de Linux que "no va a ninguna parte":

```bash
find / -name '*something*' 2>/dev/null
```

```text
/usr/share/doc/something
/usr/share/doc/something/examples/something_random
/usr/share/something
/usr/games/something
```

Los errores se envían a `/dev/null` y no se muestran.

Es importante entender la diferencia entre stdout y stderr cuando se quiere trabajar con la salida de un programa. Por ejemplo, si se aplica `grep` a la salida de `find`, los mensajes de error no se filtran, porque solo la salida estándar pasa por la tubería hacia `grep`:

```bash
find / -name '*something*' | grep 'something'
```

```text
/usr/share/doc/something
/usr/share/doc/something/examples/something_random
find: `/run/udisks2': Permission denied
find: `/run/wpa_supplicant': Permission denied
/usr/share/something
/usr/games/something
```

Sin embargo, se puede redirigir el error estándar a la salida estándar, y entonces `grep` procesa el texto de ambos:

```bash
find / -name '*something*' 2>&1 | grep 'something'
```

```text
/usr/share/doc/something
/usr/share/doc/something/examples/something_random
/usr/share/something
/usr/games/something
```

En este último comando, el descriptor de destino (1) lleva delante un signo "&".

Para más información sobre la redirección de flujos de datos, ver el tema de tuberías (*pipelines*) en la documentación de bash. Para ver ejemplos de cómo crear y usar descriptores en bash, consultar el comando integrado `exec`.
