# Revisión de la incertidumbre de la primera entrega contra la AFE R01

Este documento revisa las ecuaciones de la primera entrega
(`docs/reports/1era_Entrega_Proyecto_ME1_G5_2026.pdf`) contra la placa R01
tal como está montada, y arma el presupuesto de incertidumbre por canal según
la GUM (JCGM 100:2008). Es del 28/11/2026 y se corrigió ese mismo día con los
datos de la placa que pasaron Francisco y Enzo, y con las hojas de datos que
subieron.

- **La versión 2 del informe** (`docs/reports/1era_Entrega_Proyecto_ME1_G5_2026_v2.docx` y `.pdf`) incorpora
  esta revisión en el §3.5.2, el §3.6 y el §3.7 nuevo.
- **La planilla que lo aplica:**
  [`planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx`](planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx).
- **La genera** `scripts/calibracion/generar_planilla.py`.
- **La verifica** `scripts/calibracion/verificar_planilla.py`: la recalcula y
  busca errores de fórmula. Con `--con-datos`, carga datos de prueba en una
  copia y compara tres valores con la cuenta a mano.
- **Los dos scripts necesitan** `openpyxl`, `formulas` y `scipy`.

## La placa, tal como está montada

El esquemático y la BOM de KiCad no coinciden con la placa. Los datos de esta
tabla son de Francisco y Enzo (28/11). Corregir KiCad queda para después del
congelamiento.

| Componente | KiCad | Montado |
|---|---|---|
| R1, R2 y R3 | 90 kΩ, 900 kΩ y 9 MΩ | **100 kΩ, 1 MΩ y 10 MΩ** |
| R9 | 7,5 kΩ | **8,2 kΩ** (código 822) |
| R10, ajuste de ganancia | preset de 5 kΩ | preset de 5 kΩ, Bourns 3296W (azul, de 3 patas, hecho en Costa Rica). No se sabe en qué posición quedó |
| R8, ajuste de reposo | preset de 3,3 kΩ | **preset de 5 kΩ**, Bourns 3296W. No se sabe en qué posición quedó |
| R15, toma de 380 V | 30 MΩ | **sin montar.** No hay resistencias SMD que aguanten esa tensión; el borne 2 de `J18` queda abierto |
| U3 y U5 | IL300 | **IL300-D** los dos |
| U1, U2, U4 y U6 | OP77 | **OP77FP** |
| U7 y U11 | MCP6022 | **MCP6002.** Los MCP6022 eran falsificados, y con ellos la AFE no funcionaba |
| Resistencias y capacitores | 0805, sin tolerancia | 0805; la tolerancia es la estándar del formato, y el TCR, de 100 a 200 ppm/°C |
| Pinza | SCT013-100 | YHDC SCT013-100, 100 A/1 V, clase 1 |
| Filtro RC en `A0` y `A1` | — | **no se montó** |

## Resumen

- **El PDF no tiene ecuaciones de incertidumbre.** La deja como trabajo por
  hacer: «se debe estimar la incertidumbre de las mediciones» (p. 7), y lo
  repite la §5.5 (p. 45). Lo que se revisa es su modelo de transferencia: el
  canal de tensión en las pp. 24 a 29 y la conversión en la p. 12. El
  presupuesto se arma desde cero sobre ese modelo.
- **La ganancia de `U11` no está en el PDF de la entrega:** su canal de
  corriente es un ACS712 (p. 41). Está en la *Documentación preliminar PCB
  R01* (`docs/reports/Documentacion_Preliminar_PCB_R01.docx`):
  «Vout_ADC_1 = 13 * V_SCT + 1.65 V». Coincide con la netlist.
