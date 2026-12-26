# Guiones para los videos que faltan

Son 10 videos de 6 proyectos. Cada guion tiene lo que hay que preparar, lo que se muestra y lo que se dice. El texto de la columna **Decir** es una base: adaptalo a tu forma de hablar.

| N.º | Proyecto | Video | Duración | ¿Corregir algo antes? |
| :---: | :--- | :--- | :---: | :---: |
| [1](#video-1-filtros-bmp-presentación) | Filtros BMP (C) | Presentación | 4 min | No |
| [2](#video-2-filtros-bmp-demostración-de-uso) | Filtros BMP (C) | Demostración de uso | 7 min | No |
| [3](#video-3-menú-de-gráficos-instalación-y-demostración) | Menú de gráficos (C) | Instalación y demostración | 7 min | No |
| [4](#video-4-oxímetro-configuración-opción-2-en-inglés) | Oxímetro de pulso | Configuración, opción 2, en inglés | 6 min | No |
| [5](#video-5-dtmf-parte-1-codificador) | DTMF (MATLAB) | Parte 1: codificador | 4 min | No |
| [6](#video-6-dtmf-parte-2-decodificador) | DTMF (MATLAB) | Parte 2: decodificador | 6 min | No |
| [7](#video-7-señales-y-sistemas-parte-a) | Señales y sistemas (MATLAB) | Parte A: fundamentos | 5 min | No |
| [8](#video-8-señales-y-sistemas-parte-b) | Señales y sistemas (MATLAB) | Parte B: señales y convolución | 6 min | No |
| [9](#video-9-señales-y-sistemas-parte-c) | Señales y sistemas (MATLAB) | Parte C: circuitos RL y RLC | 6 min | No |
| [10](#video-10-procesador-de-16-bits) | Procesador de 16 bits (VHDL) | Arquitectura y simulación | 8 min | Solo en una copia |

**Orden sugerido:** empezá por el 5 y el 6 (cortos y sin correcciones), seguí con 8, 9 y 2, después 3 y 7, y dejá para el final el 10, que necesita preparar una copia.

**Actualización (25/12/2026):** en tu canal ya hay videos de tres de estos proyectos, y ahora están enlazados en los README:

- **Video 3, menú de gráficos:** ya hay una lista con 10 videos en español. Solo faltaría si querés una versión en inglés.
- **Video 4, oxímetro, opción 2 en inglés:** ya está publicado. No hace falta grabarlo.
- **Videos 5 y 6, DTMF:** ya hay un video de 36 s en inglés. Los guiones sirven si querés una explicación más completa.

Siguen sin ningún video: filtros BMP (1 y 2), señales y sistemas (7, 8 y 9) y el procesador (10).

---

## Antes de grabar

Los errores del menú de gráficos, de `script_a1.m` y de la conversión a grises ya están corregidos en el repositorio. Actualizá tu copia con `git pull` y volvé a compilar los programas en C.

**Filtros BMP (videos 1 y 2): recompilar en Linux o WSL.** `mainV1.o` y `mainV1.out` todavía son de la versión anterior a la corrección de grises, y no se pudieron volver a generar en Windows. Si no tenés WSL, instalalo con `wsl --install` desde PowerShell como administrador y reiniciá. Después, dentro de `C_BMP_Image_Processing_Filters/Program`:

```bash
gcc -c mainV1.c -o mainV1.o
gcc mainV1.o -o mainV1.out -lm
```

Probá la opción `B` con `lena_color.bmp`: el resultado tiene que ser igual a `BMP_Images/copia_RGB_a_Grayscale.bmp`, que ya está actualizada. Si coincide, subí los dos archivos:

```bash
git add mainV1.o mainV1.out
git commit -m "Rebuild the BMP filters program"
git push
```

**Procesador (video 10).** El proyecto publicado queda tal como lo aprobó el profesor: no lo modifiques. Para que la simulación coincida con `Instruction_test01.pdf`, trabajá sobre una copia y desactivá ahí *Primitives Output Register* en la ROM `pcMem`. Con la opción activada cada instrucción se atrasa un ciclo, y el puerto muestra `1234` donde la tabla dice `AABB`. Los pasos están en el video 10.

---

## Consejos para todos los videos

- Grabá en 1920 x 1080, con la letra del editor en 16 o más.
- Cerrá correo, chats y notificaciones. Revisá que no se vean contraseñas, redes WiFi ni datos personales.
- Probá todo una vez antes de grabar y dejá las ventanas ya abiertas.
- Los tiempos son máximos orientativos: incluyen escribir comandos, esperar resultados y mostrar gráficos. El texto solo lleva entre uno y dos minutos y medio por video, así que editado puede quedar bastante más corto.
- Hacé una pausa de dos segundos al cambiar de tema: facilita la edición.
- Para el README en inglés podés usar el mismo video con subtítulos en inglés.

**Cierre común** (sirve para todos): *"El código completo y la documentación están en mi repositorio de GitHub, University_Projects. El enlace está en la descripción. Gracias por mirar."*

**Descripción para YouTube:**

```text
[Qué hace el proyecto, en una o dos oraciones]
Código: https://github.com/FacundoCostarelli/University_Projects
Proyecto académico, Ingeniería Electrónica, UTN BA.
```

---

## Video 1: Filtros BMP, presentación

**Título:** Procesamiento de imágenes BMP en C | Presentación
**Objetivo:** explicar qué hace el programa y cómo está armado, sin entrar en el uso detallado.

**Preparar:** `Program/mainV1.c` abierto en el editor, y las imágenes `lena_color.bmp`, `lena512.bmp` y `houses.bmp` de `BMP_Images`.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | La carpeta del proyecto en GitHub | "Hola, soy Facundo Costarelli, estudiante de Ingeniería Electrónica en la UTN de Buenos Aires. Este programa procesa imágenes BMP y está escrito en C, sin bibliotecas de imágenes: lee y escribe el archivo byte por byte." |
| 0:25 | Imagen original al lado de una procesada | "Tiene cinco operaciones: copiar, pasar a escala de grises, pasar a blanco y negro, rotar y detectar bordes." |
| 0:50 | La estructura `DatosBMP` en el código | "Un BMP empieza con una cabecera de 54 bytes: tipo de archivo, ancho, alto y bits por píxel. La leo directamente sobre esta estructura." |
| 1:20 | La unión `Paleta_de_colores` y `Lectura_Imagen()` | "Si la imagen tiene 8 bits por píxel o menos, después viene una tabla de colores. En las de 24 bits no existe y siguen los píxeles, tres bytes por cada uno. La memoria se reserva según el tamaño de cada imagen." |
| 1:55 | El `switch` de `main()` | "El programa principal es un menú. Cada letra llama a una función y el resultado se guarda en un archivo nuevo, así la imagen original no se modifica." |
| 2:20 | `Conversion_Grayscale_a_BlancoyNegro()` y `#define UMBRAL 150` | "Para blanco y negro uso un umbral de 150: lo que lo supera pasa a blanco y el resto a negro." |
| 2:45 | Las máscaras de 3x3 en `main()` | "Para los bordes, cada píxel se combina con sus vecinos usando una máscara de tres por tres. Si la zona es pareja el resultado es cero; si hay una línea, se destaca." |
| 3:20 | `open/read/write` y `fopen/fread/fwrite` | "Usé a propósito dos formas de manejar archivos: las llamadas al sistema de Linux y las funciones estándar de C, para practicar ambas." |
| 3:40 | El README | Cierre común. Agregá: "En el próximo video muestro cómo usarlo." |

---

## Video 2: Filtros BMP, demostración de uso

**Título:** Procesamiento de imágenes BMP en C | Demostración
**Objetivo:** compilar el programa y mostrar el resultado de cada opción.

**Preparar:** hace falta Linux o WSL, porque el código usa `stdio_ext.h`. Trabajá en una carpeta aparte, para no llenar el repositorio de imágenes:

```bash
mkdir ~/bmp_demo && cd ~/bmp_demo
cp <repo>/C_BMP_Image_Processing_Filters/Program/mainV1.c .
cp <repo>/C_BMP_Image_Processing_Filters/BMP_Images/{lena_color,lena512,houses}.bmp .
```

**Qué imagen usar en cada opción:**

| Opción | Imagen | Motivo |
| :--- | :--- | :--- |
| A y B | `lena_color.bmp` (24 bits) | La conversión a grises espera 3 bytes por píxel |
| C y D | `lena512.bmp` (8 bits, 512 x 512) | La rotación solo funciona con imágenes cuadradas de 8 bits |
| E | `houses.bmp` (8 bits) | Tiene muchas líneas horizontales y verticales |

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | La terminal y las tres imágenes | "En este video compilo el programa y pruebo las cinco operaciones." |
| 0:20 | `gcc mainV1.c -o procesador_bmp -lm` | "Compilo con gcc. El `-lm` agrega la biblioteca matemática." |
| 0:45 | `./procesador_bmp lena_color.bmp` | "La imagen se pasa como argumento. Lo primero que aparece es la cabecera: 512 por 512, 24 bits por píxel." |
| 1:15 | Opción `A`, Ctrl+D para salir y `cmp lena_color.bmp copia.bmp` | "La opción A copia la imagen. Con `cmp` comparo los archivos byte a byte: si no escribe nada, son idénticos." |
| 1:50 | Volver a entrar, opción `B`, abrir `copia_RGB_a_Grayscale.bmp` | "La opción B pasa a grises. No es un promedio simple: cada color tiene un peso distinto, porque el ojo es más sensible al verde." |
| 2:35 | `./procesador_bmp lena512.bmp`, opción `C`, abrir `copia_Grayscale_a_BlancoyNegro.bmp` | "Ahora uso una imagen de 8 bits. La opción C la deja en blanco y negro puros, con umbral 150." |
| 3:15 | Opción `D`, sentido `1`, abrir `copia_Rotacion.bmp` | "La opción D rota la imagen. El 1 la gira 90 grados a la izquierda." |
| 3:45 | Opción `D`, sentido `2` | "El 2 la gira a la derecha y además queda espejada. Es una característica del algoritmo, que intercambia filas por columnas." |
| 4:10 | Opción `D`, sentido `3` | "El 3 la invierte de arriba hacia abajo." |
| 4:35 | `./procesador_bmp houses.bmp`, opción `E`, máscara `1`, abrir `copia_Deteccion_de_Bordes_lineal.bmp` | "Para los bordes uso una foto con muchas líneas. Con la máscara 1 se destacan las líneas horizontales: tejas y dinteles." |
| 5:15 | Opción `E`, máscara `2` | "Con la 2 se destacan las verticales, como los marcos de las ventanas." |
| 5:45 | Opción `E`, máscaras `3` y `4` | "La 3 y la 4 responden más a las diagonales, una en cada sentido." |
| 6:20 | Todas las imágenes juntas | "Resumen: imágenes de 24 bits para grises, y cuadradas de 8 bits para rotar." Cierre común. |

**Atención:**
- Cada opción pisa el archivo anterior. Abrí o renombrá el resultado antes de repetir `D` o `E`.
- El menú llama "Vertical" a la máscara 1 y "Horizontal" a la 2, pero en la imagen se destacan las líneas al revés. Describí lo que se ve.
- No uses `lena_color.bmp` con `D` ni `E`: la rotación puede cerrar el programa y los bordes salen incompletos.

---

## Video 3: Menú de gráficos, instalación y demostración

**Título:** Graficador de funciones en C y Octave | Instalación y demostración
**Objetivo:** mostrar cómo se instala y graficar una parábola con su tangente y una serie de Maclaurin.

**Preparar:** Linux o WSL con `gcc` y Octave (`sudo apt install gcc octave`). Copiá `GraphicsMenu.c` a una carpeta de trabajo. Practicá los datos: el programa hace muchas preguntas seguidas.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | El README | "Este programa en C calcula los puntos de distintas funciones y genera un archivo que Octave usa para graficarlas. Admite rectas, cuadráticas, polinomios, hipérbolas, módulos, logaritmo, seno, coseno y tangente, con hasta nueve gráficos en una ventana." |
| 0:35 | `gcc GraphicsMenu.c -o GraphicsMenu -lm` | "Necesita Linux o WSL, porque usa una biblioteca propia de Linux. Se compila con gcc y la biblioteca matemática." |
| 1:00 | `./GraphicsMenu`, responder `S`, nombre `parabola` | "Primero pide el nombre del archivo. No hace falta poner la extensión." |
| 1:25 | Opción `C` con los datos de la demostración 1 | "Elijo una cuadrática: equis al cuadrado menos cuatro, entre menos cinco y cinco, con cincuenta puntos." |
| 2:00 | Responder `S` a la tangente y cargar sus datos | "También puede calcular la recta tangente en un punto. Uso equis igual a dos: ahí la derivada vale cuatro." |
| 2:35 | Ctrl+D y `cat parabola.m` | "Con Control D termino. Este es el archivo generado: dos matrices de puntos y los comandos para graficarlas." |
| 3:00 | `octave --persist parabola.m` | "Y este es el gráfico: la parábola y su tangente, que la toca en el punto dos, cero." |
| 3:35 | Ejecutar de nuevo, nombre `senos`, cuatro veces la opción `S` | "Ahora algo más interesante: el seno calculado con su serie de Maclaurin, con distinta cantidad de términos." |
| 4:50 | `octave --persist senos.m` | "Con un término es una recta. Con dos y con cuatro se parece al seno cerca del cero, pero después se aleja. Con ocho, la curva ya coincide casi por completo en todo el rango." |
| 5:50 | La función `SerieMaclaurinSen()` | "Esta es la función: una suma de potencias impares divididas por el factorial, con signo alternado. No uso la función seno de C." |
| 6:30 | El README | Cierre común. |

**Datos de la demostración 1 (parábola):**

| Pregunta | Respuesta |
| :--- | :--- |
| a, b, c | `1`, `0`, `-4` |
| x inicial, x final, puntos | `-5`, `5`, `50` |
| ¿Recta tangente? | `S` |
| Punto a | `2` |
| x inicial, x final, puntos de la tangente | `0`, `4`, `10` |

**Datos de la demostración 2 (senos):** cuatro gráficos con `1`, `2`, `4` y `8` términos. En los cuatro: x inicial `-360`, x final `360`, `100` puntos y tangente `N`. El eje horizontal queda en radianes.

**Atención:**
- La primera `S` tiene que ser mayúscula; con minúscula el programa termina.
- La tangente solo está hecha para la cuadrática. En las demás funciones respondé `N`; si respondés `S`, el archivo queda mal armado.
- Usá un nombre nuevo en cada prueba, porque el archivo anterior no se borra antes de escribir.
- Si mostrás la opción `P` (polinomio), ingresá los coeficientes de mayor a menor grado. Ejemplo: grado `2` y coeficientes `1`, `-3`, `2` para x² − 3x + 2, que se anula en 1 y en 2.

---

## Video 4: Oxímetro, configuración opción 2, en inglés

**Título:** Pulse Oximeter with LPC845 | Project Configuration, Option 2
**Objetivo:** crear el proyecto de MCUXpresso desde cero. La versión en español [ya existe](https://www.youtube.com/watch?v=ol-p68hnu50); este video sigue los mismos pasos.

**Preparar:** MCUXpresso IDE 11.10 o superior con un workspace vacío, y la carpeta `Cplusplus_Pulse_Oximeter/Microcontroller` a mano.

| Tiempo | Mostrar | Decir (en inglés) |
| :---: | :--- | :--- |
| 0:00 | El README en inglés | "Hi, I'm Facundo Costarelli. In this video I'll set up the pulse oximeter firmware from scratch in MCUXpresso. This is option two; option one imports a zip file and is faster." |
| 0:25 | *File > New > Create a C/C++ project*, LPC84x, LPC845 | "First, create a new C/C++ project and choose the LPC845 as the target." |
| 0:50 | *C++ project*, nombre `SPO2_HR` | "Select C++ project, name it SPO2_HR, and keep the default location." |
| 1:15 | Desmarcar ROM divide, MTB y CRP | "Now clear these three options: the ROM divide library, the micro trace buffer, and code read protection. This project doesn't use them, and they take memory." |
| 1:50 | *Finish* y borrar la carpeta `src` | "Click Finish. When the project appears, delete the default src folder." |
| 2:15 | Copiar `src`, `Drivers_LPC845` y `Utils` | "From the repository, copy these three folders into the project: src, Drivers_LPC845, and Utils." |
| 2:50 | *Properties > C/C++ Build > Settings > MCU C++ Compiler > Includes* | "Next, tell the compiler where the header files are. Open the project properties and go to the C++ compiler includes." |
| 3:15 | *Add > Workspace*, primera carpeta y luego el resto acelerado | "Add each folder and subfolder, one at a time. I'll speed this part up. The full list is on screen and in the README." |
| 4:20 | Lista completa y *Apply and Close* | "Check that all of them are there, then click Apply and Close." |
| 4:40 | El martillo y la consola | "Build the project with the hammer icon. You may see some warnings, but there should be no errors." |
| 5:10 | `ESP8266.h`, con datos de ejemplo | "Before running it, open ESP8266.h and set your own Wi-Fi name and your computer's IP address." |
| 5:35 | El README | "That's it. The code and the full guide are in my GitHub repository, linked below. Thanks for watching." |

**Carpetas para la lista en pantalla:** `src`, `Drivers_LPC845`, `dr_init`, `esp8266`, `gpio`, `I2C`, `perifericoTemporizado`, `pinInt`, `sensor`, `SerialCom`, `systick`, `timer`, `Utils`, `queue`, `strings`.

**Atención:** no muestres el nombre ni la contraseña reales de tu WiFi en `ESP8266.h`.

---

## Video 5: DTMF, parte 1, codificador

**Título:** Tonos telefónicos DTMF en MATLAB | Parte 1: codificador
**Objetivo:** explicar qué es DTMF y cómo se genera cada tono.

**Preparar:** MATLAB en la carpeta `Scripts`, con el sonido activado y capturado por el programa de grabación.

**Tabla para mostrar en pantalla:**

| | 1209 Hz | 1336 Hz | 1477 Hz |
| :---: | :---: | :---: | :---: |
| **697 Hz** | 1 | 2 | 3 |
| **770 Hz** | 4 | 5 | 6 |
| **852 Hz** | 7 | 8 | 9 |
| **941 Hz** | * | 0 | # |

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | La tabla | "Cuando apretás una tecla del teléfono escuchás dos tonos a la vez. Ese sistema se llama DTMF. En este proyecto genero esos tonos en MATLAB y después los decodifico." |
| 0:25 | Señalar fila y columna del 5 | "Cada fila tiene una frecuencia baja y cada columna una alta. El 5, por ejemplo, combina 770 y 1336 hertz." |
| 0:55 | `make_signal_dtmf.m` | "Esta función recibe el dígito, la frecuencia de muestreo y la duración. Busca el dígito en una matriz con la forma del teclado y obtiene su fila y su columna." |
| 1:30 | La línea que suma los cosenos | "Después suma dos cosenos y multiplica por un medio, para que la amplitud no pase de uno." |
| 1:55 | Comandos de abajo: sonido y gráfico | "Genero el 5 y lo escucho. En los primeros 20 milisegundos se ve que no es una senoidal pura, sino la suma de dos." |
| 2:40 | Espectro | "Con la transformada de Fourier aparecen los dos picos: 770 y 1336 hertz." |
| 3:15 | `tp2.m` | "El script principal repite esto del 0 al 9, y guarda el audio y el gráfico de cada dígito en la carpeta outputs." |
| 3:40 | El README | "En la segunda parte muestro cómo reconocer qué tecla se apretó usando filtros." Cierre común. |

```matlab
fs = 8000;
[x, t] = make_signal_dtmf(5, fs, 2);
playblocking(audioplayer(x, fs));
plot(t(t<=0.02), x(t<=0.02)); grid on; xlabel('t [s]');

X = abs(fft(x)) / length(x);
f = (0:length(x)-1) * fs / length(x);
plot(f, X); xlim([500 1700]); grid on; xlabel('f [Hz]');
```

---

## Video 6: DTMF, parte 2, decodificador

**Título:** Tonos telefónicos DTMF en MATLAB | Parte 2: decodificador
**Objetivo:** explicar el banco de filtros y la detección por energía, y mostrar el sistema completo.

**Preparar:** MATLAB con Signal Processing Toolbox. El decodificador usa `sumsqr`, que pertenece a Deep Learning Toolbox. Si no la tenés, reemplazá `sumsqr(x)` por `sum(x.^2)`.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | La tabla de frecuencias del video 5 | "En la primera parte generé los tonos. Ahora hago el camino inverso: a partir del sonido, averiguo qué tecla es." |
| 0:20 | `row1.m` | "Uso siete filtros pasabanda, uno por cada frecuencia: cuatro filas y tres columnas. Este deja pasar de 680 a 715 hertz, alrededor de los 697." |
| 0:55 | `kaiserord` y `fir1` en el mismo archivo | "Son filtros FIR con ventana de Kaiser. MATLAB calcula el orden según lo angosta que sea la banda. Los de frecuencias más bajas necesitan más coeficientes, porque ahí las frecuencias están más juntas." |
| 1:30 | `fvtool(row1(8000))` | "Esta es la respuesta en frecuencia: pasa una banda angosta y atenúa el resto." |
| 2:00 | El `for` de `get_number_from_dtmf.m` | "La señal pasa por los siete filtros. En cada uno comparo la energía de salida con la de entrada." |
| 2:30 | La condición `Ey/Ex >= 0.45` | "Como cada tono aporta la mitad de la energía, el filtro correcto da cerca de 0,5 y los demás casi cero. Por eso el umbral es 0,45. Así obtengo una fila y una columna, y con ellas el dígito." |
| 3:10 | Ejecutar `tp2.m` completo, sin cortar el sonido | "Pruebo todo junto. Genera cada dígito, lo reproduce y muestra en la consola el que detectó." |
| 3:50 | La consola con los números del 0 al 9 | "Los diez dígitos se reconocen bien." |
| 4:10 | Prueba con ruido | "Agrego un poco de ruido y sigue funcionando. Con más ruido, la relación de energías cae por debajo del umbral y falla. Una mejora sería elegir la fila y la columna con más energía, en lugar de usar un umbral fijo." |
| 5:10 | El README | Cierre común. |

```matlab
fs = 8000;
[x, ~] = make_signal_dtmf(5, fs, 2);
get_number_from_dtmf(x, fs)
get_number_from_dtmf(x + 0.1*randn(size(x)), fs)   % sigue detectando 5
```

**Atención:** `tp2.m` tarda más de 20 segundos, porque reproduce diez tonos de 2 segundos. Para acortar el video, cambiá `d = 2` por `d = 1` mientras grabás.

---

## Video 7: Señales y sistemas, parte A

**Título:** Análisis de señales en MATLAB | Parte A: complejos, matrices y series
**Objetivo:** recorrer los seis scripts de fundamentos.

**Preparar:** MATLAB con `Scripts/Part_A` como carpeta actual.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | La carpeta `Scripts` con sus tres partes | "Este es el trabajo de Análisis de Señales y Sistemas. Son tres partes: fundamentos, señales y convolución, y circuitos. Esta es la primera." |
| 0:25 | Ejecutar `script_a1.m` | "Empiezo con números complejos: suma, resta, producto, división y potencia. El gráfico los muestra como vectores en el plano." |
| 1:00 | La consola, `modulo` y `fase` | "Por ejemplo, menos uno más dos jota tiene módulo 2,24 y fase de 2,03 radianes, unos 117 grados." |
| 1:25 | Ejecutar `script_a2.m`; mostrar `M1`, `M6` y `M7` | "Sigo con matrices. Hay una diferencia importante: elevar a la menos uno da la matriz inversa, pero con el punto adelante se invierte cada elemento por separado." |
| 2:05 | Ejecutar `script_a3.m` dos veces | "Acá genero un polinomio de grado dos con coeficientes al azar y calculo sus raíces. Cada vez que lo ejecuto, cambian." |
| 2:35 | `f_get_roots.m` y ejecutar `script_a4.m` | "Esta función calcula las raíces enésimas de un número complejo. Las raíces cuadradas de menos uno son jota y menos jota, y quedan sobre el círculo unitario." |
| 3:05 | Cambiar a `n = 5` y ejecutar | "Con cinco raíces se ve mejor: están separadas por el mismo ángulo." |
| 3:25 | Ejecutar `script_a5.m` | "Para terminar, el número e como suma de inversos de factoriales, sin usar ningún bucle. Con cinco términos da 2,7083." |
| 3:55 | Ejecutar `script_a6.m` | "Con dieciocho términos coincide con el valor de MATLAB en unas quince cifras decimales." |
| 4:25 | El README | "En la parte B trabajo con señales y convolución." Cierre común. |

**Atención:** después de grabar, volvé a dejar `n = 2` en `script_a4.m`.

---

## Video 8: Señales y sistemas, parte B

**Título:** Análisis de señales en MATLAB | Parte B: señales y convolución
**Objetivo:** construir señales y explicar la convolución con gráficos.

**Preparar:** MATLAB con `Scripts/Part_B` como carpeta actual, y el sonido activado.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | `esc.m`, `ramp.m` y `delta.m` | "En esta parte armo señales a partir de tres bloques básicos: escalón, rampa e impulso." |
| 0:25 | `script_b1.m`, líneas de `y1` a `y6` | "Combinando escalones y rampas puedo construir formas más complejas. La señal y2, por ejemplo, es un triángulo." |
| 0:55 | Ejecutar `script_b1.m` con sonido | "Van a escuchar tres sonidos: un tono constante de 500 hertz, uno de 1000 hertz que sube y baja de volumen siguiendo el triángulo, y la mezcla de los dos." |
| 1:35 | La figura con las seis señales | "Acá se ven las seis. En y3 y en y5 el triángulo es la envolvente de la senoidal." |
| 2:00 | Ejecutar `script_b3.m` | "Toda señal se puede separar en una parte par y una impar. Para n más uno, la parte par es la constante uno y la impar es n. Al sumarlas recupero la original." |
| 2:40 | `f_plot_conv.m` | "Ahora, la convolución. Permite obtener la salida de un sistema lineal e invariante si conozco su respuesta al impulso. Multiplico por el paso de tiempo para aproximar la integral." |
| 3:20 | Ejecutar `script_b5.m`, primera figura | "La entrada es un pulso de ocho segundos y la respuesta al impulso es una exponencial. La salida sube como la carga de un capacitor hasta 2,5, y cuando termina el pulso, decae." |
| 4:10 | Segunda figura | "En la segunda figura invierto el orden de las señales y la salida es la misma: la convolución es conmutativa." |
| 4:35 | Ejecutar `script_b6.m` | "En tiempo discreto, la integral pasa a ser una suma. La forma es parecida y la salida llega a unos 12,7." |
| 5:15 | El README | "En la parte C aplico esto a circuitos." Cierre común. |

---

## Video 9: Señales y sistemas, parte C

**Título:** Análisis de señales en MATLAB | Parte C: circuitos RL y RLC
**Objetivo:** pasar de la ecuación diferencial del circuito a su simulación.

**Preparar:** MATLAB con `Scripts/Part_C` como carpeta actual, y las dos imágenes `Obtención EDO` de las carpetas `publish_script_c2` y `publish_script_c4`.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | La deducción del circuito RL (imagen) | "En esta parte simulo circuitos. Parto de la ley de Kirchhoff, despejo la derivada de la corriente y obtengo una ecuación diferencial de primer orden." |
| 0:40 | `script_c1.m`, la línea con `ode23` | "MATLAB la resuelve numéricamente con ode23. Le paso la ecuación, el tiempo y la condición inicial." |
| 1:05 | Ejecutar `script_c1.m` | "Aplico un pulso de un volt durante un segundo, con una constante de tiempo también de un segundo. La corriente llega a 0,63 amperes, el 63 por ciento del valor final. Cuando el pulso termina, la tensión del inductor se vuelve negativa." |
| 1:55 | `f_resRL.m` y ejecutar `script_c2.m` | "Pasé el cálculo a una función para reutilizarlo. Con 5 ohms y 100 milihenrios la constante de tiempo es de 20 milisegundos, así que la corriente se estabiliza casi enseguida: 0,2 amperes con un volt y 0,4 con dos." |
| 2:45 | La deducción del RLC (imagen) | "Con un capacitor el circuito pasa a ser de segundo orden. Lo escribo en espacio de estados, con dos variables: la tensión del capacitor y su derivada." |
| 3:20 | `f_resRLC.m`, matrices A y B | "Estas dos matrices describen todo el circuito." |
| 3:40 | Ejecutar `script_c4.m`, figura 1 (R = 4) | "Mantengo L y C, y cambio solo la resistencia. Con 4 ohms el amortiguamiento es crítico: llega al valor final lo más rápido posible sin pasarse." |
| 4:15 | Figura 2 (R = 6) | "Con 6 ohms está sobreamortiguado: tampoco se pasa, pero tarda más." |
| 4:40 | Figura 3 (R = 2) | "Con 2 ohms está subamortiguado: se pasa un 16 por ciento, oscila y después se estabiliza." |
| 5:15 | Las tres figuras juntas | "El mismo circuito, con tres comportamientos distintos según la resistencia." Cierre común. |

**Dato por si te preguntan:** con L = 2 H y C = 0,5 F, la resistencia crítica es 2·√(L/C) = 4 Ω.

---

## Video 10: Procesador de 16 bits

**Título:** Procesador de 16 bits en VHDL | Arquitectura y simulación
**Objetivo:** explicar la arquitectura y verificar el programa `test01` contra la tabla de resultados.

**Preparar:**

1. Copiá la carpeta `guia_17` y `guia_17_coe_files` juntas a una ruta corta, por ejemplo `C:\cpu`, y abrí `guia_17.xpr` en Vivado 2024.2.
2. En *IP Sources*, abrí `pcMem`, pestaña *Port A Options*, y desmarcá **Primitives Output Register**. Aceptá y elegí *Generate*. Hacelo solo en la copia, nunca en la carpeta del repositorio.
3. Comprobá que `pcMem` use `test01.coe`.
4. Ejecutá *Run Behavioral Simulation* y, en la consola Tcl, escribí `run 3 us`. El tiempo por defecto (1 µs) no alcanza.
5. Agregá a las ondas `portWr`, `aluAcc`, `pcData`, `state` y `dataRx`, en hexadecimal (`state` queda con su nombre). Podés partir de `microIO_tb_behaveFacundo.wcfg`.
6. Compará con la tabla de tiempos de abajo **antes de grabar**.

| Tiempo | Mostrar | Decir |
| :---: | :--- | :--- |
| 0:00 | El README | "Este es un procesador de 16 bits que diseñé en VHDL para Técnicas Digitales. Usa instrucciones de 32 bits, y tiene ALU, memoria, un puerto de entrada y salida, y una UART." |
| 0:30 | El diagrama en bloques del README | "El contador de programa lee una instrucción de la ROM. La unidad de control la interpreta y le indica a cada bloque qué hacer." |
| 1:05 | La tabla del set de instrucciones | "Dos bits definen el tipo: operación de la ALU, salto o movimiento de datos. Los siguientes cuatro indican la operación exacta, y otro dice si el operando es un número o una posición de memoria." |
| 1:45 | `uc.vhd`, máquina de estados | "La unidad de control es una máquina de estados. Casi todas las instrucciones tardan cuatro ciclos de reloj: decodificar, ejecutar y dos para avanzar el contador." |
| 2:25 | `alu.vhd` | "La ALU hace operaciones lógicas, sumas, restas y rotaciones, y actualiza cuatro indicadores: cero, negativo, acarreo y overflow." |
| 2:55 | `Instruction_test01.pdf` al lado de Vivado | "Para verificarlo uso un programa de 44 instrucciones. Esta tabla tiene el resultado esperado de cada una." |
| 3:25 | Onda en 160 ns: `portWr = AABB` | "La primera salida es AABB en el puerto, igual que en la tabla." |
| 3:50 | Ondas de 880 a 1000 ns | "Siguen las operaciones lógicas: OR da 5555, AND da 0055 y XOR da FFAA." |
| 4:20 | Onda en 1040 ns: `aluAcc = 8000` | "Ahora lo más interesante. Sumo uno a 7FFF, el mayor número positivo. Sin saturación el resultado es 8000, que es negativo." |
| 4:50 | Onda en 1240 ns: `aluAcc = 7FFF` | "Activo la saturación y repito la suma. Ahora se queda en 7FFF, el máximo. Esto es muy útil en procesamiento de señales, porque evita saltos bruscos." |
| 5:20 | Ondas de 1480 a 1670 ns | "Dos saltos condicionales. El primero depende del indicador de cero, que está en cero, así que no salta. El segundo depende del acarreo, que vale uno: salta, y por eso el puerto nunca muestra AAAA ni 0002." |
| 6:00 | `uartTx` y `dataRx = 34` | "En el testbench conecté la salida de la UART con su entrada. Envío 1234, pero la UART transmite 8 bits, por eso se recibe 34." |
| 6:30 | Onda en 1670 ns: `portWr = 0034` | "El programa guarda ese dato en memoria y lo muestra en el puerto. Después vuelve al principio." |
| 7:00 | La tabla y las ondas juntas | "Todas las instrucciones que se ejecutaron dan el resultado de la tabla." |
| 7:20 | El README | "Gracias a los profesores Jerónimo Atencio y Nicolas Ríos Taurási." Cierre común. |

**Tiempos esperados** (simulación con la opción del paso 2 desactivada):

| Tiempo | Señal | Valor | Instrucción |
| ---: | :--- | :---: | :--- |
| 160 ns | `portWr` | `AABB` | PORT = 0xAABB |
| 880 ns | `aluAcc` | `5555` | OR con la memoria |
| 920 ns | `aluAcc` | `0055` | AND 0x00FF |
| 960 ns | `aluAcc` | `FFAA` | XOR 0xFFFF |
| 1040 ns | `aluAcc` | `8000` | 0x0001 + 0x7FFF, sin saturación |
| 1140 ns | `dataRx` | `34` | Dato recibido por la UART |
| 1240 ns | `aluAcc` | `7FFF` | La misma suma, con saturación |
| 1280 ns | `aluAcc` | `8000` | 0x8000 + 0xFFFF, con saturación |
| 1400 ns | `aluAcc` | `0003` | Rotación de 1 lugar a la izquierda |
| 1440 ns | `aluAcc` | `C000` | Rotación de 3 lugares a la derecha |
| 1560 ns | `portWr` | `0001` | El salto por cero no se toma |
| 1670 ns | `portWr` | `0034` | Dato de la UART en el puerto |

**Atención:** decí "verificado por simulación". Si también lo probaste en la placa, agregá una toma del hardware funcionando.

---

## Después de subir cada video

| Videos | Dónde va el enlace |
| :---: | :--- |
| 1 | `C_BMP_Image_Processing_Filters`: línea 5 de ambos README |
| 2 | `C_BMP_Image_Processing_Filters`: sección *Uso* / *Usage* |
| 3 | `C_Mathematical_Graphics_Menu`: línea 7 de `README_ESP.md`; en `README_ENG.md` hay que agregarlo |
| 4 | `Cplusplus_Pulse_Oximeter`: `README_ENG.md`, *Project Configuration Option 2* |
| 5 y 6 | `MATLAB_DTMF_Signal_Encoding_&_Decoding`: debajo de la descripción breve |
| 7, 8 y 9 | `MATLAB_Signal_Analysis_&_Processing`: debajo de la descripción breve |
| 10 | `VHDL_ProcessorDesign_Project`: sección *Simulación y Pruebas* / *Simulation & Testing* |

**Lista de control:**

- [ ] Video 1: filtros BMP, presentación
- [ ] Video 2: filtros BMP, demostración
- [ ] Video 3: menú de gráficos
- [ ] Video 4: oxímetro, opción 2 en inglés
- [ ] Video 5: DTMF, parte 1
- [ ] Video 6: DTMF, parte 2
- [ ] Video 7: señales, parte A
- [ ] Video 8: señales, parte B
- [ ] Video 9: señales, parte C
- [ ] Video 10: procesador de 16 bits
