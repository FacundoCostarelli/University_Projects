# Translated Text - Midterm info 1 2019 modelo.pdf

The PDF is a printout of a UTNianos forum thread with photos of the first 2019 midterm and its make-up exam. Only the exam content is translated here; ads and forum menus are left out. In the printout, the page breaks cut the top of the second and third photos, so the end of the practical exercise 1 and the exercise 2 of the midterm cannot be read.
Source: <https://www.utnianos.com.ar/foro/tema-aporte-info-1-primer-parcial-y-recuperatorio-de-nahuel-gonzalez-2019>

## 1st Midterm — Computer Science I — June 28, 2019 (2:30 pm to 5:30 pm)

### Theory

1. What is an operating system? What tasks is it in charge of?
2. What is the difference between a header and a library? What does each one contain?
3. Select one of the following options. Justify your answer. What factors determine the size of a pointer?
   - `sizeof(int *) > sizeof(float *)`
   - `sizeof(int *) = sizeof(float *)`
   - `sizeof(int *) < sizeof(float *)`
4. State the output of the following code, explaining how it works.

   ```c
   int main(void)
   {
       int vec[4] = {2, 1, 4, 3};
       int *p;
       p = vec;
       printf("%d", *p);
       p = (int*)(p+2);
       printf("%d", *p);
       p = (int*)(p+2);
       printf("%d", *p);

       return 0;
   }
   ```

### Practice

1. A professional needs to calculate the mean and the standard deviation of a set of values. Since calculating them by hand is very tedious, we were asked to help automate the task. To do so, we must implement two functions with the following prototypes:

   ```c
   float calcular_esperanza(int vector[], unsigned int largo);
   float calcular_desvio_estandar(int vector[], unsigned int largo);
   ```

   As we do not know how to calculate those statistical measures yet, we asked the scientist to send us the algorithm we must implement. This is the answer:

   *Calculation of the mean:*

   $$u = \frac{1}{N}(F[0] + F[1] + \dots + F[N-1])$$

   *Calculation of the standard deviation:*

   $$\sigma = \sqrt{\frac{1}{N}\left[(F[0]-u)^2 + (F[1]-u)^2 + \dots + (F[N-1]-u)^2\right]}$$

2. *(cut in the printout)*
3. Write a function that receives a character string and determines whether it is a palindrome or not, returning TRUE or FALSE. **It must not distinguish** between upper and lower case.
   *Prototype:* `int es_palindromo (const char *);`
4. Develop a function that makes a histogram of the characters that belong to a string. Develop it so that it determines how many times the characters of a sentence are repeated.
   *Prototype:* `int CuantasVeces (const char *, int *);`

   The first parameter is the beginning of the string; the second one, the vector that will be used to store the requested information. The returned value is the count of the character that was repeated the most.

### Implementation notes

a. State how to compile and link all the source files of exercises 1 and 2.
b. Put what is relevant in the corresponding `.h`.
c. Comment the code properly.
d. Do not use global variables.
e. No function may exceed 40 lines of code (including `main`).
f. Check all the error conditions.
g. Each function must be placed in a different `.c`.
h. Use `define` for the constants.

### Value of the exercises

| Theory | Points | | Practice | Points |
|---|---|---|---|---|
| 1 | 1 | | 1 | 2 |
| 2 | 1 | | 2 | 1 |
| 3 | 1 | | 3 | 1 |
| 4 | 1 | | 4 | 2 |
| **Total** | **4** | | **Total** | **6** |

**General grade:** you must add up 6 points to get a grade of 6 (see passing condition).

**Passing condition:** 2 of the 4 theory points properly solved and 2 of the 4 exercises without conceptual errors. Of the exercises, (1) or (4) is mandatory.

## Make-up exam

1. Develop a function that reports how many values of an array exceed a given threshold.
   *Prototype:* `int ObtenerMayores(int*, int, int);`
   The first argument is the vector, the second one its length and the third one the threshold.
2. Write a program that asks for integer values entered from the keyboard, which are height measurements in cm (`main.c`). The number of values to load is unknown, but the input ends with the value FIN (where FIN is a DEFINE). Once the data entry has finished, it must ask the user for the acceptance threshold and call the function `ObtenerMayores` (developed above), which will tell us how many exceeded that measurement.
3. Develop a function that determines how many times a character is repeated in a string and in which position it was found each time.
   *Prototype:* `int CuantasVeces (char *, char, int *);`

   The first parameter is the beginning of the string, the second one is the character to look for, and the third one is a vector where the positions of the occurrences of that character must be stored (its memory has already been requested). The returned value is the number of occurrences, or 0 if it was not found.
4. Write a function that receives a character string and determines whether it is a palindrome or not, returning TRUE or FALSE. It must not distinguish between upper and lower case.
   *Prototype:* `int es_palindromo (const char *);`
5. Develop a program that receives a set of words as arguments of `main` and reports whether each one is a palindrome, how many of the words entered meet this condition and in what percentage, expressed with 2 decimal places. Use what you developed in the previous item.

### Value of the exercises

| Exercise | Points |
|---|---|
| 1 | 1.5 |
| 2 | 3 |
| 3 | 2 |
| 4 | 1.5 |
| 5 | 2 |
| **Total** | **10** |

**General grade:** you must add up 6 points to get a grade of 6 (see passing condition).

**Passing condition:** (2) or (3) is mandatory.