- **Con `R9` = 8,2 kΩ, la ganancia de tensión no llega a la meta.** La
  condición de escala completa del PDF (p. 29) pide R9 + R10 = 12,69 kΩ/K3.
  Con `R10` en su máximo, R9 + R10 = 13,2 kΩ:
  - la ganancia máxima es 1,04·K3: **de 0,80 a 0,89 de la nominal** con un
    IL300-D (K3 de 0,765 a 0,859);
  - el 19/11 se midió de 0,75 a 0,78. Puede ser que `R10` no esté en el
    máximo, o que K3 sea menor en el punto de trabajo;
  - el registro de calibración pide al menos 0,91 (±10 % de la nominal). **Ni
    con `R10` al máximo se llega:** hay que cambiar `R9`. Con unos 12 kΩ, la
    ganancia de 0,93 cae con `R10` entre 1,7 y 3,4 kΩ, con margen para
    cualquier IL300-D;
  - `R9` mueve también el reposo: después de cambiarla hay que centrarlo con
    `R8`. Es un cálculo para Enzo, no una medición.
- **El atenuador no da décadas:** con 100 kΩ, 1 MΩ y 10 MΩ las relaciones son 1/11, 1/111 y 1/1111.
  - Con la conversión nominal, las escalas de 1, 10 y 100 V leen un 9 a 10 % menos. Eso explica, junto con
    `R9`, los 0,75 a 0,78 del 19/11: 0,901 · 1,040 · K3 = 0,76 con K3 = 0,81 y `R10` al máximo.
  - La escala de 0,1 V no tiene divisor, así que ninguna ganancia de la AFE deja las cinco escalas dentro
    del ±10 % del registro sin recortar en el 100 %.
  - Hay dos salidas: los fondos de escala nominales del firmware en 1,1, 11,1 y 111,1 V, o resistencias E96
    de 90,9 kΩ, 909 kΩ y 9,09 MΩ.
- **Sin R15 no hay escala para la red.** La escala más alta es la de 100 V de
  pico (70,7 Vrms). Los 220 V se trabajan con el variac por debajo de 70 Vrms.
  La planilla quedó con cuatro escalas, y la fase y la potencia van en la de
  100 V.
- **El presupuesto lo dominan las cotas de las hojas de datos.**
  - **Tensión:** la deriva máxima de K3 del IL300 (±0,15 %/°C).
  - **Corriente y potencia:** la referencia. El Fluke con la pinza i430-Flex
    tiene ±1 % de exactitud, ±2 % por la posición del conductor y ±1° de fase.
  - **Con esa referencia, los criterios de 1 % de potencia no se pueden
    verificar** (§3.4).
- **Las escalas de 0,1, 1 y 10 V no pueden demostrar el 0,5 % del
  protocolo.** Su referencia es el UT-61E (±0,8 % y ±1 %) o el Fluke con
  ±0,05 V.

## 1. Las ecuaciones del PDF y su revisión

Las ecuaciones del PDF son imágenes, así que la transcripción sale del texto y
de los nombres de los componentes.

