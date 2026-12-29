# Amplificador de Audio Clase AB con Realimentación Negativa

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Amplificador de audio de 15 W para un parlante de 8 Ω, diseñado transistor por transistor: cálculo, simulación en LTspice, placa en KiCad, armado y medición en laboratorio. Proyecto integrador grupal de Electrónica Aplicada 2, Ingeniería Electrónica, UTN BA, 2026.

| Placa armada | Banco de ensayo |
| :---: | :---: |
| ![Placa armada](Images/01_Assembled_Board.jpg) | ![Banco de ensayo](Images/02_Test_Bench.jpg) |

*El amplificador durante el ensayo, con fuentes, generador, vatímetro y osciloscopio.*

---

## Tabla de Contenidos
1. [El proyecto en un minuto](#el-proyecto-en-un-minuto)
2. [Video de demostración](#video-de-demostración)
3. [Cómo funciona](#cómo-funciona)
4. [Resultados](#resultados)
5. [Qué falló y cómo se resolvió](#qué-falló-y-cómo-se-resolvió)
6. [Placa](#placa)
7. [Simulaciones](#simulaciones)
8. [Habilidades](#habilidades)
9. [Contenido de la carpeta](#contenido-de-la-carpeta)
10. [Instalación y Uso](#instalación-y-uso)
11. [Problemas Comunes](#problemas-comunes)
12. [Contribución](#contribución)
13. [Licencia](#licencia)
14. [Autores](#autores)
15. [Reconocimientos](#reconocimientos)

---

## El proyecto en un minuto
La señal de un teléfono o de un generador tiene tensión suficiente, pero no la fuerza para mover un parlante. Un amplificador la agranda y le da potencia, sin cambiarle la forma. Este multiplica la tensión por 32,5 y entrega 16,3 W con solo 0,35 V de entrada.

La **realimentación negativa** es la clave del diseño: el circuito compara todo el tiempo la salida con la entrada y corrige su propio error. A cambio de perder ganancia, obtiene más ancho de banda, menos distorsión y una ganancia que depende de dos resistencias y no de los transistores.

---

## Video de demostración

[![Ensayo del amplificador](Images/Video_1_Amplifier_Test.jpg)](https://www.youtube.com/watch?v=WoYBAlysttY)

*Ensayo de laboratorio: ajuste, barrido de frecuencia y fuentes a máxima potencia (3:29). Hacé clic en la imagen para abrir el video en YouTube. Los [subtítulos en español](Subtitles/ESP_Class_AB_Amplifier_Test.srt) explican cada paso.*

---

## Cómo funciona
![Diagrama de bloques](Images/03_Block_Diagram.png)

| Etapa | Componentes | Función |
| :--- | :--- | :--- |
| Entrada diferencial | CA3086 y BC546B en cascodo | Compara la entrada con la realimentación |
| Fuente de corriente | Fuente Wilson con el CA3086 | Mantiene estable la etapa de entrada |
| Amplificador de tensión | BC556B, con capacitor de Miller de 150 pF | Aporta la mayor parte de la ganancia y la estabilidad |
| Polarización | Multiplicador de V<sub>BE</sub> | Mantiene los transistores de salida apenas encendidos, para evitar la distorsión de cruce |
| Salida clase AB | MOSFET IRFP240 e IRFP9240 | Entrega la corriente al parlante |

**Clase AB** significa que un transistor maneja la mitad positiva de la onda y el otro la negativa, con una pequeña superposición. Alimentación: ±24 V, con 81 mA en reposo.

![Esquemático en KiCad](Images/04_KiCad_Schematic.png)

*Esquemático completo en KiCad.*

---

## Resultados

| Parámetro | Requisito | Calculado o simulado | Medido |
| :--- | :---: | :---: | :---: |
| Potencia de salida, 8 Ω | 15 W con 350 mV | | **16,3 W con 351 mV** |
| Ganancia de tensión | | 32,1 calculada, 32,2 simulada | **32,5** |
| Frecuencia de corte superior | ≥ 60 kHz | 249 kHz | **Cerca de 170 kHz** |
| Diferencia de retorno (realimentación) | ≥ 15 | 18,7 | |
| Resistencia de entrada | ≥ 80 kΩ | 231 kΩ | |
| Margen de fase (estabilidad) | | 86° | |
| Rendimiento | | | **54 %** |
| THD a 1 kHz | | 0,16 % | No concluyente, ver abajo |

![Osciloscopio a máxima potencia](Images/07_Scope_15W.png)

*Entrada (celeste) y salida (amarillo) a 1 kHz y 16,3 W, sin recorte visible.*

**Sobre la medición de distorsión:** el análisis de Fourier del osciloscopio dio 22,9 %, un valor que no coincide con la onda limpia de la pantalla. El informe explica que se tomó en un modo que mezcla frecuencias (aliasing) y con una asimetría térmica, así que no se puede comparar con la simulación. Haría falta un analizador de distorsión para confirmarlo.

### ¿MOSFET o bipolar?
![Distorsión según la alimentación](Images/10_MOSFET_vs_Bipolar_THD.png)

*Simulación de la salida con MOSFET (rojo) y con transistores bipolares (azul) para los mismos 15 W. La bipolar aprovecha mejor la fuente: necesita unos 3 V menos en cada rama.*

---

## Qué falló y cómo se resolvió

| Problema | Causa | Solución |
| :--- | :--- | :--- |
| No se pudo ensayar la primera placa | Con ±30 V, el CA3086 superaba su límite de 20 V entre colector y sustrato | Transistores BC546B en cascodo, que soportan la tensión en su lugar, y una alimentación local de −9 V |
| La versión con transistores discretos BC547C se destruyó en el primer ensayo | Patas de los transistores invertidas y sin margen de tensión al encender, con ±30 V | Vuelta al integrado y alimentación reducida a ±24 V, que todavía alcanza para 15 W |
| Tensión continua en la salida y calentamiento del IRFP9240 | Capacitor montado al revés por un error de polaridad en la huella de KiCad | Capacitor dado vuelta y huella corregida |

---

## Placa

| Vista 3D | Cobre |
| :---: | :---: |
| ![Vista 3D de la placa](Images/05_PCB_3D_View.jpg) | ![Cobre de la placa](Images/06_PCB_Copper.png) |

*Placa de una cara, diseñada por el grupo.*

---

## Simulaciones
Están todas en [2_LTspice_Simulations](2_LTspice_Simulations), con nombres unificados en inglés. Cada esquemático tiene una nota en español e inglés con lo que muestra, el comando que usa, qué graficar y el resultado esperado.

| Archivo | Qué muestra |
| :--- | :--- |
| `01_Complete_Amplifier` | Circuito completo con una senoidal, y su distorsión |
| `02` y `03` | Ganancia de tensión, con y sin realimentación |
| `04` y `05` | Respuesta en frecuencia, sin y con realimentación |
| `06_Phase_&_Gain_Margin` | Estabilidad |
| `07_Step_Response` | Mismo circuito que `01`, punto de partida para el ensayo al escalón: hay que cambiar la fuente a un pulso, como indica su nota |
| `08_Low_Cutoff_Square_Wave_Tilt` | Frecuencia de corte inferior. Tarda unos 3 minutos |
| `09` a `12` | Impedancia de entrada y de salida, sin y con realimentación |
| `13_Slew_Rate` | Velocidad máxima de la salida, 3,6 V/µs |
| `14` y `15` | Salida bipolar y MOSFET según la tensión de alimentación |
| `16_Complete_Amplifier_Board_Values` | Circuito con los valores de resistencias de la placa real |

| Respuesta en frecuencia con realimentación | Estabilidad |
| :---: | :---: |
| ![Bode con realimentación](Images/08_Bode_Closed_Loop.png) | ![Margen de fase](Images/09_Phase_Margin.png) |

---

## Habilidades
- Diseño de amplificadores multietapa con transistores discretos y MOSFET.
- Análisis de realimentación negativa, estabilidad y compensación en frecuencia.
- Simulación en LTspice: punto de trabajo, frecuencia, transitorio, Fourier y barridos de parámetros.
- Diseño de PCB en KiCad, con huellas y modelos 3D propios.
- Disipación de potencia, disipadores y área de operación segura de los transistores.
- Medición en laboratorio, búsqueda de fallas y comparación honesta con la simulación.

---

## Contenido de la carpeta

| Carpeta | Contenido |
| :--- | :--- |
| [1_KiCad_PCB](1_KiCad_PCB) | Esquemático, placa, archivos Gerber, biblioteca propia y modelos 3D |
| [2_LTspice_Simulations](2_LTspice_Simulations) | 16 simulaciones con el modelo del CA3086 |
| [Report](Report) | Informe completo, en [español](Report/ESP_Class_AB_Audio_Amplifier_Report.pdf) (65 páginas) e [inglés](Report/ENG_Class_AB_Audio_Amplifier_Report.pdf) (64 páginas) |
| [Subtitles](Subtitles) | Subtítulos del video, en español e inglés |

---

## Instalación y Uso

**Requisitos Previos:** [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) para las simulaciones y [KiCad](https://www.kicad.org/) 10 para la placa.

1. Cloná el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/KiCad_LTspice_Class_AB_Audio_Amplifier"
```

2. Abrí `2_LTspice_Simulations/01_Complete_Amplifier.asc`, presioná *Run* y hacé clic en `Vout` para ver la salida.
3. Abrí `1_KiCad_PCB/ampli.kicad_pro` en KiCad.

---

## Problemas Comunes
1. **LTspice no encuentra el CA3086:** dejá `CA3086.asy` y `CA3086.lib` en la misma carpeta que las simulaciones.
2. **Los valores de los presets no coinciden con la placa:** el esquemático tiene los valores de diseño. Los reales, ajustados en el ensayo, están en el informe.
3. **Antes de armarlo:** ajustá la corriente de reposo con el preset antes de conectar el parlante, y usá disipadores.

---

## Contribución
Las contribuciones son bienvenidas: hacé un fork del repositorio, creá una rama, guardá tus cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE). Los modelos de fabricantes conservan sus propios términos.

---

## Autores
Grupo 4, curso R4053:
- Sergio Cabezas
- Luciano Carrettoni
- Facundo Costarelli
- [Maximiliano Ezequiel Montenegro](https://github.com/MaximilianoMontenegro)
- Magdalena Noé

---

## Reconocimientos
- Eduardo Marchionni, Kevin Wojtyszyn y Darío Donnino, cátedra de Electrónica Aplicada 2, UTN BA.

**Abreviaturas:** MOSFET: transistor de efecto de campo metal-óxido-semiconductor. PCB: placa de circuito impreso. THD: distorsión armónica total. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
