# Laboratorio de Máquinas Eléctricas y Transformadores

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Seis trabajos prácticos sobre las máquinas que mueven la industria: sistemas trifásicos, transformadores, inductores, motores asincrónicos y servomotores. Los cinco primeros van del cálculo al laboratorio, con equipos reales e instrumentos de medición. Materia: Máquinas e Instalaciones Eléctricas, Ingeniería Electrónica, UTN BA, 2026.

![Arrancador estrella-triángulo](Images/TP5_Star_Delta_Starter.jpg)

*Arrancador estrella-triángulo usado en el quinto trabajo, con contactores, relé térmico y temporizador.*

---

## Tabla de Contenidos
1. [Trabajos](#trabajos)
2. [Videos de demostración](#videos-de-demostración)
3. [Sistemas trifásicos](#1-sistemas-trifásicos)
4. [Ensayos de un transformador](#2-ensayos-de-un-transformador)
5. [Inductores e histéresis](#3-inductores-e-histéresis)
6. [Banco de transformación trifásico](#4-banco-de-transformación-trifásico)
7. [Arranque de motores asincrónicos](#5-arranque-de-motores-asincrónicos)
8. [Servomotores de baja inercia](#6-servomotores-de-baja-inercia)
9. [Habilidades](#habilidades)
10. [Instalación y Uso](#instalación-y-uso)
11. [Problemas Comunes](#problemas-comunes)
12. [Contribución](#contribución)
13. [Licencia](#licencia)
14. [Autores](#autores)
15. [Reconocimientos](#reconocimientos)

---

## Trabajos

| Carpeta | Pregunta que responde | Informe | Otros archivos |
| :--- | :--- | :---: | :--- |
| [1_Three_Phase_Systems](1_Three_Phase_Systems) | ¿Cómo se calculan la corriente y la potencia de una carga trifásica? | [Español](1_Three_Phase_Systems/ESP_Three_Phase_Systems_Exercises.pdf) · [Inglés](1_Three_Phase_Systems/ENG_Three_Phase_Systems_Exercises.pdf) | |
| [2_Transformer_Open_&_Short_Circuit_Tests](2_Transformer_Open_&_Short_Circuit_Tests) | ¿Cómo se caracteriza un transformador sin cargarlo? | [Español](2_Transformer_Open_&_Short_Circuit_Tests/ESP_Transformer_Open_&_Short_Circuit_Tests.pdf) · [Inglés](2_Transformer_Open_&_Short_Circuit_Tests/ENG_Transformer_Open_&_Short_Circuit_Tests.pdf) | XLSX: [Español](2_Transformer_Open_&_Short_Circuit_Tests/Measurements_&_Charts.xlsx) · [Inglés](2_Transformer_Open_&_Short_Circuit_Tests/ENG_Measurements_&_Charts.xlsx) |
| [3_Inductors_&_Hysteresis_Loop](3_Inductors_&_Hysteresis_Loop) | ¿Cómo cambia una bobina según el material del núcleo? | [Español](3_Inductors_&_Hysteresis_Loop/ESP_Inductors_&_Hysteresis_Loop.pdf) · [Inglés](3_Inductors_&_Hysteresis_Loop/ENG_Inductors_&_Hysteresis_Loop.pdf) | XLSX: [Español](3_Inductors_&_Hysteresis_Loop/Measurements_&_Charts.xlsx) · [Inglés](3_Inductors_&_Hysteresis_Loop/ENG_Measurements_&_Charts.xlsx) |
| [4_Three_Phase_Transformer_Bank](4_Three_Phase_Transformer_Bank) | ¿Cómo se conectan tres transformadores para que trabajen como uno? | [Español](4_Three_Phase_Transformer_Bank/ESP_Three_Phase_Transformer_Bank.pdf) · [Inglés](4_Three_Phase_Transformer_Bank/ENG_Three_Phase_Transformer_Bank.pdf) | |
| [5_Induction_Motor_Starting](5_Induction_Motor_Starting) | ¿Cómo se arranca un motor sin afectar la red? | [Español](5_Induction_Motor_Starting/ESP_Induction_Motor_Starting.pdf) · [Inglés](5_Induction_Motor_Starting/ENG_Induction_Motor_Starting.pdf) | [Videos](5_Induction_Motor_Starting/Videos) |
| [6_Low_Inertia_Servomotors](6_Low_Inertia_Servomotors) | ¿Cómo se logra un movimiento rápido y preciso? | [Español](6_Low_Inertia_Servomotors/ESP_Low_Inertia_Servomotors_Slides.pdf) · [Inglés](6_Low_Inertia_Servomotors/ENG_Low_Inertia_Servomotors_Slides.pdf) | |

---

## Videos de demostración
Grabaciones cortas de los ensayos de motores. Los rótulos están en español y en inglés. Hacé clic en una imagen para abrir el archivo en este repositorio.

| Arranque del motor en vacío (18 s) | Tensión de bobina en el arranque suave (13 s) |
| :---: | :---: |
| [![Arranque del motor en vacío](Images/Video_01_Motor_No_Load_Start.jpg)](5_Induction_Motor_Starting/Videos/01_Motor_No_Load_Start.mp4) | [![Tensión de bobina en el arranque suave](Images/Video_02_Winding_Voltage_During_Soft_Start.jpg)](5_Induction_Motor_Starting/Videos/02_Winding_Voltage_During_Soft_Start.mp4) |
| **Parada suave (6 s)** | **Impedancia de entrada del instrumento (12 s)** |
| [![Parada suave](Images/Video_03_Motor_Soft_Stop.jpg)](5_Induction_Motor_Starting/Videos/03_Motor_Soft_Stop.mp4) | [![Impedancia de entrada del instrumento](Images/Video_04_Voltmeter_Input_Impedance.jpg)](5_Induction_Motor_Starting/Videos/04_Voltmeter_Input_Impedance.mp4) |
| **Aislación del bobinado (9 s)** | **Arranque estrella-triángulo (5 s)** |
| [![Aislación del bobinado](Images/Video_05_Winding_Insulation_Test.jpg)](5_Induction_Motor_Starting/Videos/05_Winding_Insulation_Test.mp4) | [![Arranque estrella-triángulo](Images/Video_06_Star_Delta_Start.jpg)](5_Induction_Motor_Starting/Videos/06_Star_Delta_Start.mp4) |

---

## 1. Sistemas trifásicos
Ejercicios resueltos de cargas en estrella y triángulo, equilibradas y desequilibradas: corrientes de fase y de línea, diagramas fasoriales, triángulos de potencia, corrimiento del neutro y elección de la conexión de un motor. Es un trabajo individual manuscrito, en su versión corregida; la versión en inglés está pasada en limpio, con las figuras redibujadas.

---

## 2. Ensayos de un transformador
Dos ensayos describen un transformador sin conectarle una carga. El **ensayo en vacío** muestra lo que consume el núcleo de hierro, y el **ensayo en cortocircuito**, lo que se pierde en los bobinados de cobre.

| Banco del ensayo en vacío | Impedancia de cortocircuito |
| :---: | :---: |
| ![Banco del ensayo en vacío](Images/TP2_Open_Circuit_Test.jpg) | ![Impedancia de cortocircuito](Images/TP2_Short_Circuit_Impedance.png) |

| Medición sobre un transformador de 220/400 V | Resultado |
| :--- | :---: |
| Pérdidas en el hierro a 220 V | 2,35 W |
| Corriente magnetizante a 220 V | 0,099 A |
| Relación de transformación | 1,71 |
| Resistencia equivalente, del segundo al último punto | 1,65 a 2 Ω |
| Reactancia de cortocircuito | Cerca de 1 Ω |

---

## 3. Inductores e histéresis
Se midió la corriente de una bobina de 60 mH con núcleos de aire, aluminio, hierro y ferrite, en corriente continua y alterna. El núcleo solo influye en alterna. El ferrite satura antes que el hierro: a partir de cierta tensión deja de ayudar y la corriente crece.

Después se observaron en el osciloscopio las formas de onda de un transformador real. El flujo magnético no se puede medir directamente, así que se obtuvo con una resistencia y un capacitor que integran la tensión.

| Banco de ensayo | Corriente de excitación y tensión |
| :---: | :---: |
| ![Banco de ensayo](Images/TP3_Hysteresis_Setup.jpg) | ![Corriente de excitación](Images/TP3_Excitation_Current.jpg) |

*La corriente de excitación (amarillo) no es senoidal: su deformación es la marca de la saturación y la histéresis.*

---

## 4. Banco de transformación trifásico
Tres transformadores monofásicos de 380/220 V y 1 kVA se unen para formar uno trifásico. El trabajo determina la polaridad de los bobinados y analiza los grupos Yd11, Dy11, Dy5 e Yd5, que definen el desfasaje entre la entrada y la salida.

![Conexión Yd11 y su diagrama fasorial](Images/TP4_Group_Yd11.png)

*Conexión Yd11 y su diagrama fasorial, dibujado a escala.*

> **Datos estimados.** La práctica fue una demostración del docente. El informe compara los valores teóricos con **valores estimados, no con lecturas propias del grupo**, y lo aclara en cada tabla.

---

## 5. Arranque de motores asincrónicos
Cuando un motor se conecta directo a la red, toma por un momento varias veces su corriente nominal. Se probaron tres métodos de arranque.

| Arrancador suave | Conexión triángulo | Conexión estrella |
| :---: | :---: | :---: |
| ![Arrancador suave](Images/TP5_Soft_Starter.jpg) | ![Conexión triángulo](Images/TP5_Delta_Connection.jpg) | ![Conexión estrella](Images/TP5_Star_Connection.jpg) |

| Valor medido | Resultado |
| :--- | :--- |
| Corriente en vacío, motor Siemens de 0,55 kW | 1,26 A, el 86 % de la nominal |
| Corriente de línea del motor WEG, estrella | 1,55 A |
| Corriente de línea del motor WEG, triángulo | 5,61 A |
| Relación entre estrella y triángulo | 28 %, contra 33 % en teoría |
| Tensión de bobina en el arranque suave | Sube de 175 V a 234 V |
| Aislación del bobinado | Más de 2 GΩ, el límite del instrumento |

**La conexión estrella baja la corriente de línea a cerca de un tercio**, y esa es la razón del arranque estrella-triángulo. En el informe, los valores marcados con **(m)** son medidos y el resto son estimados.

---

## 6. Servomotores de baja inercia
Clase dictada por el grupo a sus compañeros, con 69 diapositivas. Un **servomotor** es un motor que sabe dónde está: un sensor mide la posición del eje y un controlador corrige el error todo el tiempo. Con un rotor largo y fino, de poca inercia, acelera y frena más rápido.

Los temas son los servomotores de corriente alterna y continua, los sensores de posición, la comparación con los motores paso a paso, la conexión y configuración de un equipo Yaskawa Sigma-7 y los motores sin escobillas.

![Lazo abierto y lazo cerrado](Images/TP6_Open_vs_Closed_Loop.png)

*Un motor paso a paso no se entera si pierde un paso. Un servomotor mide su posición y la corrige.*

---

## Habilidades
- Conexión y ensayo de transformadores y motores trifásicos.
- Uso de vatímetro, pinza amperométrica, megóhmetro, autotransformador variable y osciloscopio.
- Lectura de chapas de características y elección de la conexión estrella o triángulo.
- Mando de motores con contactores, relé térmico, temporizador y arrancador suave.
- Explicación de temas técnicos ante un curso.
- Cálculo de circuitos equivalentes a partir de mediciones, con corrección del consumo propio de los instrumentos.

---

## Instalación y Uso

**Requisitos Previos:** un lector de PDF. Una planilla de cálculo para los archivos `.xlsx`.

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Electrical_Machines_&_Transformers_Laboratory"
```

Abrí el informe de cada carpeta. Los informes y las fotos se ven directamente en GitHub.

> **Seguridad:** estos ensayos usan 220 y 380 V. Solo deben repetirse en un laboratorio, con protecciones y supervisión.

---

## Problemas Comunes
1. **Un video no se reproduce en GitHub:** presioná *View raw* o *Download raw file*.
2. **La carátula del segundo trabajo nombra otro tema:** el título de la carátula no se actualizó en el original. El contenido es el correcto.
3. **Un valor cambia de un idioma a otro:** las versiones en inglés corrigen pequeños errores de los originales en español. Por ejemplo, la resistencia de entrada de la pinza en el trabajo 5 es de 0,97 MΩ, no de 1,600 MΩ.

---

## Contribución
Las contribuciones son bienvenidas: hacé un fork del repositorio, creá una rama, guardá tus cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE). Las figuras de terceros citadas en los informes y las diapositivas pertenecen a sus autores.

---

## Autores
El trabajo 1 es individual, de Facundo Costarelli. Los trabajos 2 a 6 los hizo el Grupo 4, curso R4052:
- Enzo Belmonte
- Facundo Lautaro Costarelli
- Gabriel Escobares
- Diego Nicolás González
- Jonathan Moya
- Román Ordoñez
- Lara Zoe Rosenstein
- Franco Antonio Ruggiero

---

## Reconocimientos
- Cátedra de Máquinas e Instalaciones Eléctricas, UTN BA.

**Abreviaturas:** Yd, Dy: grupos de conexión estrella-triángulo y triángulo-estrella. El número multiplicado por 30° da el desfasaje. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
