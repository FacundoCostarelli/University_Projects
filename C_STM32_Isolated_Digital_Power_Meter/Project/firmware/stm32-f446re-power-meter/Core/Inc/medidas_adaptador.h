/*! @file medidas_adaptador.h
 *  @brief Conversión de los resultados de la medición al modelo de pantalla.
 *
 *  Traduce las magnitudes en punto flotante y unidades SI que publica
 *  `display_adapter_publish()` a la estructura `medidas_t` en punto fijo que
 *  consume la capa de pantallas, y deriva de las banderas de la telemetría la
 *  validez de cada campo.
 *
 *  El módulo no incluye el HAL ni `telemetry.h`: recibe una vista plana con
 *  los campos que necesita (`MeasurementView`), de modo que toda la lógica de
 *  unidades, escalas, redondeo y validez se pueda probar en host. El archivo
 *  `display_tft.c` es el único que conoce `TelemetryPowerMeasurement` y se
 *  encarga de llenar esa vista.
 *
 *  Criterios de validez, en orden:
 *
 *  1. Una invalidez que no se puede atribuir a ninguna magnitud concreta
 *     invalida TODOS los valores. Son dos situaciones: un bit de `flags` que
 *     este módulo no conoce, y `MEAS_FLAG_INVALID` sin ninguna de las ocho
 *     causas conocidas. La primera es la que cubre de verdad una causa nueva,
 *     como el selector físico de rango mientras no haya una posición estable:
 *     la segunda nunca se cumple mientras falte la calibración, porque
 *     `MEAS_FLAG_CALIBRATION_IDENTITY` está siempre activa.
 *
 *     Toda causa nueva tiene que traer su propio bit además de
 *     `MEAS_FLAG_INVALID`: dos causas que comparten bandera son
 *     indistinguibles desde acá.
 *
 *     Desde el 20/10/2026 la regla 1 tiene además una contraparte en
 *     compilación: un bit definido en `telemetry.h` y no registrado en
 *     `MEDIDAS_FLAGS_REGISTRADAS` no compila (ver `display_tft.c`). La regla
 *     sigue en pie para lo que la compilación no puede ver: un valor de
 *     `flags` que llegue con un bit que nadie definió.
 *  2. La falta de calibración (`MEAS_FLAG_CALIBRATION_IDENTITY`, que
 *     significa «calibración no validada para el rango activo», y
 *     `MEAS_FLAG_PHASE_UNCALIBRATED`) NO invalida los números: se informa en
 *     la barra de estado con `CAL:PEND`. Si invalidara, la pantalla estaría
 *     siempre en guiones, porque hoy ambas banderas están activas de forma
 *     permanente.
 *  3. El resto de las banderas invalida sólo las magnitudes que afecta. En
 *     particular, `MEDIDAS_FLAG_CLOCK_HSI_FALLBACK` invalida sólo la
 *     frecuencia: con el HSI de respaldo su error (±1 % a 25 °C y hasta
 *     ±4 % en temperatura, de 0,5 a 2 Hz a 50 Hz) supera las centésimas que
 *     muestra la pantalla.
 *  4. Un valor no finito (NaN o infinito) invalida su campo.
 *  5. Si dejan de llegar resultados, todos los campos pasan a guiones y la
 *     barra de estado muestra `ADQ:----`.
 *
 *  Las alarmas siguen una regla distinta de la de las magnitudes. Una
 *  magnitud vale para la ventana que la produjo y nada más; una alarma, en
 *  cambio, afirma que algo ocurrió, y el operador tiene que poder verlo
 *  aunque haya ocurrido en una sola ventana. Por eso cada alarma se retiene
 *  encendida `MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS` desde la última ventana
 *  en que se activó, y las ventanas que lleguen entre dos refrescos de la
 *  pantalla se acumulan: la que activa la alarma reinicia la cuenta. La
 *  magnitud afectada, en cambio, vuelve a mostrarse en cuanto la ventana
 *  siguiente es sana. Lo que la alarma retenida afirma es «hubo recorte, o
 *  pérdida de muestras, en los últimos dos segundos», que es exactamente lo
 *  que hace falta saber para no confiar en una lectura recién recuperada.
 *
 *  ## `SAT` y el sobre-rango son dos cosas distintas
 *
 *  `SAT` se refiere a la **saturación del front-end analógico anterior al
 *  ADC**: un amplificador saturado puede entregar una señal perfectamente
 *  contenida en 0–3,3 V, de modo que ni el detector de recorte del ADC ni el
 *  RMS la delatan. Para eso no hay ningún detector en el firmware, así que
 *  `alarma_sat` vale siempre `MED_ALARMA_SIN_DETECTOR` y la pantalla muestra
 *  guiones: una alarma apagada afirmaría que no hay saturación, y eso no se
 *  puede afirmar. Ver el punto 4 de
 *  docs/status/2026-10-18-pendientes-enzo-integracion-tft.md.
 *
 *  Comparar el RMS contra el fondo de escala del rango activo **no es** ese
 *  detector: es otra afirmación, «el rango elegido se queda chico», que no
 *  dice nada sobre el estado del front-end y que además se cumple en casos
 *  en que nada está saturado. Esa afirmación vive en `alarma_sobre_rango` y
 *  se dibuja sobre el indicador de rango del pie, que es el lugar donde el
 *  operador lee qué rango está usando.
 *
 *  Desde el 20/10/2026 este módulo **no calcula** el sobre-rango: lo lee de
 *  `MEDIDAS_FLAG_VOLTAGE_OVER_RANGE`, que el firmware evalúa con el RMS de
 *  alterna contra 0,95 · V_FS/raíz(2) del rango activo, y sólo con posición
 *  válida (`range_selector_is_over_range()`). El umbral vive así en un único
 *  lugar, y la pantalla y el visor de la PC no pueden discrepar sobre él.
 *  Lo que sigue siendo de este módulo es la retención y su descarte.
 *
 *  Por eso mismo su retención tiene un límite que las otras no tienen: el
 *  aviso vale para el rango con el que se midió, y un cambio de rango lo
 *  descarta. Si no, al pasar de «10V» en rojo a «100V» el indicador del
 *  rango nuevo quedaría en rojo dos segundos por un sobre-rango que no es
 *  suyo, y eso empuja a subir de rango de más.
 *
 *  ## Página 3 (issue #31)
 *
 *  - Los armónicos 2 a 15 de la corriente valen lo mismo que el THD de la
 *    corriente, que sale de la misma FFT, y se leen juntos: uno no finito
 *    invalida la fila.
 *  - cos phi1 vale lo mismo que Q1: sin fundamental o con un canal recortado
 *    va a guiones. Su rótulo ind/cap es `fp_tipo`, el del FP.
 *  - El factor de cresta de cada canal va a guiones con el recorte de ese
 *    canal, que achata el pico, y cuando el procesador lo deja en 0 porque
 *    el canal no tiene señal.
 */
