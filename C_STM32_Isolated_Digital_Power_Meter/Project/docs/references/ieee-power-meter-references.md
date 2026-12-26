# Referencias para el paper del medidor de potencia

Esta lista está pensada para redactar el paper del proyecto con **formato de
citación IEEE**, independientemente de que la fuente sea IEEE, IEC, BIPM,
NIST, MDPI, un libro o un fabricante. Se separan artículos académicos, normas y
documentación técnica. Las normas y datasheets no reemplazan a los artículos
científicos, pero son necesarias para definir magnitudes, procedimientos de
medición y límites del hardware.

Las copias descargadas y conservadas en el repositorio están organizadas en
[`docs/papers`](../papers/README.md), separadas en artículos académicos, notas
de aplicación y documentos metrológicos. Los enlaces locales indicados abajo
permiten distinguir una fuente efectivamente archivada de una referencia que
todavía debe descargarse o verificarse.

## Prioridad recomendada

Para la primera versión del paper conviene descargar y estudiar, como mínimo:

1. IEEE 1459 para las definiciones de potencia, energía y factor de potencia.
2. IEC 61000-4-7 para el tratamiento de armónicos e interarmónicos.
3. El artículo sobre medición de potencia monofásica mediante potencia
   instantánea.
4. El artículo sobre medición de RMS verdadera con microcontrolador bajo
   armónicos.
5. Un trabajo sobre calibración y error de fase de transformadores de
   corriente.
6. La nota de aplicación de Vishay del IL300, porque el aislamiento óptico es
   parte central del AFE.
7. `OpenZmeter`, como antecedente abierto de un medidor monofásico de bajo
   costo con FFT y calidad de energía.

## Artículos y trabajos académicos

### [1] Medición de potencia monofásica

**Referencia IEEE:**

> D. Chatterjee and S. Dalapati, “Single-Phase Average Power Measurement Using
> Instantaneous Power Theory in a Fixed Point Processor,” in *Proc. 2020 IEEE
> Calcutta Conf. (CALCON)*, Kolkata, India, Feb. 2020, pp. 297–301,
> doi: 10.1109/CALCON49167.2020.9106506.

**Rama / Sociedad IEEE:** IEEE Kolkata Section / Joint Chapter de la **IEEE Power & Energy Society (PES)** y la **IEEE Instrumentation and Measurement Society (IMS)**.

**Descarga:**  
<https://ieeexplore.ieee.org/document/9106506>

**Verificación (2026-09-29):** autores, título completo, congreso, páginas y
DOI verificados en el registro Crossref del DOI. El título anterior de esta
lista omitía “in a Fixed Point Processor”. Según el resumen publicado, el
trabajo obtiene la potencia media mediante potencia instantánea en el marco
α-β, sin integración explícita, sobre un procesador de punto fijo de 8 bits.
El proyecto, en cambio, calcula P como promedio de `v[n] i[n]`, por lo que
esta cita respalda el contexto y no el algoritmo implementado. Texto completo
no archivado en `docs/papers`.

**Uso en el paper:** fundamentar el cálculo de potencia activa a partir de
`p[n] = v[n] i[n]`, el promedio temporal y la relación entre muestreo,
ventana de observación y magnitudes eléctricas.

### [2] RMS verdadera bajo armónicos

**Referencia IEEE:**

> U. B. Mujumdar and J. S. Joshi, “Microcontroller based true RMS current
> measurement under harmonic conditions,” in *Proc. 2010 IEEE Int. Conf.
> Sustainable Energy Technologies (ICSET)*, Kandy, Sri Lanka, Dec. 2010,
> pp. 1–5, doi: 10.1109/ICSET.2010.5684468.

**Rama / Sociedad IEEE:** **IEEE Power & Energy Society (PES)** e **IEEE Industrial Electronics Society (IES)** (patrocinadores técnicos de ICSET).

**Descarga:**  
<https://ieeexplore.ieee.org/document/5684468>

**Verificación (2026-09-29):** autores, congreso, lugar, fecha, páginas y DOI
verificados en el registro Crossref del DOI. Texto completo no archivado en
`docs/papers`.

