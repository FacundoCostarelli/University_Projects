/*! @file page_button.h
 *  @brief Pulsador externo de cambio de página con contacto conmutado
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
 */
#ifndef POWERMETER_CORE_INC_PAGE_BUTTON_H_
#define POWERMETER_CORE_INC_PAGE_BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

/*! Tiempo con una combinación imposible antes de declarar la falla, en ms.
 *  Un tránsito normal dura milisegundos; 250 ms es además el período de
 *  refresco de la pantalla. */
#define PAGE_BUTTON_FAULT_MS          250U
/*! Reposo continuo que hace falta para salir de una falla, en ms. */
#define PAGE_BUTTON_RECOVERY_MS       250U
/*! Separación mínima entre dos pulsaciones aceptadas, en ms. Es el
 *  antirrebote que tenía B1 (DISPLAY_TFT_DEBOUNCE_MS). */
#define PAGE_BUTTON_MIN_INTERVAL_MS   200U

/*! @brief Estado del pulsador: en servicio o en falla. */
typedef enum
{
  PAGE_BUTTON_OK = 0,        /*!< sin falla */
  PAGE_BUTTON_FAULT_OPEN,    /*!< los dos contactos en alto: cable cortado */
  PAGE_BUTTON_FAULT_SHORT    /*!< los dos contactos en bajo: corto a GND */
} PageButtonStatus;

/*! @brief Estado interno del pulsador. */
typedef struct
{
  PageButtonStatus status;     /*!< falla vigente */
  PageButtonStatus anomaly;    /*!< combinación imposible en curso, sin
                                    confirmar todavía */
  uint32_t anomaly_since_ms;   /*!< desde cuándo dura esa combinación */
  bool resting;                /*!< en falla: ya se vio reposo */
  uint32_t rest_since_ms;      /*!< en falla: desde cuándo dura el reposo */
  bool armed;                  /*!< la próxima pulsación cuenta */
  bool has_pressed;            /*!< ya hubo una pulsación aceptada */
  uint32_t last_press_ms;      /*!< instante de la última aceptada */
  uint32_t fault_count;        /*!< fallas declaradas desde el arranque */
} PageButton;

/*! @brief Deja el pulsador desarmado y sin falla. Se arma con el primer
 *         reposo: un botón apretado durante el arranque no cuenta.
 *  @param button Estado a inicializar.
 */
void page_button_init(PageButton *button);

/*! @brief Registra una lectura de los dos contactos.
 *  @param button Estado del pulsador.
 *  @param na_high true si el contacto NA lee alto.
 *  @param nc_high true si el contacto NC lee alto.
 *  @param now_ms Instante de la lectura, en ms (HAL_GetTick()); se resta
 *         módulo 2^32.
 *  @return true si con esta lectura se completó una pulsación que avanza
 *          la página.
 */
bool page_button_update(PageButton *button, bool na_high, bool nc_high,
                        uint32_t now_ms);

/*! @brief Devuelve el estado del pulsador.
 *  @param button Estado del pulsador.
 *  @return PAGE_BUTTON_OK, o la falla vigente.
 */
PageButtonStatus page_button_status(const PageButton *button);

#endif /* POWERMETER_CORE_INC_PAGE_BUTTON_H_ */
