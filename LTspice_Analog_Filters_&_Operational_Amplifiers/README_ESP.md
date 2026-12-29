# Filtros analógicos y amplificadores operacionales: diseño, simulación y laboratorio

**Descripción Breve:** Diseño de filtros analógicos activos y pasivos, desde circuitos con amplificadores operacionales hasta un filtro elimina banda construido en un circuito impreso y medido en el laboratorio. Desarrollado para la materia *Teoría de los Circuitos II* (Ingeniería Electrónica, UTN BA, 2025).

![Placa del filtro elimina banda](Images/Band_Stop_Filter_Board.jpg)

*Segunda versión de la placa del filtro elimina banda, diseñada en KiCad y armada por el grupo.*

---

## Tabla de Contenidos
1. [Trabajos](#trabajos)
2. [Habilidades](#habilidades)
3. [Diseño y simulación de filtros](#diseño-y-simulación-de-filtros)
4. [Laboratorio del filtro elimina banda](#laboratorio-del-filtro-elimina-banda)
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
| [1_Operational_Amplifiers](1_Operational_Amplifiers) | Amplificadores inversores, circuitos pasa todo, filtro de variables de estado e impedancias activas | [PDF](1_Operational_Amplifiers/ESP/ESP_Informe_Completo_Amplificadores_Operacionales.pdf) | DOCX, LTspice, resoluciones |
| [2_Bilinear_&_Biquadratic_Transfer_Functions](2_Bilinear_&_Biquadratic_Transfer_Functions) | Retardo de grupo, síntesis de impedancias, red de énfasis, rotadores de fase y filtro notch de 50 Hz | [PDF](2_Bilinear_&_Biquadratic_Transfer_Functions/ESP/ESP_Informe_Completo_Partes_De_Funci%C3%B3n_Transferencia_Bilineal_&_Bicuadr%C3%A1tica.pdf) | DOCX, LTspice, resoluciones |
| [3_Modern_Filter_Theory](3_Modern_Filter_Theory) | Filtros Butterworth y Chebyshev con estructuras Sallen-Key y MFB | [PDF](3_Modern_Filter_Theory/ESP/ESP_Informe_Completo_Teoria_Moderna_De_Filtros.pdf) | DOCX, LTspice, resoluciones |
| [4_Classic_Filter_Design](4_Classic_Filter_Design) | Filtros de K constante y m-derivados, atenuadores, adaptación y parámetros S | [PDF](4_Classic_Filter_Design/ESP/ESP_Informe_Completo_Dise%C3%B1o_Mediante_Filtrado_Clasico.pdf) | DOCX, LTspice, resoluciones |
| [5_Active_Filter_Laboratory](5_Active_Filter_Laboratory) | Filtro elimina banda: cálculo, simulación, PCB y medición | [PDF](5_Active_Filter_Laboratory/ESP/ESP_Informe_Completo.pdf) | KiCad, Python, LTspice |

---

## Habilidades
- Diseño de filtros a partir de una especificación: orden, polos, ceros y factor de calidad.
- Elección entre aproximaciones (Butterworth, Chebyshev) y estructuras (Sallen-Key, MFB, Ackerberg-Mossberg).
- Simulación de la respuesta en frecuencia en LTspice, con valores teóricos y comerciales.
- Diseño del esquemático y del PCB en KiCad, soldadura SMD y búsqueda de fallas en la placa.
- Medición con barrido de frecuencia y gráficos de los resultados en Python.

---

## Diseño y simulación de filtros
![Simulación de un filtro pasa bajos Chebyshev](Images/Chebyshev_Filter_Simulation.png)

*Filtro pasa bajos Chebyshev en LTspice: unos 0,4 dB a 3,2 kHz y 60 dB a 9,6 kHz, para un requisito de 0,4 dB y 48 dB.*

El tercer trabajo compara ambas aproximaciones: Chebyshev logra la misma atenuación con un orden menor, a cambio de ondulación en la banda de paso y factores de calidad más altos.

---

## Laboratorio del filtro elimina banda
Filtro elimina banda de cuarto orden y máxima planicidad, formado por dos etapas Ackerberg-Mossberg.

| Diseño 2D | Vista 3D |
| :---: | :---: |
| ![Diseño 2D](5_Active_Filter_Laboratory/ENG/KicadDesign/PCB2D.jpg) | ![Vista 3D](5_Active_Filter_Laboratory/ENG/KicadDesign/PCB3D.jpg) |

![Ganancia medida del filtro elimina banda](Images/Band_Stop_Filter_Measured_Gain.png)

*Ganancia medida en la segunda placa. Las líneas verdes marcan los límites de la banda de paso (3,6 y 9,1 kHz) y las azules la banda de rechazo (5,45 a 5,9 kHz).*

| | Especificación | Medido |
| :--- | :---: | :---: |
| Atenuación en la banda de rechazo | 38 dB | Entre 29 y 33 dB, aproximadamente |
| Frecuencia de máxima atenuación | 5,45 a 5,9 kHz | Unos 6 kHz |

La placa funciona como filtro elimina banda, pero no llega a la atenuación especificada. El informe atribuye la diferencia a la tolerancia de los componentes, los efectos parásitos de la placa y las correcciones con cables.

---

## Instalación y Uso

**Requisitos:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) para correr las simulaciones. Los informes en PDF se abren directamente en GitHub.

1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/LTspice_Analog_Filters_&_Operational_Amplifiers"
```

2. Abrir un archivo `.asc` en LTspice y presionar *Run*.
3. Abrir el archivo `.kicad_pro` del quinto trabajo con [KiCad](https://www.kicad.org/) para ver el esquemático y la placa.
4. Los scripts de Python requieren `matplotlib`.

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
- Antonella De Cia
- Francisco Javier Germaniez
- Tamara Ríos
- Juan Fernández: diseño mediante filtrado clásico

Todos los trabajos se hicieron en grupo.

---

## Reconocimientos
- Carlos Navarro, Juan Francisco Balbi, Marcelo Howlin y Leandro Rodríguez Starcman, cátedra de Teoría de los Circuitos II, UTN BA.

**Abreviaturas:** MFB: realimentación múltiple. PCB: circuito impreso. SMD: dispositivo de montaje superficial. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
