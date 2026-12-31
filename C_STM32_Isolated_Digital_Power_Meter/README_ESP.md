# Vatímetro Digital Aislado con STM32

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Instrumento que mide cuánta energía eléctrica usa una carga y qué tan bien la usa: tensión, corriente, potencia activa, reactiva y aparente, factor de potencia y distorsión armónica. Se probó con cargas reales, entre ellas un generador undimotriz (energía de las olas), y se comparó con un analizador comercial. Proyecto grupal de Medidas Electrónicas I, Ingeniería Electrónica, UTN BA, 2026.

[![El vatímetro midiendo una amoladora](Images/Video_4_Angle_Grinder.jpg)](https://www.youtube.com/watch?v=CGc5pDABTiY)

*El equipo midiendo una amoladora. Hacé clic en la imagen para abrir el video.*

**Para empezar:** el [informe final](Project/docs/reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) cuenta todo el desarrollo, y el [artículo](Project/docs/paper/power_meter_paper.pdf) lo resume en 16 páginas.

---

## Tabla de Contenidos
1. [El proyecto en un minuto](#el-proyecto-en-un-minuto)
2. [Videos de demostración](#videos-de-demostración)
3. [Cómo funciona](#cómo-funciona)
4. [Hardware](#hardware)
5. [Visor de PC](#visor-de-pc)
6. [Resultados](#resultados)
7. [Habilidades](#habilidades)
8. [Contenido de la carpeta](#contenido-de-la-carpeta)
9. [Instalación y Uso](#instalación-y-uso)
10. [Problemas Comunes](#problemas-comunes)
11. [Licencia](#licencia)
12. [Autores](#autores)
13. [Reconocimientos](#reconocimientos)

---

## El proyecto en un minuto
Multiplicar volts por amperes solo es correcto con cargas simples. Los motores, las fuentes conmutadas y los variadores desfasan y deforman la corriente, y una parte de lo que circula por los cables no hace trabajo útil. Este instrumento muestrea ambas señales y separa cada componente, según la norma IEEE 1459.

| | |
| :--- | :--- |
| **Qué mide** | Tensión y corriente eficaces, frecuencia, potencia activa (P), aparente (S), reactiva (Q1), no activa (N) y de distorsión (D), factor de potencia y THD hasta el armónico 40 |
| **Tensión** | 4 rangos activos, hasta 100 V de pico |
| **Corriente** | Pinza SCT013-100, hasta 8 A eficaces, sin cortar el cable |
| **Seguridad** | El lado de medición y el microcontrolador están aislados eléctricamente |
| **Visualización** | Pantalla TFT con 3 páginas y una aplicación para la PC |

---

## Videos de demostración
Hacé clic en una imagen para abrir la primera parte de cada ensayo. La [lista completa](https://www.youtube.com/playlist?list=PLBQY6S1aQId4) tiene los 25 videos. Los subtítulos en español están en la tabla de abajo. El texto entre corchetes describe la imagen.

| Canal de tensión, 9 V | Canal de tensión, ±15 V |
| :---: | :---: |
| [![Canal de tensión, 9 V](Images/Video_1_Voltage_Channel_9V.jpg)](https://www.youtube.com/watch?v=kMa2PcxsMpk) | [![Canal de tensión, 15 V](Images/Video_2_Voltage_Channel_15V.jpg)](https://www.youtube.com/watch?v=nJlI8Z9zBPI) |
| **Autotransformador** | **Amoladora** |
| [![Autotransformador](Images/Video_3_Autotransformer.jpg)](https://www.youtube.com/watch?v=tvnULchhOMw) | [![Amoladora](Images/Video_4_Angle_Grinder.jpg)](https://www.youtube.com/watch?v=CGc5pDABTiY) |
| **Bomba de vacío** | **Generador undimotriz en vacío** |
| [![Bomba de vacío](Images/Video_5_Vacuum_Pump.jpg)](https://www.youtube.com/watch?v=sKpFBPDF8dY) | [![Generador en vacío](Images/Video_6_Generator_No_Load.jpg)](https://www.youtube.com/watch?v=YyKnEdaqTOw) |
| **Generador undimotriz con carga** | **Generador, cargas en paralelo** |
| [![Generador con carga](Images/Video_7_Generator_Loaded.jpg)](https://www.youtube.com/watch?v=LYSmOY5JejM) | [![Generador con cargas en paralelo](Images/Video_8_Generator_Parallel_Load.jpg)](https://www.youtube.com/watch?v=JFyl4CzpoXg) |

**Todos los videos del informe:**

| Ensayo | Partes del video | Subtítulos en español |
| :--- | :--- | :--- |
| Canal de tensión, 9 V | [1](https://www.youtube.com/watch?v=kMa2PcxsMpk) · [2](https://www.youtube.com/watch?v=0vgHDCKhj8A) | [1](Subtitles/ESP_Voltage_Channel_9V_1.srt) · [2](Subtitles/ESP_Voltage_Channel_9V_2.srt) |
| Canal de tensión, ±15 V | [1](https://www.youtube.com/watch?v=nJlI8Z9zBPI) · [2](https://www.youtube.com/watch?v=2lBBs8xOWNQ) | [1](Subtitles/ESP_Voltage_Channel_15V_1.srt) · [2](Subtitles/ESP_Voltage_Channel_15V_2.srt) |
| Autotransformador | [1](https://www.youtube.com/watch?v=tvnULchhOMw) · [2](https://www.youtube.com/watch?v=eostca4KF6w) · [3](https://www.youtube.com/watch?v=NlyEYO-VAcw) | [1](Subtitles/ESP_Autotransformer_1.srt) · [2](Subtitles/ESP_Autotransformer_2.srt) · [3](Subtitles/ESP_Autotransformer_3_Current_Channel.srt) |
| Amoladora | [1](https://www.youtube.com/watch?v=CGc5pDABTiY) · [2](https://www.youtube.com/watch?v=LfaIruNX5XU) | [1](Subtitles/ESP_Angle_Grinder_1.srt) · [2](Subtitles/ESP_Angle_Grinder_2.srt) |
| Bomba de vacío | [1](https://www.youtube.com/watch?v=sKpFBPDF8dY) | [1](Subtitles/ESP_Vacuum_Pump.srt) |
| Generador en vacío | [1](https://www.youtube.com/watch?v=YyKnEdaqTOw) · [2](https://www.youtube.com/watch?v=b0W6f3tVLWg) | [1](Subtitles/ESP_Generator_No_Load_1.srt) · [2](Subtitles/ESP_Generator_No_Load_2.srt) |
| Generador, parámetros en vacío | [1](https://www.youtube.com/watch?v=ELGxzYQPoog) · [2](https://www.youtube.com/watch?v=pT-vnkBlEys) · [3](https://www.youtube.com/watch?v=3DPyYT0ZaY4) · [4](https://www.youtube.com/watch?v=kUCh1VGW1hM) | [1](Subtitles/ESP_Generator_No_Load_Parameters_1.srt) · [2](Subtitles/ESP_Generator_No_Load_Parameters_2.srt) · [3](Subtitles/ESP_Generator_No_Load_Parameters_3.srt) · [4](Subtitles/ESP_Generator_No_Load_Parameters_4.srt) |
| Generador con carga | [1](https://www.youtube.com/watch?v=LYSmOY5JejM) · [2](https://www.youtube.com/watch?v=ots9gCKZuLY) · [3](https://www.youtube.com/watch?v=2j1GDwEMALw) · [4](https://www.youtube.com/watch?v=fS5sVhQFJSE) · [5](https://www.youtube.com/watch?v=gxxaWHIiYY0) · [6](https://www.youtube.com/watch?v=c4NDRS_irtc) | [1](Subtitles/ESP_Generator_With_Load_1.srt) · [2](Subtitles/ESP_Generator_With_Load_2.srt) · [3](Subtitles/ESP_Generator_With_Load_3.srt) · [4](Subtitles/ESP_Generator_With_Load_4.srt) · [5](Subtitles/ESP_Generator_With_Load_5.srt) · [6](Subtitles/ESP_Generator_With_Load_6.srt) |
| Generador, cargas en paralelo | [1](https://www.youtube.com/watch?v=JFyl4CzpoXg) · [2](https://www.youtube.com/watch?v=vaxLpj8ECEM) · [3](https://www.youtube.com/watch?v=f2PAxEcOWUQ) | [1](Subtitles/ESP_Generator_Parallel_Loads_1.srt) · [2](Subtitles/ESP_Generator_Parallel_Loads_2.srt) · [3](Subtitles/ESP_Generator_Parallel_Loads_3.srt) |

---

## Cómo funciona

```mermaid
flowchart LR
    V[Tensión] --> R[Selector<br/>de rango]
    R --> ISO[Aislación óptica<br/>IL300]
    C[Corriente] --> CT[Pinza<br/>SCT013-100]
    CT --> F[Amplificador<br/>y filtro]
    ISO --> ADC[Dos ADC simultáneos<br/>10 000 muestras/s]
    F --> ADC
    ADC --> M[STM32F446RE<br/>potencias y armónicos]
    M --> TFT[Pantalla TFT<br/>3 páginas]
    M -- UART --> PC[Visor de PC]
```

1. **Aislación.** La tensión pasa al lado del microcontrolador en forma de luz, por un optoacoplador lineal. Si algo falla del lado de medición, esa barrera protege al usuario y a la PC.
2. **Muestreo simultáneo.** Dos conversores toman la tensión y la corriente en el mismo instante. Un retardo entre ellas se leería como un factor de potencia falso. La diferencia medida es de 29 ns.
3. **Cálculo.** El microcontrolador obtiene los valores eficaces, las potencias y los armónicos.
4. **Comunicación.** Los datos viajan a la PC en paquetes con detección de errores (COBS + CRC-16), a 921 600 baudios.

---

## Hardware

| Placa analógica | Gabinete y pantalla |
| :---: | :---: |
| ![Placa analógica](Images/02_AFE_Board.jpg) | ![Gabinete y pantalla](Images/05_Enclosure_And_Screen.jpg) |

![Esquemático del canal de tensión](Images/06_Schematic.png)

*Canal de tensión en KiCad. La línea vertical de trazos es la barrera de aislación: a la izquierda está el lado de medición.*

---

## Visor de PC
![Visor de PC](Images/01_PC_Viewer.png)

*Pantalla de una versión temprana del visor, con el canal de tensión solamente. La versión actual agrega corriente, potencias y armónicos.*

Aplicación en Python y PyQt6 que muestra las formas de onda y las mediciones en tiempo real. Avisa si se pierden paquetes, si se desconecta el equipo o si la frecuencia sale de rango, y nunca muestra un valor viejo como si fuera nuevo.

---

## Resultados

| Ensayo | Resultado |
| :--- | :--- |
| Instrumento de referencia | Analizador Fluke 435-II |
| Prueba continua de 30 minutos | 140 622 bloques recibidos, ninguno perdido |
| Error de tensión, escala de 100 V | Menor que 0,24 % en los 12 puntos medidos, después de calibrar |
| Incertidumbre expandida (k = 2) | Tensión: 2,0 % a fondo de escala. Corriente: cerca de 4,2 % a 8 A, limitada por la pinza de referencia |
| Amoladora, bomba de vacío y capacitor | Tensión, corriente y potencia compatibles con la referencia (\|En\| < 1) |
| Diferencia entre los dos instantes de muestreo | 29 ns |

| Comparación con el Fluke 435-II | Ensayo en el generador undimotriz |
| :---: | :---: |
| ![Comparación con el Fluke](Images/03_Bench_Fluke_Comparison.jpg) | ![Generador undimotriz](Images/04_Wave_Energy_Generator.jpg) |

![Calibración de tensión](Images/07_Voltage_Calibration.png)

*Calibración del canal de tensión. Arriba, el valor medido contra el de referencia. Abajo, el error que queda en cada escala.*

**Limitaciones:** es un prototipo educativo sin certificación de seguridad eléctrica, y los instrumentos de referencia tenían la calibración vencida. El rango de tensión llega a 100 V de pico, así que **no debe conectarse directamente a la red de 220 V**. La pinza no mide corriente continua.

---

## Habilidades
- Diseño analógico con aislación galvánica y acondicionamiento de señales de bajo nivel.
- Muestreo simultáneo con DMA y cálculo de potencias y armónicos en un microcontrolador.
- Metrología: calibración, balance de incertidumbre y comparación con un instrumento de referencia.
- Diseño de un protocolo de comunicación con detección de errores.
- Aplicación de escritorio en Python y PyQt6, con pruebas automáticas.

---

## Contenido de la carpeta

| Carpeta | Contenido |
| :--- | :--- |
| [firmware/stm32-f446re-power-meter](Project/firmware/stm32-f446re-power-meter) | Firmware del STM32: adquisición, cálculo, pantalla y comunicación, con sus pruebas |
| [software/uart_adc_viewer](Project/software/uart_adc_viewer) | Visor de PC en Python, simulador y pruebas |
| [hardware/IL300_Isolated_AFE](Project/hardware/IL300_Isolated_AFE) | Placa analógica en KiCad: R01 (fabricada) y R02 (revisión siguiente), con lista de materiales |
| [hardware/analog-front-end](Project/hardware/analog-front-end) | Primer prototipo y simulaciones en LTspice, con [notas de los comandos usados](Project/hardware/analog-front-end/simulations/reference/README.md) |
| [hardware/enclosure](Project/hardware/enclosure) | Gabinete para impresión 3D |
| [docs/calibration](Project/docs/calibration) | Protocolos, datos e informes de calibración |
| [docs/testing](Project/docs/testing) | Guías de ensayo y fotos de las pruebas |
| [docs/status](Project/docs/status) | Bitácora de avance e informes de ensayo |
| [purchasing](Project/purchasing) | Compras y costo de los componentes |
| [Subtitles](Subtitles) | Subtítulos de los videos, en español e inglés |
| [Images](Images) | Imágenes de este documento |

**Documentos principales:**

| Documento | Español | Inglés |
| :--- | :--- | :--- |
| Informe final | [144 páginas](Project/docs/reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) | [142 páginas](Project/docs/reports/ENG_Final_Report_ME1_G5_2026.pdf) |
| Artículo en formato IEEE | [16 páginas](Project/docs/paper/power_meter_paper.pdf) | [15 páginas](Project/docs/paper/ENG_power_meter_paper.pdf) |
| Manual de usuario | [12 páginas](Project/docs/manuals/manual_usuario_vatimetro.pdf) | [12 páginas](Project/docs/manuals/ENG_user_manual_power_meter.pdf) |
| Manual técnico de diseño, calibración y mantenimiento | [17 páginas](Project/docs/manuals/manual_reservado_interno_vatimetro.pdf) | [17 páginas](Project/docs/manuals/ENG_internal_technical_manual_power_meter.pdf) |
| Manual comercial, con análisis económico | [11 páginas](Project/docs/manuals/manual_comercial_vatimetro.pdf) | [11 páginas](Project/docs/manuals/ENG_commercial_manual_power_meter.pdf) |
| Guía de desarrollo del proyecto | [README](Project/README.md) | [README](Project/README_ENG.md) |
| Guía del firmware | [README](Project/firmware/stm32-f446re-power-meter/README.md) | [README](Project/firmware/stm32-f446re-power-meter/README_ENG.md) |
| Guía del visor de PC | [README](Project/software/uart_adc_viewer/README.md) | [README](Project/software/uart_adc_viewer/README_ENG.md) |
| Anteproyecto | [5 páginas](Project/docs/reports/AnteProyecto%20-%20ME1%20-%202026.pdf) | [5 páginas](Project/docs/reports/UTN_Academic_Project_Preliminary_Report_ME1_2026.pdf) |
| Primera entrega, versión 1 | [48 páginas](Project/docs/reports/1era_Entrega_Proyecto_ME1_G5_2026.pdf) | [48 páginas](Project/docs/reports/ENG_1st_Delivery_ME1_G5_2026.pdf) |
| Primera entrega, versión 2 | [59 páginas](Project/docs/reports/1era_Entrega_Proyecto_ME1_G5_2026_v2.pdf) | [55 páginas](Project/docs/reports/ENG_1st_Delivery_ME1_G5_2026_v2.pdf) |
| Documentación preliminar de la placa R01 | [Word](Project/docs/reports/Documentacion_Preliminar_PCB_R01.docx) | [Word](Project/docs/reports/ENG_Preliminary_Documentation_PCB_R01.docx) |
| **Presentación final, diciembre de 2026** | [31 diapositivas](Project/docs/reports/presentaciones/Presentacion_Final_Vatimetro_2026.pdf) y [PowerPoint](Project/docs/reports/presentaciones/Presentacion_Final_Vatimetro_2026.pptx) | [31 diapositivas](Project/docs/reports/presentaciones/ENG_Final_Presentation_Power_Meter_2026.pdf) y [PowerPoint](Project/docs/reports/presentaciones/ENG_Final_Presentation_Power_Meter_2026.pptx) |
| Presentación del proyecto, septiembre de 2026 | [55 diapositivas](Project/docs/reports/presentaciones/V2_Final_Vatimetro_Undimotriz.pptx.pdf) | [55 diapositivas](Project/docs/reports/presentaciones/ENG_V2_Power_Meter_Presentation_Undimotriz.pdf) |
| Presentación extendida, versión anterior | [43 diapositivas](Project/docs/reports/presentaciones/Gemini_Vat%C3%ADmetro%20de%20Precisi%C3%B3n%20%28Extendido%29.pptx) | [43 diapositivas](Project/docs/reports/presentaciones/ENG_Precision_Power_Meter_Extended.pptx) |
| Esquemático de la placa R01 | [4 páginas](Project/hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.pdf) | Mismo archivo |

Los comentarios del código están en español e inglés. La bitácora y las notas internas de trabajo están solo en español.

Las hojas de datos, normas y tesis de terceros no se copian: sus listas están en [datasheets](Project/docs/datasheets/README.md) y [papers](Project/docs/papers/README.md).

---

## Instalación y Uso

**Requisitos Previos:** [Python](https://www.python.org/) 3.12 o posterior.

1. Cloná el repositorio y abrí el visor:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_STM32_Isolated_Digital_Power_Meter/Project/software/uart_adc_viewer"
pip install -r requirements.txt
python app.py
```

2. Sin el instrumento, en Linux o macOS, el simulador crea un puerto virtual con tres señales senoidales:

```bash
python -m tools.simulator
```

3. Elegí el puerto que muestra el simulador, 921 600 baudios, y presioná **Conectar**.

4. Para el firmware, importá `Project/firmware/stm32-f446re-power-meter` en [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html), compilá en modo *Release* y grabá la placa NUCLEO-F446RE.
5. Para la placa, abrí `Project/hardware/IL300_Isolated_AFE/R01/IL300_Isolated_AFE_R01.kicad_pro` en [KiCad](https://www.kicad.org/) 10.

---

## Problemas Comunes
1. **El simulador no arranca en Windows:** Windows no tiene puertos virtuales. Instalá un par con una herramienta como com0com y ejecutá `python -m tools.simulator --port COM10`.
2. **No aparece el puerto:** presioná *Actualizar puertos* y revisá el driver de la placa.

---

## Licencia
- **Visor de PC:** Licencia Pública General GNU v3.0. Ver su [LICENSE](Project/software/uart_adc_viewer/LICENSE).
- **Firmware, hardware y documentación:** todos los derechos reservados por el Grupo 5. Se publican con autorización del grupo para consulta. Para reutilizarlos hace falta su permiso: ver [LICENSE](Project/LICENSE).
- **Componentes de terceros:** conservan sus licencias. Ver los [avisos](Project/THIRD_PARTY_NOTICES.md).

---

## Autores
Grupo 5, curso R4053:
- [Enzo Nicolás Belmonte](https://github.com/ebelmonteutn)
- Facundo Lautaro Costarelli
- Francisco Javier Germaniez
- Diego Nicolás González

---

## Reconocimientos
- Cátedra de Medidas Electrónicas I, UTN BA.

**Abreviaturas:** ADC: conversor analógico-digital. COBS: codificación que delimita paquetes de datos. CRC: verificación de redundancia cíclica. RMS: valor eficaz. THD: distorsión armónica total. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
