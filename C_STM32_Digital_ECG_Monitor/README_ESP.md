# Monitor de ECG Digital con STM32 y FreeRTOS

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Monitor portátil que toma la actividad eléctrica del corazón con tres electrodos, la filtra en tiempo real y muestra el trazo, la frecuencia cardíaca y las medidas principales de cada latido. También graba en una tarjeta microSD y envía los datos por USB a una aplicación de PC. Proyecto integrador de Técnicas Digitales II, Ingeniería Electrónica, UTN BA, 2026.

![Monitor de ECG montado en su shield](Images/01_Monitor_On_Shield.jpg)

*Equipo final: sensor AD8232 (izquierda) y pantalla TFT sobre la placa diseñada en KiCad. La NUCLEO-F446RE va montada debajo.*

> **Prototipo educativo.** No es un dispositivo médico y no debe usarse para diagnosticar. No tiene aislación galvánica, así que al conectarlo a una persona hay que usarlo con una notebook a batería.

---

## Tabla de Contenidos
1. [El proyecto en un minuto](#el-proyecto-en-un-minuto)
2. [Videos de demostración](#videos-de-demostración)
3. [Cómo funciona](#cómo-funciona)
4. [Pantallas y aplicación de PC](#pantallas-y-aplicación-de-pc)
5. [Resultados](#resultados)
6. [Problemas resueltos](#problemas-resueltos)
7. [Habilidades](#habilidades)
8. [Contenido de la carpeta](#contenido-de-la-carpeta)
9. [Instalación y Uso](#instalación-y-uso)
10. [Problemas Comunes](#problemas-comunes)
11. [Contribución](#contribución)
12. [Licencia](#licencia)
13. [Autores](#autores)
14. [Reconocimientos](#reconocimientos)

---

## El proyecto en un minuto
El corazón genera una señal de alrededor de una milésima de volt, mezclada con interferencia de la red eléctrica, ruido muscular y movimiento. El equipo tiene que amplificarla, limpiarla, reconocer cada latido y, sobre todo, **no mostrar una frecuencia cardíaca falsa cuando la señal es mala**.

| | |
| :--- | :--- |
| **Qué mide** | Frecuencia cardíaca, intervalo R-R, duración del QRS, amplitud de la onda R y variación del ritmo |
| **Hardware** | STM32F446RE a 84 MHz, frente analógico AD8232, TFT ILI9341 de 2,4", teclado de 4 teclas, microSD y USB |
| **Software** | Firmware en C con FreeRTOS y CMSIS-DSP, y aplicación de PC en Python |
| **Mecánica** | Shield de una cara de 100 × 100 mm hecho en KiCad. Gabinete diseñado en FreeCAD, todavía sin imprimir |
| **Costo** | Unos USD 93 |

---

## Videos de demostración
Hacé clic en una imagen para abrir el video en YouTube.

**En español** ([lista de reproducción](https://www.youtube.com/playlist?list=PLdCtHrkuLYBw)):

| 01 Colocación de los electrodos (1:19) | 02 Teclado, menús e interfaz de PC (11:59) |
| :---: | :---: |
| [![01 Colocación de los electrodos](Images/Video_4_Electrode_Placement.jpg)](https://www.youtube.com/watch?v=OPeWd9hZrCo) | [![02 Teclado, menús e interfaz de PC](https://img.youtube.com/vi/v5r72WA0Xzk/maxresdefault.jpg)](https://www.youtube.com/watch?v=v5r72WA0Xzk) |
| **03 Insumos y preparación (2:07)** | **04 Equipo, microSD e interfaz de PC (4:04)** |
| [![03 Insumos y preparación](https://img.youtube.com/vi/NZqdFWHR8pU/maxresdefault.jpg)](https://www.youtube.com/watch?v=NZqdFWHR8pU) | [![04 Equipo, microSD e interfaz de PC](https://img.youtube.com/vi/bzNfFt1gf0E/maxresdefault.jpg)](https://www.youtube.com/watch?v=bzNfFt1gf0E) |
| **05 Equipo sobre el shield (0:39)** | **06 USB como HID, sin puerto COM (2:31)** |
| [![05 Equipo sobre el shield](Images/Video_5_Equipment_On_Shield.jpg)](https://www.youtube.com/watch?v=vDCJLUjAvZQ) | [![06 USB como HID, sin puerto COM](https://img.youtube.com/vi/qqE6gA-ZsUk/maxresdefault.jpg)](https://www.youtube.com/watch?v=qqE6gA-ZsUk) |
| **07 microSD, parte 1: grabación (2:12)** | **08 microSD, parte 2: lectura (2:18)** |
| [![07 microSD, parte 1: grabación](https://img.youtube.com/vi/vyzX6hb3i48/maxresdefault.jpg)](https://www.youtube.com/watch?v=vyzX6hb3i48) | [![08 microSD, parte 2: lectura](https://img.youtube.com/vi/9oG5k7-r5pc/maxresdefault.jpg)](https://www.youtube.com/watch?v=9oG5k7-r5pc) |

**En inglés** ([lista de reproducción](https://www.youtube.com/playlist?list=PLTE4PkWQHF54)):

| 01 Electrode placement (2:09) | 02 Keypad, menus and PC interface (12:02) |
| :---: | :---: |
| [![01 Electrode placement](Images/Video_4_Electrode_Placement.jpg)](https://www.youtube.com/watch?v=5Jjcu_wGMfg) | [![02 Keypad, menus and PC interface](https://img.youtube.com/vi/F6AOVSfcDJI/maxresdefault.jpg)](https://www.youtube.com/watch?v=F6AOVSfcDJI) |
| **03 USB as HID, no COM port (2:34)** |  |
| [![03 USB as HID, no COM port](https://img.youtube.com/vi/6DbPvxfxPOg/maxresdefault.jpg)](https://www.youtube.com/watch?v=6DbPvxfxPOg) |  |

**Subtítulos en español de los videos 01 a 05:** [colocación de electrodos](Subtitles/ESP_Video_4_Electrode_Placement.srt) · [teclado y menús](Subtitles/ESP_Video_2_Keypad_Menus_PC.srt) · [insumos](Subtitles/ESP_Video_3_Supplies.srt) · [equipo y PC](Subtitles/ESP_Video_1_Equipment_microSD_PC.srt) · [equipo sobre el shield](Subtitles/ESP_Video_5_Equipment_On_Shield.srt)

---

## Cómo funciona

```mermaid
flowchart LR
    P[3 electrodos] --> A[AD8232<br/>ganancia ≈ 1100<br/>0,5 a 40 Hz]
    A --> B[ADC 2 kHz + DMA<br/>promedio de 8<br/>250 Hz]
    B --> C[Filtros digitales<br/>pasa-altos 0,5 Hz<br/>FIR 43 Hz]
    C --> D[Detector de latidos<br/>Pan-Tompkins /<br/>Hamilton-Tompkins]
    D --> Q{¿La señal<br/>es confiable?}
    Q -- sí --> E[Muestra la frecuencia]
    Q -- no --> F["Muestra ---"]
    C --> G[Pantalla TFT]
    C --> H[microSD, archivo CSV]
    C --> I[USB a la PC]
```

**1. Adquisición.** El ADC toma 2000 muestras por segundo sin ocupar al procesador (DMA). Promediar cada 8 muestras baja el ruido y deja 250 muestras por segundo.

**2. Filtrado.** Un pasa-altos elimina el movimiento lento de la línea de base. Después el usuario elige entre un filtro FIR de fase lineal de 83 coeficientes, que atenúa 59 dB los 50 Hz de la red sin deformar la onda, y un filtro notch + IIR.

![Respuesta en frecuencia de los filtros](Images/08_Filter_Responses.png)

*Respuesta de cada etapa: promediado, pasa-altos, pasa-bajos (FIR contra IIR) y la banda usada solo para detectar latidos.*

**3. Detección de latidos.** La señal pasa por cuatro etapas hasta que cada latido queda como un pulso claro, que se compara con un umbral adaptativo.

![Etapas del detector de latidos](Images/09_QRS_Detection_Stages.png)

*Del ECG filtrado a los latidos detectados (líneas rojas), con un registro real.*

**4. Control de calidad.** Cada latido se compara con la forma promedio de los anteriores. Si no se parecen, el equipo muestra `---` en lugar de un número.

### Tareas de tiempo real

| Tarea de FreeRTOS | Prioridad | Función |
| :--- | :---: | :--- |
| DSP | 40 | Filtros y detección de latidos |
| Teclado | 32 | Lectura de las 4 teclas |
| Pantalla | 24 | Trazo, parámetros y menús |
| USB | 20 | Datos a la PC |
| microSD | 16 | Grabación en CSV, unos 25 MB por hora |

La señal tiene la prioridad más alta: ni una tarjeta lenta ni un menú interrumpen la medición. En el peor caso, el procesamiento usa 1,6 ms de cada 100 ms (1,6 % de la CPU). El programa ocupa 113 KB de Flash (22 %) y 54 KB de RAM (42 %).

---

## Pantallas y aplicación de PC

![Pantallas del equipo](Images/03_Device_Screens.jpg)

*Medición, menús de ganancia, filtro, grabación y alarmas, y pantalla de diagnóstico.*

| Señal limpia | Señal con ruido |
| :---: | :---: |
| ![Interfaz de PC con señal limpia](Images/04_PC_Interface.png) | ![Interfaz de PC con ruido](Images/05_PC_Interface_Noise.png) |

*La aplicación en Python muestra la señal en vivo por USB HID, sin drivers ni puerto COM, o abre los registros de la microSD. Con ruido, no inventa valores.*

---

## Resultados

| Ensayo | Resultado |
| :--- | :--- |
| Registro de 253 s, frecuencia cardíaca | 68 a 87 lpm, mediana 76 |
| Comparación con una Huawei Band 6 | 81 lpm en la pulsera, 76 a 82 lpm en el monitor |
| Firmware contra el recálculo en la PC | Difieren en 2 lpm o menos el 98,8 % del tiempo |
| Duración del QRS | 49 a 72 ms |
| Amplitud de la onda R | 1,34 a 1,77 mV |
| Enlace USB HID, 2 minutos | 1200 bloques en 3184 reportes, sin pérdidas |

**Validación del control de calidad.** Se clasificó un registro con tramos limpios, contactos sueltos y movimiento, y se comparó con la primera versión del detector:

![Validación del índice de calidad](Images/10_Signal_Quality_Validation.png)

*Arriba: señal, con ECG limpio en verde, sin ECG en gris y artefactos en rojo. Medio: el primer detector siempre muestra un valor, incluso con ruido. Abajo: el actual solo lo muestra con señal limpia.*

| Tramo | Frecuencia errónea, primer detector | Frecuencia errónea, detector actual | Tiempo con valor, detector actual |
| :--- | :---: | :---: | :---: |
| ECG limpio | 3,2 % | 0 % | 82 % |
| Sin ECG | 78,6 % | No muestra nada | 0 % |
| Artefactos | 54,9 % | 0 % | 18 % |

**Limitaciones:** la comparación se hizo con una pulsera y no con un electrocardiógrafo certificado, sobre pocos registros.

---

## Problemas resueltos

| Problema | Causa | Solución |
| :--- | :--- | :--- |
| Se perdía la mitad de las muestras | Se procesaba una sola mitad del buffer del DMA si llegaban dos avisos juntos | Procesar ambas mitades en orden y contar los eventos |
| El programa se colgaba al mostrar números | `sprintf` con `%f` desbordaba la pila de una tarea | Más pila, control de desborde de FreeRTOS y textos sin `printf` |
| La PC no reconocía el USB | El USB exige 48 MHz con ±0,25 % de precisión | Reloj de 8 MHz del ST-LINK, con respaldo automático |
| Frecuencia cardíaca falsa | Umbral simple que no evaluaba la señal | Detector Hamilton-Tompkins e índice de calidad de señal |
| Ficha USB del shield | Pines intercambiados en la huella | Ficha cableada, documentado para la versión 2 |

---

## Habilidades
- Firmware de tiempo real en C: tareas de FreeRTOS, colas, prioridades y medición de pilas.
- Periféricos: ADC con timer y DMA, SPI, bus paralelo, USB (HID y CDC) y sistema de archivos FatFs.
- Procesamiento digital de señales: filtros FIR e IIR, decimación y detección de latidos con CMSIS-DSP.
- Validación de un algoritmo con datos reales y sintéticos en Python.
- Diseño de esquemático y PCB en KiCad, armado y búsqueda de fallas.
- Documentación técnica: informe y manuales de ingeniería, reparación y usuario.

---

## Contenido de la carpeta

| Carpeta | Contenido |
| :--- | :--- |
| [1_Firmware](1_Firmware) | Proyecto de STM32CubeIDE y archivo `.elf` compilado |
| [2_PC_Software/USB_Interface](2_PC_Software/USB_Interface) | Aplicación de PC, con registros de ejemplo |
| [2_PC_Software/Python_Analysis](2_PC_Software/Python_Analysis) | Filtros, detector y validación en Python, con los datos usados |
| [3_Hardware](3_Hardware) | Shield en KiCad, gabinete en FreeCAD y diagramas de conexión |
| [Documents](Documents) | Informe y manuales, en español e inglés |
| [Subtitles](Subtitles) | Subtítulos de los videos, en español e inglés |

> **Cambio del USB:** a pedido de la cátedra, el USB pasó de puerto COM (CDC) a HID (Human Interface Device). La versión nueva se probó en la placa el 31/12/2026, y los documentos y las capturas están actualizados. Los videos 01 a 05 en español y los videos 01 y 02 en inglés se grabaron antes, con la [versión con puerto COM](https://github.com/FacundoCostarelli/University_Projects/tree/2b4afdf/C_FreeRTOS_Digital_ECG_Monitor).

**Documentos:** [informe final](Documents/01_Informe_final_ECG_TD2_Grupo2.pdf) · [anexo de código](Documents/02_Anexo_codigo_ECG_TD2_Grupo2.pdf) · [manual de ingeniería](Documents/03_Manual_de_ingenieria_ECG_TD2_Grupo2.pdf) · [manual de reparaciones](Documents/04_Manual_de_reparaciones_ECG_TD2_Grupo2.pdf) · [manual de usuario](Documents/05_Manual_de_usuario_ECG_TD2_Grupo2.pdf) · [resumen](Documents/06_Resumen_informe_y_manuales_ECG_TD2_Grupo2.pdf)

**En inglés:** [informe final](Documents/ENG_01_Final_Report_ECG.pdf) · [anexo de código](Documents/ENG_02_Code_Annex_ECG.pdf) · [manual de ingeniería](Documents/ENG_03_Engineering_Manual_ECG.pdf) · [manual de reparaciones](Documents/ENG_04_Repair_Manual_ECG.pdf) · [manual de usuario](Documents/ENG_05_User_Manual_ECG.pdf) · [resumen](Documents/ENG_06_Summary_ECG.pdf)

| Prototipo con módulos | Shield con la placa NUCLEO | Gabinete en FreeCAD |
| :---: | :---: | :---: |
| ![Prototipo midiendo](Images/02_Prototype_Measuring.jpg) | ![Shield con la placa NUCLEO](Images/06_Shield_Bottom_With_Nucleo.jpg) | ![Gabinete](Images/11_Enclosure_CAD.png) |

---

## Instalación y Uso

**Requisitos Previos:** [Python](https://www.python.org/) 3.10 o posterior para la aplicación de PC. [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) y una placa NUCLEO-F446RE para el firmware.

1. Cloná el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_STM32_Digital_ECG_Monitor"
```

2. Probá la aplicación de PC **sin ningún hardware**. Reproduce un registro real:

```bash
cd 2_PC_Software/USB_Interface
pip install -r requirements.txt
python ecg_monitor_usb.py --demo
```

Más detalle en las notas de la [aplicación de PC](2_PC_Software/USB_Interface/LEEME.md) y del [análisis en Python](2_PC_Software/Python_Analysis/LEEME.md).

3. Para cargar el firmware, abrí STM32CubeIDE, elegí *File > Import > Existing Projects into Workspace*, seleccioná `1_Firmware/C_FreeRTOS_Digital_ECG_Monitor_DSP`, compilá y presioná *Run*.
4. Conectá los módulos según el [diagrama de conexión](3_Hardware/Wiring/esquema_conexionado.png) y colocá los electrodos:

![Colocación de los electrodos](Images/07_Electrode_Placement.png)

*Rojo debajo de la clavícula derecha, amarillo debajo de la izquierda y verde en el abdomen inferior izquierdo.*

---

## Problemas Comunes
1. **La pantalla muestra LEAD OFF:** hay un electrodo suelto. Limpiá la piel con alcohol y cambiá el electrodo.
2. **La pantalla muestra RUIDO:** quedate quieto, alejate de cargadores y desenchufá la notebook de la red.
3. **Ruta demasiado larga al clonar en Windows:** ejecutá `git config --global core.longpaths true`.
4. **El shield no funciona con USB:** la versión 1 tiene un error de huella. Leé sus [notas](3_Hardware/PCB_Shield/LEEME.md) antes de fabricarla.

---

## Contribución
Las contribuciones son bienvenidas: hacé un fork del repositorio, creá una rama, guardá tus cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE). El código de terceros conserva sus propios términos: HAL de STM32 (BSD-3-Clause), CMSIS (Apache-2.0), FreeRTOS (MIT), FatFs y la biblioteca USB de ST (SLA0044).

---

## Autores
Grupo 2, curso R4001:
- Facundo Costarelli
- Christian Butkus
- Maximiliano Montenegro, autoría también del driver de la pantalla ILI9341

Repositorio original del grupo: [MaximilianoMontenegro/TD2](https://github.com/MaximilianoMontenegro/TD2).

---

## Reconocimientos
- Cátedra de Técnicas Digitales II, UTN BA.

**Abreviaturas:** ADC: conversor analógico-digital. DMA: acceso directo a memoria. ECG: electrocardiograma. FIR / IIR: respuesta al impulso finita / infinita. QRS: onda principal del latido. RTOS: sistema operativo de tiempo real. TFT: pantalla de transistores de película fina. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
