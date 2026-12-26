# Definiciones de potencias adoptadas

**Referencia normativa:** IEEE Std 1459-2010  
*(IEEE Standard Definitions for the Measurement of Electric Power Quantities Under Sinusoidal, Nonsinusoidal, Balanced, or Unbalanced Conditions)*  
Revisión 2025 disponible; se mantiene la separación fundamental / no-fundamental como criterio principal.

---

## 1. Magnitudes calculadas sobre cada ventana de 200 ms

Sobre cada ventana de análisis de 200 ms (2000 muestras a 10 kS/s), una vez eliminada la componente continua de tensión y de corriente, se calculan las siguientes magnitudes:

### 1.1 Potencia activa total

$$
P = \frac{1}{M}\sum_{n=0}^{M-1} v[n]\,i[n]
$$

Incluye la contribución de la fundamental y de los armónicos.  
Unidades: W. ($M = 2000$ es la cantidad de muestras por ventana; se usa $M$ para no confundirla con la potencia no activa $N$.)

### 1.2 Potencia aparente total

$$
S = V_{\mathrm{rms,ac}} \cdot I_{\mathrm{rms,ac}}
$$

Unidades: VA.

### 1.3 Factor de potencia total

$$
\mathrm{FP} = \frac{P}{S}
$$

Recortado al intervalo $[-1, 1]$.  
El signo indica el sentido del flujo de potencia activa (positivo = consumo, negativo = generación/inversión de flujo).  
**No** indica carácter inductivo o capacitivo.

---

## 2. Potencia reactiva $Q$ y potencia de distorsión $D$

Para cumplir el requisito de reportar potencia reactiva $Q$ y potencia de distorsión $D$ de forma separada, se adopta $Q_1$ según **IEEE 1459**, se reporta en paralelo la potencia no activa $N$ de la norma y se define $D$ como la parte de la potencia no activa no explicada por $Q_1$ (definición derivada, no literal de la norma):

### 2.1 Potencia reactiva de la fundamental (definición adoptada para $Q$)

$$
Q = Q_1 = V_1 \cdot I_1 \cdot \sin\varphi_1
$$

donde:
- $V_1$, $I_1$ = **valores eficaces (RMS)** de las componentes fundamentales de tensión y corriente (consistentes con $P$ y $S$, que también son RMS),
- $\varphi_1 = \theta_{v1} - \theta_{i1}$ = ángulo de fase de la fundamental de tensión menos el de la fundamental de corriente.

**Significado del signo:**
- $Q > 0$ → carga inductiva a la frecuencia fundamental,
- $Q < 0$ → carga capacitiva a la frecuencia fundamental.

### 2.2 Potencia de distorsión (definición adoptada para $D$)

$$
D = \sqrt{\max\left(0,\; N^2 - Q_1^2\right)} = \sqrt{\max\left(0,\; S^2 - P^2 - Q_1^2\right)}
$$

Esta magnitud representa la parte de la potencia no activa que **no** es atribuible a la reactiva de la fundamental. La saturación a cero evita resultados negativos (y NaN) en la raíz por ruido y error de estimación.

**Nota:** IEEE 1459 define $Q_1$, la potencia aparente no fundamental $S_N$ (con sus componentes $D_I$, $D_V$, $D_H$) y la potencia no activa $N$. La $D$ aquí definida es una magnitud derivada de esas cantidades y no una definición literal de la norma.

### 2.3 Potencia no activa total (magnitud reportada en paralelo, IEEE 1459)

$$
N = \sqrt{\max\left(0,\; S^2 - P^2\right)}
$$

Relación: $N^2 = Q_1^2 + D^2$. Unidades: var.

$N$ se calcula solo a partir de $P$ y $S$ (dominio del tiempo): no requiere fase ni espectro, por lo que es válida aun con la calibración de fase pendiente. Se entrega junto con $Q_1$ y $D$ para que el usuario disponga de ambas descomposiciones de la potencia no activa.

---

## 3. Justificación del criterio elegido

Se descarta la definición de Budeanu

$$
Q_B = \sum_{h=1}^{H} V_h I_h \sin\varphi_h, \qquad
D_B = \sqrt{S^2 - P^2 - Q_B^2}
$$

