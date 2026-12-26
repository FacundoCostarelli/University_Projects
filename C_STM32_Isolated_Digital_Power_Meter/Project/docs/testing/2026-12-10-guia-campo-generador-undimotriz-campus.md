# Guía de campo: mediciones en el generador undimotriz a escala (UTN FRBA Campus)

Guía operativa e imprimible para la jornada de medición en el **Laboratorio de Ingeniería Civil (UTN FRBA — Sede Campus)** con el vatímetro R01 *as-built* sin PC (lectura directa en pantalla TFT ILI9341) y un multímetro True-RMS del laboratorio.

- **Planilla asociada:** [`planilla-mediciones-generador-undimotriz-campus.xlsx`](planillas/planilla-mediciones-generador-undimotriz-campus.xlsx)
- **Script generador:** [`generar_planilla_undimotriz.py`](../../scripts/calibracion/generar_planilla_undimotriz.py)
- **Referencias técnicas:** [rangos de medición R01](../specs/rangos-de-medicion.md) · [estado calibración 30/11/2026](../status/2026-11-30-calibracion-r01.md) · [biblioteca undimotriz](../papers/README.md) · [simulación puente rectificador trifásico](../../hardware/analog-front-end/simulations/reference/rectification/input_rectification.asc)

---

## 1. Alcance de la campaña

Esta jornada es una **campaña de medición en campo y validación operativa del vatímetro** sobre el banco undimotriz a escala, con contraste paralelo frente a un multímetro True-RMS cuando esté disponible.

- **No constituye calibración del vatímetro:** el equipo ya fue calibrado en banco a 50 Hz el 30/11/2026 ([`2026-11-30-r01.json`](../calibration/datos/2026-11-30-r01.json)), y un generador experimental no es un patrón metrológico.
- **No constituye caracterización formal del generador:** los datos permiten observar su comportamiento eléctrico real (tensión, corriente, frecuencia, potencia y armónicos) en condiciones reales de laboratorio.

### Configuración prevista del banco (a confirmar en Paso 0)

- **Generador y topología:** generador eléctrico multipolo de imanes permanentes conectado en **trifásico triángulo ($\Delta$) sin neutro** (3 hilos: `R`, `S`, `T`).
- **Tensión de línea entre fases ($V_{\text{LL}}$):** hasta **$\approx 80\,\text{V}_{\text{rms}}$** (al borde del aviso del 95 % de la escala `100 V` = `80,25 Vrms`, con techo sin recorte en `84,48 Vrms` / `±119,5 Vp`).
- **Frecuencia eléctrica:** variable en principio en **`0–100 Hz`** (operación completa del TFT en `30–100 Hz`).
- **Rectificador previsto:** **puente trifásico no controlado de 6 diodos (topología B6U)** —equivalente al bloque trifásico de [`input_rectification.asc`](../../hardware/analog-front-end/simulations/reference/rectification/input_rectification.asc)— cuya corriente de línea presenta armónicos característicos **$h_5, h_7, h_{11}, h_{13}$** (todos observables en la Página 3 del TFT `h2–h15`).
- Los artículos publicados del proyecto UTN FRBA (`Pelissero-2020`, `Pelissero-2019`) no detallan la placa eléctrica del generador instalado actualmente, por lo que el relevamiento visual (Paso 0) y la medición en vacío entre fases (Paso 1) siguen siendo obligatorios antes de conectar el vatímetro.

---

## 2. Reglas críticas de conexión (trifásico $\Delta$ y rectificador)

En el generador **trifásico en triángulo ($\Delta$) sin neutro con etapa rectificadora B6U posterior**, respetar sin excepción:

1. **Medir SIEMPRE en el lado AC, ANTES del rectificador.**
   - El TFT muestra `Vrms-AC` e `Irms-AC` (componente alterna pura, descontando la continua) y la pinza `SCT-013-100` es un transformador de corriente que **no mide DC**. Medir sobre el bus DC posterior al puente de diodos arrojaría lecturas nulas o de mero rizado.
