# Ensayo B8 con `TIM2` detenido en caliente — 4 de noviembre de 2026

- **Ensayo:** Francisco, en su casa, el 04/11/2026 a las 23:28.
- **Firmware:** `feat/pantalla-tft` en `8206320`, configuración **Release**,
  sin cambios locales. Es el firmware de `main` salvo el cambio de nombre del
  proyecto (`248896f`): desde `8206320` no cambió ninguna línea de `Core/`.
  ELF compilado el 04/11 a las 23:25:17, SHA-256
  `f34b20984f62fbe2a45a3927ba306b007a9f9ab4a4f1f0746e6989dedf642aeb`.
- **Montaje:** NUCLEO-F446RE con el panel ILI9341, sin AFE y sin señal en
  `A0`/`A1`, registro de calibración vacío. ST-LINK en `COM5`.
- **Evidencia:** en `software/captures/b8-tim2/`, en la PC de Francisco (la
  carpeta `software/captures/` no se versiona): `smoke.txt` y `llegadas.csv`, y
  el ELF con que se corrió, `stm32-f446-test.elf` (el SHA-256 de arriba), con
  su `stm32-f446-test.map`. La salida del smoke test se copia abajo.

Documentación relacionada:
[plan de la pantalla, §8](../superpowers/plans/2026-10-18-integracion-tft-ili9341.md#8-verificación) ·
[cambio de procedimiento del 29/10](2026-10-26-ensayos-pantalla-con-generador.md#7-qué-falta-para-cerrar-los-ensayos-del-pr-6) ·
[guía para repetirla](../testing/2026-11-04-guia-b8-tim2-detenido.md) ·
[issue #12](https://github.com/ebelmonteutn/power-meter/issues/12)

---

## 1. Qué pide B8

Sin mediciones nuevas, a los 1000 ms la pantalla muestra `ADQ:----`, todos
los campos en guiones y `Rango: ----`. El 29/10 se cambió el procedimiento:
con el núcleo detenido por el depurador no avanza `HAL_GetTick()` ni se
refresca la pantalla, así que se detiene la adquisición sin detener el
núcleo, poniendo en 0 el bit `CEN` de `TIM2->CR1` (`0x40000000`) con
STM32CubeProgrammer en modo HotPlug.

## 2. Procedimiento

- **Terminal 1:** `board_smoke_test.py COM5 --seconds 60` con
  `--guardar-llegadas`, salida a `smoke.txt`.
- **Terminal 2**, siempre en HotPlug y sin reiniciar la placa:
  - antes de arrancar el smoke test, `TIM2->CR1` leía `00000001`;
  - **23:28:47.393:** se escribió `0` y la lectura dio `00000000`;
  - `Start-Sleep 5`;
  - **23:28:52.638:** se escribió `1` y la lectura dio `00000001`.

`TIM2` estuvo detenido **5,245 s** entre las dos escrituras.

## 3. Resultado

**Pantalla:**

- con `TIM2` detenido, a más o menos 1 s apareció `ADQ:----`, con todos los
  valores en guiones y `Rango: ----`; `PM` quedó apagado;
- al volver a arrancarlo, `ADQ:RUN` y los números volvieron en menos de
  medio segundo;
- no apareció `ADQ:INIT`.

**Salida del smoke test:**

```text
Duración: 60.09 s
MSG_SAMPLES válidas: 4282 (esperadas ~4694)
MSG_POWER_MEASUREMENTS válidas: 274 (esperadas ~300)
Tramas inválidas: 0; saltos de secuencia: 0; tramas faltantes: 0
  pegados a una trama inválida: 0 saltos, 0 tramas; limpios: 0 saltos, 0 tramas
Ventanas con ADC_DISCONTINUITY: 0 de 274
Frecuencia de muestreo efectiva: 8835.99 ± 58.55 Hz (k=2)
  recta de llegadas sobre 563 lecturas en 59.9770 s: 4276 bloques x 128 muestras en 1 tramo(s) sin huecos, entre las tramas de secuencia 0 y 4555 (0 tramas perdidas en el medio)
  desvío de los 10000 Hz nominales: -1164.01 Hz (-116400.8 ppm), error de escala
  umbral de error de escala: ±59.55 Hz, la incertidumbre más ±100 ppm de los relojes de la PC y del ST-LINK
  con ese error de escala, una línea de 50.00 Hz se leería 56.59 Hz (+6.59 Hz)
Llegadas guardadas en software\captures\b8-tim2\llegadas.csv
Banderas por ventana:
  ADC_DISCONTINUITY: 0
  VOLTAGE_CLIPPED: 0
  CURRENT_CLIPPED: 0
  CALIBRATION_IDENTITY: 274
  PHASE_UNCALIBRATED: 274
  VOLTAGE_THD_INVALID: 274
  CURRENT_THD_INVALID: 274
  FUNDAMENTAL_INVALID: 274
  RANGE_UNSTABLE: 0
  VOLTAGE_OVER_RANGE: 0
  CLOCK_HSI_FALLBACK: 0
  INVALID: 274
V/CH0: min=1049 max=1453 media=1258.24
I/CH1: min=753 max=1245 media=986.81
Última medición:
  Vrms=3.89036, Irms=0.857454, Vrms-AC=0.29951, Irms-AC=0.0629993, Vdc=-3.87793, Idc=-0.854929, Hz=195.376, P=0.0155421, S=0.0188767, PF=0.82335, THD-V=0, THD-I=0
  flags=0x800003F8
  Q1=0 var, N=0.0107131 var, D=0 var
```

**El corte en las llegadas** (`llegadas.csv`): 5,26 s entre las secuencias
1626 y 1627, en las 0 y 24,87 s de la corrida. Faltan 412 `MSG_SAMPLES`
contra las ~4694 de una corrida continua; 5,245 s detenido equivalen a 410
bloques de 12,8 ms.

## 4. Comparación con lo esperado

| Qué | Esperado | Observado | |
|---|---|---|---|
| Pantalla con `TIM2` detenido | `ADQ:----`, guiones y `Rango: ----` a los 1000 ms (`MEDIDAS_ADAPTADOR_TIMEOUT_MS`) | a ~1 s, `ADQ:----`, guiones y `Rango: ----` | ✅ |
| Al reanudar | números con la primera ventana que cierra: hasta 200 ms de ventana más un refresco | `ADQ:RUN` y números en menos de 0,5 s | ✅ |
| `ADQ:INIT` | sólo antes de la primera ventana después del arranque (`hubo_datos` en falso) | no apareció | ✅ |
| `PM` | apagado: sin un hueco que el firmware vea, no hay `ADC_DISCONTINUITY` (estado del 26/10, §7: «es un caso del issue #12, no un fallo de B8») | apagado | ✅ con el firmware actual |
| Transporte | sin saltos: con `TIM2` detenido no hay bloques, y no se pierde ninguno | 0 inválidas, 0 saltos, 0 faltantes | ✅ |

**B8 queda aprobada.** Lo que la corrida muestra de la continuidad temporal
no es un fallo de B8 sino la línea de base del #12 (§5).

La entrada abierta explica las banderas (`FUNDAMENTAL_INVALID` e `INVALID` en
todas las ventanas) y los 195 Hz de la última medición: B8 no necesita
señal.

## 5. Línea de base para el issue #12

Con el firmware de hoy, un corte de 5,25 s de la adquisición **no deja rastro
en la telemetría**:

- **Secuencia:** no salta. Con `TIM2` detenido no se produce ningún bloque, y
  el firmware no pierde nada.
- **`ADC_DISCONTINUITY`:** 0 de 274 ventanas. La ventana en curso al detener
  `TIM2` junta muestras de antes y de después del corte, separadas 5,25 s, y
  sale sin bandera.
- **`PM`:** apagado, por lo mismo.
- **Timestamp de `MSG_SAMPLES`:** por el código, es un contador de mitades de
  DMA, así que sigue contiguo a través del corte (punto 3 del plan del #12).
  El smoke test no lo informa; no se midió.
- **Frecuencia de muestreo:** el smoke test ajustó una sola recta sobre los
  60 s, informó «1 tramo sin huecos» y dio **8835,99 ± 58,55 Hz**, con un
  error de escala falso de −11,6 %. Separando las llegadas en el corte, cada
  tramo da 10 kHz dentro de su incertidumbre:

  | Tramo | Bloques | Lecturas | Duración | fs (k = 2) |
  |---|---|---|---|---|
  | antes del corte | 0 a 1528 | 201 | 19,51 s | 9999,41 ± 0,61 Hz |
  | después del corte | 1529 a 4281 | 362 | 35,20 s | 9999,87 ± 0,21 Hz |

  (misma recta de llegada contra bloque que el smoke test, con la última
  trama de cada lectura, aplicada a cada tramo por separado).

**Qué tiene que cambiar con el #12**, repitiendo esta misma corrida:

- el timestamp de `MSG_SAMPLES` salta lo que estuvo detenido `TIM2`;
- exactamente una ventana con `ADC_DISCONTINUITY`, la que arranca después del
  corte, y ninguna ventana con muestras de los dos lados;
- `PM` encendido unos 2 s al reanudar;
- el smoke test informa el hueco en las llegadas aunque la secuencia no
  salte, y lo deja fuera del cálculo: dos tramos y 10 kHz.

La pantalla, en cambio, tiene que seguir igual: `ADQ:----` a ~1 s y los
números de vuelta al reanudar.
