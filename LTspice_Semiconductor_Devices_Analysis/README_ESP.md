# Dispositivos semiconductores: simulación, análisis y medición

**Descripción Breve:** Estudio de diodos, transistores bipolares, MOSFET y JFET en LTspice, desde sus curvas características hasta amplificadores monoetapa completos. El último trabajo compara el cálculo, la simulación y la medición en laboratorio. Desarrollado para las materias *Dispositivos Electrónicos* y *Electrónica Aplicada* (Ingeniería Electrónica, UTN BA, 2024).

![Curvas de salida de un MOSFET BS170](Images/MOSFET_Output_Curves.png)

*Curvas de salida de un MOSFET BS170: corriente de drain en función de la tensión drain-source, para varias tensiones de gate.*

---

## Tabla de Contenidos
1. [Trabajos](#trabajos)
2. [Habilidades](#habilidades)
3. [Diodos](#diodos)
4. [Transistores TBJ](#transistores-tbj)
5. [Transistores MOSFET](#transistores-mosfet)
6. [Amplificadores de laboratorio](#amplificadores-de-laboratorio)
7. [Instalación y Uso](#instalación-y-uso)
8. [Problemas Comunes](#problemas-comunes)
9. [Contribución](#contribución)
10. [Licencia](#licencia)
11. [Autores](#autores)
12. [Reconocimientos](#reconocimientos)

---

## Trabajos
Cada carpeta contiene `ENG` y `ESP`, con el mismo trabajo en inglés y español.

| Carpeta | Tema | Informe | Otros archivos |
| :--- | :--- | :--- | :--- |
| [1_Diodes_PN_Zener_&_Schottky](1_Diodes_PN_Zener_&_Schottky) | Curvas características, resistencia dinámica y conmutación del 1N4148, BZX84C5V6 y 1N5819 | [PDF](1_Diodes_PN_Zener_&_Schottky/ESP/ESP_Simulaci%C3%B3n_&_An%C3%A1lisis_Exhaustivo_De_Diodos_%28PN_Zener_&_Schottky%29_En_LT-Spice.pdf) | DOCX, LTspice |
| [2_BJT_Transistors](2_BJT_Transistors) | Curvas de salida del 2N2222 y amplificadores en emisor común con BC546B y 2N2222 | [PDF](2_BJT_Transistors/ESP/ESP_Simulaci%C3%B3n_&_An%C3%A1lisis_Exhaustivo_De_Transistores_BJT_En_LT-Spice.pdf) | DOCX, LTspice |
| [3_MOSFET_Transistors](3_MOSFET_Transistors) | Curvas de transferencia y de salida del BS170 y amplificador en source común | [PDF](3_MOSFET_Transistors/ESP/ESP_Simulaci%C3%B3n_&_An%C3%A1lisis_Exhaustivo_De_Transistores_MOSFET_En_LT-Spice.pdf) | DOCX, LTspice |
| [4_Single_Stage_BJT_&_JFET_Amplifiers](4_Single_Stage_BJT_&_JFET_Amplifiers) | Diseño, armado y medición de amplificadores con BC548B y JFET | [PDF](4_Single_Stage_BJT_&_JFET_Amplifiers/ESP/ESP_Dise%C3%B1o_Simulaci%C3%B3n_Medici%C3%B3n_An%C3%A1lisis_De_Amplificadores_Monoetapa_TBJ_&_JFET_En_LT-Spice.pdf) | LTspice |

---

## Habilidades
- Simulación de circuitos en LTspice: barridos en continua, análisis transitorio y en frecuencia.
- Barridos de temperatura, corriente de saturación y capacidades internas mediante la edición de los modelos SPICE.
- Obtención de parámetros a partir de las curvas: tensión umbral, ganancia de corriente, resistencia de salida y transconductancia.
- Diseño de amplificadores a partir de especificaciones, con valores comerciales y hojas de datos.
- Medición con osciloscopio, generador de señales y multímetro, y análisis de las diferencias con la simulación.

---

## Diodos
![Corriente de un diodo 1N4148 con un tren de pulsos](Images/Diode_Pulse_Response.png)

*Corriente de un 1N4148 con un tren de pulsos de 1 MHz. Los picos negativos son la recuperación inversa.*

- Curvas de corriente y tensión de diodos PN, Zener y Schottky a distintas temperaturas y corrientes de saturación.
- Efecto de las capacidades de juntura y de difusión sobre la rectificación en alta frecuencia.

---

## Transistores TBJ
![Curvas de salida de un transistor 2N2222](Images/BJT_Output_Curves.png)

*Curvas de salida de un 2N2222: corriente de colector para corrientes de base de 1 µA a 100 µA.*

| Medición en simulación | Resultado |
| :--- | :--- |
| 2N2222, 27 °C, cerca de 6,5 V y 18 mA | Ganancia de corriente ≈ 200, resistencia de salida ≈ 5,75 kΩ |
| BC546B en emisor común, 1 kHz | Ganancia de tensión ≈ 140 |
| 2N2222 en emisor común con resistencia de emisor | Ganancia de tensión ≈ 6,5, banda de paso de 2,3 Hz a unos 13 MHz |
| El mismo amplificador con Cjc aumentada 1000 veces | El corte superior baja a unos 13 kHz |

---

## Transistores MOSFET
- Tensión umbral del BS170 leída de la curva de transferencia: unos 2 V.
- Amplificador en source común: ganancia de tensión cercana a 3,5, con banda de paso de 2,33 Hz a 78,7 kHz.
- Las capacidades internas Cgs y Cgd desplazan la frecuencia de corte superior y casi no cambian la inferior.

---

## Amplificadores de laboratorio
![Entrada y salida del amplificador TBJ en el osciloscopio](Images/BJT_Amplifier_Oscilloscope.png)

*Salida (amarillo, 2,56 Vpp) y entrada (violeta, 20,2 mVpp) medidas en el amplificador en base común.*

| Amplificador | Parámetro | Calculado | Simulado | Medido |
| :--- | :--- | :---: | :---: | :---: |
| BC548B, base común | Ganancia de tensión | 128 | 117,9 | 127,7 |
| BC548B, base común | Resistencia de entrada | 8,5 Ω | 9,29 Ω | 8,4 Ω |
| JFET, source común | Ganancia de tensión | 7,31 | 7,34 | 7,1 |
| JFET, source común | Resistencia de entrada | 470 Ω | 470 Ω | 465 Ω |

El primer diseño con JFET, en gate común, no superó una ganancia de 5 V/V en el laboratorio. El informe analiza las causas y la tabla muestra la mejor alternativa.

---

## Instalación y Uso

**Requisitos:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) para correr las simulaciones. Los informes en PDF se abren directamente en GitHub.

1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/LTspice_Semiconductor_Devices_Analysis"
```

2. Abrir un archivo `.asc` en LTspice y presionar *Run*.
3. Los archivos `.raw` y `.log` son resultados de corridas anteriores.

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
- Facundo Costarelli
- Antonella De Cia y Ariel Sharpe: trabajo 4

Los trabajos 1 a 3 son entregas individuales, con la colaboración de Francisco Javier Germaniez y Pablo Gabriel Avalos.

---

## Reconocimientos
- Cátedras de Dispositivos Electrónicos y Electrónica Aplicada, UTN BA.
- Pablo Andrés González Galli, por su colaboración en el trabajo 4.

**Abreviaturas:** TBJ: transistor bipolar de juntura. JFET: transistor de efecto de campo de juntura. MOSFET: transistor de efecto de campo metal-óxido-semiconductor. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
