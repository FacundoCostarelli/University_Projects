/*! @file page_button.h
 *  @brief ESP: Pulsador externo de cambio de página con contacto conmutado
 *         (issue #33).
 *
 *  El pulsador tiene común, NA (normal abierto) y NC (normal cerrado). El
 *  común va a GND y cada contacto a un GPIO con pull-up, así que:
 *
 *  | Estado    | NA   | NC   |
 *  |-----------|------|------|
 *  | reposo    | alto | bajo |
 *  | apretado  | bajo | alto |
 *  | tránsito  | alto | alto |
 *
 *  - **Pulsación:** cuenta cuando NA pasa a bajo con NC en alto, estando
 *    armado. Se desarma en ese momento y se **rearma recién en reposo**
 *    (NC en bajo con NA en alto). Los rebotes de un contacto alternan
 *    entre su estado y el tránsito, nunca pasan por el estado del otro
 *    contacto, así que no generan dos pulsaciones. Además, entre dos
 *    pulsaciones aceptadas tienen que pasar PAGE_BUTTON_MIN_INTERVAL_MS,
 *    como el antirrebote que tenía B1.
 *  - **Falla abierta:** los dos en alto más de PAGE_BUTTON_FAULT_MS. Es el
 *    cable cortado o desconectado: el común, el NC, o el NA con el botón
 *    apretado. Un tránsito normal dura milisegundos.
 *  - **Falla en corto:** los dos en bajo más de PAGE_BUTTON_FAULT_MS. Un
 *    contacto conmutado no cierra los dos a la vez: es un corto a GND.
 *  - **En falla no se cambia de página.** Se sale con
 *    PAGE_BUTTON_RECOVERY_MS seguidos de reposo, que dejan el pulsador
 *    armado: una pulsación que empezó durante la falla no cuenta.
 *  - **Sin modo degradado:** con un solo contacto no hay forma de separar
 *    un rebote de una pulsación sino por tiempo, y un NA cortado no se
 *    distingue de no apretar (decisión del issue #33).
 *
 *  Un NA cortado se ve recién al mantener el botón apretado más de
 *  PAGE_BUTTON_FAULT_MS: con el botón suelto los contactos están como en
 *  reposo.
 *
 *  Se alimenta por sondeo, con una lectura de los dos contactos por vuelta
 *  del lazo principal; no usa interrupciones. Las dos lecturas tienen que
 *  ser del mismo instante (en la placa, un solo acceso a GPIOB->IDR).
 *
 *  No depende del HAL: se prueba en el host (tests/test_page_button.c).
 * ENG: External page button with a changeover contact.
 * The common goes to GND and each contact (NA = normally open, NC = normally closed) to a GPIO with
 * pull-up: rest = NA high, NC low; pressed = NA low, NC high; transition = both high.
 * - Press: counts when NA goes low with NC high while armed. It is re-armed only at rest, so
 * bounces do not cause two presses. Two accepted presses are at least PAGE_BUTTON_MIN_INTERVAL_MS
 * apart.
 * - Open fault: both high for more than PAGE_BUTTON_FAULT_MS (cut or disconnected wire).
 * - Short fault: both low for more than PAGE_BUTTON_FAULT_MS (short to GND).
 * - During a fault the page does not change. It ends after PAGE_BUTTON_RECOVERY_MS of continuous
 * rest, which leaves the button armed.
 * - There is no degraded mode with a single contact.
 * A cut NA is seen only when the button is held longer than PAGE_BUTTON_FAULT_MS. It is polled once
 * per main loop iteration, without interrupts; both readings must be from the same instant (a
 * single access to GPIOB->IDR). It does not depend on the HAL (tests/test_page_button.c).
 */
#ifndef POWERMETER_CORE_INC_PAGE_BUTTON_H_
#define POWERMETER_CORE_INC_PAGE_BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

/*! ESP: Tiempo con una combinación imposible antes de declarar la falla, en ms.
 *  Un tránsito normal dura milisegundos; 250 ms es además el período de
 *  refresco de la pantalla.
 * ENG: Time with an impossible combination before declaring the fault, in ms. A normal transition
 * lasts milliseconds. */
