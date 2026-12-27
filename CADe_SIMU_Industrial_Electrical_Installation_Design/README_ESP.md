# Diseño de la Instalación Eléctrica de una Planta Industrial

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Proyecto eléctrico completo de una planta industrial llamada "Laboratorio", desde la acometida en media tensión hasta la última lámpara: transformador, conductores, protecciones, tableros de mando, generación de respaldo, iluminación, energía solar y recarga de vehículos eléctricos. Es un informe de 250 páginas con 23 capítulos y sus planos. Proyecto integrador grupal de Máquinas e Instalaciones Eléctricas, Ingeniería Electrónica, UTN BA, 2026.

![Diagrama unifilar de la planta](Diagrams/16_Complete_Single_Line_Diagram/unifilar_general_1.png)

*Diagrama unifilar: la energía entra en 13,2 kV arriba, pasa por el transformador y se reparte desde el tablero general a cada sector.*

**Informe:** [español (PDF, 250 páginas)](Report/ESP_Industrial_Electrical_Installation_Report.pdf) | [inglés (PDF, 248 páginas)](Report/ENG_Industrial_Electrical_Installation_Report.pdf)

---

## Tabla de Contenidos
1. [El proyecto en un minuto](#el-proyecto-en-un-minuto)
2. [Cómo circula la energía](#cómo-circula-la-energía)
3. [Capítulos y resultados](#capítulos-y-resultados)
4. [Planos destacados](#planos-destacados)
5. [Habilidades](#habilidades)
6. [Contenido de la carpeta](#contenido-de-la-carpeta)
7. [Instalación y Uso](#instalación-y-uso)
8. [Problemas Comunes](#problemas-comunes)
9. [Contribución](#contribución)
10. [Licencia](#licencia)
11. [Autores](#autores)
12. [Reconocimientos](#reconocimientos)

---

## El proyecto en un minuto
Una planta tiene 46 cargas: compresores, una cámara frigorífica, servidores, laboratorios, un puente grúa, iluminación. El proyecto responde las preguntas de quien tiene que construirla: **dónde va el tablero general, qué transformador comprar, qué cable lleva cada carga, qué pasa si hay un cortocircuito o un corte de luz y cuánta energía se consume por año**.

| | |
| :--- | :--- |
| **Cargas instaladas** | 46 cargas, 429 kW y 503,1 kVA |
| **Alimentación** | 13,2 kV, con un transformador de 630 kVA |
| **Baja tensión** | 3 × 400/220 V, esquema de puesta a tierra TT |
| **Respaldo** | UPS de 60 kVA y grupo electrógeno de 180 kVA |
| **Energía anual** | 1383 MWh, con un factor de carga de 0,30 |

Es un ejercicio académico: la planta no se construyó y los equipos se eligieron de catálogos de fabricantes.

---

## Cómo circula la energía

```mermaid
flowchart TD
    MT[Acometida de 13,2 kV] --> T[Transformador<br/>630 kVA]
    T --> TG[Tablero general<br/>400/220 V]
    TG --> C[Compresores, producción,<br/>cámara fría y oficinas]
    TG --> PF[Banco de capacitores<br/>278,9 kVAr]
    TG --> VE[Recarga de vehículos]
    FV[Paneles solares<br/>7,7 kWp] --> TG
    TG --> ATS{Transferencia<br/>automática}
    GE[Grupo electrógeno<br/>180 kVA] --> ATS
    ATS --> ES[Cargas de emergencia<br/>bombas de incendio]
    ATS --> U[UPS 60 kVA] --> S[Servidores]
```

---

## Capítulos y resultados

| N.º | Tema | Resultado principal | Planos |
| :---: | :--- | :--- | :--- |
| 1 | Centro de carga | Centro de las 46 cargas en (23,6; 42,9) m; tablero general en (8,0; 32,9) m, junto al transformador | En el informe |
| 2 | Transformador | 630 kVA, 13,2/0,4 kV, Dyn11 | En el informe |
| 3 | Agrupamiento de cargas | Reparto en tableros seccionales | En el informe |
| 4 | Centro de transformación | Local, celdas y disposición del tablero general | [Ver](Diagrams/04_Transformer_Substation) |
| 5 | Conductores | Verificación por corriente, caída de tensión y cortocircuito | [Ver](Diagrams/05_Conductors) |
| 6 | Protecciones del tablero general | Interruptores y transferencia automática | [Ver](Diagrams/06_Main_Board_Protections) |
| 7 | Cortocircuito | 23,3 kA en el tablero general | [Ver](Diagrams/07_Short_Circuit) |
| 8 | Tablero de compresores | Arranque estrella-triángulo: de 225 A a 75 A | [Ver](Diagrams/08_Compressors_Board) |
| 9 | UPS | 60 kVA, 41 min en el peor caso (se piden 30) | [Ver](Diagrams/09_UPS) |
| 10 | Grupo electrógeno | 180 kVA para cargas de emergencia y esenciales | [Ver](Diagrams/10_Generator_Set) |
| 11 | Corrección del factor de potencia | 278,9 kVAr: de 0,862 a 0,985 | [Ver](Diagrams/11_Power_Factor_Correction) |
| 12 | Extractor | Potencia y mando, arranque directo y suave | [Ver](Diagrams/12_Extractor_Fan) |
| 13 | Cámara frigorífica | 20 TR, 45,3 kW, con su tablero | [Ver](Diagrams/13_Cold_Room) |
| 14 | Tablero de la sala de servidores | Coordinación de protecciones | [Ver](Diagrams/14_Server_Room_Board) |
| 15 | Puesta a tierra y diferenciales | Esquema TT, protección de personas | [Ver](Diagrams/15_Earth_Fault_&_RCD) |
| 16 | Unifilar completo | Toda la instalación en dos hojas | [Ver](Diagrams/16_Complete_Single_Line_Diagram) |
| 17 | Iluminación del depósito | 21 luminarias LED, 234 lx | [Ver](Diagrams/17_Warehouse_Lighting) |
| 18 | Iluminación de la sala de reuniones | 8 paneles LED, 589 lx | [Ver](Diagrams/18_Meeting_Room_Lighting) |
| 19 | Energía anual | 1383 MWh por año | [Ver](Diagrams/19_Annual_Energy_Demand) |
| 20 | Instalación solar | 14 paneles, 7,7 kWp, 10 610 kWh por año | [Ver](Diagrams/20_Solar_Installation) |
| 21 | Recarga de vehículos eléctricos | 4 cargadores de 11 kW | [Ver](Diagrams/21_EV_Charging) |
| 22 | Red de incendio | Bombas de 22 kW y bomba jockey de 3 HP | [Ver](Diagrams/22_Fire_Fighting_Network) |
| 23 | Puente grúa | 14,9 kW, mando en 24 V | [Ver](Diagrams/23_Overhead_Crane_Board) |

---

## Planos destacados

| Planta del centro de transformación | Tablero de compresores |
| :---: | :---: |
| ![Planta del centro de transformación](Diagrams/04_Transformer_Substation/fig1_CT.png) | ![Tablero de compresores](Diagrams/08_Compressors_Board/fig5.png) |
| **Mando del arranque estrella-triángulo** | **Mando de las bombas de incendio** |
| ![Mando del arranque estrella-triángulo](Diagrams/08_Compressors_Board/fig4_cs.png) | ![Mando de las bombas de incendio](Diagrams/22_Fire_Fighting_Network/mando_TBI.png) |
| **Iluminación del depósito** | **Paneles solares en el techo** |
| ![Iluminación del depósito](Diagrams/17_Warehouse_Lighting/plano_deposito.png) | ![Paneles solares en el techo](Diagrams/20_Solar_Installation/plano_FV.png) |

![Potencia media a lo largo del día](Diagrams/19_Annual_Energy_Demand/curva_diaria.png)

*Potencia media por hora: día hábil en azul y fin de semana en naranja.*

---

## Habilidades
- Dimensionamiento de transformadores, conductores y protecciones, con verificación por caída de tensión y cortocircuito.
- Protección de personas: puesta a tierra, interruptores diferenciales y reglamentación AEA 90364.
- Diseño de circuitos de mando de motores: arranque directo, estrella-triángulo y suave, transferencia automática y mando en 24 V.
- Energía: corrección del factor de potencia, consumo anual, generación solar y respaldo.
- Cálculo de iluminación.
- Dibujo técnico en CADe_SIMU y ProfiCAD, y redacción del informe en LaTeX.

---

## Contenido de la carpeta

| Carpeta | Contenido |
| :--- | :--- |
| [Report](Report) | Informe completo sin anexos, en español (`ESP_`) y en inglés (`ENG_`) |
| [Diagrams](Diagrams) | Planos por capítulo: CADe_SIMU (`.cad`), ProfiCAD (`.sxe`), PDF y PNG. Los archivos terminados en `_ENG` están en inglés; los demás, en español |

No se incluyen los catálogos de fabricantes ni las páginas de libros usados como anexos, porque pertenecen a sus autores. El informe no tiene videos.

---

## Instalación y Uso

**Requisitos Previos:** ninguno para leer el informe o ver los planos en PDF y PNG. Para editarlos, CADe_SIMU (`.cad`) y [ProfiCAD](https://www.proficad.com/) (`.sxe`), en Windows.

1. Cloná el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/CADe_SIMU_Industrial_Electrical_Installation_Design"
```

2. Abrí el [informe](Report/ESP_Industrial_Electrical_Installation_Report.pdf). El índice lleva a cada capítulo.
3. Para ver funcionar un circuito de mando, abrí `Diagrams/08_Compressors_Board/fig4_simulacion.cad` en CADe_SIMU e iniciá la simulación.

---

## Problemas Comunes
1. **GitHub no muestra el informe completo:** descargá el PDF, pesa 13 MB.
2. **Los archivos `.cad` no abren en AutoCAD:** son de CADe_SIMU, que usa la misma extensión con otro formato.

---

## Contribución
Las contribuciones son bienvenidas: hacé un fork del repositorio, creá una rama, guardá tus cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE). Los datos e imágenes de fabricantes citados en el informe pertenecen a sus dueños.

---

## Autores
- Facundo Costarelli y los demás integrantes del Grupo 4, curso R4052.

---

## Reconocimientos
- Jorge Matricali y Luis Martinez, cátedra de Máquinas e Instalaciones Eléctricas, UTN BA.

**Abreviaturas:** LED: diodo emisor de luz. TR: tonelada de refrigeración. TT: esquema con puestas a tierra separadas. UPS: sistema de alimentación ininterrumpida. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
