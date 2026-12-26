# Propuesta provisional de calibración de tensión y corriente — 100 A / 1 V

**Fecha:** 29 de septiembre de 2026  
**Hallazgo relacionado:** F05, auditoría de firmware y software del 28/09  
**Estado:** configuración física declarada por el responsable; calibración y
documentación del componente aún pendientes.

## 1. Propósito

Definir una configuración de trabajo para preparar la persistencia y el plan de
calibración de ambos canales mientras se confirma la pieza física, el rango de
corriente y la transferencia completa del acondicionamiento analógico R01.

El responsable identifica la pinza física disponible como **SCT013-100
(SCT-013, 100 A / 1 V)**, con la siguiente relación nominal:

- rango nominal: **100 A RMS**;
- salida nominal del sensor: **1 V RMS a 100 A RMS**;
- sensibilidad nominal del sensor: **0,01 V/A**;
- identificador de trabajo: `SCT-013-100`, `CURRENT_RANGE_100A_1V`.

La hoja local de la familia SCT013 incluye la variante SCT013-100 de 100 A/1 V,
coincidente con la identificación de la pinza disponible. Debe conservarse una
evidencia legible de la etiqueta de la unidad y determinar la transferencia
completa del sensor, burden y AFE. Estos valores no son todavía los coeficientes
finales ADC → amperes del firmware.

## 2. Evidencia y discrepancia vigente

La conciliación documental R01 registra una selección previa de
`SCT-013-060`, identificada como **60 A / 1 V**. Ese registro queda en
conflicto con la declaración actual del responsable, que indica poseer
físicamente una pinza **SCT013-100 (SCT-013, 100 A / 1 V)**. Esta configuración pasa a
ser el escenario de trabajo vigente para preparar la calibración, pero no
debe incorporarse automáticamente al esquema, BOM o firmware hasta identificar
el componente y verificar su transferencia.

El escenario documentado previamente se conserva como antecedente:

| Escenario | Estado | Puntos de calibración posibles |
|---|---|---|
| `SCT-013-060`, 60 A / 1 V | Selección documentada previamente; supersedida como hipótesis de trabajo por la declaración física actual | 0, 10, 25, 40 y 60 A, solo si se vuelve a confirmar ese sensor |
| SCT013-100 (SCT-013), 100 A / 1 V | Pinza física identificada y variante presente en la hoja local; etiqueta, transferencia con AFE y calibración pendientes | 0, 10, 25, 50, 75 y 100 A, condicionado al ensayo seguro |

No se deben aplicar puntos por encima del rango nominal confirmado por
identificación y hoja de datos.

Antes de marcar el rango como confirmado se debe identificar la pieza física o
una fuente de compra verificable y registrar:

1. fotografía o identificación legible, fabricante y modelo exactos;
2. corriente nominal y condición de la especificación;
3. si 1 V corresponde a RMS, pico o una condición de carga concreta;
4. burden o resistencia de carga instalada;
5. relación de transformación, linealidad y frecuencia de referencia;
6. adaptación de U11 y cualquier ganancia, atenuación u offset posterior;
7. rango realmente enviado a la entrada ADC.

Hasta cerrar la identificación y ejecutar la calibración, el firmware debe
conservar `CALIBRATION_VALIDATED` y
`CALIBRATION_RECORD_FLAG_VALIDATED` desactivados.

## 3. Uso previsto en el registro de calibración

El formato vigente `CalibrationRecord` ya contiene los campos necesarios para
identificar esta configuración:

- `current_range_id`: identificador numérico estable del perfil, no el texto
  `CURRENT_RANGE_100A_1V`; la tabla de IDs aún debe definirse en código;
- `current.gain`: ganancia obtenida del ensayo completo ADC → A;
- `current.offset`: offset medido del canal de corriente;
- `phase_offset_us`: retardo entre corriente y tensión, solo si se mide;
- `reference_voltage`: referencia ADC usada durante la calibración;
- `flags`: sin marcar como validado hasta completar el procedimiento.