| # | Página | Ecuación del PDF | En la placa | Veredicto | Corrección |
|---|---|---|---|---|---|
| 1 | 12 | Valor medio: x̄ = (1/N)·Σ xₙ, y x′ₙ = xₙ − x̄ | El firmware resta la media de cada ventana de 2000 muestras | Bien | — |
| 2 | 12 | Calibración lineal: y = G·x + O, una por canal | Registro por escala: x = gain·v_pin + offset, por muestra | Bien en la forma; cambió el contrato | Desde el 24/10 hay un par por escala y por sensor, con v_pin = código·3,3/4095 |
| 3 | 12 | RMS: √((1/N)·Σ x′ₙ²) y P = (1/N)·Σ vₙ·iₙ | Igual, con N = 2000 | Bien | — |
| 4 | 24 | Divisor: α = R4/(R4 + R_superiores); J1 = 0,1 V, J2 = 1 V, J3 = 10 V y J4 = 80 V | Escalera: borne 3 –R3– borne 4 –R2– borne 5 –R1– borne 6 –R4– GND1; R15 sin montar | Bien en la forma; las escalas están mal | Con R1 = 100 kΩ, R2 = 1 MΩ y R3 = 10 MΩ montados: α = 1, **1/11, 1/111 y 1/1111**, con fondos de escala de 0,1, 1,1, 11,1 y 111,1 V de pico. Son un 9 a 10 % más que los nominales de 1, 10 y 100 V del firmware. No existe la de 80 V, y la de red (borne 2) está abierta |
| 5 | 24–25 | I_P1 = V(J1)/R6 | R6 = 10 kΩ | Bien | — |
| 6 | 25 | K1 = I_P1/I_F, K2 = I_P2/I_F, K3 = K2/K1; bin D de 0,765 a 0,859 | IL300-D en U3 y U5 | Bien | El bin D está en la hoja Vishay 83622, p. 2, nota 1 |
| 7 | 25 | V_oc = V_ref2 − I_P2·(R9 + R10); en alterna, la amplitud es K3·(R9 + R10)/R6 · v(J1) | R9 = 8,2 kΩ, R10 de 5 kΩ | Bien en la forma | El PDF usa R9 = 8,8 kΩ y R10 de 0 a 10 kΩ (pp. 29 y 39); la placa tiene 8,2 kΩ y 5 kΩ |
| 8 | 26 | V_ref2 = V_cc2·R14/(R13 + R14) | R13 = 73,2 kΩ, R14 = 3,9 kΩ | Bien | Fija el reposo; no entra en la ganancia |
| 9 | 27 | V_LS = 13,00·V_oc + 1,65 V | R_F1 = 25 kΩ, R_G1 = 2 kΩ, R_IN1 = 1 kΩ, R_REF1 = 26 kΩ | Bien | El 1,65 V sale de V_cc3 (AMS1117, ±2 %): mueve el reposo, no la ganancia |
| 10 | 27–28 | Sallen-Key: f₀ = 4,95 kHz, Q = 0,73 | Con un MCP6002 | Bien | A 50 Hz, \|H\| = 1,000006 y −0,79°; a 2 kHz, −1,6 %. Con el MCP6002 (1 MHz) deja pasar de 100 kHz a 1 MHz: es el ruido plegado del 19/11 |
| 11 | 28 | Amortiguador: f_c = 1/(2π·R_S1·C_F1) = 1,6 MHz | 100 Ω y 1 nF | Bien | No filtra el ruido de 0,1 a 1 MHz |
| 12 | 28 | V_LS/V_in = −α·K3·(R9 + R10)/R6 · 13,00 | — | Bien en la magnitud; **el signo está mal** | El 19/11 la salida dio en fase con la entrada: no es inversora |
| 13 | 29 | Escala completa: R9 + R10 = (R6/K3)·(V_cc3/2)/(G_LS·α·V_in,pico) = 15,7 kΩ con K3 = 0,81 | R9 + R10 llega a 13,2 kΩ | **La condición está bien; la placa no la cumple** | La ganancia máxima es 1,04·K3, de 0,80 a 0,89. **`R9` de unos 12 kΩ** (Resumen) |
| 14 | 41 | Corriente: V_out = V_ref + S·I (ACS712) | SCT013-100 y `U11` | **No aplica** | §2.2 |
| — | — | *No está en el PDF:* el ADC, V_DDA, la pinza, la fase y la potencia | — | **Faltan** | §2 y §3 |

## 2. Modelo de medición

### 2.1 Tensión

V = m_k·v_pin,ac + b_k, con v_pin = código·3,3/4095. m_k y b_k salen del
ajuste contra la referencia en P1 a P4 de la escala k, y absorben α, K3,
R9 + R10, R6, G_LS, la ganancia del ADC y la diferencia entre 3,3 V y V_DDA.

**Sensibilidades:** ∂V/∂v_pin,ac = m_k y ∂V/∂m_k = v_pin,ac. En forma
relativa:

u_r(V)² = u_r(v_pin,ac)² + u_r(m_k)²

- **u_r(m_k)** es lo que cambia entre la calibración y el uso, más la
  referencia de la calibración:
  - la deriva de K3;
  - el TCR de las resistencias que fijan la ganancia;
  - el coeficiente de temperatura y la estabilidad de `R10`, pesados por
    R10/(R9 + R10);
  - V_DDA.
- **u_r(v_pin,ac)** es lo que el ajuste lineal no corrige: la repetibilidad,
  la no linealidad del IL300, la INL del ADC y la resolución.