**Uso en el paper:** comparar el cálculo RMS digital del proyecto con una
medición de corriente distorsionada y justificar que no se use solamente el
valor medio rectificado.

### [3] Influencia de armónicos en medidores de energía

**Referencia IEEE:**

> “Study of the Effect of Harmonics on Measurements of Energy Meters,” IEEE
> Xplore, document no. 5372423.

**Rama / Sociedad IEEE:** **IEEE Power & Energy Society (PES)** (Transmission & Distribution Committee).

**Descarga:**  
<https://ieeexplore.ieee.org/document/5372423>

**Uso en el paper:** motivar la medición de THD, explicar el error que pueden
introducir las formas de onda no sinusoidales y discutir la diferencia entre
potencia fundamental y potencia total.

### [4] Medidor de calidad de energía de bajo costo

**Referencia IEEE:**

> “A Low-Cost Power-Quality Meter With Series Arc-Fault Detection,” IEEE
> Xplore, document no. 6502756.

**Rama / Sociedad IEEE:** **IEEE Industrial Electronics Society (IES)** (*IEEE Transactions on Industrial Electronics*).

**Descarga:**  
<https://ieeexplore.ieee.org/document/6502756>

**Uso en el paper:** antecedente de arquitectura de instrumentación digital de
bajo costo, adquisición de tensión/corriente y procesamiento embebido.
Usarlo como comparación arquitectónica, no como validación del diseño propio.

### [5] Calibración de transformadores de corriente

**Referencia IEEE:**

> “Calibration of an Instrument Current Transformer at a Ratio of 20 kA/5 A,”
> IEEE Xplore, document no. 6250635.

**Rama / Sociedad IEEE:** **IEEE Instrumentation and Measurement Society (IMS)** (*IEEE Transactions on Instrumentation and Measurement*).

**Descarga:**  
<https://ieeexplore.ieee.org/document/6250635>

**Uso en el paper:** fundamentar la necesidad de caracterizar error de relación
 y desplazamiento de fase del sensor de corriente. El rango del trabajo no es
 igual al SCT-013-060, por lo que debe citarse como metodología de calibración.

### [6] Calibración de transformadores de corriente de banda ancha

**Referencia IEEE:**

> “Calibration of Wideband Current Transformers Using a Precision Power
> Analyzer,” IEEE Xplore, document no. 10646121.

**Rama / Sociedad IEEE:** **IEEE Instrumentation and Measurement Society (IMS)** (*IEEE Transactions on Instrumentation and Measurement*).

**Descarga:**  
<https://ieeexplore.ieee.org/document/10646121>

**Uso en el paper:** referencia para la caracterización conjunta de error de
amplitud y fase mediante un instrumento patrón.

### [6a] Medidor monofásico abierto con análisis de calidad de energía

**Referencia:**

> E. Viciana *et al.*, “OpenZmeter: An Efficient Low-Cost Energy Smart
> Meter and Power Quality Analyzer,” *Sustainability*, vol. 10, no. 11, 4038,
> 2018, doi: 10.3390/su10114038.

**Publicación:** Revista de acceso abierto *Sustainability* (MDPI). No pertenece a IEEE.

**Descarga abierta:**  
<https://www.mdpi.com/2071-1050/10/11/4038>

**Uso en el paper:** comparar arquitectura, adquisición, cálculo de potencia,
FFT, armónicos y visualización con un instrumento monofásico de bajo costo.

### [6b] Medidor abierto para prosumidores fotovoltaicos

**Referencia IEEE:**

> F. Sánchez-Sutil, A. Cano-Ortega, J. C. Hernández, and C. Rus-Casas,
> “Development and Calibration of an Open Source, Low-Cost Power Smart Meter
> Prototype for PV Household-Prosumers,” *Electronics*, vol. 8, no. 8, Art. no.
> 878, Aug. 2019, doi: 10.3390/electronics8080878.

