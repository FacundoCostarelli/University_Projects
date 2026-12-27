# Texto traducido - The GNU C Library - Arithmetic Functions.pdf

**La biblioteca C de GNU: funciones aritméticas**

Fuente: manual de glibc 2.2.3, https://ftp.gnu.org/old-gnu/Manuals/glibc-2.2.3/

Este capítulo contiene información sobre funciones que realizan operaciones aritméticas básicas, como separar un número de punto flotante en sus partes entera y fraccionaria u obtener la parte imaginaria de un valor complejo. Estas funciones se declaran en los archivos de cabecera `math.h` y `complex.h`.

## Enteros

El lenguaje C define varios tipos de datos enteros: entero, entero corto, entero largo y carácter, todos con signo y sin signo. El compilador de C de GNU amplía el lenguaje para incluir también los enteros `long long`.

Los tipos enteros de C se pensaron para que el código fuera portable entre máquinas con distintos tamaños de datos (tamaños de palabra), así que cada tipo puede tener distintos rangos en distintas máquinas. El problema es que muchas veces un programa se debe escribir para un rango determinado de enteros, y a veces para un tamaño de almacenamiento determinado, sin importar en qué máquina se ejecute.

Para resolverlo, la biblioteca C de GNU contiene definiciones de tipos que permiten declarar enteros que se ajustan exactamente a lo que se necesita. Como los archivos de cabecera de la biblioteca están adaptados a cada máquina, el código fuente del programa no tiene que estarlo.

Estas definiciones están en `stdint.h`.

Si se necesita que un entero se represente con exactamente N bits, se usa uno de los siguientes tipos, cuyo nombre indica el tamaño en bits y si tiene signo:

- `int8_t`, `int16_t`, `int32_t`, `int64_t`
- `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t`

Si el compilador de C y la máquina de destino no permiten enteros de cierto tamaño, el tipo correspondiente no existe.

Si no se necesita un tamaño específico, pero se quiere la estructura de datos más pequeña con al menos N bits, se usa uno de estos:

- `int_least8_t`, `int_least16_t`, `int_least32_t`, `int_least64_t`
- `uint_least8_t`, `uint_least16_t`, `uint_least32_t`, `uint_least64_t`

Si no se necesita un tamaño específico, pero se quiere la estructura de datos de acceso más rápido con al menos N bits (y, entre las de igual velocidad, la más pequeña), se usa uno de estos:

- `int_fast8_t`, `int_fast16_t`, `int_fast32_t`, `int_fast64_t`
- `uint_fast8_t`, `uint_fast16_t`, `uint_fast32_t`, `uint_fast64_t`

Si se quiere un entero con el rango más amplio posible en la plataforma donde se usa, se elige uno de los siguientes. En ese caso, el código debe tener en cuenta que el tamaño y el rango son variables.

- `intmax_t`
- `uintmax_t`

La biblioteca C de GNU también tiene macros que indican los valores máximo y mínimo de cada tipo entero. Sus nombres siguen estos ejemplos: `INT32_MAX`, `UINT8_MAX`, `INT_FAST32_MIN`, `INT_LEAST64_MIN`, `UINTMAX_MAX`, `INTMAX_MAX`, `INTMAX_MIN`. No hay macros para el mínimo de los enteros sin signo, porque siempre es cero.

Hay macros similares para los tipos enteros propios de C, que deberían venir con el compilador. Se describen en la sección "Medidas de los tipos de datos".

No hay que olvidar que se puede usar `sizeof` con cualquiera de estos tipos para obtener la cantidad de bytes que ocupa.

## División entera

Esta sección describe funciones que realizan la división entera. Son redundantes cuando se usa GNU CC, porque en C de GNU el operador `/` siempre redondea hacia cero. Pero en otras implementaciones de C, `/` puede redondear de otra manera con argumentos negativos. `div` y `ldiv` son útiles porque especifican cómo se redondea el cociente: hacia cero. El resto tiene el mismo signo que el numerador.

Según su especificación, estas funciones devuelven un resultado `r` tal que `r.quot*denominator + r.rem` es igual a `numerator`.

Para usarlas, hay que incluir el archivo de cabecera `stdlib.h`.

### Tipo de dato: `div_t`

Es una estructura que guarda el resultado de la función `div`. Tiene los siguientes miembros:

- `int quot`: cociente de la división.
- `int rem`: resto de la división.

### Función: `div_t div (int numerator, int denominator)`

La función `div` calcula el cociente y el resto de dividir `numerator` por `denominator`, y devuelve el resultado en una estructura de tipo `div_t`.

Si el resultado no se puede representar (como en una división por cero), el comportamiento no está definido.

Este es un ejemplo, aunque no muy útil:

```c
div_t result;
result = div (20, -6);
```

Ahora `result.quot` vale -3 y `result.rem` vale 2.

### Tipo de dato: `ldiv_t`

Es una estructura que guarda el resultado de la función `ldiv`. Tiene los siguientes miembros:

- `long int quot`: cociente de la división.
- `long int rem`: resto de la división.

(Es idéntica a `div_t`, salvo que sus componentes son de tipo `long int` en lugar de `int`.)

### Función: `ldiv_t ldiv (long int numerator, long int denominator)`

La función `ldiv` es similar a `div`, salvo que los argumentos son de tipo `long int` y el resultado se devuelve en una estructura de tipo `ldiv_t`.

### Tipo de dato: `lldiv_t`

Es una estructura que guarda el resultado de la función `lldiv`. Tiene los siguientes miembros:

- `long long int quot`: cociente de la división.
- `long long int rem`: resto de la división.

(Es idéntica a `div_t`, salvo que sus componentes son de tipo `long long int` en lugar de `int`.)

### Función: `lldiv_t lldiv (long long int numerator, long long int denominator)`

La función `lldiv` es como `div`, pero los argumentos son de tipo `long long int` y el resultado se devuelve en una estructura de tipo `lldiv_t`.

La función `lldiv` se agregó en ISO C99.

### Tipo de dato: `imaxdiv_t`

Es una estructura que guarda el resultado de la función `imaxdiv`. Tiene los siguientes miembros:

- `intmax_t quot`: cociente de la división.
- `intmax_t rem`: resto de la división.

(Es idéntica a `div_t`, salvo que sus componentes son de tipo `intmax_t` en lugar de `int`.)

Ver la sección "Enteros" para una descripción del tipo `intmax_t`.

### Función: `imaxdiv_t imaxdiv (intmax_t numerator, intmax_t denominator)`

La función `imaxdiv` es como `div`, pero los argumentos son de tipo `intmax_t` y el resultado se devuelve en una estructura de tipo `imaxdiv_t`.

Ver la sección "Enteros" para una descripción del tipo `intmax_t`.

La función `imaxdiv` se agregó en ISO C99.

## Números de punto flotante

La mayoría de las computadoras admite dos clases de números: los enteros (..., -3, -2, -1, 0, 1, 2, 3, ...) y los de punto flotante. Los números de punto flotante tienen tres partes: la mantisa, el exponente y el bit de signo. El número real que representa un valor de punto flotante es `(s ? -1 : 1) · 2^e · M`, donde `s` es el bit de signo, `e` el exponente y `M` la mantisa. Para más detalles, ver la sección "Conceptos de la representación en punto flotante". (La base del exponente puede ser otra, pero todo el hardware moderno usa 2.)

Los números de punto flotante pueden representar un subconjunto finito de los números reales. Aunque es suficientemente grande para la mayoría de los usos, es importante recordar que los únicos reales que se pueden representar exactamente son los números racionales cuya expansión binaria es finita y más corta que el ancho de la mantisa. Incluso fracciones simples como 1/5 solo se pueden aproximar en punto flotante.

Las operaciones y funciones matemáticas muchas veces deben producir valores que no se pueden representar. A menudo esos valores se pueden aproximar lo suficiente para fines prácticos, pero a veces no. Históricamente no había forma de saber cuándo los resultados de un cálculo eran inexactos. Las computadoras modernas implementan la norma IEEE 754 para cálculos numéricos, que define un marco para indicarle al programa cuándo los resultados no son confiables. Ese marco consiste en un conjunto de excepciones, que indican por qué un resultado no se pudo representar, y en los valores especiales infinito y "no es un número" (NaN).

## Funciones de clasificación de números de punto flotante

ISO C99 define macros que permiten determinar qué clase de número de punto flotante contiene una variable.

### Macro: `int fpclassify (float-type x)`

Es una macro genérica que funciona con todos los tipos de punto flotante y devuelve un valor de tipo `int`. Los valores posibles son:

- `FP_NAN`: el número de punto flotante `x` es "no es un número" (ver la sección "Infinito y NaN").
- `FP_INFINITE`: el valor de `x` es más infinito o menos infinito (ver la sección "Infinito y NaN").
- `FP_ZERO`: el valor de `x` es cero. En formatos de punto flotante como IEEE 754, donde el cero puede tener signo, también se devuelve este valor si `x` es cero negativo.
- `FP_SUBNORMAL`: los números cuyo valor absoluto es demasiado pequeño para el formato normal se representan en un formato alternativo, desnormalizado (ver la sección "Conceptos de la representación en punto flotante"). Es menos preciso, pero puede representar valores más cercanos a cero. `fpclassify` devuelve este valor cuando `x` está en ese formato.
- `FP_NORMAL`: se devuelve para todos los demás valores de `x`. Indica que el número no tiene nada de especial.

