# Informes de análisis, simulación y laboratorio de circuitos

**Descripción Breve:** Informes técnicos de materias de Ingeniería Electrónica de la UTN BA: dispositivos semiconductores, amplificadores, filtros, cuadripolos y C de bajo nivel. Cada trabajo combina teoría con simulaciones en LTspice y, en los de laboratorio, con mediciones sobre circuitos reales.

---

## Tabla de Contenidos
1. [Informes](#informes)
2. [Unidades de Circuitos Analógicos](#unidades-de-circuitos-analógicos)
3. [Uso](#uso)
4. [Problemas Comunes](#problemas-comunes)
5. [Contribución](#contribución)
6. [Licencia](#licencia)
7. [Autores](#autores)
8. [Reconocimientos](#reconocimientos)

---

## Informes
Las carpetas [ESP](ESP) y [ENG](ENG) contienen los mismos trabajos en español e inglés, salvo el de componentes reales y RLC serie, que solo está en español.

| Informe | Tema | Archivos |
| :--- | :--- | :--- |
| [Campos de bits en C](ESP/Campos_De_Bits_En_C) | Teoría y ejemplos de campos de bits, disposición en memoria y acceso a registros | PDF, DOCX |
| [Diodos: PN, Zener y Schottky](ESP/Simulaci%C3%B3n_&_An%C3%A1lisis_Exhaustivo_De_Diodos_%28PN_Zener_&_Schottky%29_En_LT-Spice) | Curvas características con barridos de temperatura y corriente de saturación | PDF, DOCX, LTspice |
| [Transistores TBJ](ESP/Simulaci%C3%B3n_&_An%C3%A1lisis_Exhaustivo_De_Transistores_TBJ_En_LT-Spice) | Simulación y análisis del comportamiento del transistor bipolar | PDF, DOCX, LTspice |
| [Transistores MOSFET](ESP/Simulaci%C3%B3n_&_An%C3%A1lisis_Exhaustivo_De_Transistores_MOSFET_En_LT-Spice) | Simulación y análisis del comportamiento del transistor de efecto de campo | PDF, DOCX, LTspice |
| [Amplificadores monoetapa TBJ y JFET](ESP/Dise%C3%B1o_Simulaci%C3%B3n_Medici%C3%B3n_An%C3%A1lisis_De_Amplificadores_Monoetapa_TBJ_&_JFET_En_LT-Spice) | Diseño, simulación y medición en laboratorio | PDF, LTspice |
| [Componentes reales y circuito RLC serie](ESP/Medici%C3%B3n_&_An%C3%A1lisis_De_Componentes_Reales_&_Circuito_RLC_Serie) | Medición de capacitores e inductores reales y respuesta transitoria de un RLC | PDF |
| [Circuitos analógicos (8 unidades)](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos) | Amplificadores operacionales, filtros y cuadripolos | PDF, DOCX, simulaciones |
| [Cuadripolos: laboratorio](ESP/Dise%C3%B1o_Simulacion_Medici%C3%B3n_An%C3%A1lisis_De_Cuadripolos) | Red de impedancia constante y atenuador, simulados y medidos | PDF, LTspice |
| [Filtro analógico activo: laboratorio](ESP/Dise%C3%B1o_Simulacion_Medici%C3%B3n_An%C3%A1lisis_De_Filtro_Analogico_Activo) | Diseño del filtro, simulación, PCB en KiCad y medición | PDF, KiCad, Python, simulaciones |

---

## Unidades de Circuitos Analógicos
Cada unidad incluye la consigna, el informe completo, las resoluciones y las simulaciones.

1. [Amplificadores operacionales](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/1_Amplificadores_Operacionales)
2. [Teoría moderna de filtros](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/2_Teoria_Moderna_De_Filtros)
3. [Funciones de transferencia bilineal y bicuadrática](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/3_Partes_De_Funci%C3%B3n_Transferencia_Bilineal_&_Bicuadr%C3%A1tica)
4. [Filtro analógico activo](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/4_Filtro_Analogico_Activo)
5. [Parámetros de cuadripolos](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/5_Par%C3%A1metros_De_Cuadripolos)
6. [Síntesis de cuadripolos](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/6_S%C3%ADntesis_De_Cuadripolos)
7. [Diseño mediante filtrado clásico](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/7_Dise%C3%B1o_Mediante_Filtrado_Clasico)
8. [Circuitos especiales con cuadripolos](ESP/Dise%C3%B1o_Simulaci%C3%B3n_&_An%C3%A1lisis_De_Circuitos_Anal%C3%B3gicos/8_Circuitos_Especiales_Con_Cuadripolos)

---

## Uso
- **Informes:** los PDF se abren directamente en GitHub.
- **Simulaciones (`.asc`):** abrirlas con [LTspice](https://www.analog.com/en/resources/design-tools-and-calculators/ltspice-simulator.html) y presionar *Run*. Los archivos `.raw` y `.log` son resultados de corridas anteriores.
- **PCB:** abrir el archivo `.kicad_pro` con [KiCad](https://www.kicad.org/).
- **Scripts de Python:** requieren `numpy` y `matplotlib`.

---

## Problemas Comunes
1. **Ruta demasiado larga al clonar en Windows:** algunas carpetas tienen nombres largos. Ejecutar `git config --global core.longpaths true` o clonar cerca de la raíz del disco.
2. **LTspice no encuentra un modelo:** mantener el archivo `.asc` en su carpeta original, junto a los archivos que utiliza.

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

---

## Autores
- Facundo Costarelli

---

## Reconocimientos
- Cátedras de Teoría de los Circuitos I y II, Electrónica Aplicada e Informática, UTN BA.
- Compañeros que participaron en los trabajos grupales de laboratorio, nombrados en cada informe.

**Abreviaturas:** TBJ: transistor bipolar de juntura. JFET: transistor de efecto de campo de juntura. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
