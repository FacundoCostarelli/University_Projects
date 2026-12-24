# Análisis y procesamiento de bioseñales en Python

**Descripción Breve:** Notebooks de Jupyter sobre procesamiento de señales cardiovasculares: detección de los puntos P, Q, R, S y T de un electrocardiograma, cálculo de intervalos clínicos y simulación de la circulación sistémica con modelos Windkessel. Se desarrollaron en el tramo formativo del GIBIO *Formación Inicial en Análisis de Cardioseñales* (UTN BA).

> Trabajo académico. No es un dispositivo médico ni debe usarse para diagnóstico.

---

## Tabla de Contenidos
1. [Contenido](#contenido)
2. [Evaluación de ECG](#evaluación-de-ecg)
3. [Modelo Windkessel](#modelo-windkessel)
4. [Instalación y Uso](#instalación-y-uso)
5. [Problemas Comunes](#problemas-comunes)
6. [Fuentes De Consulta](#fuentes-de-consulta)
7. [Contribución](#contribución)
8. [Licencia](#licencia)
9. [Autores](#autores)
10. [Reconocimientos](#reconocimientos)

---

## Contenido

| Carpeta | Tema |
| :--- | :--- |
| [1_Introduction_to_Google_Colab_with_Python](1_Introduction_to_Google_Colab_with_Python) | Vectores, estadística, señales y funciones con NumPy y Matplotlib |
| [2_ECG_Evaluation_&_Pathology_Determination](2_ECG_Evaluation_&_Pathology_Determination) | Filtrado, detección de puntos del ECG e intervalos clínicos |
| [3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model) | Modelos de dos y tres elementos del sistema arterial |

Las carpetas 2 y 3 tienen los notebooks en español (`ESP`) e inglés (`ENG`), las consignas originales y los notebooks de referencia del curso.

---

## Evaluación de ECG
Cadena de procesamiento: carga del registro, filtro Butterworth pasa banda, detección de picos R, búsqueda de P, Q, S y T en ventanas alrededor de cada R, y cálculo de frecuencia cardíaca, PR, QRS, QT y QTc (Bazett).

| Notebook | Registro | Resultado |
| :--- | :--- | :--- |
| [Ejercicio 1](2_ECG_Evaluation_&_Pathology_Determination/ESP/ESP_Ejercicio_1_Actividad3_ECG_MIT_ARR_100_.ipynb) | MIT ARR 100, 360 Hz | 75 lpm, ritmo normal, QTc de unos 0,46 s |
| [Ejercicio 2](2_ECG_Evaluation_&_Pathology_Determination/ESP/ESP_Ejercicio_2_Actividad3_ECG_MIT_LST_s2031.ipynb) | MIT LST s2031 | En revisión, ver [Problemas Comunes](#problemas-comunes) |
| [Ejercicio 3](2_ECG_Evaluation_&_Pathology_Determination/ESP/ESP_Ejercicio_3_Actividad3_ECG_MIT_RSIN_16265.ipynb) | MIT RSIN 16265, 128 Hz | 98,5 lpm, ritmo sinusal normal |
| [Ejercicio 4](2_ECG_Evaluation_&_Pathology_Determination/ESP/ESP_Ejercicio_4_Actividad3_ECG_MIT_RSIN_17052.ipynb) | MIT RSIN 17052, 128 Hz | 67,5 lpm, ritmo sinusal normal |

Los resultados son los informados en los notebooks en inglés.

---

## Modelo Windkessel
El sistema arterial se representa como un circuito eléctrico: la compliance arterial es un capacitor y la resistencia periférica, un resistor. El modelo de tres elementos agrega la impedancia característica de la aorta.

| Notebook | Estudio |
| :--- | :--- |
| [1 a](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ESP/ESP_Ejercicio_1_a_Actividad4.ipynb) | Envejecimiento saludable: la menor compliance ensancha la presión de pulso |
| [1 b](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ESP/ESP_Ejercicio_1_b_Actividad4.ipynb) | Hipertensión arterial: la mayor resistencia eleva la presión media |
| [1 c](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ESP/ESP_Ejercicio_1_c_Actividad4.ipynb) | Shock séptico: la caída de la resistencia causa hipotensión severa |
| [2 a](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ESP/ESP_Ejercicio_2_a_Actividad4.ipynb) | Comparación de los modelos de dos y tres elementos |
| [2 b](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ESP/ESP_Ejercicio_2_b_Actividad4.ipynb) | Efecto de la impedancia característica en cada estado patológico |

---

## Instalación y Uso

**Opción 1, Google Colab:** abrir el notebook en [Colab](https://colab.research.google.com/) y subir a `/content` el registro `.txt` del ejercicio.

**Opción 2, local:**

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Python_BioSignals_Analysis_&_Processing"
```

```bash
pip install notebook numpy scipy pandas matplotlib
jupyter notebook
```

Para el uso local, cambiar las rutas `/content/` por la ubicación del archivo `.txt`.

---

## Problemas Comunes
1. **Frecuencia de muestreo en el Ejercicio 2:** el notebook usa 125 Hz, pero las marcas de tiempo de `ECG_MIT_LST_s2031.txt` avanzan 4 ms por muestra (250 Hz). Con ese valor hay que recalcular la frecuencia cardíaca informada (38 lpm) y todos los intervalos, por lo que el resultado de bradicardia no es válido tal como está.
2. **Ejercicios 3 y 4 en español:** usan 125 Hz, mientras que los notebooks en inglés usan 128 Hz, el valor que corresponde a los registros. La diferencia es de un 2 %.
3. **Archivo no encontrado:** el registro no se subió a Colab o la ruta es incorrecta.

---

## Fuentes De Consulta
- [PhysioNet](https://physionet.org/), origen de las bases de datos MIT-BIH.
- N. Westerhof, J.-W. Lankhaar, B. E. Westerhof, *The arterial Windkessel*, Medical & Biological Engineering & Computing, 2009.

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
- Grupo de investigación GIBIO, UTN BA, por el tramo formativo, las consignas y los notebooks de referencia.

**Abreviaturas:** ECG: electrocardiograma. GIBIO: Grupo de Investigación y Desarrollo en Bioingeniería. QTc: intervalo QT corregido. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
