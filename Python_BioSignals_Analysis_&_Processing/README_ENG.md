# Biosignal Analysis and Processing in Python

**Brief Description:** Jupyter notebooks on cardiovascular signal processing: detection of the P, Q, R, S and T points of an electrocardiogram, calculation of clinical intervals, and simulation of the systemic circulation with Windkessel models. They were developed in the GIBIO training program *Initial Training in Cardiac Signal Analysis* (UTN BA).

> Academic work. It is not a medical device and must not be used for diagnosis.

![PQRST wave detection](Images/ECG_PQRST_Detection_ENG.png)
*P, Q, R, S and T points detected in record s2031 (Exercise 2).*

---

## Table of Contents
1. [Contents](#contents)
2. [ECG Evaluation](#ecg-evaluation)
3. [Windkessel Model](#windkessel-model)
4. [Installation and Usage](#installation-and-usage)
5. [Common Issues](#common-issues)
6. [References](#references)
7. [Contribution](#contribution)
8. [License](#license)
9. [Authors](#authors)
10. [Acknowledgments](#acknowledgments)

---

## Contents

| Folder | Topic |
| :--- | :--- |
| [1_Introduction_to_Google_Colab_with_Python](1_Introduction_to_Google_Colab_with_Python) | Vectors, statistics, signals and functions with NumPy and Matplotlib |
| [2_ECG_Evaluation_&_Pathology_Determination](2_ECG_Evaluation_&_Pathology_Determination) | Filtering, detection of ECG points and clinical intervals |
| [3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model) | Two-element and three-element models of the arterial system |

Folders 2 and 3 have the notebooks in English (`ENG`) and Spanish (`ESP`), the assignments in both languages (`Instructions_In_English`, `Instructions_In_Spanish`) and the reference notebooks of the course, also with an English version (`ENG_`).

---

## ECG Evaluation
Processing chain: loading of the record, band-pass Butterworth filter, detection of R peaks, search of P, Q, S and T in windows around each R, and calculation of heart rate, PR, QRS, QT and QTc (Bazett).

| Notebook | Record | Result reported in the notebook |
| :--- | :--- | :--- |
| [Exercise 1](2_ECG_Evaluation_&_Pathology_Determination/ENG/ENG_Exercise_1_Activity3_ECG_MIT_ARR_100_.ipynb) | MIT ARR 100, 360 Hz | 75 bpm, normal rhythm, QTc of about 0.46 s |
| [Exercise 2](2_ECG_Evaluation_&_Pathology_Determination/ENG/ENG_Exercise_2_Activity3_ECG_MIT_LST_s2031.ipynb) | MIT LST s2031, 250 Hz | 77 bpm, normal sinus rhythm, no significant ST deviation |
| [Exercise 3](2_ECG_Evaluation_&_Pathology_Determination/ENG/ENG_Exercise_3_Activity3_ECG_MIT_RSIN_16265.ipynb) | MIT RSIN 16265, 128 Hz | 97 bpm, normal sinus rhythm |
| [Exercise 4](2_ECG_Evaluation_&_Pathology_Determination/ENG/ENG_Exercise_4_Activity3_ECG_MIT_RSIN_17052.ipynb) | MIT RSIN 17052, 128 Hz | 67 bpm, normal sinus rhythm |

![Original and filtered ECG](Images/ECG_Filtering_ENG.png)
*Exercise 2: the bandpass filter reduces baseline wander and noise before detection.*

![ST segment on the averaged beat](Images/ECG_ST_Segment_ENG.png)
*Exercise 2: ST segment analysis on the averaged beat of each channel. It stays within the ±0.1 mV limits.*

---

## Windkessel Model
The arterial system is represented as an electrical circuit: arterial compliance is a capacitor and peripheral resistance is a resistor. The three-element model adds the characteristic impedance of the aorta.

| Notebook | Study |
| :--- | :--- |
| [1 a](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ENG/ENG_Ejercicio_1_a_Actividad4.ipynb) | Healthy aging: lower compliance widens the pulse pressure |
| [1 b](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ENG/ENG_Ejercicio_1_b_Actividad4.ipynb) | Arterial hypertension: higher resistance raises the mean pressure |
| [1 c](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ENG/ENG_Ejercicio_1_c_Actividad4.ipynb) | Septic shock: the fall in resistance causes severe hypotension |
| [2 a](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ENG/ENG_Ejercicio_2_a_Actividad4.ipynb) | Comparison of the two-element and three-element models |
| [2 b](3_Sistemic_Circulation_Modelling_by_Windkessel_Circuit_Model/ENG/ENG_Ejercicio_2_b_Actividad4.ipynb) | Effect of the characteristic impedance on each pathological state |

![Effect of aging](Images/Windkessel_Aging_ENG.png)
*Exercise 1 a: with the same ventricular flow, lower compliance raises the peak pressure.*

![Effect of septic shock](Images/Windkessel_Septic_Shock_ENG.png)
*Exercise 1 c: drop in aortic pressure during septic shock.*

![Two- and three-element models](Images/Windkessel_Two_Vs_Three_Elements_ENG.png)
*Exercise 2 a: the characteristic impedance changes the shape of the pressure wave.*

---

## Installation and Usage

**Option 1, Google Colab:** open the notebook in [Colab](https://colab.research.google.com/) and upload the `.txt` record of the exercise to `/content`.

**Option 2, local:**

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Python_BioSignals_Analysis_&_Processing"
```

```bash
pip install notebook numpy scipy pandas matplotlib
jupyter notebook
```

For local use, change the `/content/` paths to the location of the `.txt` file.

---

## Common Issues
1. **PR and QT in Exercises 2 to 4:** the notebooks measure up to the wave peaks (P peak to Q, and Q to T peak), so both values are shorter than the clinical intervals and are not used to classify the PR.
2. **T wave in Exercises 3 and 4:** it is searched on the second channel, because on the first one it is flat or inverted.
3. **File not found:** the record was not uploaded to Colab or the path is wrong.

---

## References
- [PhysioNet](https://physionet.org/), source of the MIT-BIH databases.
- N. Westerhof, J.-W. Lankhaar, B. E. Westerhof, *The arterial Windkessel*, Medical & Biological Engineering & Computing, 2009.

---

## Contribution
Contributions are welcome: fork the repository, create a branch, commit your changes and open a pull request describing them.

---

## License
This project is licensed under the GNU General Public License v3.0. See the [LICENSE](../LICENSE) file.

---

## Authors
- Facundo Costarelli

---

## Acknowledgments
- GIBIO research group, UTN BA, for the training program, assignments and reference notebooks.

**Abbreviations:** ECG: Electrocardiogram. GIBIO: Bioengineering Research and Development Group. QTc: Corrected QT interval. UTN BA: National Technological University, Buenos Aires.
