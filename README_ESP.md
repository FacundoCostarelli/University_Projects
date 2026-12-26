# Proyectos universitarios

[English](README.md) | **Español**

Proyectos desarrollados durante la carrera de Ingeniería Electrónica en la Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN BA): sistemas embebidos, diseño de PCB, FPGA, simulación y análisis de circuitos, procesamiento de señales y programación en C. Cada carpeta tiene su propia documentación en español e inglés.

---

## Proyectos

### Sistemas embebidos y hardware

| Proyecto | Descripción | Herramientas |
| :--- | :--- | :--- |
| [Oxímetro de pulso](Cplusplus_Pulse_Oximeter/README_ESP.md) | Medidor de frecuencia cardíaca y SpO₂ con LPC845, MAX30102, ESP8266, placa en KiCad e interfaz Qt | C++, Qt, KiCad |
| [Sistemas embebidos con LPC845](Cplusplus_LPC845_Embedded_Systems/README_ESP.md) | Timers, interrupciones, displays, teclados, UART y máquinas de estados | C++, MCUXpresso |
| [Diseño de PCB en Altium](Altium_PCB_Design_Projects/README_ESP.md) | Placas NE555 (through-hole y SMD) y kit de evaluación para Arduino Nano | Altium Designer |

### Simulación y análisis de circuitos

| Proyecto | Descripción | Herramientas |
| :--- | :--- | :--- |
| [Dispositivos semiconductores](LTspice_Semiconductor_Devices_Analysis/README_ESP.md) | Diodos, TBJ, MOSFET y JFET: curvas, amplificadores y medición en laboratorio | LTspice |
| [Filtros analógicos y amplificadores operacionales](LTspice_Analog_Filters_&_Operational_Amplifiers/README_ESP.md) | Filtros activos y pasivos, y un filtro elimina banda diseñado, construido y medido | LTspice, KiCad, Python |
| [Circuitos pasivos y cuadripolos](LTspice_Passive_Circuits_&_Two_Port_Networks/README_ESP.md) | Componentes reales, síntesis de redes, atenuador y filtro de impedancia constante | LTspice, Python, MATLAB |

### Diseño digital (FPGA)

| Proyecto | Descripción | Herramientas |
| :--- | :--- | :--- |
| [Procesador de 16 bits](VHDL_ProcessorDesign_Project/README_ESP.md) | Procesador con unidad de control, ALU, memorias, UART y puertos de E/S | VHDL, Vivado |
| [Mini proyectos en VHDL](VHDL_Mini_Projects/README_ESP.md) | Ejercicios resueltos, de lógica combinacional a UART | VHDL, Vivado |
| [Biblioteca VHDL](VHDL_Multiple_Purpose_Library/README_ESP.md) | Módulos reutilizables con testbenches | VHDL |

### Procesamiento de señales

| Proyecto | Descripción | Herramientas |
| :--- | :--- | :--- |
| [Análisis de bioseñales](Python_BioSignals_Analysis_&_Processing/README_ESP.md) | Análisis de ECG y modelos Windkessel de la circulación | Python, Jupyter |
| [Ecualizador en tiempo real](Python_RealTime_Equalizer/README_ESP.md) | Filtros de audio, ganancia y eco con gráfico en vivo | Python, SciPy |
| [Codificador y decodificador DTMF](MATLAB_DTMF_Signal_Encoding_&_Decoding/README_ESP.md) | Generación y detección de tonos telefónicos con filtros FIR | MATLAB |
| [Señales y sistemas](MATLAB_Signal_Analysis_&_Processing/README_ESP.md) | Convolución, circuitos RL y RLC, ecuaciones diferenciales | MATLAB |

### Programación en C

| Proyecto | Descripción | Herramientas |
| :--- | :--- | :--- |
| [Filtros de imágenes BMP](C_BMP_Image_Processing_Filters/README_ESP.md) | Lectura y procesamiento de imágenes BMP | C |
| [Menú de gráficos matemáticos](C_Mathematical_Graphics_Menu/README_ESP.md) | Generación de gráficos de funciones para GNU Octave | C |
| [Bibliotecas de funciones en C](C_Multiple_Purpose_Functions_Libraries/README_ESP.md) | Bibliotecas, ejercicios de libro y exámenes resueltos | C |

### Investigación

| Proyecto | Descripción | Herramientas |
| :--- | :--- | :--- |
| [Sonda de SpO₂ multisitio (SABI 2025)](Research_&_Magazine_Publishing/Preliminary_Assessment_of_a_Multisite_SpO%E2%82%82_Probe_for_Clinical_Application/README_ESP.md) | Trabajo sobre una sonda de oximetría, DOI [10.1007/978-3-032-06401-1_33](https://doi.org/10.1007/978-3-032-06401-1_33) | Investigación |

---

## Videos
Demostraciones publicadas en el canal [Electronics With Facundo](https://www.youtube.com/@ElectronicsWithFacundo):

| [![Oxímetro de pulso](https://img.youtube.com/vi/6Oj863C7EKM/hqdefault.jpg)](https://www.youtube.com/watch?v=6Oj863C7EKM) | [![Ecualizador en tiempo real](https://img.youtube.com/vi/2fusliT_QJ0/hqdefault.jpg)](https://www.youtube.com/watch?v=2fusliT_QJ0) | [![Codificador y decodificador DTMF](https://img.youtube.com/vi/3kiu5b1uXbg/hqdefault.jpg)](https://www.youtube.com/watch?v=3kiu5b1uXbg) | [![Menú de gráficos matemáticos](https://img.youtube.com/vi/Cr-MmHAJQ5A/hqdefault.jpg)](https://www.youtube.com/watch?v=Cr-MmHAJQ5A) |
| :---: | :---: | :---: | :---: |
| [Oxímetro de pulso](Cplusplus_Pulse_Oximeter/README_ESP.md) | [Ecualizador en tiempo real](Python_RealTime_Equalizer/README_ESP.md) | [Codificador y decodificador DTMF](MATLAB_DTMF_Signal_Encoding_&_Decoding/README_ESP.md) | [Menú de gráficos matemáticos](C_Mathematical_Graphics_Menu/README_ESP.md) |

---

## Primeros Pasos
```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
```
El repositorio supera 1 GB. Para descargar una sola carpeta:

```bash
git clone --filter=blob:none --sparse https://github.com/FacundoCostarelli/University_Projects.git
cd University_Projects
git sparse-checkout set "Cplusplus_Pulse_Oximeter"
```
En Windows, algunas rutas son largas. Si el checkout falla, ejecutar antes `git config --global core.longpaths true`.

---

## Licencia
Licenciado bajo la [Licencia Pública General GNU v3.0](LICENSE), salvo el material de terceros (hojas de datos, guías de cátedra, archivos de fabricantes), que conserva sus propios términos.

---

## Autor
Facundo Costarelli, estudiante de Ingeniería Electrónica en la UTN BA. Algunos proyectos se realizaron en grupo; sus integrantes figuran en cada informe.