#ifndef POWERMETER_CORE_INC_MEDIDAS_ADAPTADOR_H_
#define POWERMETER_CORE_INC_MEDIDAS_ADAPTADOR_H_

#include "medidas.h"

#include <stdbool.h>
#include <stdint.h>

/*! @brief Copia local de las banderas de `telemetry.h`.
 *
 *  Se duplican para que este módulo no tenga que incluir `telemetry.h`, que
 *  arrastra el HAL y haría imposible la prueba en host. `display_tft.c`
 *  incluye los dos encabezados y verifica con `_Static_assert` que cada valor
 *  coincida, de modo que la duplicación no pueda desincronizarse en silencio.
 */
#define MEDIDAS_FLAG_VOLTAGE_CLIPPED      (1UL << 0)
#define MEDIDAS_FLAG_CURRENT_CLIPPED      (1UL << 1)
#define MEDIDAS_FLAG_ADC_DISCONTINUITY    (1UL << 2)
#define MEDIDAS_FLAG_CALIBRATION_IDENTITY (1UL << 3)
#define MEDIDAS_FLAG_PHASE_UNCALIBRATED   (1UL << 4)
#define MEDIDAS_FLAG_VOLTAGE_THD_INVALID  (1UL << 5)
#define MEDIDAS_FLAG_CURRENT_THD_INVALID  (1UL << 6)
#define MEDIDAS_FLAG_FUNDAMENTAL_INVALID  (1UL << 7)
#define MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT  8U
#define MEDIDAS_FLAG_VOLTAGE_RANGE_MASK   (0x7UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT)
#define MEDIDAS_FLAG_RANGE_UNSTABLE       (1UL << 11)
#define MEDIDAS_FLAG_VOLTAGE_OVER_RANGE   (1UL << 12)
#define MEDIDAS_FLAG_CLOCK_HSI_FALLBACK   (1UL << 13)
#define MEDIDAS_FLAG_INVALID              (1UL << 31)

/*! @brief Causas de invalidez que este módulo sabe atribuir a una magnitud.
 *
 *  Una causa nueva entra acá además de en MEDIDAS_FLAGS_REGISTRADAS. */
#define MEDIDAS_FLAGS_CAUSAS                                              \
  (MEDIDAS_FLAG_VOLTAGE_CLIPPED | MEDIDAS_FLAG_CURRENT_CLIPPED |          \
   MEDIDAS_FLAG_ADC_DISCONTINUITY | MEDIDAS_FLAG_CALIBRATION_IDENTITY |   \
   MEDIDAS_FLAG_PHASE_UNCALIBRATED | MEDIDAS_FLAG_VOLTAGE_THD_INVALID |   \
   MEDIDAS_FLAG_CURRENT_THD_INVALID | MEDIDAS_FLAG_FUNDAMENTAL_INVALID |  \
   MEDIDAS_FLAG_RANGE_UNSTABLE | MEDIDAS_FLAG_CLOCK_HSI_FALLBACK)