`fpclassify` es más útil cuando hay que verificar más de una propiedad de un número. Hay macros más específicas que verifican una sola propiedad. En general se ejecutan más rápido que `fpclassify`, porque tienen soporte especial del hardware. Por eso, conviene usar las macros específicas siempre que sea posible.

### Macro: `int isfinite (float-type x)`

Devuelve un valor distinto de cero si `x` es finito: ni más infinito, ni menos infinito, ni NaN. Equivale a:

```c
(fpclassify (x) != FP_NAN && fpclassify (x) != FP_INFINITE)
```

`isfinite` se implementa como una macro que acepta cualquier tipo de punto flotante.

### Macro: `int isnormal (float-type x)`

Devuelve un valor distinto de cero si `x` es finito y está normalizado. Equivale a:

```c
(fpclassify (x) == FP_NORMAL)
```

### Macro: `int isnan (float-type x)`

Devuelve un valor distinto de cero si `x` es NaN. Equivale a:

```c
(fpclassify (x) == FP_NAN)
```

BSD aportó otro conjunto de funciones de clasificación. La biblioteca C de GNU también las admite, pero recomendamos usar las macros de ISO C99 en el código nuevo. Son estándar y estarán disponibles en más sistemas. Además, como son macros, no hay que preocuparse por el tipo de su argumento.

### Función: `int isinf (double x)`
### Función: `int isinff (float x)`
### Función: `int isinfl (long double x)`

Devuelve -1 si `x` representa menos infinito, 1 si representa más infinito y 0 en los demás casos.

### Función: `int isnan (double x)`
### Función: `int isnanf (float x)`
### Función: `int isnanl (long double x)`

Devuelve un valor distinto de cero si `x` es un valor "no es un número", y cero en caso contrario.

Nota: la macro `isnan` definida por ISO C99 reemplaza a la función de BSD. En general no es un problema, porque las dos se comportan igual. Sin embargo, si por algún motivo se necesita la función de BSD, se puede escribir:

```c
(isnan) (x)
```

### Función: `int finite (double x)`
### Función: `int finitef (float x)`
### Función: `int finitel (long double x)`

Devuelve un valor distinto de cero si `x` es finito o es un valor "no es un número", y cero en caso contrario.

### Función: `double infnan (int error)`

Esta función existe por compatibilidad con BSD. Su argumento es un código de error, `EDOM` o `ERANGE`. `infnan` devuelve el valor que devolvería una función matemática si asignara ese código a `errno`. Ver la sección "Informe de errores en las funciones matemáticas". También se acepta `-ERANGE` como argumento, y corresponde al valor `-HUGE_VAL`.

En la biblioteca de BSD, en ciertas máquinas, `infnan` produce una señal fatal en todos los casos. La biblioteca de GNU no hace lo mismo, porque eso no se ajusta a la especificación de ISO C.

Nota de portabilidad: las funciones de esta sección son extensiones de BSD.

## Errores en los cálculos de punto flotante

### Excepciones de punto flotante

La norma IEEE 754 define cinco excepciones que pueden ocurrir durante un cálculo. Cada una corresponde a un tipo de error, como el desbordamiento.

Cuando ocurre una excepción (cuando se *produce*, en el lenguaje de la norma), puede pasar una de dos cosas. De forma predeterminada, la excepción solo se anota en la palabra de estado de punto flotante, y el programa continúa como si nada hubiera pasado. La operación produce un valor predeterminado, que depende de la excepción (ver la lista de más abajo). El programa puede consultar la palabra de estado para saber qué excepciones ocurrieron.

La otra posibilidad es habilitar *trampas* para las excepciones. En ese caso, cuando se produce una excepción, el programa recibe la señal `SIGFPE`. La acción predeterminada de esa señal es terminar el programa. Ver la sección "Manejo de señales" para saber cómo cambiar su efecto.

En la biblioteca matemática de System V, se llama a la función `matherr`, definida por el usuario, cuando ocurren ciertas excepciones dentro de las funciones de la biblioteca. Sin embargo, la norma Unix98 desaconseja esta interfaz. La admitimos por compatibilidad histórica, pero recomendamos no usarla en programas nuevos.

Las excepciones definidas en IEEE 754 son:

**Operación no válida (*Invalid Operation*)**

Se produce si los operandos no son válidos para la operación que se quiere realizar. Algunos ejemplos (ver IEEE 754, sección 7):

1. Suma o resta: ∞ - ∞. (Pero ∞ + ∞ = ∞.)
2. Multiplicación: 0 · ∞.
3. División: 0/0 o ∞/∞.
4. Resto: x REM y, donde y es cero o x es infinito.
5. Raíz cuadrada, si el operando es menor que cero. En general, cualquier función matemática evaluada fuera de su dominio produce esta excepción.
6. Conversión de un número de punto flotante a entero o a cadena decimal, cuando el número no se puede representar en el formato de destino (por desbordamiento, infinito o NaN).
7. Conversión de una cadena de entrada que no se puede reconocer.
8. Comparación mediante predicados con < o >, cuando alguno de los operandos es NaN. Se puede evitar esta excepción con las funciones de comparación no ordenada; ver la sección "Funciones de comparación de punto flotante".

Si la excepción no tiene una trampa, el resultado de la operación es NaN.

**División por cero (*Division by Zero*)**

Se produce cuando un número finito distinto de cero se divide por cero. Si no hay trampa, el resultado es +∞ o -∞, según los signos de los operandos.

**Desbordamiento (*Overflow*)**

Se produce cuando el resultado no se puede representar como un valor finito en el formato de precisión del destino. Si no hay trampa, el resultado depende del signo del resultado intermedio y del modo de redondeo actual (IEEE 754, sección 7.3):

1. El redondeo al más cercano lleva todos los desbordamientos a ∞, con el signo del resultado intermedio.
2. El redondeo hacia 0 lleva todos los desbordamientos al mayor número finito representable, con el signo del resultado intermedio.
3. El redondeo hacia -∞ lleva los desbordamientos positivos al mayor número finito representable y los negativos a -∞.
4. El redondeo hacia ∞ lleva los desbordamientos negativos al número finito representable más negativo y los positivos a ∞.

Cada vez que se produce la excepción de desbordamiento, también se produce la de resultado inexacto.

**Subdesbordamiento (*Underflow*)**

Se produce cuando un resultado intermedio es demasiado pequeño para calcularlo con exactitud, o cuando el resultado de la operación, redondeado a la precisión del destino, es demasiado pequeño para normalizarlo. Si no hay una trampa instalada, el subdesbordamiento se señala (con su bandera) solo cuando se detectan a la vez un valor muy pequeño y una pérdida de exactitud. En ese caso, la operación continúa con un valor pequeño e impreciso, o con cero si la precisión del destino no puede contener el resultado exacto.

**Resultado inexacto (*Inexact*)**

Se señala si un resultado redondeado no es exacto (como al calcular la raíz cuadrada de dos) o si un resultado se desborda y no hay una trampa de desbordamiento.

### Infinito y NaN

Los números de punto flotante de IEEE 754 pueden representar más infinito, menos infinito y NaN ("no es un número"). Estos tres valores surgen de cálculos cuyo resultado no está definido o no se puede representar con exactitud. También se los puede asignar de forma deliberada a una variable de punto flotante, lo que a veces es útil. Algunos ejemplos de cálculos que dan infinito o NaN:

```text
1/0 = ∞
log (0) = -∞
sqrt (-1) = NaN
```

Cuando un cálculo produce alguno de estos valores, también ocurre una excepción; ver la sección "Excepciones de punto flotante".

Las operaciones básicas y las funciones matemáticas aceptan infinito y NaN y producen resultados razonables. Los infinitos se propagan en los cálculos como cabe esperar: por ejemplo, 2 + ∞ = ∞, 4/∞ = 0 y atan(∞) = π/2. NaN, en cambio, contagia a cualquier cálculo en el que participa. Salvo que el cálculo diera el mismo resultado con cualquier valor real en lugar de NaN, el resultado es NaN.

En las comparaciones, más infinito es mayor que todos los valores, excepto él mismo y NaN, y menos infinito es menor que todos los valores, excepto él mismo y NaN. NaN no está ordenado: no es igual, ni mayor, ni menor que nada, *ni siquiera que él mismo*. `x == x` es falso si el valor de `x` es NaN. Esto sirve para comprobar si un valor es NaN, pero la forma recomendada es la función `isnan` (ver la sección "Funciones de clasificación de números de punto flotante"). Además, `<`, `>`, `<=` y `>=` producen una excepción cuando se aplican a NaN.

`math.h` define macros que permiten asignar explícitamente infinito o NaN a una variable.

### Macro: `float INFINITY`

Expresión que representa más infinito. Es igual al valor que producen operaciones matemáticas como `1.0 / 0.0`. `-INFINITY` representa menos infinito.

Se puede comprobar si un valor de punto flotante es infinito comparándolo con esta macro. Sin embargo, no se recomienda: conviene usar la macro `isfinite`. Ver la sección "Funciones de clasificación de números de punto flotante".

