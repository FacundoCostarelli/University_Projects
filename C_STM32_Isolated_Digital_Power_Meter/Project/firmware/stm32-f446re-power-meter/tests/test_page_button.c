/*! @file test_page_button.c
 *  @brief ESP: Pruebas en host del pulsador externo de cambio de página
 *         (issue #33): pulsaciones, rebotes, transición, intervalo mínimo,
 *         falla por cable cortado y por corto, y salida de la falla.
 *
 *  Cada prueba alimenta page_button_update() con lecturas como las del lazo
 *  principal: una combinación de los dos contactos sostenida durante un
 *  tiempo, leída cada SAMPLE_STEP_MS. Sostener una combinación N ms son N
 *  lecturas, la última a N − 1 ms de la primera: con N = 250 la falla
 *  todavía no está declarada, y con una lectura más, sí.
 * ENG: Host tests of the external page button: presses, bounces, transition, minimum interval,
 * faults by cut wire and short circuit, and recovery.
 * Each test feeds page_button_update() with readings like those of the main loop: a combination
 * held for a time, read every SAMPLE_STEP_MS. Holding it N ms means N readings, the last one N − 1
 * ms after the first: with N = 250 the fault is not declared yet, and with one more reading it is.
 */
#include "page_button.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/*! ESP: Período de lectura de las pruebas, en ms: del orden de una vuelta del
 *  lazo principal.
 * ENG: Reading period of the tests, in ms: about one main loop iteration. */
#define SAMPLE_STEP_MS   1U

/*! @brief ESP: Combinaciones de los dos contactos, con su lectura (NA, NC).
 * ENG: Combinations of both contacts, with their reading (NA, NC). */
typedef enum
{
  REST,      /*!< ESP: NA alto, NC bajo | ENG: NA high, NC low */
  PRESSED,   /*!< ESP: NA bajo, NC alto | ENG: NA low, NC high */
  OPEN,      /*!< ESP: los dos altos: tránsito, rebote o cable cortado | ENG: both high: transition, bounce or cut wire */
  SHORTED    /*!< ESP: los dos bajos: corto | ENG: both low: short circuit */
} Contacts;

/*! @brief ESP: Reloj de la prueba, en ms. | ENG: Test clock, in ms. */
static uint32_t now_ms;

/*! @brief ESP: Sostiene una combinación durante duration_ms, con una lectura
 *         cada SAMPLE_STEP_MS, y cuenta las pulsaciones.
 *  @return Pulsaciones aceptadas en ese tramo.
 * ENG: Holds a combination for duration_ms, with a reading every SAMPLE_STEP_MS. Returns the
 * presses accepted. */
static unsigned hold(PageButton *button, Contacts contacts,
                     uint32_t duration_ms)
{
  bool na_high = (contacts == REST) || (contacts == OPEN);
  bool nc_high = (contacts == PRESSED) || (contacts == OPEN);
  unsigned presses = 0U;
  uint32_t elapsed;

  for (elapsed = 0U; elapsed < duration_ms; elapsed += SAMPLE_STEP_MS)
  {
    if (page_button_update(button, na_high, nc_high, now_ms))
    {
      presses++;
    }
    now_ms += SAMPLE_STEP_MS;
  }
  return presses;
}

/*! @brief ESP: Pulsador recién inicializado y ya armado por un reposo.
 * ENG: Button just initialized and already armed by a rest. */
static void start_at_rest(PageButton *button, uint32_t start_ms)
{
  now_ms = start_ms;
  page_button_init(button);
  assert(hold(button, REST, 50U) == 0U);
  assert(page_button_status(button) == PAGE_BUTTON_OK);
}

/*! @brief ESP: Una pulsación limpia cuenta una sola vez, aunque se mantenga.
 * ENG: A clean press counts only once, even if held. */
static void test_clean_press(void)
{
  PageButton button;

  start_at_rest(&button, 1000U);
  assert(hold(&button, OPEN, 3U) == 0U);        /* ESP: tránsito | ENG: transition */
  assert(hold(&button, PRESSED, 2000U) == 1U);  /* ESP: mantenida 2 s | ENG: held for 2 s */
  assert(hold(&button, OPEN, 3U) == 0U);
  assert(hold(&button, REST, 300U) == 0U);
  assert(hold(&button, PRESSED, 100U) == 1U);   /* ESP: la segunda también | ENG: the second one too */
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
}

/*! @brief ESP: Con el botón apretado durante el arranque no cuenta nada hasta
 *         que se suelta y se vuelve a apretar.
 * ENG: With the button pressed during start-up nothing counts until it is released and pressed
 * again. */
static void test_held_at_startup(void)
{
  PageButton button;

  now_ms = 0U;
  page_button_init(&button);
  assert(hold(&button, PRESSED, 500U) == 0U);
  assert(hold(&button, REST, 300U) == 0U);
  assert(hold(&button, PRESSED, 100U) == 1U);
}

