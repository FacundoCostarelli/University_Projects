# Mini proyectos en VHDL

**Descripción Breve:** Proyectos de Vivado con los ejercicios resueltos de la guía de *Técnicas Digitales I* (Ingeniería Electrónica, UTN BA), desde lógica combinacional hasta una UART completa. Cada capítulo incluye las fuentes VHDL, los testbenches y, cuando se usó la placa, los archivos de restricciones.

Los módulos reutilizables de estos ejercicios están reunidos en la [biblioteca VHDL de propósito múltiple](../VHDL_Multiple_Purpose_Library/README_ESP.md), y la materia culmina con el [procesador de 16 bits](../VHDL_ProcessorDesign_Project/README_ESP.md).

---

## Tabla de Contenidos
1. [Capítulos](#capítulos)
2. [Estructura del Proyecto](#estructura-del-proyecto)
3. [Instalación y Uso](#instalación-y-uso)
4. [Problemas Comunes](#problemas-comunes)
5. [Fuentes De Consulta](#fuentes-de-consulta)
6. [Contribución](#contribución)
7. [Licencia](#licencia)
8. [Autores](#autores)
9. [Reconocimientos](#reconocimientos)

---

## Capítulos

| Capítulo | Tema | Diseños |
| :---: | :--- | :--- |
| [6](Project_Exercise_Guide/Exercise_Guide_Chapter_6) | Circuitos combinacionales | Codificadores, decodificadores, decodificador de 7 segmentos, multiplexor, sumador completo, overflow |
| [7](Project_Exercise_Guide/Exercise_Guide_Chapter_7) | Generics, for-generate y componentes | Conversores binario/Gray, generadores de paridad, compuertas en cascada |
| [8](Project_Exercise_Guide/Exercise_Guide_Chapter_8) | Circuitos aritméticos | Sumadores, restadores, comparadores, divisores, saturador, mini ALU |
| [9](Project_Exercise_Guide/Exercise_Guide_Chapter_9) | Circuitos secuenciales | Latches D, flip-flops D y T con reset, set y enable |
| [10](Project_Exercise_Guide/Exercise_Guide_Chapter_10) | Registros de desplazamiento | Registros de desplazamiento, contadores en anillo y Johnson, LFSR, generador y detector de secuencias, detector de flancos |
| [11](Project_Exercise_Guide/Exercise_Guide_Chapter_11) | Contadores binarios | Contadores simples, bidireccionales, de módulo y con carga paralela |
| [12](Project_Exercise_Guide/Exercise_Guide_Chapter_12) | Máquinas de estados | Ejemplos Mealy y Moore, detectores de flancos, generadores de secuencias |
| [13](Project_Exercise_Guide/Exercise_Guide_Chapter_13) | Block RAM y diseños paramétricos | IP core de Block RAM, flip-flops T de N bits, AND de N entradas |
| [15](Project_Exercise_Guide/Exercise_Guide_Chapter_15) | Ejercicios integradores | ALU, contador de programa, compansión ley A, contador de Fibonacci, cronómetro, parpadeo de 1 s |
| [16](Project_Exercise_Guide/Exercise_Guide_Chapter_16) | UART | Transmisor, receptor y testbench con formas de onda |

![Simulación del receptor UART](Project_Exercise_Guide/Exercise_Guide_Chapter_16/guia_16/Screen1_WaveForm_uartRx.png)
*Simulación del receptor UART (capítulo 16).*

![Señales internas del receptor UART](Project_Exercise_Guide/Exercise_Guide_Chapter_16/guia_16/Screen2_WaveForm_uartRx.png)
*Señales internas del mismo receptor: estados, contadores y registro de desplazamiento.*

![Diagrama en bloques del contador de Fibonacci](Project_Exercise_Guide/Exercise_Guide_Chapter_15/Diagrama%20en%20bloques%20ej%204%20guia%2015.jpg)
*Diagrama en bloques a mano del contador de Fibonacci (capítulo 15): dos registros y un sumador.*

---

## Estructura del Proyecto
```text
Exercise_Guide_Chapter_N/
├── guia_N/         # Proyecto de Vivado
│   ├── guia_N.xpr  # Archivo de proyecto
│   └── guia_N.srcs # Fuentes de diseño, simulación y restricciones
└── guia_N_tb/      # Testbenches (en algunos capítulos)
```

---

## Instalación y Uso
**Requisitos Previos:** [AMD Vivado](https://www.amd.com/en/products/software/adaptive-socs-and-fpgas/vivado.html) 2024.2 o superior. Los proyectos apuntan al dispositivo `xc7z010clg400-1` (Zynq-7000, placa Zybo).

1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/VHDL_Mini_Projects"
```

2. Abrir en Vivado el archivo `guia_N.xpr` del capítulo.
3. En *Simulation Sources*, hacer clic derecho en el testbench, elegir *Set as Top* y luego *Run Behavioral Simulation*.

---

## Problemas Comunes
1. **Ruta demasiado larga en Windows:** clonar cerca de la raíz del disco (por ejemplo `C:\repo`). Vivado falla con rutas de más de 260 caracteres.
2. **Proyecto creado con una versión más nueva:** los proyectos no se abren en versiones anteriores a 2024.2. Crear un proyecto nuevo y agregar los `.vhd`.
3. **La simulación ejecuta otro diseño:** revisar qué testbench está definido como top.

---

## Fuentes De Consulta
- Guía de clase de Técnicas Digitales I, Jerónimo F. Atencio: [original en español](Project_Exercise_Guide/LessonsExercise_Guide_ESP.pdf) y [traducción al inglés](Project_Exercise_Guide/LessonsExercise_Guide_ENG.pdf).
- Diagramas en bloques del capítulo 10, apuntes propios: [español](Project_Exercise_Guide/Exercise_Guide_Chapter_10/guia_10_BlockDiagram.pdf) e [inglés](Project_Exercise_Guide/Exercise_Guide_Chapter_10/ENG_guide_10_BlockDiagram.pdf).

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

---

## Autores
- Facundo Costarelli

---

## Reconocimientos
- Profesor Jerónimo F. Atencio, Técnicas Digitales I, UTN BA, por la guía de clase.

**Abreviaturas:** ALU: unidad aritmético-lógica. LFSR: registro de desplazamiento con realimentación lineal. UART: transmisor-receptor asíncrono universal. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
