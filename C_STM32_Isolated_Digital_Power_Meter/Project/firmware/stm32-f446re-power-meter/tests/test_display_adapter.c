/*! @file test_display_adapter.c
 *  @brief ESP: Pruebas en host del snapshot que display_adapter le pasa a la
 *         pantalla: la calidad de la página 3 (issue #31).
 *
 *  Una ventana sin calidad no puede llegar a la página 3 como cos phi1 de
 *  0,000 y armónicos de 0 %: si las banderas dijeran que la fundamental y el
 *  THD valen, la pantalla mostraría números plausibles y falsos. Llega no
 *  finita, y el adaptador de medidas la pasa a guiones (revisión del
 *  PR #32).
 * ENG: Host tests of the snapshot that display_adapter gives to the display: the quality data of
 * page 3.
 * A window without quality data must not reach page 3 as cos phi1 of 0.000 and harmonics of 0 %: it
 * arrives as non-finite values, which become dashes.
 */
#include "display_adapter.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/*! @brief ESP: Reloj de milisegundos que lee display_adapter.c.
 * ENG: Millisecond clock read by display_adapter.c. */
static uint32_t ahora_ms;

uint32_t HAL_GetTick(void)
{
  return ahora_ms;
}

/*! @brief ESP: Comprueba que toda la calidad de la página 3 sea no finita.
 * ENG: Checks that all the quality data of page 3 are non-finite. */
static void assert_no_disponible(const DisplayPowerQuality *quality)
{
  unsigned i;

  assert(!isfinite(quality->fundamental_power_factor));
  assert(!isfinite(quality->voltage_crest_factor));
  assert(!isfinite(quality->current_crest_factor));
  for (i = 0U; i < DISPLAY_HARMONIC_COUNT; i++)
  {
    assert(!isfinite(quality->current_harmonic_ratio[i]));
  }
}

/*! @brief ESP: La calidad publicada llega tal cual; sin calidad, no finita.
 * ENG: The published quality arrives unchanged; without quality, non-finite. */
static void test_publicar_con_y_sin_calidad(void)
{
  TelemetryPowerMeasurement measurement;
  DisplayPowerQuality quality;
  DisplayMeasurementSnapshot snapshot;

  memset(&measurement, 0, sizeof(measurement));
  memset(&quality, 0, sizeof(quality));
  quality.fundamental_power_factor = 0.986f;
  quality.voltage_crest_factor = 1.414f;
  quality.current_crest_factor = 1.6f;
  quality.current_harmonic_ratio[1] = 0.07f;

  assert(display_adapter_init());
  display_adapter_publish(&measurement, &quality, 1000U);
  assert(display_adapter_get_snapshot(&snapshot));
  assert(memcmp(&snapshot.quality, &quality, sizeof(quality)) == 0);

  display_adapter_publish(&measurement, NULL, 2000U);
  assert(display_adapter_get_snapshot(&snapshot));
  assert_no_disponible(&snapshot.quality);
}

/*! @brief ESP: main.c usa la misma función cuando la ventana no trae calidad.
 * ENG: main.c uses the same function when the window has no quality data. */
static void test_calidad_no_disponible(void)
{
  DisplayPowerQuality quality;

  memset(&quality, 0, sizeof(quality));
  display_power_quality_unavailable(&quality);
  assert_no_disponible(&quality);
  display_power_quality_unavailable(NULL);
}

int main(void)
{
  test_publicar_con_y_sin_calidad();
  test_calidad_no_disponible();
  printf("test_display_adapter: todas las comprobaciones pasaron\n");
  return 0;
}