/*! @brief ESP: Rebotes de NA al apretar y de NC al soltar: una sola pulsación.
 *
 *  Un contacto que rebota alterna entre su estado y el tránsito (los dos
 *  en alto), nunca pasa por el estado del otro contacto.
 * ENG: Bounces of NA when pressing and of NC when releasing: a single press. A bouncing contact
 * alternates between its state and the transition, never the state of the other contact. */
static void test_bounces(void)
{
  PageButton button;
  unsigned presses = 0U;
  unsigned bounce;

  start_at_rest(&button, 5000U);
  presses += hold(&button, OPEN, 2U);
  for (bounce = 0U; bounce < 8U; bounce++)       /* ESP: NA rebota al cerrar | ENG: NA bounces when closing */
  {
    presses += hold(&button, PRESSED, 1U);
    presses += hold(&button, OPEN, 1U);
  }
  /* ESP: Más que el intervalo mínimo: los rebotes al soltar no los tapa el
     intervalo, los descarta el rearme en reposo.
     ENG: More than the minimum interval: the release bounces are discarded by the re-arming at
     rest, not by the interval. */
  presses += hold(&button, PRESSED, 2U * PAGE_BUTTON_MIN_INTERVAL_MS);
  for (bounce = 0U; bounce < 8U; bounce++)       /* ESP: NA rebota al abrir | ENG: NA bounces when opening */
  {
    presses += hold(&button, OPEN, 1U);
    presses += hold(&button, PRESSED, 1U);
  }
  presses += hold(&button, OPEN, 2U);
  for (bounce = 0U; bounce < 8U; bounce++)       /* ESP: NC rebota al cerrar | ENG: NC bounces when closing */
  {
    presses += hold(&button, REST, 1U);
    presses += hold(&button, OPEN, 1U);
  }
  presses += hold(&button, REST, 300U);
  assert(presses == 1U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
}

/*! @brief ESP: Pulsaciones rápidas: cuentan las separadas 200 ms o más de la
 *         última aceptada, como el antirrebote de B1.
 * ENG: Fast presses: those 200 ms or more after the last accepted one count. */
static void test_minimum_interval(void)
{
  PageButton button;
  unsigned presses = 0U;
  unsigned index;

  start_at_rest(&button, 0U);
  for (index = 0U; index < 6U; index++)          /* ESP: cada 100 ms | ENG: every 100 ms */
  {
    presses += hold(&button, PRESSED, 50U);
    presses += hold(&button, REST, 50U);
  }
  /* ESP: Aceptadas en 50, 250 y 450 ms; las de 150, 350 y 550, no.
   * ENG: Accepted at 50, 250 and 450 ms; not those at 150, 350 and 550. */
  assert(presses == 3U);

  start_at_rest(&button, 0U);
  presses = 0U;
  for (index = 0U; index < 5U; index++)          /* ESP: cada 300 ms | ENG: every 300 ms */
  {
    presses += hold(&button, PRESSED, 80U);
    presses += hold(&button, REST, 220U);
  }
  assert(presses == 5U);
}

/*! @brief ESP: Un tránsito lento, con los dos en alto menos de 250 ms, no es
 *         falla y la pulsación cuenta.
 * ENG: A slow transition, with both high for less than 250 ms, is not a fault and the press counts. */
static void test_slow_transition(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, PRESSED, 100U) == 1U);
}

/*! @brief ESP: Cable cortado: los dos en alto 250 ms son falla; mientras dura
 *         no cuenta ninguna pulsación, y se sale con 250 ms de reposo.
 * ENG: Cut wire: both high for 250 ms is a fault; no press counts meanwhile, and it ends with 250
 * ms of rest. */
