# Preliminary Assessment of a Multisite SpO₂ Probe for Clinical Application (nFISIO)

[![DOI](https://img.shields.io/badge/DOI-10.1007%2F978--3--032--06401--1__33-blue.svg)](https://doi.org/10.1007/978-3-032-06401-1_33)
[![Print ISBN](https://img.shields.io/badge/Print_ISBN-978--3--032--06400--4-lightgrey.svg)](#978-3-032-06400-4)
[![Online ISBN](https://img.shields.io/badge/Online_ISBN-978--3--032--06401--1-lightgrey.svg)](#978-3-032-06401-1)
[![Conference](https://img.shields.io/badge/Congress-SABI_2025-success.svg)](https://sabi.org.ar/congresos/)

🎥 **SABI 2025 presentation video (in Spanish):**

[![Presentation at the SABI 2025 congress](https://img.youtube.com/vi/1K4XcBGGPJE/hqdefault.jpg)](https://www.youtube.com/watch?v=1K4XcBGGPJE)

English subtitles: [ENG_SABI_2025_Presentation.srt](Subtitles/ENG_SABI_2025_Presentation.srt)

Slides: [English](ENG_Paper_85_Costarelli&Contreras.pptx) · [Spanish](Paper_85_Costarelli&Contreras.pptx)

## 📌 Overview
Peripheral oxygen saturation (SpO₂) is a key non-invasive parameter for assessing systemic oxygenation. While fingertip pulse oximetry remains the clinical standard, its reliability is often compromised by motion artifacts, poor peripheral perfusion, and anatomical factors. 

This repository contains the hardware overview, methodology, and preliminary results of the **nFISIO** project: a custom-designed, pen-like probe that enables SpO₂ data acquisition from alternative arterial territories such as the neck, earlobe, and wrist, offering a robust alternative for high-demand clinical environments.

## 🛠️ Hardware & Software Architecture
The nFISIO device is fully wireless and autonomous, integrating:
* **Microcontroller:** STM32F103 (STMicroelectronics) for real-time data acquisition and processing.
* **Sensor:** MAX30102 (Analog Devices) with Red (650-670 nm) and IR (870-900 nm) LEDs.
* **Connectivity:** HC-05 Bluetooth module for wireless UART transmission.
* **Display:** 0.96-inch monochrome OLED (128x64 px) via I2C for real-time visual feedback.
* **Housing:** Custom ergonomic 3D-printed enclosure (FDM ABS for the main structure, Resin for the sensor housing to ensure optical coupling).
* **Software Interface:** A multi-platform GUI developed with the **Qt framework (v5.13)** and QCustomPlot library for real-time visualization and .csv data storage.

![nFISIO probe](Images/nFISIO_Probe.png)
*The nFISIO probe showing a measurement. Figure 1 of the paper (Contreras et al., 2025, DOI 10.1007/978-3-032-06401-1_33).*

![Acquisition interface](Images/Acquisition_Interface.png)
*Qt interface with the red and infrared LED signals and the SpO₂ value. Detail of figure 2 of the paper (Contreras et al., 2025, DOI 10.1007/978-3-032-06401-1_33).*

## 📊 Preliminary Results
The device was tested on 16 subjects comparing measurements from the neck, earlobe, upper arm, wrist, and fingertip against a commercial pulse oximeter. 
* **Error Metrics:** Mean Absolute Error (MAE): 1.51%, Mean Square Error (MSE): 2.98%, Root Mean Square Error (RMSE): 1.73%.
* **Conclusion:** The findings demonstrate the feasibility of obtaining consistent SpO₂ signals from alternative locations under varied physiological conditions, mitigating artifacts through multi-site redundancy.

![SpO₂ by measurement site](Images/SpO2_By_Measurement_Site.png)
*SpO₂ distribution at the finger, wrist, forearm, neck and earlobe. Figure 3 of the paper (Contreras et al., 2025, DOI 10.1007/978-3-032-06401-1_33).*

## 👥 Authors
* Nahuel Contreras¹, Facundo Costarelli¹, Maximiliano Montenegro¹, Martín De Luca¹, Diego E. Nuñez², Ricardo L. Armentano¹, Leandro J. Cymberknop¹
* *¹ Universidad Tecnológica Nacional, Facultad Regional Buenos Aires, Grupo de Investigación y Desarrollo en Bioingeniería (GIBIO).*
* *² Servicio de Kinesiología, Hospital Municipal San José, Buenos Aires, Argentina.*

---
*Published in Springer Nature Switzerland (Oct 2025).*