por los siguientes motivos, alineados con IEEE 1459:

1. Requiere el conocimiento de la fase de **todos** los armónicos (no solo de la fundamental).
2. Las contribuciones reactivas de distintos armónicos pueden cancelarse entre sí, dificultando la interpretación física del resultado.
3. La norma privilegia $Q_1$ (reactiva de la fundamental) y la potencia no activa $N$ (o la aparente no fundamental $S_N$) por sobre la suma de Budeanu.

La definición adoptada ($Q = Q_1$, $D = \sqrt{\max(0,\,N^2 - Q_1^2)}$) es la más cercana al espíritu de IEEE 1459 y permite separar claramente el efecto del desfase fundamental del efecto de la distorsión.

---

## 4. Nota sobre el signo de $Q$

El signo de $Q_1$ depende de la calibración de fase relativa entre los canales de tensión y corriente.  

Dicha calibración se encuentra **pendiente** al momento de la presente entrega. Por lo tanto:

- El valor de $|Q_1|$ ya es utilizable.
- El signo reportado debe considerarse **provisorio** hasta completar el procedimiento de calibración de fase.
- Se transmite el valor de $Q_1$ junto con un indicador de validez de fase (`Q_sign_valid`).
- $N$ no depende de la calibración de fase, y $D$ depende de $Q_1^2$, por lo que ninguna de las dos se ve afectada por el signo de $Q_1$.

---

## 5. THD (Total Harmonic Distortion)

Los valores de THD de tensión y de corriente se calculan respecto de la fundamental según:

$$
\mathrm{THD} = \frac{\sqrt{\sum_{h=2}^{H} A_h^2}}{|A_1|}
$$

**Limitaciones del estimador de prototipo (documentadas):**
- Rango de validez de frecuencia: 30 Hz – 100 Hz.
- Ventana fija de 200 ms (no sincronizada a un número entero de ciclos).
- Estimación de frecuencia por cruces ascendentes por cero de la tensión (sin histéresis).
- Ventana de Hann + RFFT de 2048 puntos (resolución ≈ 4,88 Hz).
- Agrupación de energía de tres bins alrededor de cada armónico.
- Hasta el armónico 40 o 5 kHz (lo que ocurra primero).
- Invalidación si la fundamental es < 1 mV o < 1 mA, o si la frecuencia estimada está fuera de 30–100 Hz.
- Al no estar la ventana sincronizada a un número entero de ciclos, aparece *spectral leakage* (mitigado parcialmente por la ventana de Hann y la agrupación de bins), que puede elevar artificialmente el THD si la frecuencia de red no es estable.

Este THD se utiliza **únicamente como indicador de presencia de armónicos** y no como magnitud metrológica conforme a IEC 61000-4-7.

---

## 6. Resumen de magnitudes entregadas

| Magnitud              | Símbolo     | Fórmula principal                  | Estado actual          |
|-----------------------|-------------|------------------------------------|------------------------|
| Potencia activa       | $P$         | Promedio de $v\cdot i$             | Implementada           |
| Potencia aparente     | $S$         | $V_{\mathrm{rms}} \cdot I_{\mathrm{rms}}$ | Implementada    |
| Factor de potencia    | FP          | $P/S$ (recorte $[-1,1]$)           | Implementada           |
| Reactiva fundamental  | $Q = Q_1$   | $V_1 I_1 \sin\varphi_1$            | Implementada (30/09); signo provisorio |
| No activa (IEEE 1459) | $N$         | $\sqrt{\max(0,\,S^2 - P^2)}$       | Implementada y transmitida (30/09) |
| Distorsión            | $D$         | $\sqrt{\max(0,\,S^2 - P^2 - Q_1^2)}$ | Implementada (30/09) |
| THD tensión/corriente | THD_V/I     | Estimador de prototipo             | Implementado (con límites) |
| FP de desplazamiento  | FP1         | $\cos\varphi_1 = P_1/S_1$          | Sólo en la pantalla (05/11, §8) |
| Factor de cresta V/I  | FC_V/I      | pico / RMS de alterna              | Sólo en la pantalla (05/11, §8) |
| Armónicos 2 a 15 de I | $I_h/I_1$   | RFFT del THD, ±2 bins              | Sólo en la pantalla (05/11, §8) |