### 2.2 Corriente

Por la netlist, `J14.2` (la punta de `J19`) entra por R_IN2 (1 kΩ) a U11A, y
`J14.1` (el cuerpo) es `GND2`:

v_PA1 = 13,5·[26/27·v_J14 + 1/27·V_cc3] = 13,0·v_J14 + 1,65 V, con v_J14 = 0,01 V/A·N·I

Con calibración: I = m_I·v_pin,ac + b_I. La relación de la pinza se absorbe en
m_I; quedan su no linealidad y lo que cambia con el uso.

### 2.3 Potencia, Q1 y FP

- P = V·I·cos φ
- u_r(P)² = u_r(V)² + u_r(I)² + (tan φ·u(φ))²
- u_r(Q1)² = u_r(V)² + u_r(I)² + (cot φ·u(φ))²
- u(FP) = sen φ·u(φ), más la resolución
- u(φ)² = (2π·f·u(Δt))² + u(φ_SCT)²: el retardo calibrado, más lo que varía la
  fase de la pinza con la corriente

## 3. Presupuesto de incertidumbre

Las cotas de especificación son rectangulares (a/√3), y la resolución es
d/(2√3). Los valores son incertidumbres típicas relativas, con estos
supuestos:

- la ganancia de 0,93 de la nominal, después de cambiar `R9`;
- ΔT = 5 °C entre la calibración y el uso;
- R10/(R9 + R10) = 0,38.

Lo marcado «a confirmar» no está sumado.

### 3.1 Las fuentes de cada aporte

| Aporte | Cota | Fuente |
|---|---|---|
| No linealidad del IL300 | ±0,25 % | Vishay 83622 Rev 2.8, p. 2: ΔK3 de I_F de 2 a 10 mA, típico. La hoja no da máximo, y la AN50 da ±0,01 % para el servo: se usa 0,25 % como cota conservadora |
| Deriva de K3 | **±0,15 %/°C máx.** (0,005 típico) | Vishay 83622, p. 2, de 0 a 75 °C |
| TCR de las resistencias 0805 | de 100 a 200 ppm/°C cada una, 6 sin correlación (4 en 0,1 V) | Valor típico de película gruesa, según Francisco. La tabla usa 100 ppm/°C, como la planilla; con 200 queda en 0,13 % (informe v2) |
| Coeficiente de temperatura de `R10` | ±100 ppm/°C | Bourns 3296, `docs/datasheets/Bourns_3296_Datasheet.pdf`, p. 1 |
| Estabilidad de `R10` | ±1 % TR | Bourns 3296, p. 1: vibración de 20 G y choque de 100 G. Es una cota conservadora del corrimiento del ajuste |
| INL del ADC | ±3 LSB | ST DS10693 Rev 11, tabla 76, p. 142 (a 30 MHz; el ADC corre a 21 MHz) |
| Respuesta en frecuencia de 49,5 a 50,5 Hz | < 0,001 % | Cálculo (Sallen-Key y RC de salida) |
| Linealidad de la SCT013-100 | ≤ 0,2 % | `YHDC_SCT013-100_salida-corriente_ALLDATASHEET.pdf`: linealidad ≤ 0,2 % y exactitud ±1 %. La de salida en tensión es clase 0,5/1 (`YHDC_SCT013_familia-salida-tension_poweruc.pdf`). Ninguna da el error de fase |
| Fase de la SCT013-100 | a medir | Clase 1, IEC 61869-2: ±60′ en la corriente nominal y ±180′ al 5 %. Con ×13,0 el canal trabaja debajo del 8 % de la nominal, donde la norma ya no fija límite |
| Fluke 435-II, tensión | ±0,1 % de V_nom, con V_nom de 50 a 500 V | `Fluke_430-II_Series_Datasheet.pdf`, p. 5 y nota ****, p. 9. Con V_nom = 50 V son ±0,05 V |
| Fluke 435-II, corriente | ±0,5 % ±5 cuentas (0,1 A en 10x), sin la pinza | Ídem, p. 5 |
| Pinza i430-Flex | ±1 % de la lectura, ±2 % por posición, ±1° de fase; linealidad de ±0,2 % del 10 al 100 % del rango (desde 60 A en 10x) | Ídem, p. 10 |
| Fluke 435-II, P, S y Q | ±1 % ±10 cuentas | Ídem, p. 5 |
| Fluke 435-II, FP y DPF | ±0,1 %, en condiciones nominales de carga | Ídem, p. 5 |
| UT-61E, tensión alterna | 220 mV: ±(1,0 % + 10). 2,2, 22 y 220 V: ±(0,8 % + 10). De 45 Hz a 1 kHz, True RMS desde el 10 % del rango | `UNI-T_UT61A-E_Manual_EN.pdf`, p. 48 |