**Verificación (2026-11-22):** autores completos verificados directamente en
la portada del PDF local archivado y en OpenAlex (`W2964701634`). La anotación
anterior atribuía erróneamente el trabajo a “F. D. A. P. R. de Oliveira
*et al.*” por el nombre histórico del archivo local; al tener cuatro autores,
la guía de citación IEEE exige nombrarlos sin *et al.*.

**Publicación:** Revista de acceso abierto *Electronics* (MDPI). No pertenece a IEEE.

**Descarga abierta:**  
<https://www.mdpi.com/2079-9292/8/8/878>

**Copia local:**
`Oliveira-2019-open-source-low-cost-PV-smart-meter.pdf`

**Uso en el paper:** comparar el procedimiento de calibración, la arquitectura
de bajo costo y la trazabilidad de las mediciones.

### [6c] Medidor de potencia trifásico inalámbrico (UTN FRLP)

**Referencia IEEE:**

> C. Bustos, O. Rodríguez, H. Mazzeo, M. Zabaljauregui, and G. Cocha,
> “Implementación de un Sistema de Medición de Potencia Inalámbrico para una
> Carga Trifásica,” in *Actas 3.º Congr. de Investigación y Transferencia
> Tecnológica en Ingeniería Eléctrica (CITTIE 2019)*, UTN FRLP, Berisso,
> Argentina, Sep. 2019.

**Verificación (2026-12-10):** autores, congreso, lugar, fecha y resultados de
las Tablas 1 y 2 verificados directamente en el PDF local archivado. Contrasta
un prototipo basado en `ADE7758`, Arduino, ESP8266 y transformadores de
corriente `SCT-013` frente a un medidor patrón Landis & Gyr TVH4.322 Clase 0,2
y variador de fase (`Table 1` a $\mathrm{FP}=1$: error medio $1{,}3\,\%$;
`Table 2` a $\mathrm{FP}=0{,}5$: error medio $3{,}8\,\%$ en $P$, máx.
$7{,}1\,\%$, y $3{,}3\,\%$ en $Q$).

**Copia local:**
`Bustos-2019-medicion-potencia-inalambrico-trifasica-UTN-FRLP-CITTIE.pdf`

**Uso en el paper:** comparar arquitecturas basadas en circuito integrado
dedicado frente al procesamiento DSP propio y documentar experimentalmente el
impacto del desfase sin compensar de los TI `SCT-013` en potencia activa a bajo
factor de potencia.

## Antecedentes del proyecto undimotriz (UTN FRBA / CYTED)

Estas fuentes documentan únicamente el contexto institucional del banco
undimotriz de la UTN FRBA y la proyección trifásica futura del instrumento. No
constituyen validación experimental del vatímetro R01 ni caracterización
eléctrica del banco físico actual del Campus.

### [6d] Actualización del Proyecto Undimotriz (UTN FRBA)

**Referencia IEEE:**

> M. Pelissero, P. A. Haim, F. Gallo, and R. Tula, “Actualización de las
> actividades del Proyecto Undimotriz. Diez años de desarrollo en el sector
> energético marino,” *Proyecciones*, vol. 18, no. 2, pp. 27–42, Oct. 2020.

**Verificación (2026-12-10):** autores, título, revista, volumen, páginas y
fecha verificados en la portada y última página del PDF local archivado.

**Copia local:**
`Pelissero-2020-actualizacion-proyecto-undimotriz-UTN-FRBA.pdf`

**Uso en el paper:** respaldar la mención al laboratorio de energía undimotriz
de la UTN FRBA, el desarrollo de prototipos a escala 1:20 y 1:10 ensayados en el
INA con generador multipolo de imanes de neodimio y el requerimiento de medir
tensión, corriente y potencia en régimen variable.

### [6e] Análisis oscilatorio del generador UNDI UTN.BA

**Referencia IEEE:**

> M. Pelissero, A. Haim, F. Muiño, J. Pozzo, and F. Gallo, “Generador eléctrico
> UNDI UTN.BA: su análisis oscilatorio,” *Proyecciones*, vol. 17, no. 2,
> pp. 39–50, Oct. 2019.

