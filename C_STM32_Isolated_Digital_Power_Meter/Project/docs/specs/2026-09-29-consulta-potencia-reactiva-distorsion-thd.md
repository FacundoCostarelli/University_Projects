# Consulta al profesor: potencia reactiva, potencia de distorsión y THD

**Fecha:** 29 de septiembre de 2026  
**Proyecto:** Medidor de potencia monofásico — Medidas Electrónicas I  
**Alcance:** un canal de tensión y un canal de corriente

## Objetivo de la consulta

Definir un método técnicamente correcto y defendible para calcular y presentar
la potencia reactiva `Q`, la potencia de distorsión `D` y la distorsión armónica
total `THD`, especialmente cuando las señales de tensión o corriente no son
sinusoidales.

La consulta es necesaria antes de cerrar la implementación y el paper, porque
la expresión actualmente usada para `Q` puede mezclar potencia reactiva y
distorsión.

## Antecedente bibliográfico: OpenZmeter

El artículo de Viciana *et al.*, “OpenZmeter: An Efficient Low-Cost Energy
Smart Meter and Power Quality Analyzer”, *Sustainability*, vol. 10, n.° 11,
4038, 2018, DOI `10.3390/su10114038`, describe un medidor monofásico abierto
con:

- medición de tensión y corriente;
- potencia activa, reactiva, aparente y de distorsión;
- factor de potencia;
- FFT y armónicos hasta el orden 50;
- THD y eventos de calidad de energía;
- muestreo a 15,625 kHz;
- ventanas de 10 ciclos para agregación;
- análisis de señales en una instalación real durante dos semanas.

El artículo es útil como antecedente de arquitectura y funcionalidades. Sin
embargo, la sección publicada no detalla suficientemente las ecuaciones,
convenciones de signo, separación entre `Q` y `D` ni el presupuesto de
incertidumbre. Por lo tanto, no se debe asumir que su método sea directamente
equivalente a una definición de IEEE 1459.

## Implementación actual del proyecto

### Potencia activa

El firmware calcula la potencia activa como el promedio del producto
instantáneo:

```text
P = promedio(v[n] * i[n])
```

Esto corresponde a la potencia activa total de la ventana utilizada.

### Potencia aparente

La potencia aparente se calcula como:

```text
S = Vrms * Irms
```

La tensión y la corriente RMS se obtienen sobre la misma ventana física,
después de retirar el offset DC.

### Factor de potencia

El firmware calcula:

```text
FP = P / S
```

con saturación al intervalo `[-1, 1]` y protección para `S` cercana a cero.

### Potencia reactiva actual

La implementación actual calcula solamente una magnitud positiva:

```text
Q_actual = sqrt(S² - P²)
```

Esta expresión puede ser razonable como potencia no activa global en un caso
sinusoidal, pero presenta dos problemas para señales distorsionadas:

1. no conserva el signo de `Q`, por lo que no distingue comportamiento
   inductivo de capacitivo;
2. la diferencia `S² - P²` puede incluir simultáneamente potencia reactiva y
   potencia asociada a armónicos.

Por este motivo, el valor actual no debe presentarse todavía como una
separación normativa completa entre potencia reactiva y potencia de
distorsión.

### Potencia de distorsión

Actualmente `D` no se calcula ni se transmite.

Una relación que aparece en modelos de potencia no sinusoidal es:

```text
D = sqrt(S² - P² - Q²)
```

Pero esta expresión sólo puede utilizarse después de definir con precisión qué
`Q` se está calculando: reactiva fundamental, reactiva total u otra definición
normativa. Si `Q` se obtiene incorrectamente como `sqrt(S² - P²)`, entonces
`D` no puede separarse de forma válida.

### THD

El firmware calcula THD por separado para tensión y corriente. El flujo actual
es:

1. tomar una ventana sincronizada de tensión y corriente;
2. retirar el componente DC;
3. aplicar una ventana Hann;
4. ejecutar una RFFT de 2048 puntos;
5. obtener la energía de tres bins alrededor de cada frecuencia armónica;
6. estimar las amplitudes `A1`, `A2`, ..., `AH`;
7. calcular:

```text
THD = sqrt(A2² + A3² + ... + AH²) / abs(A1)
```

La implementación vigente considera hasta 40 armónicos. La frecuencia
fundamental aceptada para este cálculo está actualmente limitada a 30–100 Hz.
Ambos límites deben conciliarse con el requisito académico y con el método que
se adopte.

