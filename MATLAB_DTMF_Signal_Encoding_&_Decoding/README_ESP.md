# Sistema de Codificación y Decodificación DTMF en MATLAB

**Descripción Breve:** Desarrollo de un sistema de software en MATLAB para la generación y detección de señales DTMF (Dual-Tone Multi-Frequency).
Este proyecto implementa un codificador que genera señales de audio correspondientes a los dígitos telefónicos (0-9) y un decodificador basado en un banco de filtros FIR de ventana Kaiser para identificar las frecuencias presentes y reconstruir el número marcado.

---

## Tabla de Contenidos
1. [Video Demostrativo](#video-demostrativo)
2. [Cómo Funciona](#cómo-funciona)
3. [Instalación](#instalación)
4. [Uso](#uso)
5. [Problemas Comunes](#problemas-comunes)
6. [Documentación](#documentación)
7. [Fuentes De Consulta](#fuentes-de-consulta)
8. [Contribución](#contribución)
9. [Licencia](#licencia)
10. [Autores](#autores)
11. [Reconocimientos Y Colaboraciones](#reconocimientos-y-colaboraciones)

---

## Video Demostrativo
[![Codificación y decodificación DTMF en MATLAB](https://img.youtube.com/vi/3kiu5b1uXbg/hqdefault.jpg)](https://www.youtube.com/watch?v=3kiu5b1uXbg)

*Codificación y decodificación de señales DTMF en MATLAB (en inglés, 36 s).*

---

## Cómo Funciona
Cada tecla del teléfono se transmite como la suma de dos tonos: uno indica la fila y el otro la columna.

| | 1209 Hz | 1336 Hz | 1477 Hz |
| :---: | :---: | :---: | :---: |
| **697 Hz** | 1 | 2 | 3 |
| **770 Hz** | 4 | 5 | 6 |
| **852 Hz** | 7 | 8 | 9 |
| **941 Hz** | * | 0 | # |

**1. Codificación.** `make_signal_dtmf` suma los dos cosenos de la tecla, muestreados a 8 kHz. El espectro del dígito 5 muestra sus dos tonos, 770 Hz y 1336 Hz:

![Señal y espectro del dígito 5](Images/Signal_And_Spectrum_ESP.png)

**2. Filtrado.** La señal pasa por siete filtros FIR pasabanda, uno por cada frecuencia de fila y de columna:

![Respuesta del banco de filtros](Images/Filter_Bank_ESP.png)

**3. Decisión.** Se compara la energía a la salida de cada filtro con la de entrada. Como cada tono lleva la mitad de la energía, solo superan el umbral de 0,45 el filtro de la fila y el de la columna correctos:

![Relación de energías](Images/Energy_Ratio_ESP.png)

*Las tres figuras se calcularon en Python con los mismos parámetros que los scripts de MATLAB, y los diez dígitos se identificaron correctamente.*

---

## Instalación
Se presenta una guía escrita de cómo preparar el entorno de MATLAB para la ejecución de los scripts de simulación y procesamiento digital de señales.

**Requisitos Previos:**
- PC con Windows, Linux o MacOS.
- Software necesario:
  - [MATLAB](https://www.mathworks.com/products/matlab.html) (Versión R2016a o superior recomendada).
  - [Signal Processing Toolbox](https://www.mathworks.com/products/signal.html) (Esencial para las funciones `fir1` y `kaiserord`).

**Pasos De Instalación:**
1. Clonar el repositorio o descargar los archivos:
   ```bash
   git clone https://github.com/FacundoCostarelli/University_Projects.git
   cd "University_Projects/MATLAB_DTMF_Signal_Encoding_&_Decoding"
   ```

2. Configurar el entorno en MATLAB:
    - Abrir MATLAB.
    - Navegar hasta la carpeta `Scripts`, donde están los archivos .m (deben estar todos en el mismo directorio: tp2.m, rowX.m, colX.m, make_signal_dtmf.m, etc.).
    - Hacer clic derecho en la carpeta en el navegador de archivos de MATLAB y seleccionar "Add to Path" > "Selected Folders". Esto asegura que MATLAB encuentre las funciones de los filtros y scripts auxiliares.

---

## Uso
Una vez descargados los archivos y configurado el path, se puede probar el sistema completo utilizando el script de prueba principal.

**Pasos De Uso:**
- Abrir el archivo tp2.m en el editor de MATLAB.
- Dar click en botón de play o run para correr el proyecto o presionar F5. Solo debe hacerlo desde el archivo "tp2.m" .

**Características del Script tp2.m**
- Este script realiza automáticamente lo siguiente:
- Define una frecuencia de muestreo (fs = 8000 Hz).
- Itera sobre los dígitos del 0 al 9.
- Codificación: Llama a make_signal_dtmf para generar el audio sumando los cosenos de las frecuencias correspondientes.
- Reproducción: Reproduce el sonido generado (asegúrate de tener el volumen activado).
- Decodificación: Llama a get_number_from_dtmf. Esta función pasa la señal por un banco de 7 filtros pasa-banda (diseñados con ventana Kaiser) y determina qué tecla fue presionada basándose en la relación de energía de entrada/salida.
- Muestra el resultado detectado en la ventana de comandos (Command Window).

**Funciones Principales**
* **`make_signal_dtmf(n, fs, d)`**: Genera la señal temporal DTMF.
* **`get_number_from_dtmf(x, fs)`**: Detecta el dígito analizando la energía tras filtrar la señal.
* **`rowX(fs) y colX(fs)`**: Funciones que generan los objetos de filtro FIR específicos para cada frecuencia estándar DTMF.

## Problemas Comunes
1. Error en el diseño de filtros (NaNs):
    - Descripción: Al ejecutar, aparece el error "NaN's cannot be converted to logicals" en kaiserord.
    - Solución: Esto suele ocurrir por un error de tipeo en los vectores de frecuencia. Verificar el archivo row4.m. Asegurarse de que el vector de frecuencias sea [Fstop1 Fpass1 Fpass2 Fstop2] y no se repita Fpass2 al final.

2. El dígito detectado no coincide:
    - Descripción: El sistema detecta un número erróneo o devuelve 0.
    - Solución: Revisar el umbral de energía en get_number_from_dtmf.m. Actualmente está configurado en Ey/Ex >= 0.45. Si la señal tiene mucho ruido, este umbral debe ajustarse.

3. Audio no se escucha o se escucha cortado:
    - Descripción: La función playblocking falla o el audio es muy breve.
    - Solución: Verificar que la variable d (duración) en tp2.m sea suficiente (ej. 2 segundos) y que la frecuencia de muestreo fs sea compatible con la tarjeta de audio (8000 Hz es estándar).

---

## Documentación
Para mayor información y detalles sobre los estándares y métodos utilizados:
- [ITU-T Recommendation Q.23 - Especificaciones técnicas de las frecuencias DTMF](https://www.itu.int/rec/T-REC-Q.23/en).
- [Diseño de Filtros FIR en MATLAB - Documentación sobre fir1](https://www.mathworks.com/help/signal/ug/fir-filter-design.html).
- [Ventana Kaiser - Detalles sobre la estimación de parámetros para filtros con ventana Kaiser](https://www.mathworks.com/help/signal/ref/kaiserord.html).

---

## Fuentes De Consulta
- Documentación oficial de MathWorks (MATLAB).
- Apuntes de la Cátedra de Análisis de Señales y Sistemas de Procesamiento de Señales.
- [Foros De StackOverflow - Consultas sobre errores de sintaxis en MATLAB](https://stackoverflow.com/questions).

---

## Contribución
Toda colaboración es bienvenida. Sigue estos pasos para contribuir:

  1. Realiza un fork del repositorio.
  2. Crea una nueva rama para tu mejora (ej. optimización de filtros o interfaz gráfica):
     - git checkout -b feature/nueva-mejora
  3. Realiza tus cambios y haz commit:
     - git commit -m "Mejora en la detección de energía"
  4. Haz push a tu rama:
     - git push origin feature/nueva-mejora
  5. Crea un Pull Request describiendo tus cambios.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. 
Puedes usar, modificar y distribuir este proyecto respetando los términos de la licencia.

---

## Autores
- Facundo Costarelli

---

## Reconocimientos Y Colaboraciones
- Damian Craiem y Alan Elkin Minuchin.
- Cátedra de Análisis de Señales y Sistemas - Universidad Tecnológica Nacional (UTN BA).

---

## Abreviaciones:
- DTMF --> Dual-Tone Multi-Frequency.
- FIR --> Finite Impulse Response (Filtro de Respuesta al Impulso Finita).
- FS --> Frecuencia de Muestreo (Sampling Frequency).