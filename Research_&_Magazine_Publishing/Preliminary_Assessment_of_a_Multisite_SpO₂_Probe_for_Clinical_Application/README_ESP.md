# Evaluación Preliminar de una Sonda SpO₂ Multisitio para Aplicación Clínica (nFISIO)

[![DOI](https://img.shields.io/badge/DOI-10.1007%2F978--3--032--06401--1__33-blue.svg)](https://doi.org/10.1007/978-3-032-06401-1_33)
[![Print ISBN](https://img.shields.io/badge/Print_ISBN-978--3--032--06400--4-lightgrey.svg)](#978-3-032-06400-4)
[![Online ISBN](https://img.shields.io/badge/Online_ISBN-978--3--032--06401--1-lightgrey.svg)](#978-3-032-06401-1)
[![Conference](https://img.shields.io/badge/Congress-SABI_2025-success.svg)](https://sabi.org.ar/congresos/)

🎥 **Video de la presentación en el SABI 2025:**

[![Presentación en el congreso SABI 2025](https://img.youtube.com/vi/1K4XcBGGPJE/hqdefault.jpg)](https://www.youtube.com/watch?v=1K4XcBGGPJE)

Subtítulos en inglés: [ENG_SABI_2025_Presentation.srt](Subtitles/ENG_SABI_2025_Presentation.srt)

Diapositivas: [español](Paper_85_Costarelli&Contreras.pptx) · [inglés](ENG_Paper_85_Costarelli&Contreras.pptx)

## 📌 Resumen del Proyecto
La saturación periférica de oxígeno (SpO₂) es un parámetro no invasivo clave para evaluar la oxigenación sistémica. Aunque la oximetría de pulso en el dedo es el estándar clínico, su fiabilidad suele verse comprometida por artefactos de movimiento, mala perfusión periférica y factores anatómicos.

Este repositorio documenta la arquitectura, metodología y resultados preliminares del proyecto **nFISIO**: una sonda de diseño propio en forma de lápiz que permite la adquisición de datos de SpO₂ desde territorios arteriales alternativos (cuello, lóbulo de la oreja y muñeca), ofreciendo una alternativa robusta para entornos clínicos de alta exigencia.

## 🛠️ Arquitectura de Hardware y Software
El dispositivo nFISIO es inalámbrico y autónomo, e integra:
* **Microcontrolador:** STM32F103 (STMicroelectronics) para la adquisición y procesamiento de datos en tiempo real.
* **Sensor:** MAX30102 (Analog Devices) con LEDs Rojo (650-670 nm) e Infrarrojo (870-900 nm).
* **Conectividad:** Módulo Bluetooth HC-05 para transmisión inalámbrica.
* **Visualización:** Pantalla OLED monocromática de 0.96 pulgadas (128x64 px) vía I2C.
* **Carcasa:** Diseño ergonómico impreso en 3D (ABS mediante FDM para la estructura principal y resina para la cápsula del sensor, garantizando un buen acople óptico).
* **Interfaz de Software:** Interfaz gráfica de usuario multiplataforma desarrollada en **Qt (v5.13)** con la biblioteca QCustomPlot para visualización en tiempo real y almacenamiento en formato .csv.

![Sonda nFISIO](Images/nFISIO_Probe.png)
*La sonda nFISIO con la medición en pantalla. Figura 1 del artículo (Contreras et al., 2025, DOI 10.1007/978-3-032-06401-1_33).*

![Interfaz de adquisición](Images/Acquisition_Interface.png)
*Interfaz en Qt con las señales de los LEDs rojo e infrarrojo y el valor de SpO₂. Detalle de la figura 2 del artículo (Contreras et al., 2025, DOI 10.1007/978-3-032-06401-1_33).*

## 📊 Resultados Preliminares
El dispositivo fue evaluado en 16 sujetos, comparando las mediciones del cuello, lóbulo de la oreja, brazo, muñeca y dedo con un oxímetro de pulso comercial.
* **Métricas de Error:** Error Absoluto Medio (MAE): 1.51%, Error Cuadrático Medio (MSE): 2.98%, Raíz del Error Cuadrático Medio (RMSE): 1.73%.
* **Conclusión:** Los hallazgos demuestran la viabilidad de obtener señales consistentes de SpO₂ desde ubicaciones alternativas bajo diversas condiciones fisiológicas, mitigando artefactos mediante la redundancia multisitio.

![SpO₂ por sitio de medición](Images/SpO2_By_Measurement_Site.png)
*Distribución de SpO₂ en dedo, muñeca, antebrazo, cuello y lóbulo de la oreja. Figura 3 del artículo (Contreras et al., 2025, DOI 10.1007/978-3-032-06401-1_33).*

## 👥 Autores
* Nahuel Contreras¹, Facundo Costarelli¹, Maximiliano Montenegro¹, Martín De Luca¹, Diego E. Nuñez², Ricardo L. Armentano¹, Leandro J. Cymberknop¹
* *¹ Universidad Tecnológica Nacional, Facultad Regional Buenos Aires, Grupo de Investigación y Desarrollo en Bioingeniería (GIBIO).*
* *² Servicio de Kinesiología, Hospital Municipal San José, Buenos Aires, Argentina.*

---
*Publicado en Springer Nature Switzerland (Oct 2025).*