static void test_open_fault(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, OPEN, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
  assert(button.fault_count == 1U);

  /* ESP: En falla, una pulsación no cuenta, tampoco con un reposo corto antes,
     como el de un cable flojo que hace contacto por momentos.
     ENG: In fault a press does not count, not even with a short rest before, like that of a loose
     wire. */
  assert(hold(&button, PRESSED, 100U) == 0U);
  assert(hold(&button, REST, 100U) == 0U);
  assert(hold(&button, PRESSED, 100U) == 0U);
  assert(hold(&button, OPEN, 5000U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);

  /* ESP: El reposo tiene que ser continuo: uno cortado no saca de la falla.
   * ENG: The rest must be continuous: an interrupted one does not end the fault. */
  assert(hold(&button, REST, PAGE_BUTTON_RECOVERY_MS) == 0U);
  assert(hold(&button, OPEN, 1U) == 0U);
  assert(hold(&button, REST, PAGE_BUTTON_RECOVERY_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
  assert(hold(&button, REST, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(button.fault_count == 1U);

  /* ESP: Sale armado: la próxima pulsación cuenta. | ENG: It ends armed: the next press counts. */
  assert(hold(&button, PRESSED, 100U) == 1U);
}

/*! @brief ESP: Corto: los dos en bajo 250 ms son falla, aun en medio de una
 *         pulsación, y la pulsación en curso no cuenta.
 * ENG: Short circuit: both low for 250 ms is a fault, even in the middle of a press, and that press
 * does not count. */
static void test_short_fault(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, SHORTED, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, SHORTED, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_SHORT);
  assert(hold(&button, PRESSED, 100U) == 0U);
  assert(hold(&button, SHORTED, 1000U) == 0U);
  assert(hold(&button, REST, PAGE_BUTTON_RECOVERY_MS + 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);

  /* ESP: NC en corto a GND: apretar lleva a los dos en bajo, y es falla.
   * ENG: NC shorted to GND: pressing takes both low, and it is a fault. */
  assert(hold(&button, SHORTED, PAGE_BUTTON_FAULT_MS + 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_SHORT);
  assert(button.fault_count == 2U);
}

/*! @brief ESP: Una falla puede pasar de abierta a corto sin volver al reposo.
 * ENG: A fault can change from open to short without going through rest. */
static void test_fault_changes_kind(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS + 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
  assert(hold(&button, SHORTED, PAGE_BUTTON_FAULT_MS + 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_SHORT);
  assert(button.fault_count == 2U);
}

/*! @brief ESP: Cada cable cortado, como lo vería el firmware.
 *
 *  - Común o NC cortados: los dos en alto con el botón suelto, falla
 *    abierta a los 250 ms.
 *  - NA cortado: con el botón suelto los contactos están como en reposo;
 *    una pulsación corta no avanza la página ni declara falla, y una
 *    mantenida más de 250 ms sí la declara.
 * ENG: Each cut wire, as the firmware would see it.
 * - Common or NC cut: both high with the button released, open fault after 250 ms.
 * - NA cut: released, it looks like rest; a short press neither advances the page nor declares a
 * fault, and one held for more than 250 ms does. */
static void test_cut_wires(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, 1000U) == 0U);      /* ESP: común o NC cortado | ENG: common or NC cut */
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, 150U) == 0U);       /* ESP: NA cortado, toque | ENG: NA cut, short press */
  assert(hold(&button, REST, 300U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, OPEN, 400U) == 0U);       /* ESP: NA cortado, mantenido | ENG: NA cut, held */
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
}

/*! @brief ESP: Las cuentas de tiempo valen a través del desborde de 2^32 ms.
 * ENG: The time counts are valid through the 2^32 ms overflow. */
static void test_tick_wraparound(void)
{
  PageButton button;

  start_at_rest(&button, UINT32_MAX - 120U);
  assert(hold(&button, PRESSED, 50U) == 1U);     /* ESP: cruza el desborde | ENG: crosses the overflow */
  assert(hold(&button, REST, 50U) == 0U);
  assert(hold(&button, PRESSED, 50U) == 0U);     /* ESP: a 100 ms: rechazada | ENG: at 100 ms: rejected */
  assert(hold(&button, REST, 150U) == 0U);
  assert(hold(&button, PRESSED, 50U) == 1U);     /* ESP: a 300 ms | ENG: at 300 ms */

  start_at_rest(&button, UINT32_MAX - 100U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, OPEN, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
}

/*! @brief ESP: Lecturas irregulares, como las de un lazo con vueltas largas: el
 *         resultado no depende de leer cada milisegundo.
 * ENG: Irregular readings, like those of a loop with long iterations: the result does not depend on
 * reading every millisecond. */
static void test_irregular_sampling(void)
{
  PageButton button;
  unsigned presses = 0U;

  now_ms = 0U;
  page_button_init(&button);
  presses += page_button_update(&button, true, false, now_ms) ? 1U : 0U;
  now_ms += 25U;                                  /* ESP: vuelta larga | ENG: long iteration */
  presses += page_button_update(&button, false, true, now_ms) ? 1U : 0U;
  now_ms += 11U;
  presses += page_button_update(&button, false, true, now_ms) ? 1U : 0U;
  now_ms += 30U;
  presses += page_button_update(&button, true, true, now_ms) ? 1U : 0U;
  now_ms += 240U;                                 /* ESP: lectura sola, larga | ENG: single, long reading */
  presses += page_button_update(&button, true, true, now_ms) ? 1U : 0U;
  assert(presses == 1U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  now_ms += 10U;                                  /* ESP: 250 ms en tránsito | ENG: 250 ms in transition */
  (void)page_button_update(&button, true, true, now_ms);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
}

int main(void)
{
  test_clean_press();
  test_held_at_startup();
  test_bounces();
  test_minimum_interval();
  test_slow_transition();
  test_open_fault();
  test_short_fault();
  test_fault_changes_kind();
  test_cut_wires();
  test_tick_wraparound();
  test_irregular_sampling();
  printf("test_page_button: todas las comprobaciones pasaron\n");
  return 0;
}
