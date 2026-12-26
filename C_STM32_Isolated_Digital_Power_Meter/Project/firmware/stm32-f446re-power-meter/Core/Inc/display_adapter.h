#ifndef DISPLAY_ADAPTER_H_
#define DISPLAY_ADAPTER_H_

#include "telemetry.h"

#include <stdbool.h>
#include <stdint.h>

/*! @brief Armónicos de la corriente que muestra la página 3: del 2 al 15. */
#define DISPLAY_HARMONIC_FIRST  2U
#define DISPLAY_HARMONIC_COUNT 14U

/*! @brief Calidad de una ventana que sólo usa la pantalla (issue #31).
 *
 *  No viaja en el MSG_POWER_MEASUREMENTS, que sigue en la versión 2: llevarla
 *  al visor es la segunda etapa del #31. Las banderas de la medición dicen si
 *  cada magnitud se puede mostrar.
 */
typedef struct
{
  float current_harmonic_ratio[DISPLAY_HARMONIC_COUNT]; /*!< h/h1 de I. */
  float fundamental_power_factor;  /*!< cos phi1. */
  float voltage_crest_factor;      /*!< Pico sobre RMS; 0 sin señal. */
  float current_crest_factor;      /*!< Pico sobre RMS; 0 sin señal. */
} DisplayPowerQuality;

typedef struct
{
  TelemetryPowerMeasurement measurement;
  DisplayPowerQuality quality;
  uint32_t timestamp_us;
  uint32_t generation;
} DisplayMeasurementSnapshot;

bool display_adapter_init(void);
/*! @brief Publica una ventana para la pantalla. `quality` puede ser NULL:
 *         la pantalla la recibe no disponible (ver
 *         display_power_quality_unavailable()). */
void display_adapter_publish(const TelemetryPowerMeasurement *measurement,
                             const DisplayPowerQuality *quality,
                             uint32_t timestamp_us);
/*! @brief Deja la calidad no disponible: todo no finito, que el adaptador de
 *         medidas pasa a guiones. Es lo que recibe la pantalla de una
 *         ventana sin calidad; en cero, cos phi1 y los armónicos se leerían
 *         como valores si las banderas dijeran que valen. */
void display_power_quality_unavailable(DisplayPowerQuality *quality);
void display_adapter_poll(void);
bool display_adapter_get_snapshot(DisplayMeasurementSnapshot *snapshot);

/*
 * Integration hooks for the TFT driver. Replace these weak implementations
 * in the colleague's display module. Both functions run from the main loop,
 * never from an interrupt. display_platform_present() must return quickly;
 * return false while the display/DMA is busy so the adapter can retry.
 */
bool display_platform_init(void);
bool display_platform_present(const DisplayMeasurementSnapshot *snapshot);

#endif /* DISPLAY_ADAPTER_H_ */