#define PAGE_BUTTON_FAULT_MS          250U
/*! ESP: Reposo continuo que hace falta para salir de una falla, en ms.
 * ENG: Continuous rest needed to leave a fault, in ms. */
#define PAGE_BUTTON_RECOVERY_MS       250U
/*! ESP: Separación mínima entre dos pulsaciones aceptadas, en ms. Es el
 *  antirrebote que tenía B1 (DISPLAY_TFT_DEBOUNCE_MS).
 * ENG: Minimum time between two accepted presses, in ms (the debounce that B1 had). */
#define PAGE_BUTTON_MIN_INTERVAL_MS   200U

/*! @brief ESP: Estado del pulsador: en servicio o en falla.
 * ENG: Button state: in service or in fault. */
typedef enum
{
  PAGE_BUTTON_OK = 0,        /*!< ESP: sin falla | ENG: no fault */
  PAGE_BUTTON_FAULT_OPEN,    /*!< ESP: los dos contactos en alto: cable cortado | ENG: both contacts high: cut wire */
  PAGE_BUTTON_FAULT_SHORT    /*!< ESP: los dos contactos en bajo: corto a GND | ENG: both contacts low: short to GND */
} PageButtonStatus;

/*! @brief ESP: Estado interno del pulsador. | ENG: Internal state of the button. */
typedef struct
{
  PageButtonStatus status;     /*!< ESP: falla vigente | ENG: current fault */
  PageButtonStatus anomaly;    /*!< ESP: combinación imposible en curso, sin
                                    confirmar todavía
                                    ENG: impossible combination in progress, not confirmed yet */
  uint32_t anomaly_since_ms;   /*!< ESP: desde cuándo dura esa combinación | ENG: since when that combination lasts */
  bool resting;                /*!< ESP: en falla: ya se vio reposo | ENG: in fault: rest already seen */
  uint32_t rest_since_ms;      /*!< ESP: en falla: desde cuándo dura el reposo | ENG: in fault: since when the rest lasts */
  bool armed;                  /*!< ESP: la próxima pulsación cuenta | ENG: the next press counts */
  bool has_pressed;            /*!< ESP: ya hubo una pulsación aceptada | ENG: a press has already been accepted */
  uint32_t last_press_ms;      /*!< ESP: instante de la última aceptada | ENG: time of the last accepted press */
  uint32_t fault_count;        /*!< ESP: fallas declaradas desde el arranque | ENG: faults declared since start-up */
} PageButton;

/*! @brief ESP: Deja el pulsador desarmado y sin falla. Se arma con el primer
 *         reposo: un botón apretado durante el arranque no cuenta.
 *  @param button Estado a inicializar.
 * ENG: Leaves the button disarmed and without fault. It is armed by the first rest: a button
 * pressed during start-up does not count.
 */
void page_button_init(PageButton *button);

/*! @brief ESP: Registra una lectura de los dos contactos.
 *  @param button Estado del pulsador.
 *  @param na_high true si el contacto NA lee alto.
 *  @param nc_high true si el contacto NC lee alto.
 *  @param now_ms Instante de la lectura, en ms (HAL_GetTick()); se resta
 *         módulo 2^32.
 *  @return true si con esta lectura se completó una pulsación que avanza
 *          la página.
 * ENG: Registers a reading of both contacts.
 * na_high, nc_high: true if the contact reads high. now_ms: time of the reading, in ms, modulo
 * 2^32. Returns true if this reading completed a press that advances the page.
 */
bool page_button_update(PageButton *button, bool na_high, bool nc_high,
                        uint32_t now_ms);

/*! @brief ESP: Devuelve el estado del pulsador.
 *  @param button Estado del pulsador.
 *  @return PAGE_BUTTON_OK, o la falla vigente.
 * ENG: Returns PAGE_BUTTON_OK or the current fault.
 */
PageButtonStatus page_button_status(const PageButton *button);

#endif /* POWERMETER_CORE_INC_PAGE_BUTTON_H_ */