/*! @brief Registro de bits: todos los de `flags` que este módulo interpreta.
 *
 *  El rango y el sobre-rango no son causas de invalidez: el primero es un
 *  dato y el segundo un aviso sobre el rango elegido. Un bit fuera de esta
 *  lista invalida TODAS las magnitudes (regla 1 de arriba), y
 *  `display_tft.c` exige con _Static_assert que la lista sea igual a
 *  MEAS_FLAG_DEFINED_MASK de `telemetry.h`: un bit definido allá y no
 *  registrado acá no compila. */
#define MEDIDAS_FLAGS_REGISTRADAS                                         \
  (MEDIDAS_FLAGS_CAUSAS | MEDIDAS_FLAG_INVALID |                          \
   MEDIDAS_FLAG_VOLTAGE_RANGE_MASK | MEDIDAS_FLAG_VOLTAGE_OVER_RANGE)

/*! @brief Umbral de antigüedad, en milisegundos, para declarar que no llegan
 *         resultados. La medición cierra una ventana cada 200 ms, de modo que
 *         este umbral tolera cinco ventanas perdidas antes de avisar. */
#define MEDIDAS_ADAPTADOR_TIMEOUT_MS   1000U

/*! @brief Tiempo mínimo, en milisegundos, que una alarma permanece encendida
 *         desde la última ventana en que se activó.
 *
 *  La medición cierra una ventana cada 200 ms y la pantalla se refresca cada
 *  250 ms, así que una alarma que durase una sola ventana podría caer entre
 *  dos refrescos y no verse nunca. Dos segundos son diez ventanas y ocho
 *  refrescos: alcanza para que el operador la vea incluso si se activa
 *  durante un cambio de página, y es lo bastante corto para que el indicador
 *  siga describiendo el presente y no una anomalía vieja. */
#define MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS   2000U

/*! @brief Límites en los que la estimación de frecuencia es confiable, en
 *         centésimas de hertz. Coinciden con SIGNAL_FUNDAMENTAL_MIN_HZ y
 *         SIGNAL_FUNDAMENTAL_MAX_HZ del procesador de señal. */
#define MEDIDAS_ADAPTADOR_FREQ_MIN_X100   3000L
#define MEDIDAS_ADAPTADOR_FREQ_MAX_X100  10000L

/*! @brief Vista plana de un resultado de medición, en unidades SI.
 *
 *  Réplica de los campos de `TelemetryPowerMeasurement` que necesita la
 *  pantalla. Existe para que este módulo no dependa del HAL.
 *
 *  La pantalla muestra V e I con el RMS de **alterna**, no con el total
 *  (decisión de Enzo del 20/10/2026). Es el mismo RMS con el que la medición
 *  calcula P, S y FP, así que en la pantalla V · I = S y P / S = FP cierran
 *  entre sí. Con el total no cerrarían: la continua del acondicionamiento
 *  entraría en V e I pero no en las potencias. Por eso la vista ni siquiera
 *  transporta los RMS totales.
 */
typedef struct
{
  float voltage_ac_rms_v;               /*!< RMS de alterna, sin la continua. */
  float current_ac_rms_a;               /*!< RMS de alterna, sin la continua. */
  float frequency_hz;
  float active_power_w;
  float apparent_power_va;
  float power_factor;
  float voltage_thd;                    /*!< Fracción, no porcentaje. */
  float current_thd;                    /*!< Fracción, no porcentaje. */
  float fundamental_reactive_power_var; /*!< Q1, positiva si es inductiva. */
  float distortion_power_var;           /*!< D. */
  uint32_t flags;                       /*!< Banderas MEAS_FLAG_* . */
  /* Página 3 (issue #31). No viajan en la telemetría: display_tft.c los
   * toma de la calidad de la ventana que publica main.c. */
  float fundamental_power_factor;       /*!< cos phi1, de desplazamiento. */
  float voltage_crest_factor;           /*!< Pico sobre RMS; 0 sin señal. */
  float current_crest_factor;           /*!< Pico sobre RMS; 0 sin señal. */
  float current_harmonic_ratio[MEDIDAS_ARMONICOS]; /*!< Fracción de I1. */
} MeasurementView;

/*! @brief Reinicia el estado interno: sin datos recibidos todavía. */
void medidas_adaptador_reset(void);

/*! @brief Registra un resultado nuevo y lo convierte a punto fijo.
 *  @param view Resultado de la medición en unidades SI.
 *  @param now_ms Marca de tiempo del momento de la publicación.
 */
void medidas_adaptador_publish(const MeasurementView *view, uint32_t now_ms);

/*! @brief Entrega el estado a mostrar, evaluando la antigüedad del dato.
 *  @param now_ms Instante actual, para medir la antigüedad.
 *  @param measurements Estructura de salida que consume la capa de pantallas.
 */
void medidas_adaptador_state(uint32_t now_ms, medidas_t *measurements);

#endif /* POWERMETER_CORE_INC_MEDIDAS_ADAPTADOR_H_ */