Estado al 30/09/2026: “implementada” significa calculada en firmware,
transmitida en `MSG_POWER_MEASUREMENTS` versión 2 y presentada en el visor,
con verificación sintética. No hay validación física ni metrológica. Las tres
filas del 05/11 se calculan en firmware y se muestran en la página 3 de la
pantalla, pero no viajan al visor.

---

## 7. Implementación (30/09/2026, hallazgo F06)

- **Estimador de $V_1$, $I_1$, $\varphi_1$:** proyección con ventana
  de Hann simétrica a la frecuencia fundamental estimada, sobre las mismas
  2000 muestras sin DC usadas para $P$ y $S$. Ambos canales comparten
  ventana y oscilador. $Q_1 = \mathrm{Im}(\underline{V}_1 \underline{I}_1^{*})$,
  con fasores RMS. No se usan las amplitudes de la
  RFFT de tres bins, que están sesgadas (ver método THD).
- **Validez:** los mismos criterios de §5 que THD: $f_1$ entre 30 y
  100 Hz, amplitud de $V_1 \ge 1$ mV e $I_1 \ge 1$ mA. Si no se
  cumplen, $Q_1$ y $D$ se transmiten como 0 con el bit 7
  `FUNDAMENTAL_INVALID`. $N$ se transmite siempre. $Q_1$ y $D$
  heredan el dominio 30–100 Hz (F07 pendiente).
- **Banda:** $Q_1$ usa sólo $h = 1$. $N$ y $D$ se calculan en
  el dominio del tiempo sobre toda la banda adquirida: incluyen armónicos,
  interarmónicos y ruido, sin el límite de 40 armónicos de THD.
- **`Q_sign_valid`:** equivale a la negación del bit 4
  `PHASE_UNCALIBRATED`; no se transmite un bit separado. El desfase entre
  canales, incluido el retardo de conversión secuencial del ADC, no se
  compensa.
- **Unidades:** $Q_1$, $N$ y $D$ en var.
- **Propiedades numéricas** (modelo float32,
  [`q_d_model.py`](../audits/evidence/2026-09-30/q_d_model.py)):
  - $Q_1$ difiere del valor analítico en ≤ 0,0012 % de $S$, incluso
    con fundamentales fuera de bin (30,5–99 Hz).
  - $D$ está **mal condicionada cerca de cero**: un error $\Delta Q_1$
    produce $D \approx \sqrt{2 N |\Delta Q_1|}$. Con ruido de 0,1 %
    en V e I, una carga senoidal pura da $D \approx 0{,}85$ % de $S$.
  - $D$ hereda el error de $P$ y $S$ cuando la ventana de 200 ms no
    contiene ciclos enteros: 0,34 % de $S$ a 30,5 Hz con corriente
    distorsionada.

---

## 8. Magnitudes de la página 3 de la pantalla (05/11/2026, issue #31)

Se calculan en cada ventana y sólo se muestran en la pantalla: no viajan en
`MSG_POWER_MEASUREMENTS`. Llevarlas al visor es la segunda etapa del issue.

### 8.1 Factor de potencia de desplazamiento ($\mathrm{FP}_1$)

$$
\mathrm{FP}_1 = \cos\varphi_1 = \frac{P_1}{S_1} =
\frac{\mathrm{Re}(\underline{V}_1 \underline{I}_1^{*})}{|\underline{V}_1|\,|\underline{I}_1|}
$$

Se calcula con los mismos fasores de $Q_1$ (§7) y su misma validez. Es el
*fundamental power factor* $\mathrm{PF}_1$ de IEEE 1459. Como el FP, su
signo indica el sentido del flujo de la potencia activa; el carácter
inductivo o capacitivo lo da el signo de $Q_1$, con la misma regla de la
§4. Con tensión senoidal, $\mathrm{FP} = \mathrm{FP}_1 / \sqrt{1 + \mathrm{THD}_I^2}$:
la página 3 muestra si un FP bajo viene del desfase o de la distorsión.

### 8.2 Factor de cresta de cada canal ($\mathrm{FC}$)

