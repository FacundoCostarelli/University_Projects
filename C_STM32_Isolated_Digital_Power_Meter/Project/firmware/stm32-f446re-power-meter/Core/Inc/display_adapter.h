#ifndef DISPLAY_ADAPTER_H_
#define DISPLAY_ADAPTER_H_

#include "telemetry.h"

#include <stdbool.h>
#include <stdint.h>

/*! @brief ESP: Armónicos de la corriente que muestra la página 3: del 2 al 15.
 * ENG: Current harmonics shown on page 3: from 2 to 15. */
#define DISPLAY_HARMONIC_FIRST  2U
#define DISPLAY_HARMONIC_COUNT 14U

/*! @brief ESP: Calidad de una ventana que sólo usa la pantalla (issue #31).
 *
 *  No viaja en el MSG_POWER_MEASUREMENTS, que sigue en la versión 2: llevarla
 *  al visor es la segunda etapa del #31. Las banderas de la medición dicen si
 *  cada magnitud se puede mostrar.
 * ENG: Quality data of a window used only by the display.
 * It does not travel in MSG_POWER_MEASUREMENTS, which stays in version 2. The measurement flags
 * tell whether each quantity can be shown.
 */
typedef struct
{
  float current_harmonic_ratio[DISPLAY_HARMONIC_COUNT]; /*!< ESP: h/h1 de I. | ENG: h/h1 of I. */
  float fundamental_power_factor;  /*!< ESP: cos phi1. | ENG: cos phi1. */
  float voltage_crest_factor;      /*!< ESP: Pico sobre RMS; 0 sin señal. | ENG: Peak over RMS; 0 without signal. */
  float current_crest_factor;      /*!< ESP: Pico sobre RMS; 0 sin señal. | ENG: Peak over RMS; 0 without signal. */
} DisplayPowerQuality;

typedef struct
{
  TelemetryPowerMeasurement measurement;
  DisplayPowerQuality quality;
  uint32_t timestamp_us;
  uint32_t generation;
} DisplayMeasurementSnapshot;

bool display_adapter_init(void);
/*! @brief ESP: Publica una ventana para la pantalla. `quality` puede ser NULL:
 *         la pantalla la recibe no disponible (ver
 *         display_power_quality_unavailable()).
 * ENG: Publishes a window for the display. `quality` can be NULL: the display receives it as not
 * available (see display_power_quality_unavailable()). */
void display_adapter_publish(const TelemetryPowerMeasurement *measurement,
                             const DisplayPowerQuality *quality,
                             uint32_t timestamp_us);
/*! @brief ESP: Deja la calidad no disponible: todo no finito, que el adaptador de
 *         medidas pasa a guiones. Es lo que recibe la pantalla de una
 *         ventana sin calidad; en cero, cos phi1 y los armónicos se leerían
 *         como valores si las banderas dijeran que valen.
 * ENG: Sets the quality as not available: all values non-finite, which the measurement adapter
 * turns into dashes. With zeros, cos phi1 and the harmonics would look like real values. */
void display_power_quality_unavailable(DisplayPowerQuality *quality);
void display_adapter_poll(void);
bool display_adapter_get_snapshot(DisplayMeasurementSnapshot *snapshot);

/*
 * ENG: Integration hooks for the TFT driver. Replace these weak implementations
 * in the colleague's display module. Both functions run from the main loop,
 * never from an interrupt. display_platform_present() must return quickly;
 * return false while the display/DMA is busy so the adapter can retry.
 * ESP: Puntos de integración del driver del TFT. El módulo de pantalla reemplaza estas
 * implementaciones débiles. Ambas funciones corren desde el lazo principal, nunca desde una
 * interrupción. display_platform_present() tiene que volver rápido; devuelve false mientras el
 * display o el DMA estén ocupados para que el adaptador reintente.
 */
bool display_platform_init(void);
bool display_platform_present(const DisplayMeasurementSnapshot *snapshot);

#endif /* DISPLAY_ADAPTER_H_ */