La sensibilidad `0,01 V/A` no debe escribirse directamente como
`current.gain`: el canal atraviesa el burden y el AFE. Para evitar ambigüedad,
la variable calibrada debe definirse como:

```text
I_A_rms = gain_A_per_adc_rms * adc_rms_counts + offset_A
```

Si la API ya entrega una magnitud en volts RMS, el contrato debe expresarse
explícitamente como `I_A_rms = gain_A_per_volt * adc_rms_volts + offset_A`.
Debe documentarse cuál de las dos variables usa realmente el firmware, su
ventana, signo y punto exacto de aplicación del coeficiente.

`CalibrationRecord` solo almacena coeficientes operativos y metadatos mínimos.
La evidencia completa del ensayo debe conservarse en un artefacto externo
versionado: instrumento patrón, incertidumbre, puntos, repeticiones,
residuales, temperatura, frecuencia, burden, configuración y criterio de
exclusión.

## 4. Plan de calibración propuesto

### 4.1 Confirmación previa común

No energizar ni aplicar tensión de red o corriente elevada hasta verificar
protección, aislamiento, adaptación, alimentación, rango de la placa y
condiciones de seguridad. Documentar si el ensayo se hará con la PCB R01
fabricada o con otro montaje. El laboratorio debe definir antes del ensayo:

- fuente y carga controladas;
- fusible, protección y categoría de medición;
- conexión permanente y protección contra secundario abierto de la pinza;
- incremento gradual, tiempo máximo por punto y límites de temperatura;
- enclavamiento, parada de emergencia y responsable autorizado;
- criterio de abortar ante saturación, calentamiento, ruido o tensión fuera de
  rango.

### 4.2 Calibración de tensión

Usar una fuente de tensión aislada y limitada, o un patrón aprobado para el
ensayo. No aplicar tensión de red directamente al montaje sin cerrar antes la
protección primaria, el aislamiento y el procedimiento de laboratorio.

Registrar al menos cinco puntos distribuidos en el rango previsto del canal,
por ejemplo:

| Punto | Tensión de referencia |
|---|---:|
| V0 | 0 V |
| V1 | 25 % del rango |
| V2 | 50 % del rango |
| V3 | 75 % del rango |
| V4 | 100 % del rango |

Para cada punto registrar tensión RMS de referencia, lectura cruda ADC,
lectura procesada, frecuencia, temperatura, configuración de U10 y estado del
AFE. Ajustar el modelo lineal tensión medida frente a tensión de referencia y
conservar residuales, repetibilidad e incertidumbre del patrón.

El rango numérico no se fija en esta propuesta: depende del divisor, IL300,
OP77, MCP6022, protección y margen real de ADC de R01. El valor nominal de
220 V RMS fase-neutro pertenece al alcance documentado, pero no sustituye la
confirmación del rango seguro de ensayo.

### 4.3 Puntos de corriente

Si el escenario 100 A / 1 V se confirma, registrar al menos estos puntos RMS:

| Punto | Corriente nominal |
|---|---:|
| P0 | 0 A |
| P1 | 10 A |
| P2 | 25 A |
| P3 | 50 A |
| P4 | 75 A |
| P5 | 100 A |

En cada punto registrar referencia, lectura del instrumento, lectura cruda
ADC, lectura procesada, frecuencia, temperatura, burden y configuración de
ganancia. Repetir cada punto para estimar repetibilidad.

Si se confirma `SCT-013-060`, no aplicar 75 A ni 100 A como puntos de
calibración sin una especificación del fabricante que autorice el sobre-rango.

### 4.4 Ajuste de ganancia y offset

Para cada canal usar un modelo con unidades explícitas. Para corriente:

```text
I_medida = gain * I_ADC + offset
```

En el firmware, la forma preferida es:

```text
I_A_rms = gain_A_per_adc_rms * adc_rms_counts + offset_A
```

Para tensión, usar el mismo criterio:

```text
V_V_rms = gain_V_per_adc_rms * adc_rms_counts + offset_V
```