2. **Conexión en sistema trifásico $\Delta$ sin neutro (método de los dos vatímetros / Blondel):**
   - **No existe neutro (`R-N`):** todas las mediciones de tensión se hacen **entre fases ($V_{\text{LL}}$)** y **no se debe multiplicar por 3** una lectura individual.
   - Para medir potencia trifásica activa total $P_{3\phi}$ en régimen estable (válido incluso con la distorsión no lineal del puente rectificador B6U), registrar pares consecutivos en la Hoja 2 (`C1+C2`, `C3+C4`, etc.):
     - **Toma 1 (fila impar):** entrada de tensión entre **`R-T`** (o `L1-L3`) y pinza sobre el conductor **`R`** (`L1`) $\rightarrow P_1$.
     - **Toma 2 (fila par):** entrada de tensión entre **`S-T`** (o `L2-L3`) y pinza sobre el conductor **`S`** (`L2`) $\rightarrow P_2$.
   - El **Bloque D** de la hoja `4 - Análisis y Contraste` calcula automáticamente **$P_{3\phi} = P_1 + P_2$**. Tener presente que, al combinar tensión de línea con corriente de línea, el factor de potencia individual de cada toma queda desplazado $\pm 30^\circ$ respecto del factor de potencia por fase (en cargas inductivas o con bajo $\mathrm{FP}$, una de las dos tomas puede incluso arrojar potencia negativa).
   - *(Solo si en el relevamiento físico apareciera un neutro accesible `L1-N`, anotar `L1-N` en la columna `Fase` y la planilla estimará $P_{3\phi} \approx 3 \cdot P_{1\phi}$ en régimen equilibrado.)*
3. **Corriente pulsada del puente B6U (`FC I`, armónicos $h_5, h_7, h_{11}, h_{13}$ y pico `±12,20 A`):**
   - Un puente rectificador trifásico de 6 pulsos (con o sin filtro capacitivo) demanda pulsos no sinusoidales de corriente con **factor de cresta (`FC I`) elevado** y armónicos impares no múltiplos de 3 (**$h_5, h_7, h_{11}, h_{13}$**). Aunque `Irms` sea inferior a `8,0 A`, los picos pueden superar `±12,20 Ap` (techo del canal `100A_1V` con `U11A ×13,5`) y encender la alarma **`CLP`** en la barra superior del TFT. Si ocurre, reducir carga o usar menos espiras $N$.

---

## 3. Procedimiento paso a paso (sin PC)

### Paso 0 — Relevamiento visual
- Fotografiar la placa del generador, la caja de bornes (confirmando ausencia de neutro y conexión $\Delta$), el puente rectificador B6U y la carga disponible.
- Completar la **Sección 1 (Datos de la jornada)** y **Sección 2 (Instrumental)** en la hoja `Carátula y Checklist`.

### Paso 1 — Verificación previa en vacío con multímetro True-RMS (obligatorio)
Antes de conectar el vatímetro al generador:
1. Medir en vacío **entre fases ($V_{\text{LL}}$: `R-S`, `S-T` y `R-T`)** con el multímetro en **AC (`Vrms`)** y en **DC (`Vdc`)** recorriendo desde baja velocidad de ola hasta el régimen máximo.
2. Confirmar que el máximo entre fases no supere **`80 Vrms`** (`~113 Vp` senoidal). La escala `220 Vrms` (`J18.2`) está **inactiva** (`R15` sin montar); el techo sin recorte de la escala `100 V` es **`84,48 Vrms` (`±119,5 Vp`)** y la alarma de sobre-rango dispara a **`80,25 Vrms`** (muy próxima al tope esperado de `80 Vrms`).

### Paso 2 — Conexión segura y chequeo de escalas
1. Elegir la escala adecuada en `J18` (retorno en `J18.1`) y ubicar la llave selectora física en la **misma posición** (nunca aplicar más de `10 V` en las escalas `0,1 V`, `1 V` o `10 V`, ni dejar la llave entre dos contactos):

| Escala | Borne `J18` (ret. `J18.1`) | Pin NUCLEO (`GND`) | Techo `±Vp` | Techo `Vrms` | Aviso sobre-rango (95 %) | Umbral `f` (2 %) | Umbral `THD` (10 %) |
|---|---|---|---|---:|---:|---:|---:|
| `0,1 V` | `J18.6` | `D2` (`PA10`) | `±0,108 Vp` | `0,076 Vrms` | `0,073 Vrms` | `1,71 mV` | `8,54 mV` |
| `1 V` | `J18.5` | `D4` (`PB5`) | `±1,205 Vp` | `0,852 Vrms` | `0,810 Vrms` | `18,7 mV` | `93,7 mV` |
| `10 V` | `J18.4` | `D5` (`PB4`) | `±11,83 Vp` | `8,365 Vrms` | `7,947 Vrms` | `0,183 V` | `0,917 V` |
| `100 V` | `J18.3` | `D6` (`PB10`) | `±119,5 Vp` | `84,48 Vrms` | `80,25 Vrms` | `1,854 V` | `9,271 V` |

