# Encuadre normativo y compromisos DSP/hardware

**Fecha:** 11 de diciembre de 2026  
**Alcance:** Medidor de potencia monofásico (AFE R01 + STM32F446RE + `uart_adc_viewer`)

> [!IMPORTANT]
> Este documento fija el **encuadre técnico de diseño y alcance** del instrumento frente a normas de referencia. **No acredita conformidad, cumplimiento formal ni certificación** bajo ninguna de ellas. Para el estado físico de calibración y ensayos pendientes, consultar las fuentes vigentes del repositorio.

---

## 1. Matriz comparativa por norma

| Norma | Alcance en el proyecto | Qué implementa el sistema | Brechas / por qué no acredita certificación |
|---|---|---|---|
| **IEEE Std 1459-2010** *(Definiciones de potencia)* | **Alineación alta** (criterio adoptado) | Descomposición en componentes alternas sobre ventana coherente ($P$, $S$, $\mathrm{FP}$), separación fundamental ($Q_1$, $\mathrm{FP}_1$) y potencia no activa total ($N$). | La magnitud de distorsión $D = \sqrt{\max(0, N^2 - Q_1^2)}$ es una cantidad derivada válida bajo $P_H \approx 0$ (no la descomposición literal $D_I, D_V, D_H$ de la norma). Etapa B de fase y contraste de potencia contra `Fluke 435-II` aún pendientes. |
| **IEC 61000-4-7** *(Armónicos e interarmónicos)* | **Sin conformidad** (estimador diagnóstico) | Muestreo fijo a $10\,\text{kS/s}$, ventana de $M = 2000$ muestras ($200\,\text{ms}$) con ventana de Hann, *zero-padding* a $N_{\mathrm{FFT}} = 2048$ e integración en $k_h \pm 2$ (5 bins) hasta $h = 40$ ($h f_1 < 5\,\text{kHz}$). | Exige ventana rectangular de exactamente 10 ciclos (a $50\,\text{Hz}$) sincronizada mediante PLL o remuestreo coherente. Además, el hardware R01 actual tiene filtro Sallen-Key de 2.º orden en $f_c \approx 4{,}95\,\text{kHz}$ y `MCP6002` con piso de ruido HF, limitando el ancho de banda analógico efectivo. |
| **IEC 61000-4-30** *(Calidad de energía)* | **No cumple Clase A; sin certificación Clase S** (perfil funcional de monitoreo/diagnóstico) | Emisión de `MSG_POWER_MEASUREMENTS` a $5\,\text{Hz}$ (bloques de $200\,\text{ms}$) con reloj HSE Bypass local (deriva medida $-35{,}3\,\text{ppm}$) y marcas `TIM5` de $1\,\text{MHz}$. | Clase A exige sincronización absoluta (UTC/GPS/PTP), agregaciones normalizadas (3 s, 10 min, 2 h) y *flagging* de eventos. Tampoco cumple Clase S formalmente: faltan las agregaciones/marcado de eventos y la incertidumbre GUM expandida ($k=2$) vigente en tensión es $1{,}04\,\%$ frente al límite de $\pm 0{,}5\,\%$ exigido para Clase S. |
| **IEC 61010-1 / -2-030 / -2-032** *(Seguridad eléctrica)* | **Prevista por arquitectura; sin certificación ni ensayo dieléctrico** | Aislamiento galvánico mediante doble optoacoplador `IL300-D` y dos fuentes aisladas `PHiNK URA2415YMD-10WR3`, pinza `SCT013-100` con TVS interno de $7{,}5\,\text{V}$ y alerta en visor PC para $V_{\mathrm{rms}} \ge 30\,\text{V}$. | La certificación exige ensayo de tipo por tercera parte (IRAM/UL/TÜV). El hardware actual (`R15` sin montar, tope $100\,\text{V}_{\text{p}}$) opera en ámbito de circuitos secundarios/laboratorio (tipo CAT I, sin categoría certificada); hay cuatro brechas constructivas para CAT II/III 300 V (§4). |
| **JCGM 100 (GUM) / IRAM-ISO/IEC 17025** *(Trazabilidad metrológica)* | **Presupuesto GUM aplicado en banco académico; sin acreditación OAA** | Registro de S/N de patrones, temperatura ambiente (`25 °C`), commit de firmware, $V_{\text{REF}}$ medida, calibración conjunta con la pinza `SCT013-100` e incertidumbre expandida ($k=2$) con criterio $E_n$. | No equivale a un certificado acreditado OAA (ex INTI-SAC) bajo IRAM-ISO/IEC 17025: los patrones del laboratorio registran calibración/verificación de 2013 y 2016, faltan S/N del prototipo/pinza, humedad y registro *As Found / As Left* (§5). |
| **RoHS 3 (2011/65/UE + 2015/863) / EN IEC 63000 / REACH / WEEE** *(Sustancias y cumplimiento ambiental)* | **Adoptado en BOM de reposición (38/38 ítems); evidencia parcial de fabricantes archivada** | La BOM cotizable RoHS 3 cubre 38/38 ítems en distribuidores autorizados (`37` etiquetados RoHS 3 en DigiKey + `RECOM REC10K-2415DAW/H2` respaldado por ficha oficial y DoC archivadas; 18 ítems en Mouser usan exenciones vigentes del Anexo III). Ya están archivadas en [`compliance/`](compliance/README.md) las DoC formales de RECOM (RoHS 10/10, REACH, exenciones, Conflict Free, ISO 9001/14001), la declaración `IPC-1752` de ST `L7805CV` (`7(a)`), la conformidad CE de `NUCLEO-F446RE`, los certificados UL/cUL/VDE del `IL300` y los certificados de `JLCPCB` (RoHS 3 `HASL Lead-Free`/`ENIG`/`OSP`, informe REACH 253 SVHC, UL `File E479892`, ISO 9001/14001 y AEO). | Falta compilar el legajo técnico **EN IEC 63000** completo (DoC / informes **IEC 62321** del resto de la BOM, especificación de PCB con acabado *Lead-Free* sin halógenos en orden de compra, gabinete, cables y embalaje) (§6). |
| **Resolución 16/2025 SIC (Argentina) / CE / UL** *(Comercialización y seguridad eléctrica)* | **No aplicable al prototipo académico; requerido ante comercialización (50–1000 Vca)** | Componentes sueltos e instrumentos < 50 V quedan eximidos de certificación previa; ante una eventual comercialización en 50–1000 Vca se requiere DJC + código QR con aceptación directa de certificados IEC/CE/UL vigentes. | El prototipo actual es de uso académico/laboratorio (*as-built* sin `R15`, tope $100\,\text{V}_{\text{p}}$) y no un producto comercial. Para producto terminado aplica **IEC 61010-1** (no IEC 62368-1 ni IEC 60335-1) junto con las brechas constructivas de §4 y §6.4. |