**Verificación (2026-12-10):** autores, título, revista, volumen, páginas y
fecha verificados en la portada y última página del PDF local archivado.

**Copia local:**
`Pelissero-2019-generador-electrico-UNDI-UTN-BA-analisis-oscilatorio.pdf`

**Uso en el paper:** documentar el comportamiento dinámico oscilatorio del
prototipo 1:10 UNDI-UTN.BA ensayado en el canal de olas del INA y los
transitorios ante pérdida súbita de carga eléctrica.

### [6f] Informe CYTED Red REMAR — Argentina

**Referencia IEEE:**

> P. A. Haim, R. M. Tula, A. J. Lifschitz, and N. Cristofaro, “Las energías del
> mar en Argentina,” in *Las energías del mar en los países de Iberoamérica:
> Políticas, capacidades, recurso e integración en sus redes*, Informe de la Red
> REMAR, Programa Iberoamericano de Ciencia y Tecnología para el Desarrollo
> (CYTED), Dec. 2024.

**Verificación (2026-12-10):** autores del capítulo argentino, título del
informe, editorial CYTED y fecha verificados en portada, créditos y página 1 del
capítulo de Argentina en el PDF local archivado.

**Copia local:**
`CYTED-REMAR-2024-energias-del-mar-integracion-redes-Argentina.pdf`

**Uso en el paper:** contextualizar la integración en redes eléctricas de las
energías marinas en Argentina y el estado vigente de los desarrollos UTN.

## Normas y documentos normativos

### [7] Definiciones de magnitudes de potencia

**Referencia IEEE:**

> IEEE Standard Definitions for the Measurement of Electric Power Quantities
> Under Sinusoidal, Nonsinusoidal, Balanced, or Unbalanced Conditions, IEEE
> Std. 1459-2010 (Reaffirmed 2020), IEEE Power & Energy Society, 2010.

**Rama / Sociedad IEEE:** **IEEE Power & Energy Society (PES)** — *Power System Instrumentation and Measurements Committee (PSIM)*.

**Descarga o compra oficial:**  
<https://standards.ieee.org/ieee/1459/7578/>

**Uso en el paper:** referencia principal para `P`, `Q`, `S`, factor de potencia,
componentes fundamentales, componentes armónicas y condiciones no
sinusoidales. No debe reemplazarse por una explicación informal de Internet.

### [8] Medición de armónicos e interarmónicos

**Referencia IEC:**

> Electromagnetic Compatibility (EMC) — Part 4-7: Testing and Measurement
> Techniques — General Guide on Harmonics and Interharmonics Measurements and
> Instrumentation, for Power Supply Systems and Equipment Connected Thereto,
> IEC 61000-4-7:2002+AMD1:2008 CSV, International Electrotechnical
> Commission, 2009.

**Página oficial:**  
<https://webstore.iec.ch/en/publication/4228>

**Uso en el paper:** justificar ventana, agrupación espectral, armónicos e
interarmónicos. Es especialmente importante si el paper afirma resultados de
THD o compara el instrumento con un analizador de calidad de energía.

### [9] Calidad de energía y condiciones de ensayo

**Referencia IEC:**

> Electromagnetic Compatibility (EMC) — Part 4-30: Testing and Measurement
> Techniques — Power Quality Measurement Methods, IEC 61000-4-30, International
> Electrotechnical Commission.

**Página oficial:**  
<https://webstore.iec.ch/en/search-form?q=IEC%2061000-4-30>

**Uso en el paper:** consultar métodos de medición de calidad de energía y
condiciones de ensayo. No afirmar conformidad normativa si el prototipo no fue
ensayado con el procedimiento y la clase correspondiente.

### [10] Incertidumbre de medición

**Referencia:**

> Evaluation of Measurement Data — Guide to the Expression of Uncertainty in
> Measurement, JCGM 100:2008, BIPM, 2008.

**Descarga oficial:**  
<https://www.bipm.org/en/committees/jc/jcgm/publications>

