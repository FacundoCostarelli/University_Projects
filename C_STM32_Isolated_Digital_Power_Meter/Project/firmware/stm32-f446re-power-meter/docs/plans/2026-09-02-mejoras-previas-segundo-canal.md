# Mejoras previas a incorporar el segundo canal V/I

Fecha: 2 de septiembre de 2026.

Antes de agregar el segundo canal conviene fortalecer la infraestructura que ambos canales van a compartir. El objetivo de esta etapa es llegar a un firmware reproducible, estable y verificable, evitando que la incorporación de corriente coincida con cambios estructurales difíciles de aislar.

## 1. Build reproducible y CubeMX coherente

- Eliminar la ruta absoluta de Windows del linker.
- Resolver el uso de `-fcyclomatic-complexity`, no soportado por el toolchain disponible.
- Incorporar TIM2, DMA y el sample time real del ADC al `.ioc`.
- Verificar builds limpios en Debug y Release.
- Comprobar que una regeneración desde CubeMX no elimina la adquisición existente.

### Criterio de aceptación

Clonar o regenerar el proyecto y obtener el ELF sin ajustes manuales, errores ni warnings.

## 2. Corregir la propiedad de los buffers DMA

Es la mejora más importante del firmware actual. El procesamiento no debería trabajar directamente sobre una mitad que el DMA puede reutilizar.

Alternativas posibles:

- Copiar cada mitad completada a un buffer estable.
- Implementar estados explícitos como `DMA_OWNED`, `READY` y `PROCESSING`.
- Usar una cola de bloques con número de secuencia.
- Detectar y contabilizar overruns reales, incluidos los que ocurran durante el procesamiento.

### Criterio de aceptación

Introducir demoras artificiales y comprobar que se detectan los descartes, sin procesar ni transmitir bloques parcialmente sobrescritos.

## 3. Separar adquisición, medición y protocolo

Actualmente `queue_adc_block()` combina procesamiento de señal, actualización de resultados, construcción de tramas y administración de buffers UART.

La separación deseada es:

```text
ADC/DMA → bloque estable → procesador → resultados → protocolo → UART
```

Esta división facilitará incorporar V/I sin duplicar lógica y permitirá probar cada etapa de forma independiente.

### Criterio de aceptación

- La adquisición no conoce el formato de las tramas.
- El procesador recibe bloques estables y produce resultados tipados.
- El módulo de protocolo serializa muestras o resultados sin realizar cálculos DSP.
- La UART solo administra la transmisión y sus estados.

## 4. Preparar estructuras independientes del número de canales

Aunque todavía se adquiera un único canal:

- Definir identificadores como `VOLTAGE_CHANNEL` y `CURRENT_CHANNEL`.
- Evitar constantes rígidas dispersas como `ADC_CHANNEL_COUNT = 1`.
- Representar cada bloque mediante `channel_count`, `samples_per_channel` y formato intercalado.
- Validar tamaños antes de acceder a las muestras.
- Definir desde ahora el futuro orden de transmisión:

```text
V[t0], I[t0], V[t1], I[t1], ...
```

No se debe simular que ya existen dos canales; solamente dejar interfaces que admitan el cambio de manera explícita.

### Criterio de aceptación

Los tests actuales de un canal siguen funcionando y las APIs pueden describir correctamente un bloque futuro de dos canales sin reinterpretaciones ambiguas.

## 5. Mejorar los tests del procesamiento existente

Agregar señales sintéticas para:

- DC puro.
- Seno con diferentes amplitudes y offsets.
- Frecuencias de 1, 5, 10, 50, 60 y 100 Hz.
- Ventanas que no contengan un número entero de ciclos.
- Señales rectificadas, cuadradas y con armónicos.
- Ruido alrededor de los cruces por cero.
- ADC en 0, 4095 y cerca de saturación.
- Entradas `NaN`, infinitas y configuraciones inválidas.

Los valores esperados deberían calcularse con una referencia independiente en `double`.

### Criterio de aceptación

- Cada caso tiene tolerancia explícita.
- Los resultados se comparan contra una referencia independiente.
- Los casos inválidos producen un resultado o estado documentado.
- La suite se ejecuta de forma reproducible con warnings tratados como errores.

## 6. Robustecer la estimación de frecuencia

El estimador actual puede mejorarse sin necesitar el segundo canal:

- Agregar una amplitud mínima válida.
- Incorporar histéresis para evitar cruces provocados por ruido.
- Rechazar períodos físicamente incompatibles con el rango de 0 a 100 Hz.
- Informar resultado inválido o calidad insuficiente, en lugar de confundirlo siempre con 0 Hz.
- Usar una ventana adaptativa para frecuencias bajas.

No se prioriza todavía un estimador espectral complejo; puede resolverse posteriormente junto con la FFT.

### Criterio de aceptación

- No se generan frecuencias espurias ante señal constante o ruido de pequeña amplitud.
- Se diferencian 0 Hz válido y frecuencia no determinable.
- Los casos de 1 a 100 Hz cumplen las tolerancias y latencias definidas.

## 7. Incorporar clipping y calidad de adquisición

Por cada bloque se debería registrar:

- Cantidad de muestras cerca de 0.
- Cantidad de muestras cerca de 4095.
- Overruns DMA.
- Frames UART descartados.
- Secuencia del bloque.
- Configuración efectiva de muestreo.
- Flags de medición válida.

La información puede exponerse primero mediante el debugger y posteriormente a través de `MSG_STATUS`.

### Criterio de aceptación

- Una señal saturada no se reporta como medición válida silenciosamente.
- Los contadores permiten distinguir pérdida de adquisición y pérdida de transmisión.
- El software de PC puede reconocer discontinuidades mediante secuencia y estado.

## 8. Preparar correctamente la calibración

Se puede definir y probar ahora el modelo, sin implementar todavía la persistencia Flash:

$$
V_{\text{real}} = G_V\left(V_{\text{ADC}} - O_V\right)
$$

$$
I_{\text{real}} = G_I\left(V_{\text{ADC,I}} - O_I\right)
$$

Se debe precisar:

- Unidades de cada coeficiente.
- Límites válidos.
- Valores por defecto.
- Orden de aplicación de offset y ganancia.
- Rechazo de `NaN`, infinito y ganancia cero.
- Versión futura de la estructura.

Por ahora los coeficientes pueden ser constantes de desarrollo controladas. La persistencia Flash debería esperar a que el hardware final esté definido y caracterizado.

### Criterio de aceptación

- La semántica y las unidades del modelo están documentadas.
- Los coeficientes inválidos se rechazan.
- Existen tests de offset, ganancia, signo y saturación.
- El diseño admite agregar posteriormente la corrección de fase entre canales.

## 9. Medir el tiempo de ejecución

Instrumentar mediante DWT o un GPIO:

- Callback DMA.
- Procesamiento de un bloque.
- Cierre de la ventana RMS.
- Cálculo de CRC y COBS.
- Ocupación total del bucle principal.

Las mediciones deben repetirse en Debug y Release. Esto proporcionará una línea base para estimar el impacto del segundo canal y de la futura FFT.

### Criterio de aceptación

- Se conoce el peor tiempo medido de cada etapa.
- Se compara explícitamente contra los 12,8 ms entre bloques.
- Se define un margen mínimo antes de agregar nueva carga.
- No se observan overruns durante un ensayo sostenido.

## 10. Probar sistemáticamente el protocolo PC

El recorrido extremo a extremo ya existe. Conviene automatizar:

- Vectores conocidos de CRC.
- Codificación y decodificación COBS.
- Pérdida e inserción de bytes.
- Frames truncados.
- Secuencias discontinuas.
- Rollover de secuencia y timestamp.
- Longitudes y tipos de mensaje desconocidos.

No se prioriza todavía agregar ACK/NACK ni un sistema completo de comandos.

### Criterio de aceptación

- El receptor descarta tramas inválidas sin perder sincronización permanente.
- Las discontinuidades se detectan mediante secuencia.
- El rollover no se interpreta como reinicio o pérdida masiva.
- Firmware y cliente comparten vectores de prueba del protocolo.

## Entrega recomendada antes del segundo canal

La entrega previa debería incluir:

- Firmware reproducible.
- Un canal estable.
- Buffers sin corrupción silenciosa.
- Diagnóstico de adquisición.
- Tests sintéticos amplios.
- Protocolo PC probado automáticamente.
- Tiempos de ejecución medidos.

Con esta base, agregar el canal de corriente será una ampliación controlada y no una reestructuración simultánea.

## Orden resumido de ejecución

1. Build y CubeMX.
2. Ownership de buffers DMA.
3. Separación de responsabilidades.
4. Estructuras preparadas para V/I.
5. Tests sintéticos.
6. Frecuencia robusta.
7. Clipping y diagnóstico.
8. Modelo de calibración.
9. Perfil temporal.
10. Tests automatizados del protocolo PC.
