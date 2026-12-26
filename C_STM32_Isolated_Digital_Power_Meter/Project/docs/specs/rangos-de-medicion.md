# Rangos de medición de tensión y corriente (consulta rápida)

Guía de referencia rápida sobre las escalas del vatímetro, sus límites **pico**, **pico a pico** y **RMS senoidales**, los umbrales de alarma/validez del firmware y las diferencias entre el diseño nominal y la placa **AFE R01 *as-built*** calibrada el 30/11/2026.

## 1. Reglas rápidas de lectura y uso

- **Qué indica el nombre de cada escala de tensión:**
  - `0,1 V`, `1 V`, `10 V` y `100 V` están nombradas por **tensión de pico (`±Vp`)** nominal (equivalen a `0,2 Vpp`, `2 Vpp`, `20 Vpp` y `200 Vpp` pico a pico, y `Vp / √2` en RMS senoidal).
  - `220 Vrms` es la única nombrada en **RMS** por conveniencia de red: su fondo de escala de diseño es **`±400 Vp`** (`800 Vpp`, `282,8 Vrms` teóricos). En la R01 *as-built* **no está activa** porque `R15` no está montado.
- **Qué muestran el TFT y el visor PC:** siempre **`Vrms-AC`** e **`Irms-AC`** (valores eficaces de alterna), nunca pico ni pico a pico.
- **Señales no senoidales:** si el factor de cresta supera $\sqrt{2} \approx 1{,}414$, manda el **techo de pico (`±Vp`)**: el ADC puede saturar y disparar `CLP` (`VOLTAGE_CLIPPED` / `CURRENT_CLIPPED`) antes de que el valor eficaz alcance el aviso de sobre-rango (`95 %`).
- **Múltiples espiras ($N$) en la pinza `SCT-013-100`:** la lectura del instrumento corresponde a amperios·vuelta en la ventana de la pinza. Con $N$ vueltas del conductor de carga pasando por el núcleo, la corriente y potencia reales de la carga valen:
  $$I_{\text{real}} = \frac{I_{\text{leída}}}{N}, \qquad P_{\text{real}} = \frac{P_{\text{leída}}}{N}$$

---

## 2. Rangos de tensión (Canal V — `J18` / `PA0`)

El firmware calcula el techo real sin recorte de cada escala calibrada con el margen simétrico del reposo del ADC (`V_ref = 3,3 V`):

$$\text{margen} = \min\!\left(V_{\text{rep}},\ 3{,}3 - V_{\text{rep}}\right), \qquad V_{\text{rep}} = -\frac{\text{offset}}{\text{gain}}, \qquad V_{p,\text{clip}} = |\text{gain}| \cdot \text{margen}$$

El aviso de sobre-rango (`VOLTAGE_OVER_RANGE`, rótulo de rango en rojo en el TFT) dispara a partir del `95 %` de $V_{\text{rms,clip}} = V_{p,\text{clip}} / \sqrt{2}$.

| Escala (`range_id`) | Borne `J18` (retorno `J18.1`) | Pin NUCLEO (`GND`) | Nominal: **Pico (`±Vp`)** | Nominal: **Pico a pico (`Vpp`)** | Nominal: **RMS senoidal (`Vrms`)** | **R01 calibrado: techo Pico (`±Vp`)** | **R01 calibrado: techo `Vpp`** | **R01 calibrado: techo `Vrms`** | **R01 calibrado: aviso sobre-rango (`95 % Vrms`)** | Estado R01 *as-built* |
|---|---|---|---|---:|---:|---:|---:|---:|---:|---|
| **`0,1 V`** (`1`) | `J18.6` (`Vin_0.1V`) | `D2` (`PA10`) | `±0,100 Vp` | `0,200 Vpp` | `0,071 Vrms` | `±0,108 Vp` | `0,216 Vpp` | `0,076 Vrms` | `0,073 Vrms` | Activa y calibrada (`V_rep = 1,823 V`) |
| **`1 V`** (`2`) | `J18.5` (`Vin_1V`) | `D4` (`PB5`) | `±1,000 Vp` | `2,000 Vpp` | `0,707 Vrms` | `±1,205 Vp` | `2,411 Vpp` | `0,852 Vrms` | `0,810 Vrms` | Activa y calibrada (`V_rep = 1,799 V`) |
| **`10 V`** (`3`) | `J18.4` (`Vin_10V`) | `D5` (`PB4`) | `±10,00 Vp` | `20,00 Vpp` | `7,071 Vrms` | `±11,83 Vp` | `23,66 Vpp` | `8,365 Vrms` | `7,947 Vrms` | Activa y calibrada (`V_rep = 1,795 V`) |
| **`100 V`** (`4`) | `J18.3` (`Vin_100V`) | `D6` (`PB10`) | `±100,0 Vp` | `200,0 Vpp` | `70,71 Vrms` | `±119,5 Vp` | `238,9 Vpp` | `84,48 Vrms` | `80,25 Vrms` | Activa, calibrada y fase Etapa A (`V_rep = 1,796 V`) |
| **`220 Vrms`** (`5`) | `J18.2` (`Vin_220Vrms`) | `D7` (`PA8`) | `±400,0 Vp` | `800,0 Vpp` | `282,8 Vrms` | — | — | — | *(nom. `268,7 Vrms`)* | **Inactiva** (`R15` sin montar; usar máx. `80 Vrms` en `100 V`) |

