/*! @file test_page_button.c
 *  @brief Pruebas en host del pulsador externo de cambio de página
 *         (issue #33): pulsaciones, rebotes, transición, intervalo mínimo,
 *         falla por cable cortado y por corto, y salida de la falla.
 *
 *  Cada prueba alimenta page_button_update() con lecturas como las del lazo
 *  principal: una combinación de los dos contactos sostenida durante un
 *  tiempo, leída cada SAMPLE_STEP_MS. Sostener una combinación N ms son N
 *  lecturas, la última a N − 1 ms de la primera: con N = 250 la falla
 *  todavía no está declarada, y con una lectura más, sí.
 */
#include "page_button.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/*! Período de lectura de las pruebas, en ms: del orden de una vuelta del
 *  lazo principal. */
#define SAMPLE_STEP_MS   1U

/*! @brief Combinaciones de los dos contactos, con su lectura (NA, NC). */
typedef enum
{
  REST,      /*!< NA alto, NC bajo */
  PRESSED,   /*!< NA bajo, NC alto */
  OPEN,      /*!< los dos altos: tránsito, rebote o cable cortado */
  SHORTED    /*!< los dos bajos: corto */
} Contacts;

/*! @brief Reloj de la prueba, en ms. */
static uint32_t now_ms;

/*! @brief Sostiene una combinación durante duration_ms, con una lectura
 *         cada SAMPLE_STEP_MS, y cuenta las pulsaciones.
 *  @return Pulsaciones aceptadas en ese tramo. */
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

/*! @brief Pulsador recién inicializado y ya armado por un reposo. */
static void start_at_rest(PageButton *button, uint32_t start_ms)
{
  now_ms = start_ms;
  page_button_init(button);
  assert(hold(button, REST, 50U) == 0U);
  assert(page_button_status(button) == PAGE_BUTTON_OK);
}

/*! @brief Una pulsación limpia cuenta una sola vez, aunque se mantenga. */
static void test_clean_press(void)
{
  PageButton button;

  start_at_rest(&button, 1000U);
  assert(hold(&button, OPEN, 3U) == 0U);        /* tránsito */
  assert(hold(&button, PRESSED, 2000U) == 1U);  /* mantenida 2 s */
  assert(hold(&button, OPEN, 3U) == 0U);
  assert(hold(&button, REST, 300U) == 0U);
  assert(hold(&button, PRESSED, 100U) == 1U);   /* la segunda también */
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
}

/*! @brief Con el botón apretado durante el arranque no cuenta nada hasta
 *         que se suelta y se vuelve a apretar. */
static void test_held_at_startup(void)
{
  PageButton button;

  now_ms = 0U;
  page_button_init(&button);
  assert(hold(&button, PRESSED, 500U) == 0U);
  assert(hold(&button, REST, 300U) == 0U);
  assert(hold(&button, PRESSED, 100U) == 1U);
}

/*! @brief Rebotes de NA al apretar y de NC al soltar: una sola pulsación.
 *
 *  Un contacto que rebota alterna entre su estado y el tránsito (los dos
 *  en alto), nunca pasa por el estado del otro contacto. */
static void test_bounces(void)
{
  PageButton button;
  unsigned presses = 0U;
  unsigned bounce;

  start_at_rest(&button, 5000U);
  presses += hold(&button, OPEN, 2U);
  for (bounce = 0U; bounce < 8U; bounce++)       /* NA rebota al cerrar */
  {
    presses += hold(&button, PRESSED, 1U);
    presses += hold(&button, OPEN, 1U);
  }
  /* Más que el intervalo mínimo: los rebotes al soltar no los tapa el
     intervalo, los descarta el rearme en reposo. */
  presses += hold(&button, PRESSED, 2U * PAGE_BUTTON_MIN_INTERVAL_MS);
  for (bounce = 0U; bounce < 8U; bounce++)       /* NA rebota al abrir */
  {
    presses += hold(&button, OPEN, 1U);
    presses += hold(&button, PRESSED, 1U);
  }
  presses += hold(&button, OPEN, 2U);
  for (bounce = 0U; bounce < 8U; bounce++)       /* NC rebota al cerrar */
  {
    presses += hold(&button, REST, 1U);
    presses += hold(&button, OPEN, 1U);
  }
  presses += hold(&button, REST, 300U);
  assert(presses == 1U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
}

/*! @brief Pulsaciones rápidas: cuentan las separadas 200 ms o más de la
 *         última aceptada, como el antirrebote de B1. */
static void test_minimum_interval(void)
{
  PageButton button;
  unsigned presses = 0U;
  unsigned index;

  start_at_rest(&button, 0U);
  for (index = 0U; index < 6U; index++)          /* cada 100 ms */
  {
    presses += hold(&button, PRESSED, 50U);
    presses += hold(&button, REST, 50U);
  }
  /* Aceptadas en 50, 250 y 450 ms; las de 150, 350 y 550, no. */
  assert(presses == 3U);

  start_at_rest(&button, 0U);
  presses = 0U;
  for (index = 0U; index < 5U; index++)          /* cada 300 ms */
  {
    presses += hold(&button, PRESSED, 80U);
    presses += hold(&button, REST, 220U);
  }
  assert(presses == 5U);
}

/*! @brief Un tránsito lento, con los dos en alto menos de 250 ms, no es
 *         falla y la pulsación cuenta. */
static void test_slow_transition(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, PRESSED, 100U) == 1U);
}

