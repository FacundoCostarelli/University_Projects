/*! @file range_selector.h
 *  @brief ESP: Interfaz del módulo de selección física de rango de tensión.
 * ENG: Interface of the module that reads the physical voltage range selector. */

#ifndef POWERMETER_CORE_INC_RANGE_SELECTOR_H_
#define POWERMETER_CORE_INC_RANGE_SELECTOR_H_

#include "signal_tools.h"

#include <stdbool.h>
#include <stdint.h>

#define RANGE_SELECTOR_DEBOUNCE_MS      30U
#define RANGE_SELECTOR_OPEN_FALLBACK_MS 100U
#define RANGE_SELECTOR_PIN_MASK_ALL     0x1FU

#define RANGE_VREF_HALF_VOLTS           1.65f
/*! ESP: Referencia del ADC que supone la calibración nominal, en V.
 * ENG: ADC reference assumed by the nominal calibration, in V. */
#define RANGE_ADC_REFERENCE_VOLTS       (2.0f * RANGE_VREF_HALF_VOLTS)
#define RANGE_0V1_FULL_SCALE_VOLTS      0.10f
#define RANGE_1V_FULL_SCALE_VOLTS       1.00f
#define RANGE_10V_FULL_SCALE_VOLTS      10.0f
#define RANGE_100V_FULL_SCALE_VOLTS     100.0f
#define RANGE_220VRMS_FULL_SCALE_VOLTS  400.0f

/*! @brief ESP: Fracción del fondo de escala eficaz a partir de la cual el RMS de
 *         alterna de la tensión se declara en sobre-rango.
 *
 *  Los fondos de escala de arriba son de pico, así que el umbral queda en
 *  RANGE_OVER_RANGE_FRACTION · V_FS/raíz(2). Con 0,95 el aviso llega antes de
 *  que la señal toque el techo del acondicionamiento, que es cuando todavía
 *  sirve de algo. Es el único lugar donde vive el umbral: la pantalla y el
 *  visor leen el resultado en MEAS_FLAG_VOLTAGE_OVER_RANGE.
 * ENG: Fraction of the RMS full scale from which the AC RMS of the voltage is declared over-range.
 * The full scales above are peak values, so the threshold is RANGE_OVER_RANGE_FRACTION ·
 * V_FS/sqrt(2). With 0.95 the warning arrives before the signal reaches the limit of the
 * conditioning. This is the only place with the threshold: the display and the viewer read
 * MEAS_FLAG_VOLTAGE_OVER_RANGE. */
#define RANGE_OVER_RANGE_FRACTION       0.95f

/*! @brief ESP: Raíz de dos, para pasar un fondo de escala de pico a eficaz.
 * ENG: Square root of two, to convert a peak full scale to RMS. */
#define RANGE_SQRT_TWO                  1.41421356f

typedef enum
{
  VOLTAGE_RANGE_ADC_DIRECT = 0,
  VOLTAGE_RANGE_0V1 = 1,
  VOLTAGE_RANGE_1V = 2,
  VOLTAGE_RANGE_10V = 3,
  VOLTAGE_RANGE_100V = 4,
  VOLTAGE_RANGE_220VRMS = 5
} VoltageRangeId;

typedef struct
{
  VoltageRangeId active_range;
  VoltageRangeId candidate_range;
  uint32_t candidate_since_ms;
  uint32_t open_since_ms;
  bool open_waiting;
  bool position_valid;
  bool initialized;
} RangeSelector;

/*! @brief ESP: Inicializa la estructura del selector con respaldo lógico en 10 V e inválido.
 *  @param[out] selector Puntero a la estructura RangeSelector.
 * ENG: Initializes the selector with 10 V as a logical, invalid backup. */
void range_selector_init(RangeSelector *selector);

/*! @brief ESP: Procesa la máscara de pines activos en bajo con antirrebote y fallback.
 *  @param[in,out] selector Puntero a la estructura RangeSelector.
 *  @param[in] active_low_mask Máscara de 5 bits leída de los pines con pull-up (1 = GND).
 *  @param[in] now_ms Marca de tiempo actual en milisegundos (ej. HAL_GetTick()).
 *  @param[out] new_range Puntero donde se almacena el rango aceptado al transicionar.
 *  @return true una única vez cuando una posición única se valida tras 30 ms estables.
 * ENG: Processes the active-low pin mask with debounce and fallback.
 * active_low_mask: 5 bits (1 = GND). now_ms: current time. new_range: accepted range. Returns true
 * only once, when a single position is validated after 30 stable ms. */
bool range_selector_update(RangeSelector *selector,
                           uint8_t active_low_mask,
                           uint32_t now_ms,
                           VoltageRangeId *new_range);

/*! @brief ESP: Retorna el rango lógico actualmente activo (o de respaldo).
 *  @param[in] selector Puntero a la estructura RangeSelector.
 *  @return Identificador de rango VoltageRangeId.
 * ENG: Returns the logical range currently active (or the backup one). */
VoltageRangeId range_selector_get_active(const RangeSelector *selector);