---

## 2. Arquitectura híbrida verificada en código

La implementación vigente en [`signal_processor.c`](../../firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c) y [`signal_tools.c`](../../firmware/stm32-f446re-power-meter/Core/Src/signal_tools.c) combina procesamiento en el dominio del tiempo sobre prefijo coherente para las magnitudes energéticas con análisis espectral en ventana fija para el diagnóstico armónico:

1. **Estimación de frecuencia fundamental ($f_1$):**
   - La tensión cruda pasa por un filtro pasabajos Butterworth de 2.º orden a $150\,\text{Hz}$ (`freq_lpf_init` / `freq_lpf_process`, omitiendo las primeras 100 muestras en la ventana inicial tras reinicio).
   - Se detectan cruces ascendentes por cero con histéresis adaptativa del $15\,\%$ del RMS de la ventana filtrada, exigiendo al menos 3 cruces y una dispersión entre intervalos consecutivos $\le 5\,\%$ del intervalo medio (`frequency_estimate`).
   - El dominio válido aceptado es $30\text{--}100\,\text{Hz} \pm 0{,}05\,\text{Hz}$ (tolerancia H09 en `validated_fundamental_hz`).
   - Los parámetros quedan condicionados por umbrales relativos al fondo de escala con histéresis de reactivación $\times 1{,}25$: $2\,\%$ ($2{,}5\,\%$) del RMS de fondo de escala para $f_1$, $\mathrm{FC}$, $\mathrm{FP}_1$, $Q_1$ y $D$; $10\,\%$ ($12{,}5\,\%$) del pico de fondo de escala para $\mathrm{THD}$ y barras armónicas.

2. **Dominio temporal coherente ($V_{\mathrm{rms,ac}}, I_{\mathrm{rms,ac}}, \mathrm{DC}, P, S, N, \mathrm{FP}$):**
   - Sobre cada bloque de $M = 2000$ muestras ($200{,}0\,\text{ms}$ a $f_s = 10\,\text{kS/s}$), cuando $f_1$ es válida se recorta el prefijo de ciclos completos:
     $$M_{\mathrm{coh}} = \operatorname{round}\!\left(\left\lfloor \frac{M \cdot f_1}{f_s} \right\rfloor \frac{f_s}{f_1}\right) \le 2000$$
     (`signal_coherent_sample_count`, con un mínimo de 2 ciclos).
   - El redondeo al entero de muestra introduce un error residual de truncamiento de a lo sumo $\pm 0{,}5\,T_s = \pm 50\,\mu\text{s}$ en la ventana. La continua coherente se remueve antes de calcular $P$, $S$, $N$ y $\mathrm{FP}$ (`calculate_active_power`).