/*! @brief Cable cortado: los dos en alto 250 ms son falla; mientras dura
 *         no cuenta ninguna pulsación, y se sale con 250 ms de reposo. */
static void test_open_fault(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, OPEN, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
  assert(button.fault_count == 1U);

  /* En falla, una pulsación no cuenta, tampoco con un reposo corto antes,
     como el de un cable flojo que hace contacto por momentos. */
  assert(hold(&button, PRESSED, 100U) == 0U);
  assert(hold(&button, REST, 100U) == 0U);
  assert(hold(&button, PRESSED, 100U) == 0U);
  assert(hold(&button, OPEN, 5000U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);

  /* El reposo tiene que ser continuo: uno cortado no saca de la falla. */
  assert(hold(&button, REST, PAGE_BUTTON_RECOVERY_MS) == 0U);
  assert(hold(&button, OPEN, 1U) == 0U);
  assert(hold(&button, REST, PAGE_BUTTON_RECOVERY_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
  assert(hold(&button, REST, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(button.fault_count == 1U);

  /* Sale armado: la próxima pulsación cuenta. */
  assert(hold(&button, PRESSED, 100U) == 1U);
}

/*! @brief Corto: los dos en bajo 250 ms son falla, aun en medio de una
 *         pulsación, y la pulsación en curso no cuenta. */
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

  /* NC en corto a GND: apretar lleva a los dos en bajo, y es falla. */
  assert(hold(&button, SHORTED, PAGE_BUTTON_FAULT_MS + 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_SHORT);
  assert(button.fault_count == 2U);
}

/*! @brief Una falla puede pasar de abierta a corto sin volver al reposo. */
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

/*! @brief Cada cable cortado, como lo vería el firmware.
 *
 *  - Común o NC cortados: los dos en alto con el botón suelto, falla
 *    abierta a los 250 ms.
 *  - NA cortado: con el botón suelto los contactos están como en reposo;
 *    una pulsación corta no avanza la página ni declara falla, y una
 *    mantenida más de 250 ms sí la declara. */
static void test_cut_wires(void)
{
  PageButton button;

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, 1000U) == 0U);      /* común o NC cortado */
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);

  start_at_rest(&button, 0U);
  assert(hold(&button, OPEN, 150U) == 0U);       /* NA cortado, toque */
  assert(hold(&button, REST, 300U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, OPEN, 400U) == 0U);       /* NA cortado, mantenido */
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
}

/*! @brief Las cuentas de tiempo valen a través del desborde de 2^32 ms. */
static void test_tick_wraparound(void)
{
  PageButton button;

  start_at_rest(&button, UINT32_MAX - 120U);
  assert(hold(&button, PRESSED, 50U) == 1U);     /* cruza el desborde */
  assert(hold(&button, REST, 50U) == 0U);
  assert(hold(&button, PRESSED, 50U) == 0U);     /* a 100 ms: rechazada */
  assert(hold(&button, REST, 150U) == 0U);
  assert(hold(&button, PRESSED, 50U) == 1U);     /* a 300 ms */

  start_at_rest(&button, UINT32_MAX - 100U);
  assert(hold(&button, OPEN, PAGE_BUTTON_FAULT_MS) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  assert(hold(&button, OPEN, 1U) == 0U);
  assert(page_button_status(&button) == PAGE_BUTTON_FAULT_OPEN);
}

/*! @brief Lecturas irregulares, como las de un lazo con vueltas largas: el
 *         resultado no depende de leer cada milisegundo. */
static void test_irregular_sampling(void)
{
  PageButton button;
  unsigned presses = 0U;

  now_ms = 0U;
  page_button_init(&button);
  presses += page_button_update(&button, true, false, now_ms) ? 1U : 0U;
  now_ms += 25U;                                  /* vuelta larga */
  presses += page_button_update(&button, false, true, now_ms) ? 1U : 0U;
  now_ms += 11U;
  presses += page_button_update(&button, false, true, now_ms) ? 1U : 0U;
  now_ms += 30U;
  presses += page_button_update(&button, true, true, now_ms) ? 1U : 0U;
  now_ms += 240U;                                 /* lectura sola, larga */
  presses += page_button_update(&button, true, true, now_ms) ? 1U : 0U;
  assert(presses == 1U);
  assert(page_button_status(&button) == PAGE_BUTTON_OK);
  now_ms += 10U;                                  /* 250 ms en tránsito */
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