El ajuste debe hacerse sobre los datos de la cadena completa y conservar:

- unidades y definición de cada variable;
- coeficientes obtenidos;
- residuales por punto;
- criterio de exclusión;
- incertidumbre de la referencia;
- condiciones del ensayo.

No usar solo los extremos para declarar linealidad. Si el residual no es
compatible con el modelo lineal, detener la integración y decidir si se
requiere un modelo por tramos o una revisión del AFE.

### 4.5 Compensación de fase

Aplicar tensión y corriente simultáneas con una carga conocida, a una o más
frecuencias documentadas. Estimar el desfase entre canales mediante una
referencia temporal común, especificando algoritmo, signo, resolución y
repeticiones. Guardar `phase_offset_us` solo cuando el signo, la unidad y la
repetibilidad estén definidos. Si el desfase depende de frecuencia, carga o
rango, un único valor global no es suficiente sin declarar su dominio de
validez.

Mientras no exista este ensayo, mantener el indicador de fase no calibrada y
no usar el registro para afirmar exactitud de potencia o factor de potencia.

## 5. Límites provisionales de aceptación

Los límites metrológicos deben acordarse después de confirmar sensor, AFE,
referencia y objetivo académico. Como protección de configuración, el
software debería rechazar:

- `current_range_id` desconocido;
- ganancia u offset no finitos;
- coeficientes fuera de límites derivados del esquema y del rango confirmado;
- `phase_offset_us` fuera de un límite documentado;
- `reference_voltage` fuera del intervalo de operación del ADC;
- registro sin CRC o con versión no soportada;
- registro que no tenga el flag de validación cuando se pretenda usarlo como
  calibración activa.

Estas son reglas propuestas, no todas están implementadas actualmente:
`calibration_record_check_limits()` valida finitud, rangos numéricos de
ganancia/offset y fase, pero todavía no valida `current_range_id`, flags ni
`reference_voltage`; `calibration_save/load()` siguen siendo stubs.

Antes de ejecutar la calibración deben aprobarse criterios cuantitativos para
error por punto, repetibilidad, residual máximo, margen ADC, deriva térmica y
condición de rechazo. Sin esos criterios el ensayo produce datos, pero no una
decisión de aceptación.

Estos límites de plausibilidad no sustituyen la incertidumbre de calibración ni
prueban que el instrumento mida correctamente.

## 6. Decisiones pendientes

1. Registrar fabricante y evidencia de etiqueta/hoja de datos de la pinza
   física identificada como `SCT-013-100`, **100 A / 1 V**. Mantener
   `SCT-013-060` como selección documental anterior de P0.
2. Confirmar el rango seguro de tensión, la cadena del divisor/AFE y la
   variante real de U10.
3. Identificar burden, adaptación y ganancia efectiva de U11.
4. Confirmar el rango máximo seguro de ensayo y la protección externa.
5. Definir el instrumento patrón y su incertidumbre para ambos canales.
6. Definir una tabla numérica estable para `current_range_id`, separando
   sensor, rango nominal y perfil de calibración.
7. Definir si habrá un único rango de 100 A o varios perfiles.
8. Reservar el espacio Flash y conectar `calibration_save/load()` al registro
   validado.
9. Completar el presupuesto GUM para tensión, corriente, potencia y factor de
   potencia.

## 7. Estado de implementación

| Parte | Estado |
|---|---|
| Serialización versionada y CRC-32 | Implementada en `calibration_record.c` |
| Persistencia Flash | Pendiente |
| Integración con `calibration_save/load()` | Pendiente; actualmente son stubs |
| Tabla y validación de `current_range_id` | Pendiente |
| Coeficientes de tensión y corriente | Pendientes de medición |
| Compensación de fase | Pendiente de ensayo |
| Artefacto externo de evidencia | Pendiente |
| Presupuesto GUM | Pendiente |

Esta propuesta permite avanzar con el diseño del almacenamiento y del
procedimiento sin convertir una relación nominal del sensor en una afirmación
de calibración del instrumento.
