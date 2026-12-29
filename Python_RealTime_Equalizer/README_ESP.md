# Ecualizador de audio en tiempo real en Python

**Descripción Breve:** Aplicación de escritorio que reproduce un archivo WAV, le aplica filtros digitales, ganancia y eco durante la reproducción, y grafica la señal de salida en tiempo real. La interfaz está hecha con CustomTkinter y el procesamiento con NumPy, SciPy y PyAudio.

![Interfaz del ecualizador](Images/Interface_Original_Signal.png)
*Interfaz con los primeros segundos de `marcha-san-lorenzo.wav`, sin filtro.*

---

## Tabla de Contenidos
1. [Funciones](#funciones)
2. [Video Demostrativo](#video-demostrativo)
3. [Instalación](#instalación)
4. [Uso](#uso)
5. [Cómo Funciona](#cómo-funciona)
6. [Problemas Comunes](#problemas-comunes)
7. [Fuentes De Consulta](#fuentes-de-consulta)
8. [Contribución](#contribución)
9. [Licencia](#licencia)
10. [Autores](#autores)
11. [Reconocimientos](#reconocimientos)

---

## Funciones
- Filtros Butterworth pasa bajos, pasa altos, pasa banda y rechaza banda, con frecuencia de corte de 20 Hz a 20 kHz. Los filtros de banda usan ±10 % alrededor de la frecuencia elegida.
- Ganancia de 0,1 a 3 y retardo de eco de 0 a 1,5 s.
- Gráfico temporal en vivo de la señal procesada.
- Los archivos estéreo se mezclan a mono.

---

## Video Demostrativo
[![Ecualizador de audio en tiempo real](https://img.youtube.com/vi/2fusliT_QJ0/hqdefault.jpg)](https://www.youtube.com/watch?v=2fusliT_QJ0)

*Demostración con sonido: filtros, ganancia y eco sobre "Marcha de San Lorenzo" (2 min 27 s).*

---

## Instalación

**Requisitos Previos:** Python 3.12 o 3.13 y un dispositivo de salida de audio.

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Python_RealTime_Equalizer"
```

```bash
pip install numpy scipy matplotlib soundfile pyaudio customtkinter
```

---

## Uso
```bash
cd Equalizer
python NewInterfaz.py
```
1. **Abrir archivo**: elegir un archivo `.wav`. Se incluyen dos muestras: `WOLF.wav` y `marcha-san-lorenzo.wav`.
2. **Graficar y Reproducir**: inicia la reproducción y el gráfico.
3. Ajustar los sliders y presionar el botón de un filtro o **Delay**. **Limpiar Filtros** quita el filtro activo.
4. **Reiniciar y Reproducir** vuelve al comienzo; **Cerrar** termina el programa.

![Filtro pasa bajos aplicado](Images/Interface_Low_Pass_Filter.png)
*A los 4 s se activa el filtro pasa bajos con corte en 300 Hz y ganancia 1,5. El cambio se ve en el gráfico sin reiniciar la reproducción.*

---

## Cómo Funciona

| Archivo | Función |
| :--- | :--- |
| `Equalizer/NewInterfaz.py` | Ventana, botones y sliders |
| `Equalizer/New_Funciones.py` | Reproducción, filtros, eco y gráfico |

PyAudio pide bloques de 1024 muestras mediante un callback. Cada bloque pasa por eco, filtro y ganancia, en ese orden, se limita al rango de -1 a 1 y se envía a la placa de sonido. Una cola entrega los mismos bloques a la interfaz, que redibuja el gráfico cada 100 ms con unos 1500 puntos como máximo.

![Respuesta en frecuencia de los filtros](Images/Filters_Frequency_Response.png)
*Respuesta de los cuatro filtros para una frecuencia elegida de 1 kHz, calculada con las funciones de `New_Funciones.py` a 44,1 kHz.*

---

## Problemas Comunes
1. **El slider de orden del filtro no tiene efecto:** la interfaz lo muestra, pero los filtros siempre usan orden 5.
2. **Chasquidos entre bloques:** cada bloque se filtra sin conservar el estado del filtro (`zi` en `lfilter`), lo que puede producir discontinuidades en los bordes.
3. **Error con frecuencias de corte altas:** el corte debe ser menor que la mitad de la frecuencia de muestreo del archivo (y 1,1 veces el corte en los filtros de banda).
4. **PyAudio no se instala en Linux o macOS:** instalar antes PortAudio (`portaudio19-dev` en Debian/Ubuntu, `portaudio` en Homebrew).

---

## Fuentes De Consulta
- [scipy.signal.butter](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.butter.html)
- [Documentación de PyAudio](https://people.csail.mit.edu/hubert/pyaudio/docs/)
- [CustomTkinter](https://customtkinter.tomschimansky.com/)

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

---

## Autores
- Facundo Costarelli
- Francisco Javier Germaniez
- Pablo Gabriel Avalos

---

## Reconocimientos
- Cátedra de Teoría de los Circuitos I.
- Universidad Tecnológica Nacional, Facultad Regional Buenos Aires (UTN BA).
