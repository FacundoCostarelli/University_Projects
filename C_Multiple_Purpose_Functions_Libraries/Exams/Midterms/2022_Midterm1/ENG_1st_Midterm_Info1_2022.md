# Translated Text - 1st_Midterm_Info1_2022_pt1.jpeg and 1st_Midterm_Info1_2022_pt2.jpeg

**Universidad Tecnológica Nacional — Facultad Regional Buenos Aires — Electronic Engineering Department**
**Computer Science I (Informática I) — 1st Midterm — Course R1001**

## Theory

1. Write code that generates the following warnings; then give a possible solution for each one.
   - `warning: assignment to 'char *' from incompatible pointer type 'int (*)[2]' [-Wincompatible-pointer-types]`
   - `warning: assignment to 'char' from 'char *' makes integer from pointer without a cast [-Wint-conversion]`
   - `warning: 'p3' is used uninitialized in this function [-Wuninitialized]`
2. Point out the differences, the similarities and the precautions to take with the following definitions:
   - `char Cadena1[100]="Info 1";`
   - `char Cadena2[]="Info 1";`
   - `char *p1="Info 1";`
   - `char *p2;`
3. Differences and similarities between `sizeof()` and `strlen()`; give examples.
4. Declaration, definition and call of a function: explain each one and give an example that includes the three concepts.

| T1 | T2 | T3 | T4 | P | Total |
|---|---|---|---|---|---|
| 1 | 1 | 1 | 1 | 6 | |

*Page 1 of 2*

## Practice

Write the following functions, given their prototypes:

- `int MiFuncion(punto *);`

  Receives a pointer to a structure of type `punto` (point) that already contains the value of x, and loads its corresponding variable y according to the formula

  $$\frac{\pi^2}{3} + 4\cdot\sum_{n=1}^{k} (-1)^n\,\frac{\cos(n\cdot x)}{n^2}$$

  where k is the number of terms to use. It returns 0 if successful.

- `punto * Maximo(punto **, long double x);`

  Receives a pointer to a vector of pointers to structures of type `punto` and an x-coordinate value; it returns the pointer to the structure in the vector that contains a maximum starting from x.

- `punto * Minimo(punto **, long double x);`

  Receives a pointer to a vector of pointers to structures of type `punto` and an x-coordinate value; it returns the pointer to the structure in the vector that contains a minimum starting from x.

The code of `main` is also required. It asks for the initial and final x values (Xmin and Xmax) and the number of points to calculate, and then calls the functions above. Finally, generate the file to plot in Octave.

The structure of type `punto` is defined as:

```c
typedef struct elemento {
    long double x;
    long double y;
} punto;
```

| Item | Detail | Weight |
|---|---|---|
| Comments | | 5.00 % |
| No warnings | | 5.00 % |
| `main` | Data entry | 5.00 % |
| | Function calls | 5.00 % |
| | Files | 5.00 % |
| | String | 10.00 % |
| | Memory release | 5.00 % |
| `MiFuncion` | Algorithm | 10.00 % |
| | Arguments | 5.00 % |
| `Maximo` | Algorithm | 5.00 % |
| | Arguments | 5.00 % |
| `Minimo` | Algorithm | 5.00 % |
| | Arguments | 5.00 % |
| Dynamic memory | | 10.00 % |
| Pointers | | 10.00 % |
| Structure | | 5.00 % |
| **Total** | | **100.00 %** |

*Page 2 of 2*
*The formula includes the handwritten corrections made on the exam sheet.*