Esta macro se introdujo en la norma ISO C99.

### Macro: `float NAN`

Expresión que representa un valor "no es un número". Es una extensión de GNU, disponible solo en las máquinas que admiten ese valor, es decir, en todas las que admiten el punto flotante de IEEE.

Se puede usar `#ifdef NAN` para comprobar si la máquina admite NaN. (Por supuesto, hay que hacer visibles las extensiones de GNU, por ejemplo definiendo `_GNU_SOURCE`, y después incluir `math.h`.)

IEEE 754 también permite otro valor poco común: el cero negativo. Se obtiene al dividir un número positivo por menos infinito, o cuando un resultado negativo es menor que los límites de la representación. El cero negativo se comporta igual que el cero en todos los cálculos, salvo que se compruebe explícitamente el bit de signo con `signbit` o `copysign`.

### Consulta de la palabra de estado de la FPU

ISO C99 define funciones para consultar y manipular la palabra de estado de punto flotante. Permiten verificar las excepciones sin trampa cuando resulte conveniente, en lugar de preocuparse por ellas en medio de un cálculo.

Estas constantes representan las distintas excepciones de IEEE 754. No todas las FPU informan todas las excepciones. Cada constante está definida solo si la FPU para la que se compila admite esa excepción, así que se puede comprobar con `#ifdef`. Están definidas en `fenv.h`.

- `FE_INEXACT`: excepción de resultado inexacto.
- `FE_DIVBYZERO`: excepción de división por cero.
- `FE_UNDERFLOW`: excepción de subdesbordamiento.
- `FE_OVERFLOW`: excepción de desbordamiento.
- `FE_INVALID`: excepción de operación no válida.

La macro `FE_ALL_EXCEPT` es el OR bit a bit de todas las macros de excepción que admite la implementación de punto flotante.

Las siguientes funciones permiten borrar las banderas de excepción, comprobar si hubo excepciones, y guardar y restaurar el conjunto de excepciones señaladas.

### Función: `int feclearexcept (int excepts)`

Borra todas las banderas de excepción admitidas que indica `excepts`.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

### Función: `int feraiseexcept (int excepts)`

Produce las excepciones admitidas que indica `excepts`. Si hay más de un bit de excepción activado, el orden en que se producen no está definido, salvo que el desbordamiento (`FE_OVERFLOW`) o el subdesbordamiento (`FE_UNDERFLOW`) se producen antes que el resultado inexacto (`FE_INEXACT`). Que el desbordamiento o el subdesbordamiento también produzcan la excepción de resultado inexacto depende de la implementación.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

### Función: `int fetestexcept (int excepts)`

Comprueba si las banderas de excepción que indica el parámetro `excepts` están activadas. Si alguna lo está, devuelve un valor distinto de cero que especifica cuáles. Si no, el resultado es cero.

Para entender estas funciones, se puede imaginar que la palabra de estado es una variable entera llamada `status`. Entonces, `feclearexcept` equivale a `status &= ~excepts`, y `fetestexcept` equivale a `(status & excepts)`. Por supuesto, la implementación real puede ser muy distinta.

Las banderas de excepción solo se borran cuando el programa lo pide explícitamente con `feclearexcept`. Si se quieren verificar las excepciones de un conjunto de cálculos, primero hay que borrar todas las banderas. Este es un ejemplo sencillo de cómo usar `fetestexcept`:

```c
{
  double f;
  int raised;
  feclearexcept (FE_ALL_EXCEPT);
  f = compute ();
  raised = fetestexcept (FE_OVERFLOW | FE_INVALID);
  if (raised & FE_OVERFLOW) { /* ... */ }
  if (raised & FE_INVALID) { /* ... */ }
  /* ... */
}
```

No se pueden activar bits de la palabra de estado de forma explícita. Sí se puede guardar la palabra completa y restaurarla más tarde, con las siguientes funciones:

### Función: `int fegetexceptflag (fexcept_t *flagp, int excepts)`

Guarda en la variable a la que apunta `flagp` un valor, definido por la implementación, que representa el estado actual de las banderas de excepción que indica `excepts`.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

### Función: `int fesetexceptflag (const fexcept_t *flagp, int excepts)`

Restaura las banderas de las excepciones que indica `excepts` con los valores guardados en la variable a la que apunta `flagp`.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

Hay que tener en cuenta que el valor guardado en `fexcept_t` no se parece a la máscara de bits que devuelve `fetestexcept`. El tipo puede no ser siquiera un entero. No se debe intentar modificar una variable `fexcept_t`.

### Informe de errores en las funciones matemáticas

Muchas funciones matemáticas están definidas solo en un subconjunto de los números reales o complejos. Aunque estén definidas matemáticamente, su resultado puede ser mayor o menor que el rango representable por el tipo que devuelven. Estos casos se conocen como *errores de dominio*, *desbordamientos* y *subdesbordamientos*, respectivamente. Cuando ocurre alguno, las funciones matemáticas hacen varias cosas. En este manual, a la respuesta completa la llamamos *señalar* un error de dominio, un desbordamiento o un subdesbordamiento.

Cuando una función matemática tiene un error de dominio, produce la excepción de operación no válida y devuelve NaN. También asigna `EDOM` a `errno`, por compatibilidad con sistemas antiguos que no admiten el manejo de excepciones de IEEE 754. Del mismo modo, cuando hay un desbordamiento, las funciones matemáticas producen la excepción de desbordamiento y devuelven ∞ o -∞, según corresponda. También asignan `ERANGE` a `errno`. Cuando hay un subdesbordamiento, se produce la excepción correspondiente y se devuelve cero (con el signo adecuado). Es posible que se asigne `ERANGE` a `errno`, pero no está garantizado.

Algunas funciones matemáticas dan, por definición, un valor complejo en partes de su dominio. El ejemplo más conocido es la raíz cuadrada de un número negativo. Las funciones matemáticas complejas, como `csqrt`, devuelven en ese caso el valor complejo correspondiente. Las funciones de valores reales, como `sqrt`, señalan un error de dominio.

Cierto hardware antiguo no admite infinitos. En él, los desbordamientos devuelven un número muy grande determinado (por lo general, el mayor representable). `math.h` define macros que se pueden usar para comprobar si hubo desbordamiento tanto en hardware antiguo como nuevo.

### Macro: `double HUGE_VAL`
### Macro: `float HUGE_VALF`
### Macro: `long double HUGE_VALL`

Expresión que representa un número muy grande determinado. En las máquinas que usan el formato IEEE 754, `HUGE_VAL` es infinito. En otras máquinas, suele ser el mayor número positivo representable.

Las funciones matemáticas devuelven la versión de `HUGE_VAL` o `-HUGE_VAL` del tipo adecuado cuando el resultado es demasiado grande para representarlo.

## Modos de redondeo

Los cálculos de punto flotante se realizan internamente con precisión adicional y después se redondean para que quepan en el tipo de destino. Eso asegura que los resultados sean tan precisos como los datos de entrada. IEEE 754 define cuatro modos de redondeo posibles:

- **Redondeo al más cercano.** Es el modo predeterminado. Se debe usar salvo que haya una necesidad específica de otro. Los resultados se redondean al valor representable más cercano. Si el resultado está justo en el medio entre dos valores representables, se elige el *par*. Par significa aquí que el bit menos significativo es cero. Este modo evita el sesgo estadístico y garantiza la estabilidad numérica: los errores de redondeo en un cálculo largo se mantienen por debajo de la mitad de `FLT_EPSILON`.
- **Redondeo hacia más infinito.** Todos los resultados se redondean al menor valor representable que sea mayor que el resultado.
- **Redondeo hacia menos infinito.** Todos los resultados se redondean al mayor valor representable que sea menor que el resultado.
- **Redondeo hacia cero.** Todos los resultados se redondean al mayor valor representable cuya magnitud sea menor que la del resultado. Es decir, si el resultado es negativo, se redondea hacia arriba; si es positivo, hacia abajo.

`fenv.h` define constantes para referirse a los distintos modos de redondeo. Cada una está definida solo si la FPU admite el modo correspondiente.

- `FE_TONEAREST`: redondeo al más cercano.
- `FE_UPWARD`: redondeo hacia +∞.
- `FE_DOWNWARD`: redondeo hacia -∞.
- `FE_TOWARDZERO`: redondeo hacia cero.

El subdesbordamiento es un caso especial. Normalmente, los números de punto flotante de IEEE 754 siempre están normalizados (ver la sección "Conceptos de la representación en punto flotante"). Los números menores que 2^r (donde r es el exponente mínimo, `FLT_MIN_RADIX-1` para `float`) no se pueden representar como números normalizados. Redondearlos todos a cero o a 2^r haría fallar algunos algoritmos en 0. Por eso, se dejan en forma desnormalizada. Eso produce una pérdida de precisión, porque se usan algunos bits de la mantisa para indicar el punto decimal.

Si un resultado es demasiado pequeño para representarlo como número desnormalizado, se redondea a cero. Sin embargo, se conserva el signo: si el cálculo era negativo, el resultado es *cero negativo*. El cero negativo también puede ser el resultado de algunas operaciones con infinito, como 4/-∞. Se comporta igual que el cero, salvo cuando se usan las funciones `copysign` o `signbit` para comprobar directamente el bit de signo.