### 3.2 Tensión, calibrada

| Aporte | u en P4 | u en P1 |
|---|---|---|
| Repetibilidad, tipo A | de los datos | de los datos |
| No linealidad del IL300 | 0,144 % | 0,144 % |
| Deriva de K3 (0,15 %/°C × 5 °C) | **0,433 %** | **0,433 %** |
| TCR de las resistencias (√6·100 ppm/°C × 5 °C) | 0,071 % | 0,071 % |
| Coeficiente de temperatura de `R10` | 0,011 % | 0,011 % |
| Estabilidad de `R10` (1 % × 0,38) | 0,219 % | 0,219 % |
| INL del ADC | 0,091 % (1904 cuentas de pico) | 0,364 % (476) |
| Referencia de la calibración: Fluke, en el P4 de 100 V | 0,041 % | 0,041 % |
| Resolución | ≤ 0,02 % | ≤ 0,02 % |
| **u_c, sin el tipo A** | **0,52 %** | **0,63 %** |
| **U, con k = 2** | **1,04 %** | **1,26 %** |

- **Con la deriva típica del IL300 (0,005 %/°C)** en lugar de la máxima,
  U(P4) baja a 0,58 %. La deriva real de la placa se mide calibrando a dos
  temperaturas, o repitiendo la calibración.
- **La referencia en la verificación**, U_ref con k = 2:

  | Escala | Punto | Instrumento | U_ref |
  |---|---|---|---|
  | 100 V | P4 (70,7 V) | Fluke | 0,08 % |
  | 100 V | P1 (17,7 V) | Fluke | 0,33 % |
  | 10 V | P4 (7,07 V) | Fluke | 0,82 % |
  | 1 V | P4 | UT-61E | 1,09 % |
  | 0,1 V | P4 | UT-61E | 1,32 % |

  **Con estas referencias, el 0,5 % del protocolo sólo se puede verificar en
  la escala de 100 V.**

### 3.3 Corriente, calibrada (×13,0)

| Aporte | u en 8 A·vuelta | u en 0,5 A·vuelta |
|---|---|---|
| Repetibilidad, tipo A | de los datos | de los datos |
| Linealidad de la SCT013-100 | 0,115 % | 0,115 % |
| TCR de R_F2 y R_G2 | 0,041 % | 0,041 % |
| INL del ADC | 0,095 % (1825 cuentas) | 1,52 % (114) |
| Referencia de la calibración: Fluke e i430-Flex con N_F espiras y 80 A | **1,45 %** | **1,45 %** |
| **u_c, sin el tipo A** | **1,46 %** | **2,10 %** |
| **U, con k = 2** | **2,9 %** | **4,2 %** |

- **La referencia de la calibración se descompone así:**
  - el Fluke, (0,5 % · 80 A + 5 · 0,1 A)/√3: 0,65 %;
  - la exactitud de la pinza: 0,58 %;
  - la posición: **1,15 %**;
  - en conjunto: 1,45 %.

  Centrar el conductor achica el término de posición, pero la hoja sólo da el
  máximo.
- **N_F:** con 8 A en el cable, la pinza del Fluke tiene que abrazar unas 10
  espiras para llegar a 60 A, desde donde la hoja da su linealidad.
- **Con ×1 (si M1 lo da):** a 100 A·vuelta la INL da 0,10 %, y el resto es
  igual.

### 3.4 Potencia, Q1 y FP, en la escala de 100 V con unos 4 A