> **Nota sobre `D3` (`PB3`):** ese pin queda libre para la traza `SWO`; la posición `0,1 V` usa **`D2` (`PA10`)**. Si ningún pin está en `GND` (`RANGE_UNSTABLE`), el selector aplica el respaldo lógico de `10 V` tras `100 ms`.

---

## 3. Rango de corriente (Canal I — `J19` / `PA1`)

La pinza física instalada es `YHDC SCT-013-100` (`100 A / 1 Vrms`). En la AFE R01 *as-built*, la etapa `U11A` está montada con ganancia **×13,5** sin rework (ganancia calibrada `7,82912787 A/V`, `offset = -12,202778 A`, reposo `V_rep = 1,5586 V`).

| Configuración (`current_range_id`) | Sensor / ganancia `U11A` | **Techo Pico (`±Ip`)** | **Techo Pico a pico (`Ipp`)** | **Techo RMS senoidal (`Irms`)** | Tope operativo validado en banco | Resolución / piso de ruido | Estado |
|---|---|---:|---:|---:|---|---|---|
| **`100A_1V` R01 calibrado (`×13,5`)** | `SCT-013-100` + `U11A ×13,5` | `±12,20 Ip` | `24,41 Ipp` | `8,63 Irms` | `8,0 A rms` (códigos `50..3907 LSB`) | `~6,31 mA/LSB` · piso `~0,07 A rms` | **Activo y calibrado** (R01 actual) |
| **`100A_1V` nominal con rework (`×1`)** | `SCT-013-100` + `U11A ×1` | `±165,0 Ip` *(nom.)* | `330,0 Ipp` | `116,7 Irms` *(100 A nom. @ 1 Vrms)* | Hasta `100 A rms` (requiere rework `U11A`) | `~80,6 mA/LSB` | **Pendiente de rework** (propuesta > 8 A) |
| `60A_1V` nominal (`×1`, diseño P0) | `SCT-013-060` + `U11A ×1` | `±99,0 Ip` | `198,0 Ipp` | `70,0 Irms` *(60 A nom. @ 1 Vrms)* | — | — | **Antecedente P0** (pinza física es 100 A) |

> **Observación:** el canal de corriente no dispone de aviso de sobre-rango equivalente al bit 12 de tensión; al superar `±12,20 A` pico (en R01 *as-built*) se activa **`CLP` (`CURRENT_CLIPPED`)** cuando el código ADC alcanza `≤ 4` o `≥ 4091 LSB`.

---

## 4. Umbrales mínimos de validez en pantalla y telemetría (`#41`)

Para evitar lecturas espurias con señales débiles o ruido sin señal, el DSP deshabilita ciertas magnitudes (muestra guiones en TFT y enciende las banderas correspondientes) cuando la señal cae por debajo de un porcentaje del fondo de escala eficaz nominal del canal calibrado ($\text{FS}_{\text{rms}} = |\text{gain}| \cdot 1{,}65 / \sqrt{2}$), con histéresis de reactivación `1,25×`:

| Escala activa (R01 calibrado) | $\text{FS}_{\text{rms}}$ | `f`, `FC`, `FP1`, `Q1`, `D` (`2 %` / react. `2,5 %`) | `THD` y barras armónicas (`10 %` / react. `12,5 %`) |
|---|---:|---:|---:|
| **Tensión `0,1 V`** | `0,0854 Vrms` | `1,71 mV` / `2,13 mV` | `8,54 mV` / `10,67 mV` |
| **Tensión `1 V`** | `0,9371 Vrms` | `18,7 mV` / `23,4 mV` | `93,7 mV` / `117,1 mV` |
| **Tensión `10 V`** | `9,173 Vrms` | `0,183 V` / `0,229 V` | `0,917 V` / `1,147 V` |
| **Tensión `100 V`** | `92,71 Vrms` | `1,854 V` / `2,318 V` | `9,271 V` / `11,59 V` |
| **Corriente `100A_1V` (`×13,5`)** | `9,134 Arms` | `0,183 A` / `0,228 A` | `0,913 A` / `1,142 A` |

---

## 5. Fuentes de verdad en el repositorio

- Selector de rangos y cálculo de sobre-rango: [`range_selector.h`](../../firmware/stm32-f446re-power-meter/Core/Inc/range_selector.h), [`range_selector.c`](../../firmware/stm32-f446re-power-meter/Core/Src/range_selector.c)
- Umbrales relativos con histéresis: [`signal_processor.c`](../../firmware/stm32-f446re-power-meter/Core/Src/signal_processor.c#L20-L25)
- Tolerancias y slots de calibración: [`calibration_table.c`](../../firmware/stm32-f446re-power-meter/Core/Src/calibration_table.c#L22-L57)
- Coeficientes R01 vigentes (30/11/2026): [`datos/2026-11-30-r01.json`](../calibration/datos/2026-11-30-r01.json)
- Informes de calibración: [tensión](../calibration/voltage-channel-calibration-report.md) · [corriente](../calibration/current-channel-calibration-report.md)
