## Actualización vigente — 2026-09-05

Entrega 2026 **monofásica** (tensión + corriente). Trifásico: posible ampliación para 2027, sin compromiso. Existen hardware R01, firmware STM32 con CMSIS-DSP y software de PC; consultar el [estado verificado y pendientes](../../docs/status/2026-09-05-estado-proyecto.md). Las afirmaciones de estado anteriores que contradigan ese relevamiento quedan supersedidas y se conservan como antecedentes. `firmware/host/` continúa siendo exclusivo de Linux; el proyecto ARM está en `firmware/stm32-f446re-power-meter/`.

---

# CMSIS-DSP Migration Guide

## Objetivo

Este documento define qué módulos del firmware deben migrarse a CMSIS-DSP y cuáles deben mantenerse con implementación propia.

La idea es:

* usar CMSIS-DSP para operaciones matemáticas y DSP optimizadas;
* mantener APIs propias del proyecto;
* desacoplar la lógica de instrumentación de la implementación DSP específica.

---

# Filosofía de arquitectura

La arquitectura recomendada es:

```text
Application Layer
↓
Power / THD / Frequency APIs
↓
DSP Wrappers Propios
↓
CMSIS-DSP
↓
Cortex-M4F
```

El resto del firmware NO debe llamar directamente funciones `arm_*`.

Ejemplo correcto:

```c
rms = rms_calculate(signal, sample_count);
```

Ejemplo incorrecto:

```c
arm_rms_f32(signal, sample_count, &rms);
```

fuera del módulo DSP.

---

# Módulos que deben usar CMSIS-DSP

## RMS

### API pública

```c
float rms_calculate(const float *signal,
                    uint32_t sample_count);
```

### Implementación CMSIS recomendada

```c
arm_rms_f32(signal,
            sample_count,
            &rms);
```

### Estado

✅ Reemplazar completamente por CMSIS-DSP.

---

# Mean / DC Offset

## API pública

```c
float signal_calculate_dc_offset(
    const float *signal,
    uint32_t sample_count);
```

### Implementación CMSIS recomendada

```c
arm_mean_f32(signal,
             sample_count,
             &mean);
```

### Estado

✅ Reemplazar completamente por CMSIS-DSP.

---

# Eliminación de offset DC

## API pública

```c
void signal_remove_dc_offset(
    float *signal,
    uint32_t sample_count,
    float offset);
```

### Implementación CMSIS recomendada

Inicialmente puede mantenerse manual.

Más adelante:

```c
arm_offset_f32(signal,
               -offset,
               signal,
               sample_count);
```

### Estado

⚠️ Opcional migrar a CMSIS.

---

# FFT

## API pública

```c
void fft_compute(float *input,
                 float *output);
```

### Implementación CMSIS recomendada

STM32F446:

```c
arm_rfft_fast_init_f32(...)
arm_rfft_fast_f32(...)
```

### Magnitud espectral

```c
arm_cmplx_mag_f32(...)
```

### Estado

✅ Usar CMSIS-DSP obligatoriamente.

NO implementar FFT manual.

---

# THD

## API pública

```c
float thd_calculate(const float *harmonics,
                    uint32_t harmonic_count);
```

### Implementación CMSIS recomendada

La FFT debe usar CMSIS.

El cálculo THD puede mantenerse propio.

Opcionalmente:

```c
arm_power_f32(...)
```

para sumar armónicos.

### Estado

⚠️ Parcialmente CMSIS.

---

# Potencia activa

## API pública

```c
float power_calculate_active(
    const float *voltage,
    const float *current,
    uint32_t sample_count);
```

### Implementación CMSIS recomendada

Opcional:

```c
arm_dot_prod_f32(...)
```

La potencia activa es un producto punto:

P = promedio(v[n] * i[n])

### Estado

⚠️ Recomendado migrar a CMSIS.

---

# Potencia aparente

## API pública

```c
float power_calculate_apparent(
    const float voltage_rms,
    const float current_rms);
```

### Estado

❌ No requiere CMSIS.

Operación escalar simple.

---

# Factor de potencia

## API pública

```c
float power_calculate_factor(
    const float active_power,
    const float apparent_power);
```

### Estado

❌ No requiere CMSIS.

Operación escalar simple.

---

# Frequency Estimation

## API pública

```c
float frequency_estimate(
    const float *signal,
    uint32_t sample_count,
    float sample_rate_hz);
```

### Estado actual

Implementación propia mediante:

* zero crossing;
* interpolación lineal;
* promedio de períodos.

### CMSIS recomendado

NO existe una función CMSIS específica para frequency estimation.

Sin embargo puede usarse CMSIS para:

* filtrado previo;
* FFT peak detection;
* magnitud espectral.

### Estado

⚠️ Mantener implementación propia inicialmente.

---

# Filtros FIR

## API pública sugerida

```c
float fir_filter_update(...);
```

### Implementación CMSIS recomendada

```c
arm_fir_init_f32(...)
arm_fir_f32(...)
```

### Estado

✅ Usar CMSIS-DSP.

---

# Filtros IIR

## API pública sugerida

```c
float iir_filter_update(...);
```

### Implementación CMSIS recomendada

```c
arm_biquad_cascade_df1_init_f32(...)
arm_biquad_cascade_df1_f32(...)
```

### Estado

✅ Usar CMSIS-DSP.

---

# Operaciones vectoriales

## Posibles migraciones

### Copia

```c
arm_copy_f32(...)
```

### Escalado

```c
arm_scale_f32(...)
```

### Suma

```c
arm_add_f32(...)
```

### Offset

```c
arm_offset_f32(...)
```

### Multiplicación

```c
arm_mult_f32(...)
```

### Estado

⚠️ Migración opcional.

---

# Qué NO debe usar CMSIS

## HAL

CMSIS-DSP NO reemplaza:

* ADC;
* DMA;
* UART;
* SPI;
* GPIO;
* timers.

Eso permanece en HAL STM32.

---

# Qué NO conviene implementar manualmente

Evitar implementar manualmente:

* FFT;
* FIR;
* IIR;
* operaciones vectoriales pesadas.

CMSIS-DSP está extremadamente optimizado para Cortex-M4F.

---

# Configuración recomendada STM32F446

## FPU

Habilitar FPU hardware.

Compilación:

```text
-mcpu=cortex-m4
-mfpu=fpv4-sp-d16
-mfloat-abi=hard
```

---

# Estructura recomendada

```text
firmware/
│
├── dsp/
│   ├── rms/
│   ├── fft/
│   ├── filters/
│   ├── frequency/
│   ├── thd/
│   ├── signal_processing/
│   └── power_calc/
│
├── ADC/
├── DMA/
├── calibration/
└── app/
```

---

# Estrategia de desarrollo recomendada

## Fase 1

Implementaciones simples propias:

* RMS;
* offset;
* potencia;
* frecuencia.

Objetivo:

* validación matemática;
* debugging sencillo;
* comparación con instrumentos.

---

## Fase 2

Migrar gradualmente a CMSIS-DSP.

Objetivo:

* optimización;
* reducción de carga CPU;
* FFT y THD robustos.

---

## Fase 3

Optimización avanzada:

* ventanas FFT;
* sincronización;
* filtros adaptativos;
* estimación espectral avanzada.

---

# Conclusión

CMSIS-DSP debe utilizarse como motor matemático optimizado, no como arquitectura del firmware.

El proyecto debe mantener:

* APIs propias;
* modularidad;
* separación clara entre DSP y lógica de instrumentación;
* independencia respecto del fabricante del microcontrolador.
