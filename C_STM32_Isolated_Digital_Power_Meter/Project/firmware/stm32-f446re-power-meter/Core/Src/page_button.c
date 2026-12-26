/*! @file page_button.c
 *  @brief ESP: Pulsador externo de cambio de página con contacto conmutado
 *         (issue #33). Ver page_button.h.
 * ENG: External page button with a changeover contact. See page_button.h.
 */
#include "page_button.h"

#include <stddef.h>

/*! @brief ESP: Combinación leída de los dos contactos.
 * ENG: Combination read from both contacts. */
typedef enum
{
  CONTACTS_REST = 0,   /*!< ESP: NA alto, NC bajo | ENG: NA high, NC low */
  CONTACTS_PRESSED,    /*!< ESP: NA bajo, NC alto | ENG: NA low, NC high */
  CONTACTS_OPEN,       /*!< ESP: los dos altos | ENG: both high */
  CONTACTS_SHORT       /*!< ESP: los dos bajos | ENG: both low */
} ContactState;

/*! @brief ESP: Clasifica una lectura de los dos contactos.
 * ENG: Classifies a reading of both contacts. */
static ContactState classify(bool na_high, bool nc_high)
{
  if (na_high && !nc_high)
  {
    return CONTACTS_REST;
  }
  if (!na_high && nc_high)
  {
    return CONTACTS_PRESSED;
  }
  return na_high ? CONTACTS_OPEN : CONTACTS_SHORT;
}

/*! @brief ESP: Falla que corresponde a una combinación imposible, o
 *         PAGE_BUTTON_OK para el reposo y el apretado.
 * ENG: Fault of an impossible combination, or PAGE_BUTTON_OK for rest and pressed. */
static PageButtonStatus anomaly_of(ContactState contacts)
{
  if (contacts == CONTACTS_OPEN)
  {
    return PAGE_BUTTON_FAULT_OPEN;
  }
  if (contacts == CONTACTS_SHORT)
  {
    return PAGE_BUTTON_FAULT_SHORT;
  }
  return PAGE_BUTTON_OK;
}

/*! @brief ESP: Sigue cuánto dura una combinación imposible y declara la falla
 *         cuando pasa de PAGE_BUTTON_FAULT_MS.
 * ENG: Follows how long an impossible combination lasts and declares the fault after
 * PAGE_BUTTON_FAULT_MS. */
static void track_anomaly(PageButton *button, ContactState contacts,
                          uint32_t now_ms)
{
  PageButtonStatus anomaly = anomaly_of(contacts);

  if (anomaly != button->anomaly)
  {
    button->anomaly = anomaly;
    button->anomaly_since_ms = now_ms;
  }
  if ((anomaly == PAGE_BUTTON_OK) || (anomaly == button->status) ||
      ((uint32_t)(now_ms - button->anomaly_since_ms) < PAGE_BUTTON_FAULT_MS))
  {
    return;
  }
  button->status = anomaly;
  button->fault_count++;
  button->resting = false;
}

/*! @brief ESP: En falla, sale de ella con PAGE_BUTTON_RECOVERY_MS seguidos de
 *         reposo, y deja el pulsador armado.
 * ENG: In fault, leaves it after PAGE_BUTTON_RECOVERY_MS of continuous rest, with the button armed. */
static void track_recovery(PageButton *button, ContactState contacts,
                           uint32_t now_ms)
{
  if (contacts != CONTACTS_REST)
  {
    button->resting = false;
    return;
  }
  if (!button->resting)
  {
    button->resting = true;
    button->rest_since_ms = now_ms;
  }
  if ((uint32_t)(now_ms - button->rest_since_ms) >= PAGE_BUTTON_RECOVERY_MS)
  {
    button->status = PAGE_BUTTON_OK;
    button->armed = true;
  }
}

/*! @brief ESP: Sin falla, rearma en reposo y acepta la pulsación si pasó el
 *         intervalo mínimo desde la anterior.
 * ENG: Without fault, re-arms at rest and accepts the press if the minimum interval since the
 * previous one has passed. */
static bool track_press(PageButton *button, ContactState contacts,
                        uint32_t now_ms)
{
  if (contacts == CONTACTS_REST)
  {
    button->armed = true;
    return false;
  }
  if ((contacts != CONTACTS_PRESSED) || !button->armed)
  {
    return false;
  }
  button->armed = false;
  if (button->has_pressed &&
      ((uint32_t)(now_ms - button->last_press_ms) <
       PAGE_BUTTON_MIN_INTERVAL_MS))
  {
    return false;
  }
  button->has_pressed = true;
  button->last_press_ms = now_ms;
  return true;
}

void page_button_init(PageButton *button)
{
  if (button == NULL)
  {
    return;
  }
  button->status = PAGE_BUTTON_OK;
  button->anomaly = PAGE_BUTTON_OK;
  button->anomaly_since_ms = 0U;
  button->resting = false;
  button->rest_since_ms = 0U;
  button->armed = false;
  button->has_pressed = false;
  button->last_press_ms = 0U;
  button->fault_count = 0U;
}

bool page_button_update(PageButton *button, bool na_high, bool nc_high,
                        uint32_t now_ms)
{
  ContactState contacts;

  if (button == NULL)
  {
    return false;
  }
  contacts = classify(na_high, nc_high);
  track_anomaly(button, contacts, now_ms);
  if (button->status != PAGE_BUTTON_OK)
  {
    track_recovery(button, contacts, now_ms);
    return false;
  }
  return track_press(button, contacts, now_ms);
}

PageButtonStatus page_button_status(const PageButton *button)
{
  return (button != NULL) ? button->status : PAGE_BUTTON_OK;
}