**Uso en el paper:** construir el presupuesto de incertidumbre de tensión,
 corriente, potencia y factor de potencia. Es necesaria para que una
 comparación contra el Fluke 435-II no sea sólo una tabla de diferencias.

**Copia local:**
`JCGM-100-2008-GUM.pdf`

### Documentos metrológicos descargados

Además del GUM principal, el repositorio conserva documentos complementarios
para modelado, simulación Monte Carlo, evaluación de conformidad y vocabulario
metrológico:

- `JCGM-100-2008-GUM-amendment-2026.pdf`
- `JCGM-101-2008-Monte-Carlo.pdf`
- `JCGM-102-2011-measurement-models.pdf`
- `JCGM-106-2012-conformity-assessment.pdf`
- `JCGM-200-2012-metrology-vocabulary.pdf`
- `JCGM-GUM-1-introduction.pdf`
- `JCGM-GUM-5-2026-uncertainty.pdf`
- `JCGM-GUM-6-2020-modeling.pdf`

 ### [10a] Guía NIST para incertidumbre

 **Referencia IEEE:**

 > B. N. Taylor and C. E. Kuyatt, “Guidelines for Evaluating and Expressing the
 > Uncertainty of NIST Measurement Results,” NIST Technical Note 1297, 1994.

 **Descarga oficial:**  
 <https://www.nist.gov/pml/nist-technical-note-1297>

 **Copia local:**
 `NIST-TN-1297.pdf`

 **Uso en el paper:** explicar incertidumbre tipo A/tipo B, componentes,
 incertidumbre combinada y presentación de resultados.

 ### [10b] Libro abierto sobre armónicos y calidad de energía

 **Referencia:**

 > G. Romero and L. Martinez, Eds., *Power Quality: Harmonics Analysis and Real
 > Measurements Data*. Rijeka, Croatia: IntechOpen, 2011, doi: 10.5772/699.

 **Descarga abierta:**  
 <https://www.intechopen.com/books/172>

 **Uso en el paper:** antecedentes de armónicos, mediciones reales y
 procesamiento digital aplicado a calidad de energía.

 ### [10c] Fundamentos de ADC, SNR y FFT

 **Referencia técnica:**

 > Analog Devices, “Taking the Mystery out of the Infamous Formula, ‘SNR =
 > 6.02N + 1.76 dB,’ and Why You Should Care,” MT-001, tutorial.

 **Descarga:**  
 <https://www.analog.com/media/en/training-seminars/tutorials/MT-001.pdf>

 **Uso en el paper:** justificar cuantización, SNR, resolución ADC y límites de
 interpretación de una FFT. Es documentación técnica, no un artículo arbitrado.

 **Copia local:**
 `Analog-Devices-MT-001-SNR-ADC.pdf`

## Aislamiento óptico y sensores

### [11] IL300: diseño del amplificador lineal

**Referencia técnica:**

> Vishay Semiconductors, “Designing Linear Amplifiers Using the IL300
> Optocoupler,” Application Note 50, document no. 83708.

**Descarga oficial:**  
<https://www.vishay.com/docs/83708/appnote50.pdf>

**Copia local:**
`Vishay_IL300_AN50_83708_Rev1.8.pdf`

**Uso en el paper:** describir la realimentación óptica, linealidad, relación
 entre fotodiodos, selección de resistencias y limitaciones del aislamiento
 analógico. Es una nota de aplicación, no un artículo arbitrado.

### [12] IL300: monitoreo aislado de tensión y corriente

**Referencia técnica:**

> Vishay Semiconductors, “Using the IL300 Linear Optocoupler for Isolated
> Voltage and Current Monitoring,” Application Note.

**Descarga oficial:**  
<https://www.vishay.com/doc/?80660>

**Uso en el paper:** comparar la topología del AFE del proyecto con una
 aplicación de monitoreo aislado de tensión/corriente.

**Copia local:**
`Vishay-IL300-linear-isolated-voltage-current-monitor.pdf`

### [13] Sensor de corriente SCT-013

**Referencia técnica local:**

> YHDC, “SCT013 Current Transformer Datasheet,” datasheet de la familia SCT013.

