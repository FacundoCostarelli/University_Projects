# Bibliotecas de Funciones Multipropósito en C

## Descripción General

Este repositorio contiene una colección de **bibliotecas utilitarias reutilizables en C**, **resoluciones de exámenes**, **ejercicios de libro** y **material de referencia** desarrollados durante la cursada de **Informática 1** en la **Universidad Tecnológica Nacional — Buenos Aires (UTNBA)** en el año **2022**.

Funciona como un portfolio profesional de habilidades de programación en C, abarcando estructuras de datos, manejo de archivos, programación de sockets (networking), algoritmos de ordenamiento, manipulación de strings, y más.

> 📖 Para la versión en inglés de este documento, ver [README_ENG.md](README_ENG.md).

---

## Estructura del Repositorio

| Carpeta | Descripción |
|---|---|
| **Libraries/** | Funciones utilitarias reutilizables en C organizadas por tema (Strings, Sorting, LinkedLists, Matrix, FileIO, Math, Bitwise, Encryption, Conversion, Signals, Networking, Misc) |
| **Exams/** | Resoluciones de exámenes de Informática 1 en UTNBA — parciales, finales, recuperatorios y ejercicios de práctica |
| **Book_Exercises/** | Ejercicios resueltos del libro *"Cómo Programar en C"* de Deitel & Deitel |
| **Reference_Docs/** | PDFs de referencia y documentación en inglés y español |
| **Theory_Notes/** | Apuntes de teoría y materiales de estudio para la preparación de exámenes, y un informe sobre [campos de bits en C](Theory_Notes/Bit_Fields_In_C) en español e inglés |

---

## Resumen de Bibliotecas

| Módulo | Descripción |
|---|---|
| `Strings/` | Funciones de manipulación de strings (copiar, comparar, tokenizar, etc.) |
| `Sorting/` | Algoritmos de ordenamiento (burbuja, selección, inserción, etc.) |
| `LinkedLists/` | Listas enlazadas simples/dobles, colas, pilas y algoritmos recursivos |
| `Matrix/` | Operaciones con matrices (creación, suma, resta, multiplicación) y menú interactivo |
| `FileIO/` | Utilidades de manejo de archivos: lectura/escritura binaria, copia, renombrado, filtrado |
| `Math/` | Funciones matemáticas |
| `Bitwise/` | Utilidades de operaciones a nivel de bits |
| `Encryption/` | Funciones de encriptación/desencriptación de strings |
| `Conversion/` | Conversiones entero-a-string y string-a-long |
| `Signals/` | Ejemplos de manejo de señales UNIX |
| `Networking/` | Biblioteca de sockets e implementación servidor-cliente |
| `Misc/` | Utilidades varias (números aleatorios, inversión de arrays, etc.) |

---

## Ejemplos de Código
Todas las funciones están comentadas en español e inglés. Algunas muestras:

![Inserción en una lista enlazada](Code%20Snippet%20Screenshots/Screenshot_LinkedLists.png)
*`LinkedLists/`: inserción de un nodo al principio de una lista.*

![Operaciones a nivel de bits](Code%20Snippet%20Screenshots/Screenshot_Bitwise.png)
*`Bitwise/`: encendido y apagado de un bit con máscaras.*

![Conexión por sockets](Code%20Snippet%20Screenshots/Screenshot_Networking.png)
*`Networking/`: conexión de un cliente a un servidor TCP.*

Hay más capturas en la carpeta [Code Snippet Screenshots](Code%20Snippet%20Screenshots).

---

## Instalación y Uso
```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_Multiple_Purpose_Functions_Libraries/Libraries"
```

Cada módulo tiene sus fuentes (`.c`) y su cabecera (`.h`), y la mayoría incluye un `main.c` de ejemplo. Para probar uno, por ejemplo el de operaciones con bits:

```bash
cd Bitwise
gcc main.c bit_ops.c -o ejemplo
./ejemplo
```

```text
=== PrintBits ===
b:10100101
En hexadecimal / In hexadecimal: (0xA5)
```
*Fragmento de la salida.*

Para usarlo en otro programa, copiar el `.c` y el `.h`, incluir la cabecera y compilar ambos archivos juntos. La documentación de cada módulo está en [Libraries](Libraries/README_ESP.md).

---

## Información de la Materia

- **Materia**: Informática 1
- **Universidad**: Universidad Tecnológica Nacional — Buenos Aires (UTNBA)
- **Año**: 2022
- **Lenguaje**: C (C99/C11)
- **Plataforma**: Linux (GCC), con algunos ejercicios también desarrollados en Qt Creator

---

## Autor

**Facundo Costarelli** — Estudiante de Ingeniería Electrónica, UTNBA

Con la colaboración de Francisco Javier Germaniez.

---

## Licencia

Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).