3. **Fasores fundamentales ($\underline{V}_1, \underline{I}_1$ para $Q_1$ y $\mathrm{FP}_1$):**
   - No se extraen de los bins de la RFFT. Se calculan mediante **proyección síncrona (DFT de un punto a la $f_1$ exacta detectada)** con ventana de Hann simétrica sobre las $M_{\mathrm{coh}}$ muestras (`fundamental_phasors_estimate` en `signal_tools.c`).
   - Este método evita el *scalloping loss* sobre $Q_1$ y $\mathrm{FP}_1$ aun cuando $f_1$ no coincide con un bin de la RFFT (error numérico verificado en host $\le 0{,}0012\,\%$ de $S$).

4. **Sincronismo y compensación de fase entre canales:**
   - Adquisición simultánea por hardware en modo `ADC_DUALMODE_REGSIMULT` (`ADC1` + `ADC2`, disparo `TIM2_TRGO` a $10\,\text{kHz}$, *skew* medido $\Delta t = +29\,\text{ns}$).
   - Compensación digital mediante línea de retardo de 31 muestras en tensión y filtro FIR sinc con ventana Blackman de 63 *taps* en corriente.
   - Calibración física Etapa A cargada en la escala `100V` ($-42{,}29\,\mu\text{s}$, $\sigma = 1{,}22\,\mu\text{s}$). **Quedan pendientes la Etapa B de fase y el contraste de potencia contra el `Fluke 435-II` (#10, #15).**

---

## 3. Justificación técnica de RFFT 2048 (*zero-padding* desde 2000) + Hann frente a IEC 61000-4-7

En [`calculate_harmonics_rfft`](../../firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c#L81-L143), el firmware aplica una ventana de Hann simétrica sobre las $M = 2000$ muestras centradas ($S_w = \sum w[n] = 0{,}5(M-1) = 999{,}5$), rellena con 48 ceros hasta $N_{\mathrm{FFT}} = 2048$ y ejecuta `arm_rfft_fast_f32`. Esta elección responde a cuatro restricciones de diseño:

1. **Determinismo hardware con base de tiempo fija y FPU Cortex-M4:**  
   El muestreo fijo a $f_s = 10\,\text{kS/s}$ por `TIM2_TRGO` garantiza la simultaneidad de ambos ADC sin PLL analógico ni remuestreo digital intensivo. En `CMSIS-DSP`, `arm_rfft_fast_f32` opera sobre longitudes potencia de dos ($N_{\mathrm{FFT}} = 2048 = 2^{11}$); ejecutar una DFT o FFT de base mixta sobre 2000 puntos comprometería el presupuesto de tiempo real del cierre de ventana (que hoy ya ronda $14{,}15\text{--}14{,}49\,\text{ms}$ con el FIR activo sobre bloques de $12{,}8\,\text{ms}$).

2. **Operación sin PLL en banda ancha ($30\text{--}100\,\text{Hz}$):**  
   El instrumento está diseñado no sólo para red de $50\,\text{Hz}$, sino también para frecuencias variables entre $30$ y $100\,\text{Hz}$ (pensado para el banco de energía undimotriz). En ese dominio, $200\,\text{ms}$ no contienen en general un número entero de ciclos; además, el *zero-padding* a $N_{\mathrm{FFT}} = 2048$ ubica incluso la fundamental nominal de $50\,\text{Hz}$ en el bin $10{,}24$ (no entero). Una ventana rectangular provocaría fuga espectral severa; la ventana de Hann atenúa los lóbulos laterales ($-31{,}5\,\text{dB}$ en el primer lóbulo, caída de $-18\,\text{dB/octava}$) sin requerir PLL.

3. **Resolución espectral ($\Delta f \approx 4{,}883\,\text{Hz}$) e integración en $k_h \pm 2$ (5 bins):**  
   Con $\Delta f = 10\,000 / 2048 \approx 4{,}8828\,\text{Hz}$, el firmware ubica el bin central $k_h = \lfloor h f_1 N_{\mathrm{FFT}} / f_s + 0{,}5 \rfloor$ e integra la energía en un radio de $r = 2$ bins ($5$ bins totales):
   $$A_h = \frac{2}{S_w}\sqrt{\sum_{k=k_h-2}^{k_h+2} |X[k]|^2}$$
   - Incluso en el extremo inferior de operación ($f_1 = 30\,\text{Hz}$), los centros armónicos distan $\Delta k \ge 6{,}14$ bins ($\approx 10{,}24$ bins a $50\,\text{Hz}$), evitando solapamiento entre ventanas de 5 bins.
   - En pruebas de host, la integración en radio 2 redujo el error sintético máximo de THD de $9 \times 10^{-4}$ (radio 1) a $9 \times 10^{-5}$, y el error de los armónicos impares entre $49{,}5$ y $50{,}5\,\text{Hz}$ se mantuvo $\le 0{,}064\,\text{pp}$ ([`test_harmonic_accuracy.c`](../../firmware/stm32-f446re-power-meter/tests/test_harmonic_accuracy.c)).
   - El factor de escala absoluto de la suma energética ($1{,}2395\times$ respecto de la amplitud pico) se cancela exactamente en los cocientes $\mathrm{THD}$ e $I_h/I_1$.

4. **Separación entre capacidad algorítmica y ancho de banda analógico (AFE R01 *as-built*):**  
   Aunque el algoritmo evalúa hasta $H = 40$ ($h f_1 < 5\,\text{kHz}$), el hardware R01 montado presenta un filtro Sallen-Key de 2.º orden con $f_c \approx 4{,}95\,\text{kHz}$ ($\approx 3\,\text{dB}$ de atenuación a $5\,\text{kHz}$ y $\approx 8\,\text{dB}$ a $8\,\text{kHz}$, que se repliega sobre $2\,\text{kHz} = h_{40}$) y amplificadores `MCP6002` ($1\,\text{MHz}$ GBWP) que dejan pasar ruido de alta frecuencia ($0{,}1\text{--}1\,\text{MHz}$) hacia el ADC ([ensayos del 19/11](../status/2026-11-19-ensayos-laboratorio.md)). Por ello, `THD` e $I_{h2\dots 15}$ se documentan como indicadores diagnósticos y permanece recomendada la mejora opcional de filtro RC pasivo (`1 kΩ / 10 nF C0G`) en `PA0` y `PA1` ([hoja de pruebas pendientes](../testing/2026-11-28-hoja-pruebas-pendientes.md)).

---

## 4. Seguridad eléctrica (IEC 61010-1 / -2-030 / -2-032) y requisitos para 220 Vrms

La seguridad y las categorías de medición (CAT I a CAT IV) están regidas por la familia **IEC 61010**: la norma base **IEC 61010-1** junto con **IEC 61010-2-030** (circuitos de prueba y medición y categorías CAT), **IEC 61010-2-032** (pinzas amperimétricas y sensores de corriente como la `SCT013-100`) e **IEC 61010-031** (conjuntos de puntas y sondas manuales). Una autodeclaración no acredita seguridad: la certificación real exige ensayos destructivos y de impulso por una tercera parte acreditada (IRAM, UL, TÜV, CSA, VDE).

- **Estado físico actual:** en la placa AFE R01 *as-built*, la resistencia `R15` ($30\,\text{M}\Omega$, borne 2 de `J18`) **no está montada** por ausencia de resistores SMD aptos para tensión de red, dejando cuatro escalas activas hasta $100\,\text{V}_{\text{p}}$ ($70{,}7\,\text{V}_{\text{rms}}$ nominales, $111{,}1\,\text{V}_{\text{p}}$ reales con divisor `1/1111`). En banco aislado y en el generador undimotriz ($\le 80\,\text{V}_{\text{rms}}$), el prototipo opera en ámbito de circuitos secundarios de laboratorio (**tipo CAT I, sin categoría declarada ni certificada**).
- **Barreras presentes:** doble optoacoplador lineal `IL300-D` en el canal de tensión, doble convertidor CC/CC aislado `PHiNK URA2415YMD-10WR3` (alimentando por separado `GND1` y `GND2`) y advertencia visual en el visor de PC para tensiones $\ge 30\,\text{V}_{\text{rms}}$.
- **Exigencia de impulsos para red de 220 Vrms (300 V nominales, IEC 61010-2-030):** en baja tensión monofásica, los picos transitorios se ensayan con baja impedancia de fuente: **CAT II 300 V** (tomacorrientes y cargas enchufables) exige impulso de **$2\,500\,\text{V}$ con $12\,\Omega$**, y **CAT III 300 V** (tableros e instalaciones fijas) exige **$4\,000\,\text{V}$ con $2\,\Omega$** (además de requisitos más severos de energía de falla y protección contra arco).
- **Cuatro cuellos de botella constructivos de R01 antes de aspirar a 220 Vrms CAT II/III:**
  1. **Fuentes CC/CC `PHiNK URA2415YMD-10WR3`:** la serie de referencia MORNSUN especifica aislamiento funcional/básico de $1{,}5\,\text{kVDC}$, muy por debajo del aislamiento reforzado e impulsos de $2{,}5\text{--}4\,\text{kV}$ (mientras el `IL300` alcanza $\sim 5{,}3\,\text{kV}_{\text{rms}}$, las fuentes aisladas constituyen hoy el eslabón débil de la barrera entre `GND1` y `GND2`, y falta además ensayo dieléctrico propio de los módulos `PHiNK` montados).
  2. **Condición de falla única y sobrecarga en `J18`:** falta seleccionar `R15` (resistor o cadena calificada para sobretensiones transitorias de red) e incorporar protección de entrada (resistencia serie de alta tensión/pulso, fusible HRC o resistor fusible y *clamping*) ante error de conexión (p. ej. aplicar $220\,\text{V}_{\text{rms}}$ en el borne de `0,1 V` o `1 V`).
  3. **Distancias en el PCB R01:** auditar y verificar distancias reales de separación por aire (*clearance*) y superficie (*creepage*) entre `GND1` y `GND2` y entre terminales de `J18` (evaluando ranurado físico si hiciera falta).
  4. **Gabinete y pinza de corriente:** la carcasa impresa en 3D en **PETG** carece de clasificación ignífuga certificada (p. ej. UL 94 V-0) y ensayos mecánicos/IP, y la pinza `SCT013-100` (con TVS interno de $7{,}5\,\text{V}$) no cuenta con certificación CAT II/III para conductores desnudos bajo IEC 61010-2-032.

---

## 5. Trazabilidad metrológica: calibración académica de banco vs. IRAM-ISO/IEC 17025 (OAA–INTI)

La **seguridad eléctrica (IEC 61010)** no debe confundirse con la **calibración metrológica (JCGM 100 GUM / IRAM-ISO/IEC 17025)**: la primera protege al operador frente a fallas y transitorios; la segunda cuantifica el error de lectura y su incertidumbre respecto de patrones trazables. En Argentina, tras la disolución de la antigua red **INTI-SAC**, la acreditación de competencia técnica de los laboratorios de calibración bajo **IRAM-ISO/IEC 17025** se canaliza ante el **OAA** (Organismo Argentino de Acreditación), con trazabilidad ininterrumpida a los patrones nacionales del **INTI** (o firmantes CIPM-MRA).

- **Prácticas metrológicas ya aplicadas en los informes de banco ([informe de tensión](../calibration/voltage-channel-calibration-report.md), [revisión GUM](../calibration/revision-incertidumbre-primera-entrega.md)):**
  - Registro explícito de modelo y número de serie de los instrumentos patrón (`Fluke 435-II S/N 26093101`, `UNI-T UT-61E S/N H160776194`), temperatura ambiente (`25 °C`), commit exacto de firmware y tensión $V_{\text{REF}}$ medida (`3,299 V`).
  - Cálculo de incertidumbre expandida **GUM ($k = 2$, ~95 %)** por canal y contraste mediante criterio $E_n$ en planillas auditables.
  - Calibración del canal de corriente **en conjunto con su pinza `SCT013-100`**, incluyendo el sensor dentro del lazo medido.
- **Brechas frente a un certificado auditable (ISO 9001 / SRT / OAA):**
  1. **Vigencia de trazabilidad al INTI:** los patrones disponibles en el laboratorio de docencia registran última calibración `2013-11-18` (`Fluke 435-II`) y última verificación `2016-07-01` (`UT-61E`). Es válido como caracterización académica en cátedra, pero no constituye cadena de trazabilidad vigente al INTI para auditorías industriales.
  2. **Acreditación OAA bajo IRAM-ISO/IEC 17025:** el laboratorio universitario no es un laboratorio acreditado ante el OAA; para uso industrial o regulado sería necesario calibrar los rangos efectivamente utilizados (junto con su pinza emparejada) en un laboratorio acreditado OAA con alcance en tensión, corriente y potencia AC.
  3. **Requisitos formales de registro:** faltaría asignar identificación y número de serie único al prototipo y a la pinza `SCT013-100`, registrar la humedad relativa junto con la temperatura ambiente y documentar valores ***As Found / As Left*** cada vez que se actualice `docs/calibration/datos/*.json`.

---

## 6. Cumplimiento ambiental, de sustancias y marco regulatorio de comercialización

### 6.1 RoHS 3 (Directiva 2011/65/UE + 2015/863) y norma EN IEC 63000 / IEC 62321

Cada material homogéneo dentro de los componentes de la BOM de reposición ([`bom_mouser_digikey_import.csv`](../../purchasing/bom-cotizacion/bom_mouser_digikey_import.csv), 38 ítems) se evalúa frente a las 10 sustancias restringidas por **RoHS 3** (Directiva 2011/65/UE enmendada por la Directiva Delegada 2015/863/UE):

| Grupo | Sustancia | Límite máximo permitido (peso en material homogéneo) | Estado verificado en la BOM de reposición (38 ítems) |
|---|---|---:|---|
| 6 originales (RoHS 1 y 2) | Plomo (Pb) | 0,1 % (1000 ppm) | Cumplen 38/38 *(18 ítems en Mouser mediante exenciones vigentes del Anexo III)* |
| 6 originales (RoHS 1 y 2) | Mercurio (Hg) | 0,1 % (1000 ppm) | Cumplen 38/38 |
| 6 originales (RoHS 1 y 2) | Cadmio (Cd) | 0,01 % (100 ppm) | Cumplen 38/38 |
| 6 originales (RoHS 1 y 2) | Cromo hexavalente ($\text{Cr}^{6+}$) | 0,1 % (1000 ppm) | Cumplen 38/38 |
| 6 originales (RoHS 1 y 2) | Polibromobifenilos (PBB) | 0,1 % (1000 ppm) | Cumplen 38/38 |
| 6 originales (RoHS 1 y 2) | Éteres difenílicos polibromados (PBDE) | 0,1 % (1000 ppm) | Cumplen 38/38 |
| 4 ftalatos (RoHS 3) | Ftalato de bis(2-etilhexilo) (DEHP) | 0,1 % (1000 ppm) | Cumplen 38/38 (`37` RoHS 3 en DigiKey + `REC10K-2415DAW/H2` declarado RoHS 10/10 por RECOM) |
| 4 ftalatos (RoHS 3) | Ftalato de bencilo y butilo (BBP) | 0,1 % (1000 ppm) | Cumplen 38/38 (`37` RoHS 3 en DigiKey + `REC10K-2415DAW/H2` declarado RoHS 10/10 por RECOM) |
| 4 ftalatos (RoHS 3) | Ftalato de dibutilo (DBP) | 0,1 % (1000 ppm) | Cumplen 38/38 (`37` RoHS 3 en DigiKey + `REC10K-2415DAW/H2` declarado RoHS 10/10 por RECOM) |
| 4 ftalatos (RoHS 3) | Ftalato de diisobutilo (DIBP) | 0,1 % (1000 ppm) | Cumplen 38/38 (`37` RoHS 3 en DigiKey + `REC10K-2415DAW/H2` declarado RoHS 10/10 por RECOM) |

- **Aclaración sobre el ítem etiquetado genéricamente «RoHS» en DigiKey:** en [`cotizacion_bom_digikey_11_12_2026.xlsx`](../../purchasing/bom-cotizacion/cotizacion_bom_digikey_11_12_2026.xlsx), `37` ítems figuran como `Cumple con RoHS3` y el único ítem con etiqueta genérica `Cumple con RoHS` es el conversor aislado **`RECOM REC10K-2415DAW/H2`** (`PS1`/`PS2`). La hoja técnica oficial de la serie `REC10K-AW` declara cumplimiento **RoHS 2+ (10/10: 2011/65/UE + 2015/863)** y **REACH**, por lo que no requiere reemplazo; la DoC formal de RECOM ya se archivó en `compliance/RECOM_DoC-RoHS3_V10_2024-10-28.pdf` junto con `compliance/RECOM_DoC-REACH_V31_2026-02-09.pdf` y `compliance/RECOM_RoHS-Exemptions-Status_V1_2026-05-07.pdf`.
- **Exenciones legales vigentes del Anexo III:** en la cotización de Mouser ([`cotizacion_bom_mouser_11_12_2026.xls`](../../purchasing/bom-cotizacion/cotizacion_bom_mouser_11_12_2026.xls)), `18` ítems informan *«En conformidad con la RoHS por exención»*: 15 resistencias SMD YAGEO + trimmer `3296W-1-502LF` por exención **7(c)-I** (trazas de Pb en vidrio/cerámica resistiva), regulador `L7805CV` por exención **7(a)** (soldadura interna de alta temperatura, respaldada por la declaración firmada `IPC-1752` de STMicroelectronics) y bornera `TB007-508-06BE` por exención **6(c)** (aleación de cobre con $< 4\,\%$ Pb). Todas constituyen cumplimiento válido y estándar bajo RoHS 3 vigente.
- **Legajo técnico bajo EN IEC 63000:** para declarar conformidad RoHS 3 de un equipo terminado (exportación o venta corporativa), **EN IEC 63000** exige recopilar y conservar las DoC de proveedor o informes de ensayo bajo **IEC 62321** de todos los componentes, la placa PCB (pedir acabado *HASL Lead-Free* o *ENIG*), soldadura, cableado y gabinete.

### 6.2 Normativas ambientales internacionales complementarias (sustancias, ciclo de vida, baterías y empaques)

- **REACH (Reglamento CE 1907/2006):** exige controlar y notificar si algún artículo supera el $0{,}1\,\%$ p/p de alguna **Sustancia Extremadamente Preocupante (SVHC)** de la lista candidata de la ECHA.
- **WEEE / RAEE (Directiva 2012/19/UE):** regula los Residuos de Aparatos Eléctricos y Electrónicos; exige diseño orientado al reciclaje, marcado con el contenedor tachado y financiamiento de recolección/tratamiento al final de la vida útil en Europa.
- **Minerales de Conflicto (Dodd-Frank Act / Reglamento UE 2017/821):** requiere trazabilidad de estaño, tantalio, tungsteno y oro (**3TG**) mediante plantillas **CMRT** de los fabricantes Tier-1.
- **Halogen-Free (IEC 61249-2-21 / IPC-4101):** requisito industrial frecuente para asegurar laminados PCB y plásticos libres de cloro y bromo (reducción de gases tóxicos ante incendio).
- **PFAS («químicos eternos») y Convenio de Estocolmo (POPs):** restricciones progresivas en la UE, EE. UU. y tratados POPs sobre compuestos perfluoroalquilados potencialmente presentes en recubrimientos impermeables, lubricantes, aislantes de cables/sondas y ciertos conectores.
- **Ecodiseño (Directiva 2009/125/CE):** lineamientos de eficiencia energética, consumo en *standby* y durabilidad/reparabilidad de equipos eléctricos.
- **Reglamento Europeo de Baterías (UE 2023/1542):** impone límites estrictos de Hg, Cd y Pb, facilidad de extracción/reemplazo por el usuario, declaración de huella de carbono y Pasaporte Digital de Batería. **No aplica al prototipo actual**, ya que el instrumento carece de pilas o baterías internas; sólo aplicaría si una revisión futura incorporara pila botón de reloj en tiempo real (RTC) o batería de respaldo.
- **Envases y Residuos de Envases (Directiva 94/62/CE / Reglamento PPWR):** limita metales pesados y exige porcentajes mínimos de material reciclado y simbología de separación (ej. Triman en Francia o etiquetado ambiental obligatorio en Italia) en cajas, bolsas antiestáticas ESD y espumas de embalaje ante comercialización en la UE.

### 6.3 Marco regulatorio vigente en Argentina (seguridad eléctrica y ambiente)

- **Resolución 16/2025 de la Secretaría de Industria y Comercio (junto con Res. 236/2024 para materiales de instalación):**
  - *Componentes e insumos sueltos y equipos $< 50\,\text{V}$:* la adquisición o importación de componentes individuales para ensamble y los productos que operan por debajo de $50\,\text{V}$ quedan eximidos de certificación eléctrica previa (requiriendo respaldo documental como insumo industrial).
  - *Equipos terminados ($50\,\text{V}$ a $1000\,\text{V}$ CA):* ante fabricación o importación comercial del producto final, exige presentar una **Declaración Jurada de Conformidad (DJC)** y exhibir un **código QR de conformidad**, aceptando directamente certificados internacionales vigentes emitidos bajo normas IEC o sellos reconocidos (**CE, UL, INMETRO, NOM**), sin repetir ensayos locales ante IRAM o INTI.
  - *Encuadre del proyecto:* el prototipo actual es un instrumento académico/de laboratorio (*as-built* sin `R15`, tope $100\,\text{V}_{\text{p}}$) y no un producto comercializado; los requisitos de DJC, código QR y certificación internacional aplicarían recién ante una eventual etapa comercial.
- **Normativa ambiental argentina:**
  - **Ley Nacional 24.051 (Residuos Peligrosos):** regula la generación, manipulación, transporte y disposición final de descartes electrónicos o industriales que contengan metales pesados (Pb, Cd, Hg).
  - **Regulaciones provinciales y de CABA sobre RAEE:** exigen a grandes generadores y empresas trazabilidad de residuos electrónicos mediante operadores habilitados.
  - **Normas IRAM e IEC de eficiencia energética:** establecen requisitos obligatorios de etiquetado de eficiencia para las categorías de fuentes y electrodomésticos alcanzadas.

### 6.4 Certificaciones eléctricas clave y verificación de componentes barrera de la BOM

| Certificación / Norma | Alcance | Qué evalúa y relación con el vatímetro |
|---|---|---|
| **UL Recognized (`UR` / `cURus`)** | Componentes individuales | Acredita aptitud de componentes barrera (varistores, optoacopladores, fuentes internas, borneras, laminado PCB **UL 94 V-0**) para integración en equipos mayores. |
| **UL Listed / CSA** | Equipos terminados (EE. UU. y Canadá) | Evalúa el producto completo frente a choque eléctrico e incendio. |
| **Marcado CE (`LVD 2014/35/UE` y `EMC 2014/30/UE`)** | Equipos terminados (UE) | Seguridad eléctrica de baja tensión y compatibilidad electromagnética. |
| **IEC / EN 61010-1 (-2-030 / -2-032)** | Instrumentos de medición y ensayo | **Norma específica aplicable al producto terminado** (y pinzas amperimétricas) bajo categorías CAT I–IV (§4). |
| **IEC / EN 62368-1** | Equipos de audio, video y TI | Norma de referencia a nivel **submódulo** (ej. fuentes DC/DC certificadas); no reemplaza a **IEC 61010-1** en el instrumento de medición completo. |
| **IEC / EN 60335-1** | Electrodomésticos y uso comercial ligero | Citada solo como contraste de alcance; no aplica a instrumentos de medición de laboratorio/red. |
| **VDE / TÜV / ENEC** | Componentes y equipos (Europa) | Ensayos de tercera parte de alta exigencia para barreras de aislamiento, fusibles, transformadores y filtros EMI. |

Verificación de barreras críticas sobre la BOM de reposición ([`bom_mouser_digikey_import.csv`](../../purchasing/bom-cotizacion/bom_mouser_digikey_import.csv)):

| Componente / Subconjunto | Certificación verificada | Estado y brecha respecto al prototipo *as-built* |
|---|---|---|
| `Littelfuse TMOV14RP300E` (`RV1`) | **UL Recognized (UL 1449)**, RoHS 3 | Varistor térmicamente protegido para sobretensiones de entrada. |
| `Vishay IL300-DEFG` (`U3`, `U5`) | **UL 1577**, **DIN EN 60747-5-5 / VDE 0884-5** (según opción), RoHS 3 | Barrera galvánica óptica del canal de tensión; certificados archivados (UL `FPQU2.E52744`, cUL `FPQU8.E52744` y VDE `104817`). |
| `RECOM REC10K-2415DAW/H2` (`PS1`, `PS2`) | **UL/cUL/IEC/EN 62368-1** (CB Scheme), RoHS 10/10, REACH | Seleccionado para reposición segura (`3 kVDC / 1 min`); el prototipo físico actual monta `PHiNK URA2415YMD-10WR3` (sin ensayo dieléctrico propio, §4). |
| PCB, `R15` (220 V), gabinete y pinza | Pendiente para R02 / etapa comercial | Certificados de `JLCPCB` ya archivados (UL `File E479892`, RoHS 3 `HASL LF/ENIG/OSP` y REACH 253 SVHC); en R02/producción comercial se debe solicitar acabado *Lead-Free* y laminado **UL 94 V-0**, y siguen pendientes fusible HRC y cadena `R15` HV para 220 Vrms, gabinete certificado **UL 94 V-0** (actual PETG) y pinza con categoría CAT II/III bajo IEC 61010-2-032. |

### 6.5 Estándares corporativos y de gestión voluntarios (B2B / licitaciones)

En provisiones corporativas, licitaciones o auditorías de cadena de suministro suelen requerirse además estándares voluntarios de proceso y ciclo de vida:

- **ISO 14001:** certificación internacional del Sistema de Gestión Ambiental del fabricante o planta productiva.
- **ISO 14067 / Huella de Carbono:** cuantificación y declaración de emisiones de gases de efecto invernadero a lo largo del ciclo de vida del componente o equipo.
- **EPEAT / TCO Certified:** ecoetiquetas voluntarias exigidas habitualmente en licitaciones de equipamiento informático, monitores y electrónica de oficina (referenciales para políticas de compra B2B, aunque orientadas a TI y no a instrumentos de medición eléctrica).

---

## 7. Referencias cruzadas

- [Certificados y declaraciones de cumplimiento de fabricantes (RoHS 3, REACH, UL/cUL/VDE, CE, ISO)](compliance/README.md)
- [Alineación con los ODS de la Agenda 2030 (ODS 7, 9, 12 y 4)](2026-12-11-ods-agenda-2030.md)
- RECOM REC10K — Layout & EMI Guidelines (Rev. 02)
- ZVEI — Guideline: Selection of safety standards for power supplies (2019)
- [Definiciones de potencias adoptadas (IEEE Std 1459-2010)](definiciones_potencias_IEEE1459.md)
- [Informe de calibración en banco: canal de tensión (AFE R01)](../calibration/voltage-channel-calibration-report.md)
- [Revisión de la incertidumbre de la primera entrega y presupuesto por canal](../calibration/revision-incertidumbre-primera-entrega.md)
- [Estado de la calibración R01 — 30/11/2026](../status/2026-11-30-calibracion-r01.md)
- [Validación de adquisición sostenida con AFE R01 — 01/12/2026](../status/2026-12-01-validacion-adquisicion-sostenida-issue-14.md)
- [BOM cotizable RoHS3 — AFE R01 y sistema completo](../../purchasing/bom-cotizacion/README.md)
- [Resumen de compras y cotizaciones de referencia](../../purchasing/resumen-compras.md)
- [Manual comercial del vatímetro (tabla de marco normativo)](../manuals/manual_comercial_vatimetro.tex)
- [Manuscrito del paper IEEE](../paper/power_meter_paper.tex)
