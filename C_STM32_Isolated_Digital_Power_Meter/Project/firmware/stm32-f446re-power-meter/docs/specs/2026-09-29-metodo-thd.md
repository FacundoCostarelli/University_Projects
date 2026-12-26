# Método de estimación de THD implementado

**Fecha:** 29 de septiembre de 2026  
**Origen:** hallazgo F08 de
[`docs/audits/2026-09-28-auditoria-firmware-software-bibliografia.md`](../../../../docs/audits/2026-09-28-auditoria-firmware-software-bibliografia.md)  
**Estado:** descripción del prototipo vigente. **No afirma conformidad con
IEC 61000-4-7.**

## 1. Procedimiento

Implementación: `calculate_harmonics_rfft()` y `calculate_power_quality()` en
`Core/Src/signal_processor.c`; `frequency_estimate()` y `thd_calculate()` en
`Core/Src/signal_tools.c`.

| Paso | Implementación |
|---|---|
| Ventana de análisis | 2000 pares V/I a 10 kS/s (200 ms), sin sincronización con la fundamental |
| Componente continua | Se resta la media de la ventana antes del análisis |
| Fundamental | Cruces ascendentes por cero del canal de **tensión** (sin histéresis, ver F09); la corriente usa la misma fundamental |
| Dominio aceptado | 30 Hz ≤ f₁ ≤ 100 Hz; fuera de ese dominio THD se marca inválido (F07, pendiente) |
| Ponderación | Hann simétrica, w[n] = 0,5·(1 − cos(2πn/(N−1))), N = 2000 |
| Transformada | RFFT CMSIS-DSP de 2048 puntos con 48 ceros de relleno |
| Resolución de bin | fs/2048 = 4,8828 Hz; resolución efectiva limitada por la ventana de 200 ms |
| Armónico h | Bin central c = round(h·f₁·2048/fs); se suma la energía de c−1, c y c+1 |
| Amplitud | A_h = (2 / Σw)·√E_h, con Σw = 0,5·(N−1) |
| Cantidad | h = 1…40 mientras h·f₁ < fs/2 |
| Validez | Al menos dos armónicos y A₁ ≥ 1 mV (tensión) o 1 mA (corriente) |
| Resultado | THD_F = √(Σ_{h≥2} A_h²) / A₁ (relativa a la fundamental) |

## 2. Propiedades observadas

Réplica NumPy del algoritmo, sin ejecución en el firmware:
[`thd_model.py`](../../../../docs/audits/evidence/2026-09-28/thd_model.py),
salida en [`thd-model.txt`](../../../../docs/audits/evidence/2026-09-28/thd-model.txt).
Se usó una señal 1 + 0,1·h3 + 0,05·h5 (THD real 11,180 %).

- **Amplitud absoluta sobrestimada.** Sumar la energía de tres bins con
  escala 2/Σw no corrige el ancho de banda equivalente de ruido de Hann
  (1,5 bins). Por eso A_h resulta alrededor de 1,22–1,24 veces el valor real
  (≈ √1,5). Hoy el firmware sólo transmite THD, pero cualquier uso futuro de
  amplitudes o fases armónicas (por ejemplo Q/D, F06) requiere corregirlo y
  validarlo. Desde el 30/09, Q1 y D **no** usan estas amplitudes: estiman
  la fundamental por proyección Hann en f1 (`fundamental_phasors_estimate()`
  en `signal_tools.c`).
- **THD como cociente.** El sesgo común se cancela en primera aproximación. En
  el modelo, el error fue de −0,07 a +0,01 puntos porcentuales entre 30 y
  97 Hz, incluida una fundamental fuera de bin (51,3 Hz).
- **Borde inferior del dominio.** El barrido de la auditoría del 05/09
  (`docs/audits/evidence/2026-09-05/thd-sweep.txt`) estimó 29,999998 Hz para
  una señal de 30 Hz y marcó THD inválido. El límite de 30 Hz no es robusto
  frente al redondeo del estimador; queda vinculado a F07.

## 3. Aspectos a contrastar con IEC 61000-4-7 (pendiente)

No hay copia local de la norma. La guía pública consultada para esta
comparación describe una ventana de 200 ms, resolución de 5 Hz y agrupación
de 7 bins para armónicos. Se conserva como referencia de trabajo, no como
copia ni sustituto de la norma:
[Newtons4th, IEC 61000-4-7 harmonic and interharmonic grouping]
(https://www.newtons4th.com/media/docs/D000134-APP-GUIDE-IEC61000-4-7-Harmonic-and-interharmonic-grouping.pdf).

La implementación actual coincide con la duración nominal de 200 ms, pero no
con la resolución ni la agrupación de esa referencia:

1. Usa RFFT de 2048 puntos: 4,8828 Hz/bin, no 5 Hz.
2. Usa Hann y suma fija de tres bins, no agrupación de siete bins con bordes
   ponderados.
3. No calcula ni transporta subgrupos de interarmónicos.
4. El límite de 40 armónicos y la clase de exactitud siguen sin resolverse.

La comparación reproducible está en
[`thd_model.py`](../../../../docs/audits/evidence/2026-09-28/thd_model.py).
Incluye dos fundamentales fuera de bin, un tercer armónico y un componente
interarmónico a 75 Hz. El modelo permite verificar comportamiento numérico,
pero no convierte al firmware en un instrumento conforme.

## 4. Pruebas pendientes

La validación ejecutable del modelo cubre:

- fundamentales fuera de bin a 48,3 Hz y 51,3 Hz;
- un tercer armónico de amplitud conocida;
- un interarmónico de 75 Hz, que el THD actual no reporta como magnitud
  separada;
- comparación de la energía del grupo de 7 bins con la amplitud conocida.

Todavía requiere:

- ejecutar el mismo ensayo sobre firmware ARM o datos adquiridos;
- contrastar la definición exacta de agrupación con la norma adquirida;
- probar interarmónicos variables, ruido y señales registradas;
- comparar contra Fluke 435-II y construir el presupuesto de error.