2. Abrazar **un solo conductor** de fase con la pinza `SCT-013-100` (flecha hacia la carga). Si `I < 1 A`, dar $N$ espiras por la ventana de la pinza y registrar `N` en la planilla (sin superar `8,0 Arms` leídos en pantalla, es decir $N \cdot I_{\text{real}} \le 8{,}0\text{ A}$).
3. Encender el vatímetro y verificar en el TFT: `ADQ: RUN`, `CAL: OK`, `Rango` en blanco (no rojo), `CLP` y `PM` apagados. Tildar el checklist de la Carátula.

### Paso 3 — Barrido en vacío (`1 - Vacío y Barrido f`)
- Con el generador en vacío (o carga mínima), variar el régimen de oleaje/velocidad dentro de `0–100 Hz`.
- Anotar multímetro (`V_mult AC`, `V_mult DC`, `f_mult`) y TFT (`V_tft`, `f_tft` de Pág. 1; `THDu`, `FC V` de Pág. 3).
- Si se miden las tres fases secuencialmente (`L1`, `L2`, `L3`), registrar una fila por fase indicando cuál es en `Fase / Punto`.

### Paso 4 — Ensayos con carga (`2 - Carga` y `3 - Calidad`)
- Conectar la carga disponible y estabilizar cada punto (`C1..C15`).
- En cada punto, anotar las lecturas en el orden exacto de la pantalla:
  1. **Página 1:** `V_tft`, `I_leída`, `P_leída`, `FP`, `ind/cap`, `f`.
  2. Pulsar el botón externo → **Página 2:** `Q_leída`, `S_leída`, `D_leída`.
  3. Pulsar el botón externo → **Página 3:** `THDu`, `THDi`, `FP1`, `ind/cap`, `FC V`, `FC I`, armónico mayor `H# / %`, escala de barras `esc %`.
- Anotar el número de foto de respaldo (foto del TFT + display del multímetro juntos cuando sea posible).

---

## 4. Qué esperar en `0–100 Hz`

| Banda de frecuencia | Comportamiento del vatímetro y del sensor | Qué anotar en papel |
|---|---|---|
| **`< 5 Hz`** | Ventana fija de `200 ms` (`2000` muestras a `10 kHz`): no entra un ciclo completo. `SCT-013-100` atenúa/desfasa fuerte. | Anotar `V_mult AC/DC` y lo que indique `V_tft`; poner `---` donde el TFT muestre guiones. |
| **`5 – 30 Hz`** | `SIGNAL_FUNDAMENTAL_MIN_HZ = 30 Hz`: el firmware deshabilita `f`, `Q`, `D`, `FP1`, `THD` y barras armónicas. | Anotar `---` en los campos con guiones (es comportamiento esperado, no una falla). |
| **`30 – 100 Hz`** | Operación nominal completa siempre que `V` supere `2 % FS` (para `f`, `Q`, `D`, `FP1`) y `10 % FS` (para `THD` y barras; en `100 V` son `1,854 V` y `9,271 V`; en corriente `0,183 A` y `0,913 A`). | Registrar todas las columnas de las Páginas 1, 2 y 3. |

---

## 5. Impresión y post-proceso al volver

1. **Imprimir en papel A4 las primeras 4 hojas** de [`planilla-mediciones-generador-undimotriz-campus.xlsx`](planillas/planilla-mediciones-generador-undimotriz-campus.xlsx):
   - `Carátula y Checklist`: **A4 Vertical** (1 página).
   - `1 - Vacío y Barrido f`: **A4 Apaisada** (1 página).
   - `2 - Carga (TFT Pág 1-2)`: **A4 Apaisada** (1 página).
   - `3 - Calidad (TFT Pág 3)`: **A4 Apaisada** (1 página).
2. **No hace falta imprimir la hoja `4 - Análisis y Contraste`.**
3. **Al regresar del laboratorio:** transcribir las celdas escritas a mano en los casilleros amarillos de las hojas 1 a 3 (respetando `"---"` o dejando vacío cuando corresponda, nunca tocando la fila `Ej.`). La hoja `4 - Análisis y Contraste` calculará automáticamente `I_real`, `P/Q/S/D_real`, **`P_3φ = P1 + P2`** (Bloque D para pares `C1+C2`..`C13+C14` en `3φ-Δ` sin neutro), `P_3φ` estimado (solo si alguna fila tiene `-N`), errores relativos frente al multímetro, chequeos `S vs V·I` e IEEE 1459 y el resumen ejecutivo.
