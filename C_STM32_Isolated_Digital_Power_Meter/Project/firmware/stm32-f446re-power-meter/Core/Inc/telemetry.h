#ifndef TELEMETRY_H_
#define TELEMETRY_H_

#include "stm32f4xx_hal.h"

#include <stdbool.h>
#include <stdint.h>

#define TELEMETRY_MAX_CHANNELS             2U
#define TELEMETRY_MAX_SAMPLES_PER_CHANNEL  128U

typedef struct
{
  float rms_volts;
  float ac_rms_volts;
  float dc_volts;
  float frequency_hz;
} TelemetryMeasurement;

#define MEAS_FLAG_VOLTAGE_CLIPPED       (1UL << 0)
#define MEAS_FLAG_CURRENT_CLIPPED       (1UL << 1)
#define MEAS_FLAG_ADC_DISCONTINUITY     (1UL << 2)
/* Bit 3: calibración no validada para el rango activo. El nombre es
 * histórico: desde que existe el selector físico, el canal de tensión ya no
 * está en identidad sino en la ganancia NOMINAL del rango (V_FS / 1,65 V),
 * calculada del divisor de diseño y no verificada contra el Fluke 435-II, y
 * el de corriente sí sigue en identidad. Lo que el bit afirma es que no hay
 * una calibración trazable para el rango con que se midió. Se conserva el
 * nombre y el valor (decisión del 20/10/2026). Lo decide
 * calibration_table_flags() por rango: se apaga sólo si el registro de
 * calibración valida la escala de tensión aplicada y el sensor de corriente
 * instalado. */
#define MEAS_FLAG_CALIBRATION_IDENTITY  (1UL << 3)
/* Q_sign_valid (§4 de definiciones_potencias_IEEE1459.md) equivale a la
 * negación de MEAS_FLAG_PHASE_UNCALIBRATED: con el bit activo, el signo de
 * Q1 es provisorio y |Q1|, N y D siguen siendo utilizables. Se apaga sólo en
 * los rangos con la fase validada en el registro (100 V y 220 V) y con el
 * retardo entre canales cargado en el procesador. */
#define MEAS_FLAG_PHASE_UNCALIBRATED    (1UL << 4)
#define MEAS_FLAG_VOLTAGE_THD_INVALID   (1UL << 5)
#define MEAS_FLAG_CURRENT_THD_INVALID   (1UL << 6)
/* Fundamental no determinable (f1 fuera de 30-100 Hz, V1 < 1 mV o
 * I1 < 1 mA): Q1 y D se transmiten como 0.0. */
#define MEAS_FLAG_FUNDAMENTAL_INVALID   (1UL << 7)

/* Bits 8..10: identificador del rango de tensión, 0..5 (VoltageRangeId).
 *
 * Es el rango cuya calibración se aplicó a las magnitudes de esta medición,
 * no la posición que lee la llave en este instante. Con posición válida las
 * dos coinciden. Con la llave abierta o entre dos contactos el identificador
 * sigue siendo el del último rango aceptado (10 V desde el arranque), porque
 * la calibración no cambia hasta que se acepta otra posición; si corresponde
 * a una posición leída lo dice MEAS_FLAG_RANGE_UNSTABLE, que en ese caso
 * está activo. Decisión del 20/10/2026: no se reserva un valor para «sin
 * posición». */
#define MEAS_FLAG_VOLTAGE_RANGE_SHIFT   8U
#define MEAS_FLAG_VOLTAGE_RANGE_MASK    (0x7UL << MEAS_FLAG_VOLTAGE_RANGE_SHIFT)
#define MEAS_FLAG_ENCODE_VOLTAGE_RANGE(id) \
  ((((uint32_t)(id)) << MEAS_FLAG_VOLTAGE_RANGE_SHIFT) & MEAS_FLAG_VOLTAGE_RANGE_MASK)

/* Bit 11: Selector de rango en transición o estado no válido/inestable. */
#define MEAS_FLAG_RANGE_UNSTABLE        (1UL << 11)

/* Bit 12: el RMS de alterna de la tensión alcanzó 0,95 · V_FS/raíz(2) del
 * rango activo, con la calibración aplicada
 * (range_selector_is_over_range_calibrated()). Sólo se evalúa con posición
 * válida. Es un aviso de que el rango elegido se queda chico, no una causa de
 * invalidez: no activa MEAS_FLAG_INVALID, y si la señal llega a recortar lo
 * informa MEAS_FLAG_VOLTAGE_CLIPPED. Tampoco es saturación del front-end. El
 * umbral supone una senoidal: una cuadrada avisa con el pico al 67 % del
 * recorte, y con un factor de cresta mayor que 1,49 la señal recorta antes
 * de avisar. */
#define MEAS_FLAG_VOLTAGE_OVER_RANGE    (1UL << 12)