u(Δt) = 3 µs/√5 = 1,34 µs (el criterio de la fase) da u(φ) = 0,42 mrad, sin
la variación de fase de la pinza, que está a medir.

| Magnitud | FP 1 | FP 0,5 | Lo dominante |
|---|---|---|---|
| U(P) del vatímetro, k = 2 | 3,1 % | 3,1 %; **4,7 %** si la pinza varía 1° | la calibración de corriente |
| U(P) de la referencia | 3,1 % | **4,8 %** | posición y fase de la i430-Flex |
| U(FP) del vatímetro | 0,0006 | 0,0009 | resolución y fase |
| U(FP) de la referencia | 0,0012 | **0,0175** | el ±1° de la i430-Flex |

- **Con el Fluke y la i430-Flex de referencia no se pueden decidir** los
  criterios del protocolo de fase: |e_P| ≤ 1 % y |e_FP| ≤ 0,010 con FP 0,5.
  La incertidumbre de la referencia ya los supera.
- **Opciones, para Enzo:**
  - una pinza de referencia de rango bajo, con mejor fase;
  - una carga resistiva medida como patrón de corriente;
  - o declarar los criterios que se pueden verificar con este equipo.

### 3.5 Grados de libertad, k y E_n

- **ν_eff = u_c⁴ / [u_A⁴/(n − 1)]**, con los aportes de tipo B con ν = ∞
  (GUM, G.4).
- **k = t con p = 95,45 % y ν_eff** (`TINV(0,0455; ν_eff)` en la planilla).
  Con 3 repeticiones, si domina el tipo A, k llega a 4,53.
- **E_n = (x_vat − x_ref)/√(U_vat² + U_ref²),** que cumple si |E_n| ≤ 1.
  - U_ref = 2·u_ref.
  - U_vat incluye la referencia de la calibración, y la correlación no se
    resta: es conservador.
  - Con el firmware sin calibrar, E_n mide el error de la conversión nominal.

## 4. Supuestos y lo que queda a confirmar

**Supuestos:**

1. ΔT = 5 °C entre la calibración y el uso: celda C35 de «Parámetros
   incertidumbre».
2. La ganancia de tensión queda en 0,93 de la nominal, después de cambiar
   `R9`.
3. R10/(R9 + R10) = 0,38 (celda C40).
4. La tolerancia de las 0805 es la estándar del formato. Sólo pesa antes de
   calibrar: la calibración la absorbe.
   - Las de código de 3 dígitos, como la «822» de `R9`, suelen ser de la
     serie E24 al ±5 %.
   - Las de ±1 % suelen tener código de 4 dígitos o EIA-96.
   - R13 (73,2 kΩ) es un valor E96, que sólo se vende al ±1 %.
5. La linealidad típica del IL300 (±0,25 %) se usa como cota, porque la hoja
   no da máximo.

**A confirmar:**

1. **R1, R2 y R3:** resuelto (100 kΩ, 1 MΩ y 10 MΩ).
2. **El TCR de las 0805:** de 100 a 200 ppm/°C, según Francisco. La planilla
   usa 100 en C36, y el informe v2 usa 200, el extremo conservador.
3. **Las posiciones de `R10` y `R8`,** y con eso R10/(R9 + R10): quedan para el informe final.
4. **La fase de la SCT013-100 y su variación con la corriente** (C56): se mide
   en el #10, a varias corrientes.
5. **La ganancia de `U11`** (C50): ×13,0 según la netlist y la documentación
   preliminar de la R01; la confirma M1.
6. **La resolución de P del Fluke** en el rango que se use (C19).
7. **Si el «var» del Fluke es la reactiva fundamental (Q1).**
8. **La deriva de V_DDA entre visitas** (C41): medir el 3V3 en cada una.
9. **KiCad desactualizado:** `R9`, `R8`, R15, U7 y U11. Se corrige después
   del congelamiento.
10. **Las correcciones propias de Francisco y Enzo a la planilla** no llegaron
    con el pedido. La planilla está reconstruida desde la descripción que
    pasaron.