Es el mayor apartamiento de los códigos crudos de la ventana respecto de la
continua, dividido por el RMS de alterna del canal: la continua y el RMS que
muestra la pantalla.

- **Antes del retardo fraccionario:** su interpolación agrega rizado en los
  flancos, y con una cuadrada subía el pico de la corriente un 27 %
  (revisión del PR #32).
- **Piso:** con menos de 1 mV o 1 mA de RMS, el de $P$ y $S$, no está
  definido. Lo que queda al restar la continua es redondeo, y un canal
  plano daría 1,00.
- **Límite:** con 10 kHz de muestreo subestima los picos muy rápidos.

### 8.3 Armónicos 2 a 15 de la corriente

Son los mismos 40 con que se calcula el THD (RFFT de 2048 puntos con Hann
sobre 2000 muestras, ±2 bins por armónico), divididos por la fundamental; valen
lo mismo que el THD de la corriente. La escala absoluta de cada armónico,
$\sqrt{1{,}5 \cdot 2048/2000} = 1{,}2395$ veces la amplitud, se cancela en el
cociente. El error medido en host entre 49,5 y 50,5 Hz es de 0,064 pp o menos
en los impares
([`test_harmonic_accuracy.c`](../../firmware/stm32-f446re-power-meter/tests/test_harmonic_accuracy.c));
no es la medición normalizada de la IEC 61000-4-7.

---

## 9. Actualización de implementación y encuadre normativo (11/12/2026)

Las secciones §4, §5 y §7 conservan el registro histórico del 30/09/2026. En la implementación vigente en `main` (`signal_processor.c` y `signal_tools.c`) se integraron las siguientes mejoras sobre ese antecedente:

- **Adquisición y compensación de fase:** muestreo simultáneo Dual ADC (`ADC_DUALMODE_REGSIMULT`, *skew* medido $+29\,\text{ns}$) y filtro FIR de retardo fraccionario (63 *taps* Blackman en corriente y 31 muestras en tensión), con calibración física Etapa A cargada en la escala `100V` ($-42{,}29\,\mu\text{s}$, $\sigma = 1{,}22\,\mu\text{s}$). La Etapa B de fase y el contraste de potencia contra el `Fluke 435-II` permanecen pendientes ([#10, #15](../status/2026-11-30-calibracion-r01.md)).
- **Ventana coherente y estimación de frecuencia:** prefijo de ciclos enteros $M_{\mathrm{coh}} \le 2000$ muestras (`signal_coherent_sample_count`) para $V_{\mathrm{rms,ac}}$, $I_{\mathrm{rms,ac}}$, continua, $P$, $S$, $N$ y proyección síncrona de $\underline{V}_1, \underline{I}_1$ (`fundamental_phasors_estimate`). La frecuencia se estima tras un pasabajos Butterworth de 2.º orden a $150\,\text{Hz}$, con histéresis adaptativa del $15\,\%$ RMS, mínimo de 3 cruces y dispersión entre intervalos $\le 5\,\%$ (`frequency_estimate`).
- **Espectro y umbrales relativos:** integración espectral de $\pm 2$ bins (5 bins por armónico, $r=2$) sobre RFFT de 2048 puntos con ventana de Hann y *zero-padding* desde 2000 muestras, más umbrales relativos al fondo de escala con histéresis $\times 1{,}25$ ($2\,\%$ RMS para $f_1$, $\mathrm{FC}$, $\mathrm{FP}_1$, $Q_1$, $D$; $10\,\%$ pico para $\mathrm{THD}$ y barras).

En conjunto, el sistema adopta los criterios de **IEEE Std 1459-2010** (con $D$ como magnitud derivada bajo $P_H \approx 0$) y un perfil funcional de monitoreo/diagnóstico de armónicos sin PLL, **sin acreditar conformidad ni certificación** bajo IEC 61000-4-7, IEC 61000-4-30 (Clase A ni S) ni ensayo dieléctrico IEC 61010-1. El detalle comparativo y la justificación técnica completa figuran en [`2026-12-11-encuadre-normativo.md`](2026-12-11-encuadre-normativo.md).

---

*Documento preparado para la entrega 2026. Criterio de potencias alineado con IEEE Std 1459-2010.*
