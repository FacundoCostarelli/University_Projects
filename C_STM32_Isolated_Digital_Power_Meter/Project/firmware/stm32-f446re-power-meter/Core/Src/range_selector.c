/*! @file range_selector.c
 *  @brief ESP: Implementación del selector físico de rango de tensión con antirrebote.
 * ENG: Implementation of the physical voltage range selector with debounce. */

#include "range_selector.h"

#include <math.h>
#include <stddef.h>

/*! @brief ESP: Decodifica una máscara de pines activos en bajo a su VoltageRangeId.
 *  @param[in] mask Máscara filtrada a los 5 bits del selector.
 *  @return Identificador de rango si es único; VOLTAGE_RANGE_ADC_DIRECT si es cero o múltiple.
 * ENG: Decodes an active-low pin mask to its VoltageRangeId.
 * mask: filtered to the 5 bits of the selector. Returns VOLTAGE_RANGE_ADC_DIRECT if none or several
 * are active. */
static VoltageRangeId decode_pin_mask(uint8_t mask)
{
  switch (mask)
  {
    case 0x01U:
      return VOLTAGE_RANGE_0V1;
    case 0x02U:
      return VOLTAGE_RANGE_1V;
    case 0x04U:
      return VOLTAGE_RANGE_10V;
    case 0x08U:
      return VOLTAGE_RANGE_100V;
    case 0x10U:
      return VOLTAGE_RANGE_220VRMS;
    default:
      return VOLTAGE_RANGE_ADC_DIRECT;
  }
}

void range_selector_init(RangeSelector *selector)
{
  if (selector == NULL)
  {
    return;
  }

  selector->active_range = VOLTAGE_RANGE_10V;
  selector->candidate_range = VOLTAGE_RANGE_ADC_DIRECT;
  selector->candidate_since_ms = 0U;
  selector->open_since_ms = 0U;
  selector->open_waiting = false;
  selector->position_valid = false;
  selector->initialized = true;
}

/*! @brief ESP: Gestiona el temporizador de circuito abierto y el respaldo a 10 V.
 * ENG: Handles the open-circuit timer and the 10 V backup. */
static void handle_open_circuit(RangeSelector *selector, uint32_t now_ms)
{
  selector->candidate_range = VOLTAGE_RANGE_ADC_DIRECT;
  selector->position_valid = false;
  if (!selector->open_waiting)
  {
    selector->open_waiting = true;
    selector->open_since_ms = now_ms;
  }
  else if ((now_ms - selector->open_since_ms) >=
           RANGE_SELECTOR_OPEN_FALLBACK_MS)
  {
    selector->active_range = VOLTAGE_RANGE_10V;
  }
}

/*! @brief ESP: Evalúa el antirrebote de una posición candidata única.
 * ENG: Evaluates the debounce of a single candidate position. */
static bool handle_candidate_debounce(RangeSelector *selector,
                                      VoltageRangeId detected,
                                      uint32_t now_ms,
                                      VoltageRangeId *new_range)
{
  selector->open_waiting = false;
  if (detected != selector->candidate_range)
  {
    selector->candidate_range = detected;
    selector->candidate_since_ms = now_ms;
    selector->position_valid = false;
    return false;
  }

  if ((now_ms - selector->candidate_since_ms) >= RANGE_SELECTOR_DEBOUNCE_MS)
  {
    if (!selector->position_valid || (selector->active_range != detected))
    {
      selector->position_valid = true;
      selector->active_range = detected;
      if (new_range != NULL)
      {
        *new_range = detected;
      }
      return true;
    }
  }

  return false;
}

bool range_selector_update(RangeSelector *selector,
                           uint8_t active_low_mask,
                           uint32_t now_ms,
                           VoltageRangeId *new_range)
{
  uint8_t mask;
  VoltageRangeId detected;

  if (selector == NULL)
  {
    return false;
  }

  mask = active_low_mask & RANGE_SELECTOR_PIN_MASK_ALL;
  if (mask == 0x00U)
  {
    handle_open_circuit(selector, now_ms);
    return false;
  }

  detected = decode_pin_mask(mask);
  if (detected == VOLTAGE_RANGE_ADC_DIRECT)
  {
    /* ESP: Múltiples pines activos a la vez | ENG: Several pins active at the same time */
    selector->candidate_range = VOLTAGE_RANGE_ADC_DIRECT;
    selector->position_valid = false;
    selector->open_waiting = false;
    return false;
  }

  return handle_candidate_debounce(selector, detected, now_ms, new_range);
}