/* Bit 13: el reloj no arrancó con HSE y SystemClock_Config() cayó al HSI de
 * respaldo. La frecuencia de muestreo hereda entonces el error del HSI
 * (ACC_HSI de la hoja de datos, tabla 41: ±1 % a 25 °C sin soldar, ±4 % de
 * −10 a 85 °C; +0,41 % medido en placa el 19/10/2026), y con ella la
 * frecuencia de línea: a 50 Hz son de 0,5 a 2 Hz, cuando la pantalla muestra
 * centésimas. Se acompaña con MEAS_FLAG_INVALID y es permanente hasta el
 * próximo reinicio. */
#define MEAS_FLAG_CLOCK_HSI_FALLBACK    (1UL << 13)

#define MEAS_FLAG_INVALID               (1UL << 31)

/* Registro de bits: todos los que este archivo define, sin excepción.
 *
 * Todo bit nuevo de `flags` se suma acá en el mismo cambio que lo define.
 * `display_tft.c` verifica con _Static_assert que esta máscara sea igual a
 * MEDIDAS_FLAGS_REGISTRADAS, la lista de bits que el adaptador de la
 * pantalla sabe interpretar: definir un bit acá sin registrarlo allá rompe la
 * compilación, en lugar de dejar la pantalla en guiones en el banco. Y
 * tests/test_telemetry_flags.py verifica que ningún MEAS_FLAG_* de este
 * archivo haya quedado afuera de esta máscara, y que el visor y el smoke
 * test conozcan cada uno. */
#define MEAS_FLAG_DEFINED_MASK                                           \
  (MEAS_FLAG_VOLTAGE_CLIPPED | MEAS_FLAG_CURRENT_CLIPPED |               \
   MEAS_FLAG_ADC_DISCONTINUITY | MEAS_FLAG_CALIBRATION_IDENTITY |        \
   MEAS_FLAG_PHASE_UNCALIBRATED | MEAS_FLAG_VOLTAGE_THD_INVALID |        \
   MEAS_FLAG_CURRENT_THD_INVALID | MEAS_FLAG_FUNDAMENTAL_INVALID |       \
   MEAS_FLAG_VOLTAGE_RANGE_MASK | MEAS_FLAG_RANGE_UNSTABLE |             \
   MEAS_FLAG_VOLTAGE_OVER_RANGE | MEAS_FLAG_CLOCK_HSI_FALLBACK |         \
   MEAS_FLAG_INVALID)

typedef struct
{
  float voltage_rms_v;
  float current_rms_a;
  float voltage_ac_rms_v;
  float current_ac_rms_a;
  float voltage_dc_v;
  float current_dc_a;
  float frequency_hz;
  float active_power_w;
  float apparent_power_va;
  float power_factor;
  float voltage_thd;
  float current_thd;
  uint32_t flags;
  float fundamental_reactive_power_var;
  float nonactive_power_var;
  float distortion_power_var;
} TelemetryPowerMeasurement;

/* Estado del firmware para el MSG_STATUS (0x03, versión 1, issue #12).
 * Contadores desde el arranque y tiempo de process_adc_block en ciclos,
 * con los bloques que cierran ventana aparte. */
typedef struct
{
  uint32_t uptime_ms;
  uint32_t core_clock_hz;
  uint32_t blocks_acquired;
  uint32_t queue_overruns;
  uint32_t adc_restarts;
  uint32_t time_gaps;
  uint32_t telemetry_dropped_frames;
  uint32_t block_cycles_last;
  uint32_t block_cycles_min;
  uint32_t block_cycles_max;
  uint32_t window_cycles_last;
  uint32_t window_cycles_min;
  uint32_t window_cycles_max;
} TelemetryStatus;

extern volatile uint32_t telemetry_dropped_frame_count;

bool telemetry_init(UART_HandleTypeDef *uart);
bool telemetry_queue_samples(const uint16_t *samples,
                             uint8_t channel_count,
                             uint16_t samples_per_channel,
                             uint32_t sample_rate_hz,
                             uint8_t adc_bits,
                             uint32_t timestamp_us);
bool telemetry_queue_measurement(const TelemetryMeasurement *measurement,
                                 uint32_t timestamp_us);
bool telemetry_queue_power_measurement(
    const TelemetryPowerMeasurement *measurement,
    uint32_t timestamp_us);
/* Encola un MSG_STATUS sólo si la UART está libre (los dos buffers sin
 * uso). Si no lo está, devuelve false sin consumir secuencia ni contar un
 * descarte: el estado nunca le quita lugar a las muestras, y quien llama lo
 * reintenta más tarde. */
bool telemetry_queue_status(const TelemetryStatus *status,
                            uint32_t timestamp_us);
void telemetry_poll(void);
void telemetry_uart_tx_complete(UART_HandleTypeDef *uart);

#endif /* TELEMETRY_H_ */