/*! @brief ESP: Indica si la posición de la llave es física y temporalmente válida.
 *  @param[in] selector Puntero a la estructura RangeSelector.
 *  @return true si hay un contacto único y estable; false si está abierto o en rebote.
 * ENG: Tells whether the switch position is valid: a single stable contact; false if open or
 * bouncing. */
bool range_selector_is_position_valid(const RangeSelector *selector);

/*! @brief ESP: Fondo de escala de pico de un rango, en volts.
 *  @param[in] range_id Identificador de rango VoltageRangeId.
 *  @return El fondo de escala de pico, o 0 si el identificador no existe.
 *
 *  El modo ADC directo tiene el fondo de escala del propio ADC centrado en
 *  su punto medio, RANGE_VREF_HALF_VOLTS.
 * ENG: Peak full scale of a range, in volts, or 0 if the identifier does not exist. The direct ADC
 * mode uses the full scale of the ADC centred on its midpoint, RANGE_VREF_HALF_VOLTS. */
float range_selector_full_scale_volts(VoltageRangeId range_id);

/*! @brief ESP: Indica si la tensión está en sobre-rango para el rango activo.
 *  @param[in] selector Puntero a la estructura RangeSelector.
 *  @param[in] ac_rms_volts RMS de alterna de la tensión, en volts.
 *  @return true si la posición es válida y el RMS de alterna alcanza
 *          RANGE_OVER_RANGE_FRACTION · V_FS/raíz(2) del rango activo.
 *
 *  Se compara el RMS de alterna y no el total: la continua es el punto medio
 *  de 1,65 V con que el acondicionamiento centra la señal y no consume
 *  excursión. Sin posición válida no se sabe con qué rango se mide, así que
 *  no se afirma nada; tampoco con un RMS no finito.
 * ENG: Tells whether the voltage is over-range for the active range.
 * ac_rms_volts: AC RMS of the voltage. Returns true if the position is valid and the AC RMS reaches
 * RANGE_OVER_RANGE_FRACTION · V_FS/sqrt(2). The AC RMS is used because the DC part is the 1.65 V
 * midpoint of the conditioning. Without a valid position or with a non-finite RMS nothing is
 * stated. */
bool range_selector_is_over_range(const RangeSelector *selector,
                                  float ac_rms_volts);

/*! @brief ESP: Sobre-rango con la calibración aplicada al canal de tensión.
 *  @param[in] selector Puntero a la estructura RangeSelector.
 *  @param[in] ac_rms_volts RMS de alterna de la tensión, en volts.
 *  @param[in] calibration Calibración aplicada en la ventana.
 *  @param[in] reference_voltage Referencia del ADC, en V.
 *  @return true si la posición es válida y el RMS de alterna alcanza
 *          RANGE_OVER_RANGE_FRACTION · |ganancia| · margen / raíz(2), con
 *          margen = min(V_rep, referencia − V_rep) y V_rep = −offset/ganancia.
 *          También true si el margen no se puede calcular o no es positivo.
 *
 *  Con la nominal (V_rep = 1,65 V) da el umbral de
 *  range_selector_is_over_range(), salvo redondeo. Con un reposo descentrado
 *  o una ganancia medida menor que la nominal, el aviso se adelanta para
 *  llegar antes del recorte (D8 del plan de calibración por rango).
 *
 *  El umbral supone una senoidal: es el RMS de la que tiene el pico en el
 *  95 % del margen. Una cuadrada, cuyo RMS es su pico, avisa con el pico al
 *  67 % del margen (2,22 Vpp en el pin con la nominal). Con un factor de
 *  cresta mayor que raíz(2)/0,95 ≈ 1,49 la señal recorta antes de que el RMS
 *  llegue al umbral, y el aviso es el de recorte (MEAS_FLAG_VOLTAGE_CLIPPED,
 *  CLP en la pantalla).
 * ENG: Over-range with the calibration applied to the voltage channel.
 * Threshold: RANGE_OVER_RANGE_FRACTION · |gain| · margin / sqrt(2), with margin = min(V_rest,
 * reference − V_rest) and V_rest = −offset/gain. Also true if the margin cannot be computed or is
 * not positive. With the nominal values it equals range_selector_is_over_range(), except for
 * rounding.
 * The threshold assumes a sine wave: a square wave warns with its peak at 67 % of the margin, and
 * with a crest factor above ≈ 1.49 the signal clips before the warning (then
 * MEAS_FLAG_VOLTAGE_CLIPPED reports it). */
bool range_selector_is_over_range_calibrated(const RangeSelector *selector,
                                             float ac_rms_volts,
                                             const Calibration *calibration,
                                             float reference_voltage);

/*! @brief ESP: Retorna los coeficientes de calibración nominales para un rango dado.
 *  @param[in] range_id Identificador de rango VoltageRangeId.
 *  @param[out] calibration Puntero a la estructura Calibration a completar.
 * ENG: Returns the nominal calibration coefficients of a range. */
void range_selector_get_calibration(VoltageRangeId range_id,
                                    Calibration *calibration);

#endif /* POWERMETER_CORE_INC_RANGE_SELECTOR_H_ */