**Referencia del repositorio:**  
`docs/datasheets/YHDC_SCT013_2024-07-30.pdf`

**Uso en el paper:** documentar relación de transformación, salida nominal,
rango y restricciones del sensor. La documentación P0 seleccionó SCT-013-060,
60 A/1 V; la pinza física disponible está identificada como SCT013-100,
100 A/1 V. La hoja local de la familia incluye esa variante; documentar la
etiqueta de la unidad y verificar su transferencia con el AFE antes de fijar
la calibración.

## Notas de aplicación ya archivadas en el repositorio

Estas fuentes **ya están disponibles localmente** y no es necesario volver a
descargarlas:

| Fuente | Archivo local | Uso |
|---|---|---|
| Vishay AN50, IL300 | `docs/references/Vishay_IL300_AN50_83708_Rev1.8.pdf` | Realimentación óptica, linealidad y amplificador aislado |
| Allegro AN296180 | `docs/references/Allegro_ACS71020-ACS37800_AN296180_Rev1.pdf` | Antecedente de sensores Hall y monitoreo de corriente |
| Allegro AN295045 | `docs/references/Allegro_Hall-Current-Sensing_AN295045_Rev2.pdf` | Comparación de tecnologías de sensado Hall |
| SparkFun/Qwiic | `docs/references/SparkFun_Qwiic-Power-Meter-ACS37800_Schematic.pdf` | Referencia de circuito de evaluación; no describe el hardware R01 |
| Datasheet IL300 | `docs/datasheets/Vishay_IL300_83622_Rev2.8.pdf` | Parámetros eléctricos, aislamiento y límites del componente |
| Datasheet SCT013 | `docs/datasheets/YHDC_SCT013_2024-07-30.pdf` | Familia de transformadores de corriente; falta confirmar la variante -060 |
| Datasheet MCP6002 | `docs/datasheets/Microchip_MCP6001-2-4_DS20001733L.pdf` | Operacional montado en `U7`/`U11` (1 MHz GBWP, 0,6 V/µs); DS20001733L, Mar. 2020 |
| Datasheet URA2415YMD-10WR3 | `docs/datasheets/MORNSUN_URA-URB_YMD-10WR3_2025-01-21.pdf` | Convertidor CC/CC aislado ±15 V, 9–36 VDC, aislamiento 1,5 kVDC; Rev. 2025.01.21-B/4, Jan. 2025 |

Las tres referencias Allegro y el esquema Qwiic son antecedentes de sensores
alternativos o de evaluación. No deben citarse como evidencia de que R01 usa
ACS37800/ACS712: la selección documental P0 de R01 fue SCT-013-060. La pinza
física disponible está identificada como SCT-013-100, 100 A/1 V.

## Documentación del instrumento patrón

### [14] Fluke 435-II

**Referencia técnica:**

> Fluke Corporation, *Fluke 434-II/435-II/437-II Three-Phase Power Quality
> Analyzer: Users Manual*.

**Referencia local relacionada:**  
`docs/datasheets/README.md`

**Uso en el paper:** documentar el procedimiento de comparación, las funciones
 utilizadas como referencia y las condiciones de medición. Registrar modelo,
 número de serie, fecha de calibración y configuración usada en el ensayo.

## Cómo completar las citas IEEE antes de entregar

- Descargar cada artículo desde IEEE Xplore y completar autores, año,
 publicación, volumen, número, páginas y DOI directamente desde la primera
 página del PDF.
- El formato IEEE se aplica también a fuentes no IEEE: se conserva la
 información bibliográfica propia del editor y se cita el enlace o DOI.
- No inventar autores, DOI o páginas a partir del título del buscador.
- Citar IEEE 1459 e IEC 61000-4-7 como normas, no como artículos.
- Citar datasheets y application notes sólo para especificaciones del
 componente y topologías recomendadas.
- Para resultados propios, describir siempre frecuencia, amplitud, carga,
 ventana, frecuencia de muestreo, número de muestras, instrumento patrón,
 incertidumbre y criterio de aceptación.