En todo momento está seleccionado uno de los cuatro modos de redondeo. Se puede averiguar cuál con esta función:

### Función: `int fegetround (void)`

Devuelve el modo de redondeo seleccionado, representado por uno de los valores de las macros definidas.

Para cambiar el modo de redondeo, se usa esta función:

### Función: `int fesetround (int round)`

Cambia el modo de redondeo seleccionado a `round`. Si `round` no corresponde a uno de los modos admitidos, no se cambia nada. `fesetround` devuelve cero si cambió el modo, y un valor distinto de cero si el modo no se admite.

Conviene evitar cambiar el modo de redondeo si es posible. Puede ser una operación costosa. Además, cierto hardware exige compilar el programa de otra manera para que funcione, y el código resultante puede ser más lento. Para más detalles, consultar la documentación del compilador.

## Funciones de control de punto flotante

Las implementaciones de punto flotante de IEEE 754 permiten decidir, para cada excepción, si se activa una trampa, mediante bits de la *palabra de control*. En C, las trampas hacen que el programa reciba la señal `SIGFPE`; ver la sección "Manejo de señales".

Nota: IEEE 754 dice que los manejadores de trampas reciben los detalles de la situación excepcional y pueden definir el resultado. Las señales de C no tienen ningún mecanismo para pasar esa información. Por eso, activar trampas para las excepciones en C no es muy útil.

A veces hay que guardar el estado de la unidad de punto flotante mientras se realiza un cálculo. La biblioteca tiene funciones que guardan y restauran las banderas de excepción, el conjunto de excepciones que generan trampas y el modo de redondeo. Esta información se conoce como *entorno de punto flotante*.

Las funciones que guardan y restauran el entorno usan una variable de tipo `fenv_t` para almacenar la información. Este tipo está definido en `fenv.h`. Su tamaño y su contenido dependen de la implementación. No se debe intentar manipular directamente una variable de este tipo.

Para guardar el estado de la FPU, se usa una de estas funciones:

### Función: `int fegetenv (fenv_t *envp)`

Guarda el entorno de punto flotante en la variable a la que apunta `envp`.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

### Función: `int feholdexcept (fenv_t *envp)`

Guarda el entorno de punto flotante actual en el objeto al que apunta `envp`. Después borra todas las banderas de excepción y configura la FPU para que ninguna excepción active una trampa. No todas las FPU lo permiten: si `feholdexcept` no puede activar ese modo, devuelve un valor distinto de cero. Si tiene éxito, devuelve cero.

Las funciones que restauran el entorno de punto flotante aceptan estos tipos de argumentos:

- Punteros a objetos `fenv_t`, inicializados antes con una llamada a `fegetenv` o a `feholdexcept`.
- La macro especial `FE_DFL_ENV`, que representa el entorno de punto flotante disponible al comenzar el programa.
- Macros definidas por la implementación, con nombres que comienzan con `FE_` y de tipo `fenv_t *`. Si es posible, la biblioteca C de GNU define la macro `FE_NOMASK_ENV`, que representa un entorno en el que cada excepción activa una trampa. Se puede comprobar si existe con `#ifdef`. Solo está definida si `_GNU_SOURCE` lo está. Algunas plataformas pueden definir otros entornos.

Para establecer el entorno de punto flotante, se puede usar cualquiera de estas funciones:

### Función: `int fesetenv (const fenv_t *envp)`

Establece el entorno de punto flotante que describe `envp`.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

### Función: `int feupdateenv (const fenv_t *envp)`

Igual que `fesetenv`, establece el entorno de punto flotante que describe `envp`. Pero, si había excepciones señaladas en la palabra de estado antes de llamar a `feupdateenv`, siguen señaladas después. En otras palabras, después de la llamada, la palabra de estado es el OR bit a bit de la palabra anterior y la guardada en `envp`.

La función devuelve cero si la operación tuvo éxito y un valor distinto de cero en caso contrario.

Para controlar si cada excepción activa una trampa cuando se produce, se pueden usar las siguientes funciones.

Nota de portabilidad: todas estas funciones son extensiones de GNU.

### Función: `int feenableexcept (int excepts)`

Habilita las trampas de cada una de las excepciones que indica el parámetro `excepts`. Las excepciones se describen en la sección "Consulta de la palabra de estado de la FPU". Solo se habilitan las excepciones indicadas; el estado de las demás no cambia.

La función devuelve las excepciones que estaban habilitadas antes si la operación tuvo éxito, y -1 en caso contrario.

### Función: `int fedisableexcept (int excepts)`

Deshabilita las trampas de cada una de las excepciones que indica el parámetro `excepts`. Las excepciones se describen en la sección "Consulta de la palabra de estado de la FPU". Solo se deshabilitan las excepciones indicadas; el estado de las demás no cambia.

La función devuelve las excepciones que estaban habilitadas antes si la operación tuvo éxito, y -1 en caso contrario.

### Función: `int fegetexcept (int excepts)`

Devuelve una máscara de bits con todas las excepciones habilitadas. Devuelve -1 si falla.

## Funciones aritméticas

La biblioteca de C tiene funciones para realizar operaciones básicas con números de punto flotante. Entre ellas están el valor absoluto, el máximo y el mínimo, la normalización, la manipulación de bits, el redondeo y algunas otras.

### Valor absoluto

Estas funciones obtienen el *valor absoluto* (o *magnitud*) de un número. El valor absoluto de un número real x es x si x es positivo, y -x si x es negativo. Para un número complejo z, cuya parte real es x y cuya parte imaginaria es y, el valor absoluto es `sqrt (x*x + y*y)`.

Los prototipos de `abs`, `labs` y `llabs` están en `stdlib.h`; `imaxabs` se declara en `inttypes.h`; `fabs`, `fabsf` y `fabsl`, en `math.h`; `cabs`, `cabsf` y `cabsl`, en `complex.h`.

### Función: `int abs (int number)`
### Función: `long int labs (long int number)`
### Función: `long long int llabs (long long int number)`
### Función: `intmax_t imaxabs (intmax_t number)`

Devuelven el valor absoluto de `number`.

La mayoría de las computadoras representa los enteros en complemento a dos, donde no se puede representar el valor absoluto de `INT_MIN` (el menor `int` posible). Por eso, `abs (INT_MIN)` no está definido.

`llabs` e `imaxabs` son nuevas en ISO C99.

Ver la sección "Enteros" para una descripción del tipo `intmax_t`.

### Función: `double fabs (double number)`
### Función: `float fabsf (float number)`
### Función: `long double fabsl (long double number)`

Devuelve el valor absoluto del número de punto flotante `number`.

### Función: `double cabs (complex double z)`
### Función: `float cabsf (complex float z)`
### Función: `long double cabsl (complex long double z)`

Devuelven el valor absoluto del número complejo `z` (ver la sección "Números complejos"). El valor absoluto de un número complejo es:

```c
sqrt (creal (z) * creal (z) + cimag (z) * cimag (z))
```

Siempre se debe usar esta función en lugar de la fórmula directa, porque toma precauciones especiales para no perder precisión. También puede aprovechar el soporte del hardware para esta operación. Ver `hypot` en la sección "Potencias y logaritmos".

### Funciones de normalización

Las funciones de esta sección permiten, sobre todo, realizar con eficiencia ciertas manipulaciones de bajo nivel sobre números de punto flotante representados internamente en base binaria; ver la sección "Conceptos de la representación en punto flotante". Deben tener un comportamiento equivalente aunque la representación no use base 2, pero en esos casos es poco probable que sean muy eficientes.

Todas se declaran en `math.h`.

### Función: `double frexp (double value, int *exponent)`
### Función: `float frexpf (float value, int *exponent)`
### Función: `long double frexpl (long double value, int *exponent)`

Separan el número `value` en una fracción normalizada y un exponente.

Si el argumento `value` no es cero, el valor devuelto es `value` por una potencia de dos, y siempre está en el rango de 1/2 (incluido) a 1 (excluido). El exponente correspondiente se guarda en `*exponent`; el valor devuelto multiplicado por 2 elevado a ese exponente es igual al número original.

Por ejemplo, `frexp (12.8, &exponent)` devuelve `0.8` y guarda `4` en `exponent`.

Si `value` es cero, el valor devuelto es cero y se guarda cero en `*exponent`.

### Función: `double ldexp (double value, int exponent)`
### Función: `float ldexpf (float value, int exponent)`
### Función: `long double ldexpl (long double value, int exponent)`

Devuelven el resultado de multiplicar el número de punto flotante `value` por 2 elevado a `exponent`. (Sirve para volver a armar números separados con `frexp`.)

Por ejemplo, `ldexp (0.8, 4)` devuelve `12.8`.

Las siguientes funciones, que provienen de BSD, son equivalentes a `ldexp` y `frexp`.

### Función: `double logb (double x)`
### Función: `float logbf (float x)`
### Función: `long double logbl (long double x)`