## Diferencia conceptual entre las magnitudes

| Magnitud | Significado |
|---|---|
| `P` | Potencia activa promedio transferida |
| `S` | Potencia aparente, `Vrms × Irms` |
| `Q` | Potencia reactiva; requiere una definición y, normalmente, signo |
| `D` | Componente de potencia asociada a distorsión/no sinusoidalidad |
| `THD-V` | Distorsión armónica total de la tensión |
| `THD-I` | Distorsión armónica total de la corriente |
| `FP` | Relación entre potencia activa y aparente; puede verse afectado por desfase y distorsión |

`THD` no es una potencia. Es un indicador relativo de contenido armónico.
Tampoco permite, por sí sola, separar la potencia reactiva de la potencia de
distorsión.

## Decisiones que se deben consultar

1. ¿Qué definición de `Q` debe adoptarse para el proyecto: potencia reactiva
   fundamental, potencia reactiva total u otra definición de IEEE 1459?
2. ¿Debe calcularse y transmitirse el signo de `Q` para distinguir cargas
   inductivas y capacitivas?
3. ¿Se debe implementar `D` explícitamente o basta con declarar que queda fuera
   del alcance de esta entrega?
4. Si se implementa `D`, ¿qué ecuación y qué componentes espectrales deben
   utilizarse?
5. ¿La potencia activa debe calcularse con las señales totales o únicamente con
   sus componentes fundamentales para alguna de las magnitudes reportadas?
6. ¿La THD debe calcularse con FFT, con proyección síncrona o con otro método?
7. ¿El límite de 40 armónicos y la ventana actual son suficientes para el
   objetivo académico?
8. ¿Debe alinearse el resultado con IEC 61000-4-7, o sólo presentarse como una
   estimación de prototipo sin afirmar conformidad?
9. ¿Qué cargas o señales deben utilizarse para validar el método: resistiva,
   inductiva, capacitiva, rectificador, fuente conmutada o combinaciones?
10. ¿Qué magnitudes mínimas deben quedar en la interfaz y en la telemetría para
    la entrega 2026?

## Propuesta de validación después de la decisión

Una vez definida la convención, se propone validar con:

- carga predominantemente resistiva: `Q` cercano a cero;
- carga inductiva conocida: `Q` con signo inductivo;
- carga capacitiva conocida, si está disponible: `Q` con signo opuesto;
- señal sinusoidal con desfase conocido;
- señal con tercer y quinto armónico de amplitud conocida;
- comparación de `P`, `S`, `Q`, `D`, `FP` y `THD` contra valores calculados
  independientemente;
- comparación posterior contra el Fluke 435-II, registrando condiciones,
  configuración, calibración e incertidumbre.

## Estado y advertencias

- La implementación actual de `Q` no debe interpretarse como una separación
  completa entre reactiva y distorsión.
- `D` todavía no se transmite.
- THD de tensión y corriente sí está integrado y su método está descrito. La
  validación frente al alcance elegido sigue pendiente.
- El paper de OpenZmeter demuestra un antecedente funcional, pero no reemplaza
  la decisión normativa ni la validación del proyecto propio.
- Ninguna de estas definiciones debe presentarse como validada
  metrológicamente antes de ensayar el conjunto R01 con señales conocidas y un
  instrumento patrón.

## Criterio adoptado tras la consulta

El criterio formal de potencias y magnitudes resultante fue definido y documentado en:
- [Definiciones de potencias adoptadas (IEEE Std 1459-2010)](../references/definiciones_potencias_IEEE1459.md).

Se adopta la potencia reactiva de la fundamental $Q = Q_1 = V_1 I_1 \sin\varphi_1$ (con signo según el ángulo de fase fundamental), la potencia no activa total $N = \sqrt{\max(0, S^2 - P^2)}$ calculable en el dominio del tiempo y la potencia de distorsión derivada $D = \sqrt{\max(0, N^2 - Q_1^2)}$.

## Referencias internas

- [Definiciones de potencias adoptadas (IEEE Std 1459-2010)](../references/definiciones_potencias_IEEE1459.md).
- [Referencias bibliográficas del medidor](../references/ieee-power-meter-references.md).
- [Método THD vigente](../../firmware/stm32-f446re-power-meter/docs/specs/2026-09-29-metodo-thd.md).
- `firmware/stm32-f446re-power-meter/Core/Src/signal_tools.c`.
- `firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c`.
- [Estado vigente del proyecto](../status/2026-09-28-estado-vigente.md).