VoltageRangeId range_selector_get_active(const RangeSelector *selector)
{
  if (selector == NULL)
  {
    return VOLTAGE_RANGE_10V;
  }
  return selector->active_range;
}

bool range_selector_is_position_valid(const RangeSelector *selector)
{
  if (selector == NULL)
  {
    return false;
  }
  return selector->position_valid;
}

float range_selector_full_scale_volts(VoltageRangeId range_id)
{
  switch (range_id)
  {
    case VOLTAGE_RANGE_ADC_DIRECT:
      return RANGE_VREF_HALF_VOLTS;
    case VOLTAGE_RANGE_0V1:
      return RANGE_0V1_FULL_SCALE_VOLTS;
    case VOLTAGE_RANGE_1V:
      return RANGE_1V_FULL_SCALE_VOLTS;
    case VOLTAGE_RANGE_10V:
      return RANGE_10V_FULL_SCALE_VOLTS;
    case VOLTAGE_RANGE_100V:
      return RANGE_100V_FULL_SCALE_VOLTS;
    case VOLTAGE_RANGE_220VRMS:
      return RANGE_220VRMS_FULL_SCALE_VOLTS;
    default:
      return 0.0f;
  }
}

bool range_selector_is_over_range(const RangeSelector *selector,
                                  float ac_rms_volts)
{
  Calibration nominal;

  if (!range_selector_is_position_valid(selector) ||
      (range_selector_full_scale_volts(selector->active_range) <= 0.0f))
  {
    return false;
  }

  range_selector_get_calibration(selector->active_range, &nominal);
  return range_selector_is_over_range_calibrated(
      selector, ac_rms_volts, &nominal, RANGE_ADC_REFERENCE_VOLTS);
}

/*! @brief ESP: Excursión de pico admitida en el pin antes de recortar, en V.
 *  @param[in] calibration Calibración aplicada.
 *  @param[in] reference_voltage Referencia del ADC, en V.
 *  @return min(V_rep, referencia − V_rep) con V_rep = −offset/ganancia, o
 *          un valor no positivo si no se puede calcular.
 * ENG: Peak swing allowed at the pin before clipping, in V.
 * Returns min(V_rest, reference − V_rest) with V_rest = −offset/gain, or a non-positive value if it
 * cannot be computed. */
static float pin_margin_volts(const Calibration *calibration,
                              float reference_voltage)
{
  float rest_v;

  if ((calibration == NULL) || !isfinite(calibration->gain) ||
      !isfinite(calibration->offset) || (calibration->gain == 0.0f) ||
      !isfinite(reference_voltage))
  {
    return 0.0f;
  }
  rest_v = -calibration->offset / calibration->gain;
  if (!isfinite(rest_v))
  {
    return 0.0f;
  }
  return fminf(rest_v, reference_voltage - rest_v);
}

bool range_selector_is_over_range_calibrated(const RangeSelector *selector,
                                             float ac_rms_volts,
                                             const Calibration *calibration,
                                             float reference_voltage)
{
  float margin;
  float threshold;

  if (!range_selector_is_position_valid(selector) || !isfinite(ac_rms_volts))
  {
    return false;
  }

  /* ESP: Un reposo fuera del ADC o una calibración sin margen calculable no
     dejan saber cuándo recorta: se avisa.
     ENG: A rest level outside the ADC, or a calibration without a margin, does not tell when it
     clips: the warning is given. */
  margin = pin_margin_volts(calibration, reference_voltage);
  if (!(margin > 0.0f))
  {
    return true;
  }

  threshold = RANGE_OVER_RANGE_FRACTION * fabsf(calibration->gain) * margin /
              RANGE_SQRT_TWO;
  return ac_rms_volts >= threshold;
}

void range_selector_get_calibration(VoltageRangeId range_id,
                                    Calibration *calibration)
{
  float full_scale;

  if (calibration == NULL)
  {
    return;
  }

  /* ESP: Cada rango lleva su fondo de escala de pico a los extremos del ADC: la
     ganancia escala la mitad de la referencia a V_FS y el offset quita el
     punto medio. Un identificador desconocido cae al respaldo de 10 V.
     ENG: Each range takes its peak full scale to the ends of the ADC: the gain scales half of the
     reference to V_FS and the offset removes the midpoint. An unknown identifier uses the 10 V
     backup. */
  full_scale = range_selector_full_scale_volts(range_id);
  if (full_scale <= 0.0f)
  {
    full_scale = RANGE_10V_FULL_SCALE_VOLTS;
  }

  calibration->gain = full_scale / RANGE_VREF_HALF_VOLTS;
  calibration->offset = -full_scale;
}