Devuelven la parte entera del logaritmo en base 2 de `x`, un valor entero representado en el tipo `double`. Es la mayor potencia entera de 2 contenida en `x`. Se ignora el signo de `x`. Por ejemplo, `logb (3.5)` es `1.0` y `logb (4.0)` es `2.0`.

Cuando `x` se divide por 2 elevado a esa potencia, el cociente está entre 1 (incluido) y 2 (excluido).

Si `x` es cero, el valor devuelto es menos infinito si la máquina admite infinitos, y un número muy pequeño si no los admite. Si `x` es infinito, el valor devuelto es infinito.

Para `x` finito, el valor que devuelve `logb` es uno menos que el que `frexp` guardaría en `*exponent`.

### Función: `double scalb (double value, int exponent)`
### Función: `float scalbf (float value, int exponent)`
### Función: `long double scalbl (long double value, int exponent)`

`scalb` es el nombre de BSD para `ldexp`.

### Función: `long long int scalbn (double x, int n)`
### Función: `long long int scalbnf (float x, int n)`
### Función: `long long int scalbnl (long double x, int n)`

`scalbn` es idéntica a `scalb`, salvo que el exponente `n` es un `int` en lugar de un número de punto flotante.

### Función: `long long int scalbln (double x, long int n)`
### Función: `long long int scalblnf (float x, long int n)`
### Función: `long long int scalblnl (long double x, long int n)`

`scalbln` es idéntica a `scalb`, salvo que el exponente `n` es un `long int` en lugar de un número de punto flotante.

### Función: `long long int significand (double x)`
### Función: `long long int significandf (float x)`
### Función: `long long int significandl (long double x)`

`significand` devuelve la mantisa de `x` escalada al rango [1, 2). Equivale a `scalb (x, (double) -ilogb (x))`.

Esta función existe sobre todo para usarla en ciertas pruebas estandarizadas de conformidad con IEEE 754.

### Funciones de redondeo

Las funciones de esta sección realizan operaciones como el redondeo y el truncamiento de valores de punto flotante. Algunas convierten números de punto flotante en valores enteros. Todas se declaran en `math.h`.

También se puede convertir un número de punto flotante en entero con una simple conversión explícita a `int`. Eso descarta la parte fraccionaria, es decir, redondea hacia cero. Pero solo funciona si el resultado se puede representar como `int`, lo que es imposible con números muy grandes. Para evitar ese problema, las funciones de esta sección devuelven el resultado como `double`.

### Función: `double ceil (double x)`
### Función: `float ceilf (float x)`
### Función: `long double ceill (long double x)`

Redondean `x` hacia arriba, al entero más cercano, y devuelven ese valor como `double`. Así, `ceil (1.5)` es `2.0`.

### Función: `double floor (double x)`
### Función: `float floorf (float x)`
### Función: `long double floorl (long double x)`

Redondean `x` hacia abajo, al entero más cercano, y devuelven ese valor como `double`. Así, `floor (1.5)` es `1.0` y `floor (-1.5)` es `-2.0`.

### Función: `double trunc (double x)`
### Función: `float truncf (float x)`
### Función: `long double truncl (long double x)`

Redondean `x` hacia cero, al entero más cercano (devuelto en formato de punto flotante). Así, `trunc (1.5)` es `1.0` y `trunc (-1.5)` es `-1.0`.

### Función: `double rint (double x)`
### Función: `float rintf (float x)`
### Función: `long double rintl (long double x)`

Redondean `x` a un valor entero según el modo de redondeo actual. Ver la sección "Parámetros de punto flotante" para más información sobre los distintos modos. El modo predeterminado es redondear al entero más cercano; algunas máquinas admiten otros, pero siempre se usa el más cercano salvo que se elija otro explícitamente.

Si `x` no era un entero, estas funciones producen la excepción de resultado inexacto.

### Función: `double nearbyint (double x)`
### Función: `float nearbyintf (float x)`
### Función: `long double nearbyintl (long double x)`

Devuelven el mismo valor que las funciones `rint`, pero no producen la excepción de resultado inexacto si `x` no es un entero.

### Función: `double round (double x)`
### Función: `float roundf (float x)`
### Función: `long double roundl (long double x)`

Son similares a `rint`, pero en los casos intermedios redondean alejándose de cero, en lugar de ir al entero par más cercano.

### Función: `long int lrint (double x)`
### Función: `long int lrintf (float x)`
### Función: `long int lrintl (long double x)`

Son iguales a `rint`, pero devuelven un `long int` en lugar de un número de punto flotante.

### Función: `long long int llrint (double x)`
### Función: `long long int llrintf (float x)`
### Función: `long long int llrintl (long double x)`

Son iguales a `rint`, pero devuelven un `long long int` en lugar de un número de punto flotante.

### Función: `long int lround (double x)`
### Función: `long int lroundf (float x)`
### Función: `long int lroundl (long double x)`

Son iguales a `round`, pero devuelven un `long int` en lugar de un número de punto flotante.

### Función: `long long int llround (double x)`
### Función: `long long int llroundf (float x)`
### Función: `long long int llroundl (long double x)`

Son iguales a `round`, pero devuelven un `long long int` en lugar de un número de punto flotante.

### Función: `double modf (double value, double *integer-part)`
### Función: `float modff (float value, float *integer-part)`
### Función: `long double modfl (long double value, long double *integer-part)`

Separan el argumento `value` en una parte entera y una parte fraccionaria (entre -1 y 1, excluidos). Su suma es igual a `value`. Cada parte tiene el mismo signo que `value`, y la parte entera siempre se redondea hacia cero.

`modf` guarda la parte entera en `*integer-part` y devuelve la parte fraccionaria. Por ejemplo, `modf (2.5, &intpart)` devuelve `0.5` y guarda `2.0` en `intpart`.

### Funciones de resto

Las funciones de esta sección calculan el resto de la división de dos números de punto flotante. Cada una es un poco distinta; hay que elegir la que convenga para el problema.

### Función: `double fmod (double numerator, double denominator)`
### Función: `float fmodf (float numerator, float denominator)`
### Función: `long double fmodl (long double numerator, long double denominator)`

Calculan el resto de dividir `numerator` por `denominator`. En concreto, el valor devuelto es `numerator - n * denominator`, donde `n` es el cociente de `numerator` dividido por `denominator`, redondeado hacia cero a un entero. Así, `fmod (6.5, 2.3)` devuelve `1.9`, que es `6.5` menos `4.6`.

El resultado tiene el mismo signo que `numerator`, y su magnitud es menor que la de `denominator`.

Si `denominator` es cero, `fmod` señala un error de dominio.

### Función: `double drem (double numerator, double denominator)`
### Función: `float dremf (float numerator, float denominator)`
### Función: `long double dreml (long double numerator, long double denominator)`

Son como `fmod`, salvo que redondean el cociente interno `n` al entero más cercano, en lugar de hacia cero. Por ejemplo, `drem (6.5, 2.3)` devuelve `-0.4`, que es `6.5` menos `6.9`.

El valor absoluto del resultado es menor o igual que la mitad del valor absoluto de `denominator`. La diferencia entre `fmod (numerator, denominator)` y `drem (numerator, denominator)` siempre es `denominator`, menos `denominator` o cero.

Si `denominator` es cero, `drem` señala un error de dominio.

### Función: `double remainder (double numerator, double denominator)`
### Función: `float remainderf (float numerator, float denominator)`
### Función: `long double remainderl (long double numerator, long double denominator)`

Es otro nombre de `drem`.

### Activación y modificación de bits de valores de punto flotante

Hay operaciones demasiado complicadas o costosas para hacerlas a mano con números de punto flotante. ISO C99 define funciones para realizarlas; la mayoría consiste en cambiar bits individuales.

### Función: `double copysign (double x, double y)`
### Función: `float copysignf (float x, float y)`
### Función: `long double copysignl (long double x, long double y)`

Devuelven `x`, pero con el signo de `y`. Funcionan incluso si `x` o `y` son NaN o cero. Ambos pueden tener signo (aunque no todas las implementaciones lo admiten), y esta es una de las pocas operaciones que permiten notar la diferencia.

`copysign` nunca produce una excepción.

Esta función está definida en IEC 559 (y en el apéndice de funciones recomendadas de IEEE 754/IEEE 854).

### Función: `int signbit (float-type x)`

`signbit` es una macro genérica que funciona con todos los tipos de punto flotante. Devuelve un valor distinto de cero si el bit de signo de `x` está activado.

No es lo mismo que `x < 0.0`, porque el punto flotante de IEEE 754 permite que el cero tenga signo. La comparación `-0.0 < 0.0` es falsa, pero `signbit (-0.0)` devuelve un valor distinto de cero.

### Función: `double nextafter (double x, double y)`
### Función: `float nextafterf (float x, float y)`
### Función: `long double nextafterl (long double x, long double y)`

`nextafter` devuelve el siguiente valor representable a partir de `x` en dirección a `y`. El tamaño del paso entre `x` y el resultado depende del tipo del resultado. Si `x` = `y`, la función devuelve `y`. Si alguno de los valores es NaN, devuelve NaN. En los demás casos, se suma o se resta, según la dirección, el valor del bit menos significativo de la mantisa. `nextafter` señala desbordamiento o subdesbordamiento si el resultado sale del rango de los números normalizados.

