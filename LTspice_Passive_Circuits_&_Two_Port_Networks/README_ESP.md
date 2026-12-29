# Circuitos pasivos y cuadripolos: análisis, síntesis y laboratorio

**Descripción Breve:** Medición de componentes pasivos reales y estudio de cuadripolos, desde sus parámetros y su síntesis hasta un atenuador y un filtro de impedancia constante construidos y medidos en el laboratorio. Desarrollado para las materias *Teoría de los Circuitos I* (2024) y *Teoría de los Circuitos II* (2025) (Ingeniería Electrónica, UTN BA).

![Respuesta simulada y medida del filtro con atenuador](Images/Filter_Simulation_Vs_Measurement.png)

*Respuesta del atenuador y el filtro pasa banda en cascada: simulación (azul) y medición en laboratorio (naranja).*

---

## Tabla de Contenidos
1. [Trabajos](#trabajos)
2. [Habilidades](#habilidades)
3. [Componentes reales y circuito RLC](#componentes-reales-y-circuito-rlc)
4. [Laboratorio de cuadripolos](#laboratorio-de-cuadripolos)
5. [Instalación y Uso](#instalación-y-uso)
6. [Problemas Comunes](#problemas-comunes)
7. [Contribución](#contribución)
8. [Licencia](#licencia)
9. [Autores](#autores)
10. [Reconocimientos](#reconocimientos)

---

## Trabajos
Cada carpeta contiene `ENG` y `ESP`, con el mismo trabajo en inglés y español. `ESP/Resoluciones` tiene las hojas originales de los ejercicios resueltos a mano. `ENG/Solutions` tiene esas mismas resoluciones tipeadas en inglés, con las correcciones marcadas en cada documento. Los informes completos en inglés incluyen estas resoluciones tipeadas.

| Carpeta | Tema | Informe | Otros archivos |
| :--- | :--- | :--- | :--- |
| [1_Real_Components_&_Series_RLC_Circuit](1_Real_Components_&_Series_RLC_Circuit) | Capacitores e inductores reales, y respuesta al escalón de un circuito RLC serie | [PDF](1_Real_Components_&_Series_RLC_Circuit/ESP/ESP_Informe_Completo.pdf) | - |
| [2_Two_Port_Network_Parameters](2_Two_Port_Network_Parameters) | Matrices Z, Y y T, equivalentes lattice y parámetros Y de un MOSFET BS170 | [PDF](2_Two_Port_Network_Parameters/ESP/ESP_Informe_Completo_Par%C3%A1metros_De_Cuadripolos.pdf) | DOCX, LTspice, resoluciones |
| [3_Synthesis_Of_Two_Port_Networks](3_Synthesis_Of_Two_Port_Networks) | Redes RC, LC y lattice obtenidas a partir de una transferencia | [PDF](3_Synthesis_Of_Two_Port_Networks/ESP/ESP_Informe_Completo_S%C3%ADntesis_De_Cuadripolos.pdf) | DOCX, LTspice, resoluciones |
| [4_Two_Port_Networks_Laboratory](4_Two_Port_Networks_Laboratory) | Atenuador de 50 Ω y filtro pasa banda de impedancia constante | [PDF](4_Two_Port_Networks_Laboratory/ESP/ESP_Informe_Completo.pdf) | DOCX, LTspice |

---

## Habilidades
- Análisis con parámetros Z, Y, T, imagen y S.
- Síntesis de redes pasivas a partir de su transferencia.
- Medición con osciloscopio, generador de señales y medidor LCR.
- Bobinado manual de inductores y ajuste de su valor con el medidor LCR.
- Comparación de simulación y medición en Python y MATLAB, con análisis de las fuentes de error.

---

## Componentes reales y circuito RLC
![Carga medida de un capacitor](Images/Capacitor_Charge_Measurement.png)

*Carga de un capacitor capturada con el osciloscopio y graficada en MATLAB.*

Se midió la respuesta al escalón del circuito RLC con distintos valores de resistencia e inductancia, para obtener los regímenes subamortiguado, crítico y sobreamortiguado.

---

## Laboratorio de cuadripolos
![Esquemático del filtro de impedancia constante](Images/Constant_Impedance_Filter_Schematic.png)

*Filtro pasa banda T puenteado en LTspice, con el valor medido de los inductores bobinados a mano.*

| Circuito | Objetivo | Resultado |
| :--- | :--- | :--- |
| Atenuador, 50 Ω | -24 dB | Unos -23,3 dB medidos, con resistencias comerciales |
| Filtro pasa banda, 50 Ω | Frecuencia central de 1100 kHz | Respuesta cercana a la simulación alrededor de la frecuencia central |

El filtro también se midió con cargas desadaptadas de 5 Ω y 510 Ω. Las mayores diferencias con la simulación aparecen con señales muy débiles, donde el ruido de los instrumentos limita la medición.

---

## Instalación y Uso

**Requisitos:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) para correr las simulaciones. Los informes en PDF se abren directamente en GitHub.

1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/LTspice_Passive_Circuits_&_Two_Port_Networks"
```

2. Abrir un archivo `.asc` en LTspice y presionar *Run*.

---

## Problemas Comunes
1. **Ruta demasiado larga al clonar en Windows:** ejecutar `git config --global core.longpaths true` o clonar cerca de la raíz del disco.
2. **LTspice no encuentra un modelo:** mantener el archivo `.asc` en su carpeta original. Algunos modelos, como los amplificadores operacionales comerciales, dependen de la versión de LTspice instalada.

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

---

## Autores
- Facundo Costarelli y Francisco Javier Germaniez: todos los trabajos
- Pablo Gabriel Avalos, Camila María De Uriarte, Andrea Susana Mallón y Matías Leonel Soto: componentes reales y circuito RLC serie
- Antonella De Cia, Juan Fernández y Tamara Ríos: trabajos de cuadripolos

---

## Reconocimientos
- Cátedras de Teoría de los Circuitos I y II, UTN BA.

**Abreviaturas:** medidor LCR: medidor de inductancia, capacidad y resistencia. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
