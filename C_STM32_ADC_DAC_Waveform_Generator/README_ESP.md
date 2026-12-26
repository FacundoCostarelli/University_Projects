# Generador de Formas de Onda con ADC y DAC en STM32

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Generador de señales hecho con un microcontrolador. Produce ondas triangular, senoidal, cuadrada y diente de sierra, con la amplitud y la frecuencia ajustadas por dos potenciómetros y la forma elegida con un pulsador. También mide la temperatura del chip y prende un LED cuando una tensión supera un límite. Ejercicio individual de Técnicas Digitales II, Ingeniería Electrónica, UTN BA, 2026.

![Las cuatro formas de onda del generador](Images/01_Generated_Waveforms.png)

*Dos períodos de cada forma a máxima amplitud, **calculados** con las mismas fórmulas del firmware. No son capturas de osciloscopio.*

---

## Tabla de Contenidos
1. [Qué hace](#qué-hace)
2. [Cómo funciona](#cómo-funciona)
3. [Especificaciones](#especificaciones)
4. [Decisiones de diseño](#decisiones-de-diseño)
5. [Habilidades](#habilidades)
6. [Contenido de la carpeta](#contenido-de-la-carpeta)
7. [Instalación y Uso](#instalación-y-uso)
8. [Problemas Comunes](#problemas-comunes)
9. [Contribución](#contribución)
10. [Licencia](#licencia)
11. [Autor](#autor)
12. [Reconocimientos](#reconocimientos)

---

## Qué hace
Un generador de funciones es un instrumento básico de cualquier laboratorio de electrónica: produce señales conocidas para probar circuitos. Este proyecto arma uno chico con una placa de desarrollo, dos potenciómetros y muy poco código corriendo en el procesador.

| Control | Efecto |
| :--- | :--- |
| Potenciómetro 1 | Amplitud, de 0 a 3,3 V |
| Potenciómetro 2 | Frecuencia, de 50 Hz a 1 kHz (100 Hz a 2 kHz en el diente de sierra) |
| Pulsador azul (B1) | Cambia la forma: triangular → senoidal → cuadrada → diente de sierra |
| LED verde (LD2) | Se prende cuando el potenciómetro 1 está alto y se apaga cuando está bajo, con un margen entre ambos niveles para que no titile |

---

## Cómo funciona

```mermaid
flowchart LR
    P1[Potenciómetro 1<br/>PA0] --> ADC[ADC1<br/>12 bits]
    P2[Potenciómetro 2<br/>PA1] --> ADC
    T[Sensor interno<br/>de temperatura] --> ADC
    ADC -- DMA --> CPU[Lazo principal<br/>cada 20 ms]
    ADC -- watchdog --> LED[LED LD2]
    B[Pulsador B1] -- interrupción --> CPU
    CPU -- forma y amplitud --> TAB[(Tabla de<br/>100 muestras)]
    CPU -- frecuencia --> TIM[Timer TIM2]
    TIM -- marca el ritmo --> DAC[DAC]
    TAB -- DMA --> DAC
    DAC --> OUT[Salida<br/>PA4]
```

Un período de la señal se guarda en una tabla de 100 números. Un timer marca el ritmo y el DMA lleva cada número al DAC, que lo convierte en una tensión. **El procesador no participa en la generación de la onda**: solo recalcula la tabla o el timer cuando el usuario mueve un control.

La frecuencia depende de un único registro del timer, `ARR`:

$$f = \frac{90\ \text{MHz}}{100 \cdot (ARR + 1)}$$

El código está en [main.c](Program/Core/Src/main.c), comentado en español e inglés.

---

## Especificaciones
Valores de diseño, tomados del firmware:

| Parámetro | Valor |
| :--- | :--- |
| Microcontrolador | STM32F446RE a 180 MHz |
| Resolución | 12 bits, tanto en el ADC como en el DAC |
| Muestras por período | 100, iguales para las cuatro formas |
| Amplitud | 0 a 3,3 V, siempre positiva |
| Actualización de los controles | Cada 20 ms |
| Umbrales del LED | Se prende por encima de 3000 cuentas (2,42 V) y se apaga por debajo de 1000 cuentas (0,81 V) |

---

## Decisiones de diseño

| Decisión | Motivo |
| :--- | :--- |
| **Cantidad fija de muestras** | La calidad de la onda es la misma a cualquier frecuencia. Solo cambia el timer |
| **DMA para entrada y salida** | Los conversores trabajan solos y el procesador queda libre |
| **Watchdog analógico para el LED** | El hardware compara la tensión y avisa solo cuando sale de los límites |
| **Zona muerta de 32 cuentas** | El ruido del ADC no hace temblar la amplitud ni la frecuencia |
| **Lazo principal sin `HAL_Delay`** | El programa nunca se detiene a esperar |
| **Antirrebote de 250 ms en el pulsador** | Cada pulsación cambia una sola forma |

Este ejercicio no tiene fotos ni videos.

---

## Habilidades
- Uso coordinado de ADC, DAC, timer y DMA.
- Generación de señales a partir de una tabla y cálculo de los registros del timer.
- Detección de umbrales con histéresis por hardware.
- Manejo de interrupciones y de un programa sin esperas bloqueantes.

---

## Contenido de la carpeta

| Carpeta | Contenido |
| :--- | :--- |
| [Program](Program) | Proyecto completo de STM32CubeIDE |
| [Documents](Documents) | Consigna de la cátedra, en [español](Documents/ESP_Assignment_ADC_DAC.pdf) e [inglés](Documents/ENG_Assignment_ADC_DAC.pdf) |
| [Images](Images) | Formas de onda calculadas |

---

## Instalación y Uso

**Requisitos Previos:** placa NUCLEO-F446RE, [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html), dos potenciómetros de 10 kΩ y un osciloscopio para ver la salida.

1. Cloná el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_STM32_ADC_DAC_Waveform_Generator"
```

2. En STM32CubeIDE, elegí *File > Import > Existing Projects into Workspace*, seleccioná la carpeta `Program`, compilá y presioná *Run*.
3. Conectá los extremos de cada potenciómetro a 3,3 V y GND, y los terminales del medio a estos pines:

| Señal | Pin del microcontrolador | Conector de la placa |
| :--- | :---: | :---: |
| Amplitud | PA0 | A0 |
| Frecuencia | PA1 | A1 |
| Salida | PA4 | A2 |

4. Conectá el osciloscopio entre A2 y GND. Presioná el pulsador azul para cambiar la forma.

---

## Problemas Comunes
1. **La salida siempre está en 0 V:** el potenciómetro 1 está al mínimo.
2. **No conectes más de 3,3 V a las entradas:** podés dañar el microcontrolador.
3. **La salida no puede alimentar un parlante ni un motor:** el DAC entrega muy poca corriente y necesita un amplificador.

---

## Contribución
Las contribuciones son bienvenidas: hacé un fork del repositorio, creá una rama, guardá tus cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE). El material de terceros conserva sus propios términos: HAL de STM32 (BSD-3-Clause), CMSIS (Apache-2.0) y la consigna de la cátedra.

---

## Autor
- Facundo Costarelli

---

## Reconocimientos
- Cátedra de Técnicas Digitales II, UTN BA, autora de la consigna.

**Abreviaturas:** ADC: conversor analógico-digital. DAC: conversor digital-analógico. DMA: acceso directo a memoria. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