Esta función está definida en IEC 559 (y en el apéndice de funciones recomendadas de IEEE 754/IEEE 854).

### Función: `double nexttoward (double x, long double y)`
### Función: `float nexttowardf (float x, long double y)`
### Función: `long double nexttowardl (long double x, long double y)`

Son idénticas a las versiones correspondientes de `nextafter`, salvo que su segundo argumento es un `long double`.

### Función: `double nan (const char *tagp)`
### Función: `float nanf (const char *tagp)`
### Función: `long double nanl (const char *tagp)`

`nan` devuelve una representación de NaN, siempre que la plataforma de destino lo admita. `nan ("n-char-sequence")` equivale a `strtod ("NAN(n-char-sequence)")`.

El argumento `tagp` se usa de una manera no especificada. En los sistemas IEEE 754 hay muchas representaciones de NaN, y `tagp` elige una. En otros sistemas puede no hacer nada.

### Funciones de comparación de punto flotante

Los operadores de comparación estándar de C provocan excepciones cuando alguno de los operandos es NaN. Por ejemplo,

```c
int v = a < 1.0;
```

produce una excepción si `a` es NaN. (No ocurre con `==` y `!=`, que simplemente devuelven falso y verdadero, respectivamente, cuando se examina NaN.) A menudo esa excepción no es deseable. Por eso, ISO C99 define funciones de comparación que no producen excepciones con NaN. Todas se implementan como macros, así que sus argumentos pueden ser de cualquier tipo de punto flotante. Se garantiza que las macros evalúan sus argumentos una sola vez.

### Macro: `int isgreater (real-floating x, real-floating y)`

Determina si el argumento `x` es mayor que `y`. Equivale a `(x) > (y)`, pero no se produce ninguna excepción si `x` o `y` son NaN.

### Macro: `int isgreaterequal (real-floating x, real-floating y)`

Determina si el argumento `x` es mayor o igual que `y`. Equivale a `(x) >= (y)`, pero no se produce ninguna excepción si `x` o `y` son NaN.

### Macro: `int isless (real-floating x, real-floating y)`

Determina si el argumento `x` es menor que `y`. Equivale a `(x) < (y)`, pero no se produce ninguna excepción si `x` o `y` son NaN.

### Macro: `int islessequal (real-floating x, real-floating y)`

Determina si el argumento `x` es menor o igual que `y`. Equivale a `(x) <= (y)`, pero no se produce ninguna excepción si `x` o `y` son NaN.

### Macro: `int islessgreater (real-floating x, real-floating y)`

Determina si el argumento `x` es menor o mayor que `y`. Equivale a `(x) < (y) || (x) > (y)` (aunque evalúa `x` e `y` una sola vez), pero no se produce ninguna excepción si `x` o `y` son NaN.

Esta macro no equivale a `x != y`, porque esa expresión es verdadera si `x` o `y` son NaN.

### Macro: `int isunordered (real-floating x, real-floating y)`

Determina si sus argumentos no están ordenados. En otras palabras, es verdadera si `x` o `y` son NaN, y falsa en caso contrario.

No todas las máquinas tienen soporte de hardware para estas operaciones. En las que no lo tienen, las macros pueden ser muy lentas. Por eso, no conviene usarlas cuando NaN no es un problema.

Nota: no existen las macros `isequal` ni `isunequal`. No hacen falta, porque los operadores `==` y `!=` no producen una excepción si uno o ambos operandos son NaN.

### Otras funciones aritméticas de punto flotante

Las funciones de esta sección realizan operaciones variadas pero frecuentes, que son incómodas de expresar con los operadores de C. En algunos procesadores pueden usar instrucciones especiales de la máquina y ser más rápidas que el código C equivalente.

### Función: `double fmin (double x, double y)`
### Función: `float fminf (float x, float y)`
### Función: `long double fminl (long double x, long double y)`

`fmin` devuelve el menor de los valores `x` e `y`. Es similar a la expresión

```c
((x) < (y) ? (x) : (y))
```

salvo que `x` e `y` se evalúan una sola vez.

Si un argumento es NaN, se devuelve el otro. Si ambos son NaN, se devuelve NaN.

### Función: `double fmax (double x, double y)`
### Función: `float fmaxf (float x, float y)`
### Función: `long double fmaxl (long double x, long double y)`

`fmax` devuelve el mayor de los valores `x` e `y`.

Si un argumento es NaN, se devuelve el otro. Si ambos son NaN, se devuelve NaN.

### Función: `double fdim (double x, double y)`
### Función: `float fdimf (float x, float y)`
### Función: `long double fdiml (long double x, long double y)`

`fdim` devuelve la diferencia positiva entre `x` e `y`. La diferencia positiva es `x - y` si `x` es mayor que `y`, y 0 en caso contrario.

Si `x`, `y` o ambos son NaN, se devuelve NaN.

### Función: `double fma (double x, double y, double z)`
### Función: `float fmaf (float x, float y, float z)`
### Función: `long double fmal (long double x, long double y, long double z)`

`fma` realiza la multiplicación con suma en punto flotante. Es la operación (x · y) + z, pero el resultado intermedio no se redondea al tipo de destino. A veces eso mejora la precisión de un cálculo.

Se introdujo porque algunos procesadores tienen una instrucción especial para multiplicar y sumar. El compilador de C no la puede usar directamente, porque la expresión `x*y + z` está definida de modo que se redondea el resultado intermedio. `fma` permite elegir que se redondee una sola vez.

En los procesadores que no tienen la multiplicación con suma en el hardware, `fma` puede ser muy lenta, porque debe evitar el redondeo intermedio. `math.h` define los símbolos `FP_FAST_FMA`, `FP_FAST_FMAF` y `FP_FAST_FMAL` cuando la versión correspondiente de `fma` no es más lenta que la expresión `x*y + z`. En la biblioteca C de GNU, eso siempre significa que la operación está implementada en el hardware.

## Números complejos

ISO C99 incorpora los números complejos al lenguaje C, con un nuevo calificador de tipo, `complex`. Es una palabra clave solo si se incluyó `complex.h`. Hay tres tipos complejos, que corresponden a los tres tipos reales: `float complex`, `double complex` y `long double complex`.

Para construir números complejos hace falta indicar la parte imaginaria. No hay una notación estándar para una constante imaginaria de punto flotante. En su lugar, `complex.h` define dos macros que se pueden usar para crear números complejos.

### Macro: `const float complex _Complex_I`

Es una representación del número complejo "0+1i". Al multiplicar un valor real de punto flotante por `_Complex_I`, se obtiene un número complejo puramente imaginario. Se puede usar para construir constantes complejas:

```c
3.0 + 4.0i = 3.0 + 4.0 * _Complex_I
```

El valor de `_Complex_I * _Complex_I` es `-1`, pero su tipo es `complex`.

`_Complex_I` es un nombre bastante largo. `complex.h` también define un nombre más corto para la misma constante.

### Macro: `const float complex I`

Tiene exactamente el mismo valor que `_Complex_I`. En general es preferible. Sin embargo, causa problemas si se quiere usar el identificador `I` para otra cosa. Se puede escribir sin riesgo

```c
#include <complex.h>
#undef I
```

si se necesita `I` para otros fines. (En ese caso, recomendamos definir también otro nombre corto para `_Complex_I`, como `J`.)

## Proyecciones, conjugados y descomposición de números complejos

ISO C99 también define funciones que realizan operaciones básicas con números complejos, como la descomposición y la conjugación. Los prototipos de todas estas funciones están en `complex.h`. Todas tienen tres variantes, una para cada tipo complejo.

### Función: `double creal (complex double z)`
### Función: `float crealf (complex float z)`
### Función: `long double creall (complex long double z)`

Devuelven la parte real del número complejo `z`.

### Función: `double cimag (complex double z)`
### Función: `float cimagf (complex float z)`
### Función: `long double cimagl (complex long double z)`

Devuelven la parte imaginaria del número complejo `z`.

### Función: `complex double conj (complex double z)`
### Función: `complex float conjf (complex float z)`
### Función: `complex long double conjl (complex long double z)`

Devuelven el conjugado del número complejo `z`. El conjugado tiene la misma parte real y la parte imaginaria con el signo cambiado. En otras palabras, `conj(a + bi) = a + -bi`.

### Función: `double carg (complex double z)`
### Función: `float cargf (complex float z)`
### Función: `long double cargl (complex long double z)`

Devuelven el argumento del número complejo `z`. El argumento es el ángulo, en el plano complejo, entre el semieje real positivo y la recta que pasa por cero y por el número. Se mide de la forma habitual y va de 0 a 2π.

`carg` tiene un corte de rama a lo largo del semieje real positivo.

### Función: `complex double cproj (complex double z)`
### Función: `complex float cprojf (complex float z)`
### Función: `complex long double cprojl (complex long double z)`

Devuelven la proyección del valor complejo `z` sobre la esfera de Riemann. Los valores con parte imaginaria infinita se proyectan a más infinito en el eje real, aunque la parte real sea NaN. Si la parte real es infinita, el resultado equivale a:

```c
INFINITY + I * copysign (0.0, cimag (z))
```

## Análisis de números

