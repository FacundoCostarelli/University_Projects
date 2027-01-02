# Proyectos de diseño de PCB en Altium Designer

**Descripción Breve:** Tres circuitos impresos diseñados en Altium Designer, desde la captura del esquemático y las bibliotecas propias de componentes hasta el ruteo, la verificación de reglas de diseño, la lista de materiales y el modelo 3D. Se desarrollaron para la materia *Diseño Asistido por Computadora* (Ingeniería Electrónica, UTN BA, 2022) y crecen en complejidad: una placa through-hole, su versión de montaje superficial y un kit de evaluación de tecnología mixta para Arduino Nano.

![Kit de evaluación Arduino Nano - vista 3D](Images/Arduino_Kit_3D_Render.png)

---

## Tabla de Contenidos
1. [Proyectos](#proyectos)
2. [Proyecto 1: Astable NE555 through-hole](#proyecto-1-astable-ne555-through-hole)
3. [Proyecto 2: Astable NE555 SMD](#proyecto-2-astable-ne555-smd)
4. [Proyecto 3: Kit de evaluación Arduino Nano](#proyecto-3-kit-de-evaluación-arduino-nano)
5. [Instalación y Uso](#instalación-y-uso)
6. [Problemas Comunes](#problemas-comunes)
7. [Fuentes De Consulta](#fuentes-de-consulta)
8. [Contribución](#contribución)
9. [Licencia](#licencia)
10. [Autores](#autores)
11. [Reconocimientos](#reconocimientos)

---

## Proyectos

| Carpeta | Placa | Tecnología | Contenido principal |
| :--- | :--- | :--- | :--- |
| [1_NE555_Astable_Through_Hole](1_NE555_Astable_Through_Hole) | Destellador LED con NE555 | Through-hole, versiones simple y doble faz | Esquemático, 2 PCB, bibliotecas, salidas PDF, reportes DRC |
| [2_NE555_Astable_SMD](2_NE555_Astable_SMD) | El mismo circuito con componentes SMD | 0805 y SOIC-8 | Esquemático, PCB, bibliotecas, reporte DRC |
| [3_Arduino_Nano_Evaluation_Kit](3_Arduino_Nano_Evaluation_Kit) | Placa de E/S para Arduino Nano | Mixta SMD y through-hole | Esquemático jerárquico, PCB, bibliotecas, BOM, modelo STEP |

---

## Proyecto 1: Astable NE555 through-hole

![Esquemático NE555 through-hole](Images/NE555_THT_Schematic.png)

Oscilador astable pensado para hacer destellar un LED rojo de 5 mm. El mismo esquemático se ruteó dos veces: en una sola capa de cobre y en dos.

- Valores del esquemático: R2 = 72 kΩ, R3 = 360 kΩ, C2 = 1 µF, por lo que f ≈ 1,44 / ((R2 + 2·R3)·C2) ≈ **1,8 Hz**, con un ciclo de trabajo cercano al 55 %.
- Verificación de reglas de diseño del 24 de junio de 2022: **0 violaciones** en ambas versiones.
- Salidas PDF: [esquemático](1_NE555_Astable_Through_Hole/PDF_Outputs/TP1_Astable_R00_SchDoc.pdf), [placa](1_NE555_Astable_Through_Hole/PDF_Outputs/TP1_Astable_R00_Board.pdf) y [BOM](1_NE555_Astable_Through_Hole/PDF_Outputs/TP1_Astable_R00_BOM.pdf).

> El PDF del BOM corresponde a una revisión anterior e indica R2 = 15 kΩ. El valor del esquemático es 72 kΩ.

**Error conocido: el LED D1 está al revés**, en el esquemático y en las dos placas. El ánodo va a la salida del NE555 y el cátodo, a través de R1, a la alimentación, así que no enciende. Se corrige al armar la placa: hay que soldar D1 girado 180° respecto del dibujo. La señal de salida en J2 no tiene este problema.

---

## Proyecto 2: Astable NE555 SMD

![Esquemático NE555 SMD](Images/NE555_SMD_Schematic.png)

Rediseño de la placa anterior con componentes de montaje superficial: pasivos y LED 0805, y el NE555 en encapsulado SOIC-8. Incluye su propia biblioteca de footprints. Verificación de reglas de diseño del 16 de julio de 2022: **0 violaciones**.

**Error conocido:** el LED D1 también está al revés, como en el Proyecto 1, y se corrige igual.

---

## Proyecto 3: Kit de evaluación Arduino Nano

Placa que conecta un Arduino Nano con un conjunto de periféricos listos para usar. El esquemático es jerárquico: una hoja de bloques (`BLK`) vincula la hoja del procesador (`CPU`) con la de periféricos (`PER`).

![Hoja de bloques](Images/Arduino_Kit_BLK_Schematic.png)

![Hoja de periféricos](Images/Arduino_Kit_PER_Schematic.png)

| Bloque | Componentes |
| :--- | :--- |
| Procesador | Arduino Nano |
| Visualización | LCD 16x2 WH1602B |
| Entrada de usuario | Joystick analógico de dos ejes con pulsador (COM-09032) |
| Salidas de potencia | 2 relés SRD-05, cada uno con transistor BC817-25 y diodo de rueda libre 1N4148, en borneras enchufables de 3 vías |
| Indicadores | 2 LED rojos de 5 mm |
| Alimentación | Jack de DC PJ-002BH |

Archivos: [BOM en Excel](3_Arduino_Nano_Evaluation_Kit/Kit_Arduino_R00_Corregido_Costarelli.xlsx) y [modelo 3D STEP](3_Arduino_Nano_Evaluation_Kit/Kit_Arduino_R00_Corregido_Costarelli.step). Es la versión corregida, aprobada en febrero de 2023. La PCB y su biblioteca de footprints son obra de Briia.

**Errores conocidos**, los dos en las conexiones de la pantalla:

| Error | Consecuencia | Corrección |
| :--- | :--- | :--- |
| La luz de fondo está al revés: la pata 15 (ánodo) va a GND y la 16 (cátodo) a +5 V, a través de R5 | La luz de fondo no enciende | Intercambiar las conexiones de las patas 15 y 16 |
| R3 (1,1 kΩ) y R4 (3,3 kΩ) están intercambiadas | El contraste queda muy bajo: la pantalla recibe 1,25 V entre VDD y V0, y su hoja de datos recomienda 3,7 V | Montar 3,3 kΩ en R3 y 1,1 kΩ en R4: da 3,75 V |

Los errores de los tres proyectos se detectaron después, al revisar los esquemáticos. La verificación de reglas de diseño no controla este tipo de error.

---

## Instalación y Uso

**Requisitos Previos:** [Altium Designer](https://www.altium.com/altium-designer) (los proyectos se crearon con la versión 22). Los archivos PDF, XLSX y STEP se abren sin Altium.

1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Altium_PCB_Design_Projects"
```

2. En Altium Designer elegir *File > Open Project* y seleccionar el archivo `.PrjPcb` del proyecto.
3. Abrir los documentos `.SchDoc` y `.PcbDoc` desde el panel *Projects*. En el editor de PCB, la tecla `3` muestra la vista 3D.

---

## Problemas Comunes
1. **Altium pide una plantilla o un logo que no encuentra:** las hojas usan la plantilla de la cátedra de UTN, que no está incluida. El aviso no afecta al diseño.
2. **Vínculos rotos al renombrar archivos:** el `.PrjPcb` referencia cada documento por su nombre, por lo que conviene conservar los nombres originales.

---

## Fuentes De Consulta
- Hoja de datos NE555 Precision Timer, Texas Instruments.
- [Hoja de datos WH1602B](https://www.winstar.com.tw/uploads/editor/files/WH1602B-16x2-datasheet.pdf), Winstar.
- IPC-SM-782A, Surface Mount Design and Land Pattern Standard.
- Apuntes de la materia Diseño Asistido por Computadora, UTN BA.

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

---

## Autores
- Facundo Costarelli
- Briia: PCB y biblioteca de footprints del Proyecto 3 (kit de evaluación Arduino Nano)

---

## Reconocimientos
- Cátedra de Diseño Asistido por Computadora, Departamento de Ingeniería Electrónica, UTN BA.

**Abreviaturas:** BOM: lista de materiales. DRC: verificación de reglas de diseño. PCB: circuito impreso. SMD: dispositivo de montaje superficial. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
