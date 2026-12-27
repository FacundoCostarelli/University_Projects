# Menú de Gráficas Matemáticas - Proyecto Integrado

**Descripción Breve:** Programa de consola en C que calcula los puntos de funciones matemáticas elegidas por el usuario y genera un archivo `.m` listo para graficar en GNU Octave. Permite reunir hasta 9 gráficos en una misma ventana.

![Nueve funciones en una ventana](Images/Nine_Functions_Plot.png)
*Las nueve funciones disponibles en una sola ventana. Los puntos y la disposición salen del archivo generado por el programa, dibujado aquí con Matplotlib y con títulos agregados.*

---

## Tabla de Contenidos
1. [Funciones Disponibles](#funciones-disponibles)
2. [Videos Demostrativos](#videos-demostrativos)
3. [Instalación](#instalación)
4. [Uso](#uso)
5. [Problemas Comunes](#problemas-comunes)
6. [Fuentes De Consulta](#fuentes-de-consulta)
7. [Contribución](#contribución)
8. [Licencia](#licencia)
9. [Autores](#autores)
10. [Reconocimientos Y Colaboraciones](#reconocimientos-y-colaboraciones)

---

## Funciones Disponibles
| Tecla | Función | Cálculo |
| :---: | :--- | :--- |
| `R` | Recta, por fórmula o por dos puntos | Directo |
| `C` | Cuadrática, con recta tangente opcional | Directo |
| `P` | Polinomio de grado 0 a 10 | Directo |
| `H` | Hipérbola `(ax + b)/(cx + d)` | Directo |
| `M` | Módulo | Directo |
| `L` | Logaritmo natural | Serie de Taylor |
| `S`, `O`, `T` | Seno, coseno y tangente | Series de Maclaurin |

Para cada función el programa pide los coeficientes, el intervalo de x y la cantidad de puntos. En las series también pide la cantidad de términos, lo que permite ver cómo mejora la aproximación.

![Seno con distinta cantidad de términos](Images/Sine_Maclaurin_Terms.png)
*Seno calculado por el programa con 1, 3, 6 y 9 términos (azul), comparado con sen(x) (gris). Dibujado con Matplotlib a partir del archivo generado.*

![Cuadrática con su recta tangente](Images/Quadratic_And_Tangent_Line.png)
*Cuadrática x² − 2x − 3 con su recta tangente en a = 3. La pendiente se obtiene con la derivada 2ax + b.*

---

## Videos Demostrativos
Lista de reproducción completa: [Menú de gráficos matemáticos](https://www.youtube.com/playlist?list=PLJ6_LB1a1MI28qo2MP76MHQNBKqyr4AbD).

Subtítulos en inglés de los 10 videos (archivos `.srt`, en el mismo orden que la tabla): [Subtitles](Subtitles).

| [![Presentación del proyecto](https://img.youtube.com/vi/Cr-MmHAJQ5A/hqdefault.jpg)](https://www.youtube.com/watch?v=Cr-MmHAJQ5A) | [![Recta por fórmula, pendiente positiva](https://img.youtube.com/vi/C2E35_QoPp8/hqdefault.jpg)](https://www.youtube.com/watch?v=C2E35_QoPp8) | [![Recta por fórmula, pendiente negativa](https://img.youtube.com/vi/hVBKYAiRzoM/hqdefault.jpg)](https://www.youtube.com/watch?v=hVBKYAiRzoM) |
| :---: | :---: | :---: |
| Presentación del proyecto | Recta por fórmula, pendiente positiva | Recta por fórmula, pendiente negativa |
| [![Recta por 2 puntos, pendiente positiva](https://img.youtube.com/vi/WKuoYZIoVls/hqdefault.jpg)](https://www.youtube.com/watch?v=WKuoYZIoVls) | [![Recta por 2 puntos, pendiente negativa](https://img.youtube.com/vi/qPZtRjohn_w/hqdefault.jpg)](https://www.youtube.com/watch?v=qPZtRjohn_w) | [![Cuadrática, efecto de `a`, parte 1](https://img.youtube.com/vi/V0M6DApv3N0/hqdefault.jpg)](https://www.youtube.com/watch?v=V0M6DApv3N0) |
| Recta por 2 puntos, pendiente positiva | Recta por 2 puntos, pendiente negativa | Cuadrática, efecto de `a`, parte 1 |
| [![Cuadrática, efecto de `a`, parte 2](https://img.youtube.com/vi/UjKJQen7Q4E/hqdefault.jpg)](https://www.youtube.com/watch?v=UjKJQen7Q4E) | [![Cuadrática, efecto de `b`, parte 1](https://img.youtube.com/vi/4yP01GGCswo/hqdefault.jpg)](https://www.youtube.com/watch?v=4yP01GGCswo) | [![Cuadrática, efecto de `b`, parte 2](https://img.youtube.com/vi/BtDMYjIsHB0/hqdefault.jpg)](https://www.youtube.com/watch?v=BtDMYjIsHB0) |
| Cuadrática, efecto de `a`, parte 2 | Cuadrática, efecto de `b`, parte 1 | Cuadrática, efecto de `b`, parte 2 |
| [![Cuadrática, efecto de `c`](https://img.youtube.com/vi/0MAq2Ajylwc/hqdefault.jpg)](https://www.youtube.com/watch?v=0MAq2Ajylwc) |  |  |
| Cuadrática, efecto de `c` |  |  |

---

## Instalación
Para instalar y ejecutar este proyecto, siga los siguientes pasos:

**Requisitos Previos:**
- Sistema operativo Linux o WSL(Windows Subsystem for Linux) ya que el proyecto utiliza la biblioteca `stdio_ext.h` específica de Linux.
- Octave instalado para visualizar las gráficas generadas.

**Pasos De Instalación:**
1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_Mathematical_Graphics_Menu/Program"
```

2. Compilar el programa:

```bash
gcc GraphicsMenu.c -o GraphicsMenu -lm
```

---

## Uso
1. Ejecutar el programa:

```bash
./GraphicsMenu
```

2. Responder las preguntas en pantalla. Cada dato se confirma con Enter. Por ejemplo, para graficar una cuadrática con su recta tangente:

```text
S                   <- crear un gráfico / create a plot
parabola            <- nombre del archivo / file name
C                   <- cuadrática / quadratic
1 ⏎ -2 ⏎ -3 ⏎       <- a, b, c
-4 ⏎ 6 ⏎ 60 ⏎       <- x inicial, x final, puntos / first x, last x, points
S                   <- agregar recta tangente / add tangent line
3                   <- punto de tangencia / tangent point
0 ⏎ 6 ⏎ 30 ⏎        <- x inicial, x final, puntos / first x, last x, points
Ctrl+D              <- terminar y guardar / finish and save
```

3. Abrir el archivo generado (`parabola.m`) en Octave y ejecutarlo para ver el gráfico.

---

## Problemas Comunes
1. **Problemas De Compilación En Sistemas No Linux:**
   - Descripción: El archivo `stdio_ext.h` es específico de Linux.
   - Solución: Utilizar un sistema operativo Linux o WSL para compilar y ejecutar el programa.

2. **Errores Al Ingresar El Nombre Del Archivo De Salida:**
   - Descripción: Si el nombre del archivo excede los 50 caracteres, puede causar errores.
   - Solución: Asegurarse de que el nombre del archivo no exceda los 50 caracteres.

3. **Problemas Al Graficar En Octave:**
   - Descripción: Octave puede no graficar inmediatamente la cuadrática con su recta tangente.
   - Solución: Hacer clic en la ventana de Octave o minimizar y maximizar la ventana para forzar la actualización de la gráfica.

4. **Problemas Con La Gráfica De La Tangente:**
   - Descripción: La forma de la gráfica de la tangente depende de varios factores:
     - Si comienza la gráfica en -89 a 89 grados.
     - La cantidad de términos y de puntos. En general, entre 10 y 20 términos con 10 a 20 puntos funciona sin problema.
   - Solución: Ajustar los parámetros de la gráfica según sea necesario.

5. **Valores "nan" En El Seno Y El Coseno:**
   - Descripción: Con x de -360 a 360 grados, el seno desde 25 términos y el coseno desde 26 dan "nan" en los extremos, porque las potencias superan el máximo de un `float`. Cuanto más grande es el rango de x, menos términos hacen falta para que ocurra.
   - Solución: Usar entre 10 y 20 términos en ese rango.

6. **Recta Tangente En Otras Funciones:**
   - Descripción: La recta tangente solo está disponible para la cuadrática. En las demás funciones, si se responde `S`, el programa lo avisa y continúa sin ella.
   - Solución: Responder `N`.
   
---

## Fuentes De Consulta
- [Foros de StackOverflow](https://stackoverflow.com/)
- [Documentación de Octave](https://www.gnu.org/software/octave/doc/interpreter/)

---

## Contribución

Toda colaboración es bienvenida. Sigue estos pasos para contribuir:

1. Realiza un fork del repositorio.
2. Crea una nueva rama para tu funcionalidad o corrección:
    - git checkout -b feature/nueva-caracteristica
3. Realiza tus cambios y haz commit:
    - git commit -m "Descripción de los cambios realizados"
4. Haz push a tu rama:
    - git push origin feature/nueva-caracteristica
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
- Prof Ing Mariano Gonzalez                     (Electrónica en UTN BA)
- Estudiante de Ing Francisco Germaniez			(Electrónica en UTN BA)

**Abreviaciones:**
- UTN BA --> Universidad Tecnológica Nacional de Buenos Aires.