Esta sección describe funciones para "leer" números enteros y de punto flotante de una cadena. En algunos casos puede ser más cómodo usar `sscanf` o una función relacionada; ver la sección "Entrada con formato". Pero muchas veces el programa es más robusto si se buscan a mano los elementos de la cadena y después se convierten los números uno por uno.

### Análisis de enteros

Las funciones `str` se declaran en `stdlib.h`, y las que comienzan con `wcs`, en `wchar.h`. Puede llamar la atención el uso de `restrict` en los prototipos de esta sección. Parece inútil, pero la norma ISO C lo usa (en las funciones que define), así que también debemos usarlo.

### Función: `long int strtol (const char *restrict string, char **restrict tailptr, int base)`

La función `strtol` ("cadena a long") convierte la parte inicial de `string` en un entero con signo, que devuelve como un valor de tipo `long int`.

Intenta descomponer `string` de la siguiente manera:

- Una secuencia, que puede estar vacía, de caracteres de espacio en blanco. La función `isspace` determina cuáles son (ver la sección "Clasificación de caracteres"). Se descartan.
- Un signo más o menos optativo (`+` o `-`).
- Una secuencia no vacía de dígitos en la base que especifica `base`. Si `base` es cero, se supone base decimal, salvo que la serie de dígitos comience con `0` (indica base octal) o con `0x` o `0X` (indica base hexadecimal); es decir, la misma sintaxis que las constantes enteras de C. En los demás casos, `base` debe estar entre 2 y 36. Si `base` es 16, los dígitos pueden ir precedidos por `0x` o `0X`. Si `base` no tiene un valor permitido, el valor devuelto es `0l` y se asigna `EINVAL` a la variable global `errno`.
- Los caracteres que queden en la cadena. Si `tailptr` no es un puntero nulo, `strtol` guarda en `*tailptr` un puntero a ese resto.

Si la cadena está vacía, contiene solo espacios en blanco o no comienza con la sintaxis esperada para un entero en la base especificada, no se realiza ninguna conversión. En ese caso, `strtol` devuelve cero y el valor guardado en `*tailptr` es el de `string`.

En una configuración regional distinta de la estándar `"C"`, esta función puede reconocer otra sintaxis que depende de la implementación.

Si la cadena tiene la sintaxis válida de un entero, pero el valor no se puede representar por desbordamiento, `strtol` devuelve `LONG_MAX` o `LONG_MIN` (ver la sección "Rango de un tipo entero"), según el signo del valor. También asigna `ERANGE` a `errno` para indicar que hubo desbordamiento.

No se debe verificar si hubo errores mirando el valor que devuelve `strtol`, porque la cadena podría ser una representación válida de `0l`, `LONG_MAX` o `LONG_MIN`. En su lugar, hay que comprobar si `tailptr` apunta a lo que se espera después del número (por ejemplo, `'\0'` si la cadena debe terminar después del número). También hay que poner `errno` en cero antes de la llamada y verificarlo después, por si hubo desbordamiento.

Hay un ejemplo al final de esta sección.

### Función: `long int wcstol (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstol` equivale a `strtol` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Se introdujo en la enmienda 1 de ISO C90.

### Función: `unsigned long int strtoul (const char *restrict string, char **restrict tailptr, int base)`

La función `strtoul` ("cadena a unsigned long") es como `strtol`, salvo que convierte a un valor `unsigned long int`. La sintaxis es la descrita para `strtol`. El valor que devuelve si hay desbordamiento es `ULONG_MAX` (ver la sección "Rango de un tipo entero").

Si `string` representa un número negativo, `strtoul` actúa igual que `strtol`, pero convierte el resultado en un entero sin signo. Eso significa, por ejemplo, que `strtoul` con `"-1"` devuelve `ULONG_MAX`, y con una entrada más negativa que `LONG_MIN` devuelve (`ULONG_MAX` + 1) / 2.

`strtoul` asigna `EINVAL` a `errno` si `base` está fuera de rango, o `ERANGE` si hay desbordamiento.

### Función: `unsigned long int wcstoul (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstoul` equivale a `strtoul` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Se introdujo en la enmienda 1 de ISO C90.

### Función: `long long int strtoll (const char *restrict string, char **restrict tailptr, int base)`

`strtoll` es como `strtol`, salvo que devuelve un valor `long long int` y acepta números de un rango mayor.

Si la cadena tiene la sintaxis válida de un entero, pero el valor no se puede representar por desbordamiento, `strtoll` devuelve `LONG_LONG_MAX` o `LONG_LONG_MIN` (ver la sección "Rango de un tipo entero"), según el signo del valor. También asigna `ERANGE` a `errno` para indicar que hubo desbordamiento.

Se introdujo en ISO C99.

### Función: `long long int wcstoll (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstoll` equivale a `strtoll` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Se introdujo en la enmienda 1 de ISO C90.

### Función: `long long int strtoq (const char *restrict string, char **restrict tailptr, int base)`

`strtoq` ("cadena a palabra cuádruple") es el nombre de BSD para `strtoll`.

### Función: `long long int wcstoq (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstoq` equivale a `strtoq` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Es una extensión de GNU.

### Función: `unsigned long long int strtoull (const char *restrict string, char **restrict tailptr, int base)`

`strtoull` se relaciona con `strtoll` de la misma manera que `strtoul` con `strtol`.

Se introdujo en ISO C99.

### Función: `unsigned long long int wcstoull (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstoull` equivale a `strtoull` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Se introdujo en la enmienda 1 de ISO C90.

### Función: `unsigned long long int strtouq (const char *restrict string, char **restrict tailptr, int base)`

`strtouq` es el nombre de BSD para `strtoull`.

### Función: `unsigned long long int wcstouq (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstouq` equivale a `strtouq` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Es una extensión de GNU.

### Función: `intmax_t strtoimax (const char *restrict string, char **restrict tailptr, int base)`

`strtoimax` es como `strtol`, salvo que devuelve un valor `intmax_t` y acepta números del rango correspondiente.

Si la cadena tiene la sintaxis válida de un entero, pero el valor no se puede representar por desbordamiento, `strtoimax` devuelve `INTMAX_MAX` o `INTMAX_MIN` (ver la sección "Enteros"), según el signo del valor. También asigna `ERANGE` a `errno` para indicar que hubo desbordamiento.

Ver la sección "Enteros" para una descripción del tipo `intmax_t`. La función `strtoimax` se introdujo en ISO C99.

### Función: `intmax_t wcstoimax (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstoimax` equivale a `strtoimax` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Se introdujo en ISO C99.

### Función: `uintmax_t strtoumax (const char *restrict string, char **restrict tailptr, int base)`

`strtoumax` se relaciona con `strtoimax` de la misma manera que `strtoul` con `strtol`.

Ver la sección "Enteros" para una descripción del tipo `intmax_t`. La función `strtoumax` se introdujo en ISO C99.

### Función: `uintmax_t wcstoumax (const wchar_t *restrict string, wchar_t **restrict tailptr, int base)`

`wcstoumax` equivale a `strtoumax` en casi todos los aspectos, pero trabaja con cadenas de caracteres anchos.

Se introdujo en ISO C99.

### Función: `long int atol (const char *string)`

Es similar a `strtol` con `10` como argumento `base`, salvo que no está obligada a detectar errores de desbordamiento. `atol` existe sobre todo por compatibilidad con el código existente; `strtol` es más robusta.

### Función: `int atoi (const char *string)`

Es como `atol`, salvo que devuelve un `int`. `atoi` también se considera obsoleta; conviene usar `strtol`.

### Función: `long long int atoll (const char *string)`

Es similar a `atol`, salvo que devuelve un `long long int`.

Se introdujo en ISO C99. También es obsoleta (aunque se acababa de agregar); conviene usar `strtoll`.

Ninguna de las funciones mencionadas hasta ahora en esta sección maneja las representaciones alternativas de caracteres que describen los datos de la configuración regional. Algunas configuraciones definen un separador de miles y la forma de usarlo, lo que ayuda a leer los números grandes. Para leer esos números hay que usar las funciones `scanf` con la bandera `'`.

La siguiente función analiza una cadena como una secuencia de enteros y devuelve su suma:

```c
int
sum_ints_from_string (char *string)
{
  int sum = 0;
  while (1) {
    char *tail;
    int next;
    /* Saltea a mano los espacios en blanco, para detectar el final.  */
    while (isspace (*string)) string++;
    if (*string == 0)
      break;
    /* Quedan caracteres que no son espacios,  */
    /* así que debería haber otro número.  */
    errno = 0;
    /* Lo analiza.  */
    next = strtol (string, &tail, 0);
    /* Lo suma, si no hubo desbordamiento.  */
    if (errno)
      printf ("Overflow\n");
    else
      sum += next;
    /* Avanza hasta después del número.  */
    string = tail;
  }
  return sum;
}
```

### Análisis de números de punto flotante

Las funciones `str` se declaran en `stdlib.h`, y las que comienzan con `wcs`, en `wchar.h`. Puede llamar la atención el uso de `restrict` en los prototipos de esta sección. Parece inútil, pero la norma ISO C lo usa (en las funciones que define), así que también debemos usarlo.

