# Real-Time Audio Equalizer in Python

**Brief Description:** Desktop application that plays a WAV file, applies digital filters, gain and echo while it is playing, and plots the output signal in real time. The interface is built with CustomTkinter and the processing with NumPy, SciPy and PyAudio.

![Equalizer interface](Images/Interface_Original_Signal.png)
*Interface showing the first seconds of `marcha-san-lorenzo.wav`, unfiltered. The labels are in Spanish.*

---

## Table of Contents
1. [Features](#features)
2. [Demo Video](#demo-video)
3. [Installation](#installation)
4. [Usage](#usage)
5. [How It Works](#how-it-works)
6. [Common Issues](#common-issues)
7. [References](#references)
8. [Contribution](#contribution)
9. [License](#license)
10. [Authors](#authors)
11. [Acknowledgments](#acknowledgments)

---

## Features
- Low-pass, high-pass, band-pass and band-reject Butterworth filters, with cutoff frequency from 20 Hz to 20 kHz. Band filters use ±10 % around the selected frequency.
- Gain from 0.1 to 3 and echo delay from 0 to 1.5 s.
- Live time-domain plot of the processed signal.
- Stereo files are mixed down to mono.

---

## Demo Video
[![Real-time audio equalizer](https://img.youtube.com/vi/2fusliT_QJ0/hqdefault.jpg)](https://www.youtube.com/watch?v=2fusliT_QJ0)

*Demo with sound: filters, gain and echo on "Marcha de San Lorenzo" (2 min 27 s).*

---

## Installation

**Prerequisites:** Python 3.12 or 3.13, and an audio output device.

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Python_RealTime_Equalizer"
```

```bash
pip install numpy scipy matplotlib soundfile pyaudio customtkinter
```

---

## Usage
```bash
cd Equalizer
python NewInterfaz.py
```
1. **Abrir archivo**: choose a `.wav` file. Two samples are included: `WOLF.wav` and `marcha-san-lorenzo.wav`.
2. **Graficar y Reproducir**: starts playback and the plot.
3. Set the sliders and press a filter button or **Delay**. **Limpiar Filtros** removes the active filter.
4. **Reiniciar y Reproducir** plays from the beginning; **Cerrar** exits.

![Low-pass filter applied](Images/Interface_Low_Pass_Filter.png)
*At 4 s the low-pass filter is enabled with a 300 Hz cutoff and a gain of 1.5. The change appears in the plot without restarting playback.*

---

## How It Works

| File | Role |
| :--- | :--- |
| `Equalizer/NewInterfaz.py` | Window, buttons and sliders |
| `Equalizer/New_Funciones.py` | Playback, filters, echo and plot |

PyAudio requests blocks of 1024 samples through a callback. Each block goes through echo, filter and gain, in that order, is limited to the range from -1 to 1 and is sent to the sound card. A queue passes the same blocks to the interface, which redraws the plot every 100 ms with up to about 1500 points.

![Frequency response of the filters](Images/Filters_Frequency_Response.png)
*Response of the four filters for a selected frequency of 1 kHz, calculated with the functions of `New_Funciones.py` at 44.1 kHz.*

---

## Common Issues
1. **The filter order slider has no effect:** the interface shows it, but filters always use order 5.
2. **Clicks between blocks:** each block is filtered without keeping the filter state (`zi` in `lfilter`), which may cause discontinuities at block edges.
3. **Error with high cutoff frequencies:** the cutoff must be lower than half the sampling frequency of the file (and 1.1 times the cutoff for band filters).
4. **PyAudio does not install on Linux or macOS:** install PortAudio first (`portaudio19-dev` on Debian/Ubuntu, `portaudio` in Homebrew).

---

## References
- [scipy.signal.butter](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.butter.html)
- [PyAudio documentation](https://people.csail.mit.edu/hubert/pyaudio/docs/)
- [CustomTkinter](https://customtkinter.tomschimansky.com/)

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.

---

## Authors
- Facundo Costarelli
- Francisco Javier Germaniez
- Pablo Gabriel Avalos

---

## Acknowledgments
- Circuit Theory I course.
- National Technological University, Buenos Aires (UTN BA).