### Función: `double strtod (const char *restrict string, char **restrict tailptr)`

La función `strtod` ("cadena a double") convierte la parte inicial de `string` en un número de punto flotante, que devuelve como un valor de tipo `double`.

Intenta descomponer `string` de la siguiente manera:

- Una secuencia, que puede estar vacía, de caracteres de espacio en blanco. La función `isspace` determina cuáles son (ver la sección "Clasificación de caracteres"). Se descartan.
- Un signo más o menos optativo (`+` o `-`).
- Un número de punto flotante en formato decimal o hexadecimal. El formato decimal es:
  - Una secuencia no vacía de dígitos, que puede contener un carácter de punto decimal. Normalmente es `.`, pero depende de la configuración regional (ver la sección "Parámetros genéricos de formato numérico").
  - Un exponente optativo, formado por un carácter `e` o `E`, un signo optativo y una secuencia de dígitos.

  El formato hexadecimal es:
  - `0x` o `0X` seguido de una secuencia no vacía de dígitos hexadecimales, que puede contener un carácter de punto decimal. Normalmente es `.`, pero depende de la configuración regional (ver la sección "Parámetros genéricos de formato numérico").
  - Un exponente binario optativo, formado por un carácter `p` o `P`, un signo optativo y una secuencia de dígitos.
- Los caracteres que queden en la cadena. Si `tailptr` no es un puntero nulo, se guarda en `*tailptr` un puntero a ese resto.

Si la cadena está vacía, contiene solo espacios en blanco o no comienza con la sintaxis esperada para un número de punto flotante, no se realiza ninguna conversión. En ese caso, `strtod` devuelve cero y el valor devuelto en `*tailptr` es el de `string`.

En una configuración regional distinta de las estándar `"C"` o `"POSIX"`, esta función puede reconocer otra sintaxis que depende de la configuración.

Si la cadena tiene la sintaxis válida de un número de punto flotante, pero el valor está fuera del rango de un `double`, `strtod` señala desbordamiento o subdesbordamiento, como se describe en la sección "Informe de errores en las funciones matemáticas".

`strtod` reconoce cuatro cadenas de entrada especiales. Las cadenas `"inf"` e `"infinity"` se convierten en ∞, o en el mayor valor representable si el formato de punto flotante no admite infinitos. Se puede anteponer `"+"` o `"-"` para especificar el signo. No se distingue entre mayúsculas y minúsculas al leer estas cadenas.

Las cadenas `"nan"` y `"nan(chars...)"` se convierten en NaN. Tampoco se distingue entre mayúsculas y minúsculas. Si se indican `chars...`, se usan de una manera no especificada para elegir una representación particular de NaN (puede haber varias).

Como cero es un resultado válido y también el valor que se devuelve si hay un error, hay que verificar los errores igual que con `strtol`, examinando `errno` y `tailptr`.

### Función: `float strtof (const char *string, char **tailptr)`
### Función: `long double strtold (const char *string, char **tailptr)`

Son análogas a `strtod`, pero devuelven valores `float` y `long double`, respectivamente. Informan los errores de la misma manera que `strtod`. `strtof` puede ser bastante más rápida que `strtod`, pero tiene menos precisión; a la inversa, `strtold` puede ser mucho más lenta, pero tiene más precisión (en los sistemas donde `long double` es un tipo distinto).

Estas funciones eran extensiones de GNU y son nuevas en ISO C99.

### Función: `double wcstod (const wchar_t *restrict string, wchar_t **restrict tailptr)`
### Función: `float wcstof (const wchar_t *string, wchar_t **tailptr)`
### Función: `long double wcstold (const wchar_t *string, wchar_t **tailptr)`

`wcstod`, `wcstof` y `wcstold` equivalen a `strtod`, `strtof` y `strtold` en casi todos los aspectos, pero trabajan con cadenas de caracteres anchos.

`wcstod` se introdujo en la enmienda 1 de ISO C90. `wcstof` y `wcstold` se introdujeron en ISO C99.

### Función: `double atof (const char *string)`

Es similar a `strtod`, salvo que no está obligada a detectar errores de desbordamiento y subdesbordamiento. `atof` existe sobre todo por compatibilidad con el código existente; `strtod` es más robusta.

La biblioteca C de GNU también tiene versiones `_l` de estas funciones, con un argumento adicional: la configuración regional que se usa en la conversión. Ver la sección "Análisis de enteros".

## Funciones antiguas de System V para convertir números en cadenas

La antigua biblioteca C de System V tenía tres funciones para convertir números en cadenas, con una semántica poco común y difícil de usar. La biblioteca C de GNU también tiene esas funciones y algunas extensiones naturales.

Estas funciones solo están disponibles en glibc y en los sistemas derivados del Unix de AT&T. Por eso, salvo que hagan exactamente lo que se necesita, es mejor usar `sprintf`, que es estándar.

Todas están definidas en `stdlib.h`.

### Función: `char * ecvt (double value, int ndigit, int *decpt, int *neg)`

`ecvt` convierte el número de punto flotante `value` en una cadena con un máximo de `ndigit` dígitos decimales. La cadena devuelta no contiene punto decimal ni signo. El primer dígito no es cero (salvo que `value` sea realmente cero) y el último se redondea al más cercano. A `*decpt` se le asigna el índice, dentro de la cadena, del primer dígito después del punto decimal. A `*neg` se le asigna un valor distinto de cero si `value` es negativo, y cero en caso contrario.

Si `ndigit` dígitos decimales superan la precisión de un `double`, se reduce a un valor propio del sistema.

La cadena devuelta se guarda en memoria estática, y cada llamada a `ecvt` la sobrescribe.

Si `value` es cero, depende de la implementación que `*decpt` sea `0` o `1`.

Por ejemplo: `ecvt (12.3, 5, &d, &n)` devuelve `"12300"`, y asigna `2` a `d` y `0` a `n`.

### Función: `char * fcvt (double value, int ndigit, int *decpt, int *neg)`

`fcvt` es como `ecvt`, pero `ndigit` especifica la cantidad de dígitos después del punto decimal. Si `ndigit` es menor que cero, `value` se redondea a la posición `ndigit+1` a la izquierda del punto decimal. Por ejemplo, si `ndigit` es `-1`, `value` se redondea a la decena más cercana. Si `ndigit` es negativo y mayor que la cantidad de dígitos a la izquierda del punto decimal de `value`, `value` se redondea a un dígito significativo.

Si `ndigit` dígitos decimales superan la precisión de un `double`, se reduce a un valor propio del sistema.

La cadena devuelta se guarda en memoria estática, y cada llamada a `fcvt` la sobrescribe.

### Función: `char * gcvt (double value, int ndigit, char *buf)`

`gcvt` equivale en su funcionamiento a `sprintf(buf, "%*g", ndigit, value)`. Existe solo por compatibilidad. Devuelve `buf`.

Si `ndigit` dígitos decimales superan la precisión de un `double`, se reduce a un valor propio del sistema.

Como extensiones, la biblioteca C de GNU tiene versiones de estas tres funciones que reciben argumentos `long double`.

### Función: `char * qecvt (long double value, int ndigit, int *decpt, int *neg)`

Equivale a `ecvt`, salvo que su primer parámetro es un `long double` y que `ndigit` está limitado por la precisión de un `long double`.

### Función: `char * qfcvt (long double value, int ndigit, int *decpt, int *neg)`

Equivale a `fcvt`, salvo que su primer parámetro es un `long double` y que `ndigit` está limitado por la precisión de un `long double`.

### Función: `char * qgcvt (long double value, int ndigit, char *buf)`

Equivale a `gcvt`, salvo que su primer parámetro es un `long double` y que `ndigit` está limitado por la precisión de un `long double`.

`ecvt` y `fcvt`, y sus equivalentes para `long double`, devuelven una cadena ubicada en un búfer estático, que la siguiente llamada a la función sobrescribe. La biblioteca C de GNU tiene otro conjunto de funciones ampliadas que escriben la cadena convertida en un búfer que indica el usuario. Llevan el sufijo convencional `_r`.

`gcvt_r` no hace falta, porque `gcvt` ya usa un búfer que indica el usuario.

### Función: `char * ecvt_r (double value, int ndigit, int *decpt, int *neg, char *buf, size_t len)`

Es igual a `ecvt`, salvo que escribe el resultado en el búfer al que apunta `buf`, de longitud `len`.

Es una extensión de GNU.

### Función: `char * fcvt_r (double value, int ndigit, int *decpt, int *neg, char *buf, size_t len)`

Es igual a `fcvt`, salvo que escribe el resultado en el búfer al que apunta `buf`, de longitud `len`.

Es una extensión de GNU.

### Función: `char * qecvt_r (long double value, int ndigit, int *decpt, int *neg, char *buf, size_t len)`

Es igual a `qecvt`, salvo que escribe el resultado en el búfer al que apunta `buf`, de longitud `len`.

Es una extensión de GNU.

### Función: `char * qfcvt_r (long double value, int ndigit, int *decpt, int *neg, char *buf, size_t len)`

Es igual a `qfcvt`, salvo que escribe el resultado en el búfer al que apunta `buf`, de longitud `len`.

Es una extensión de GNU.
