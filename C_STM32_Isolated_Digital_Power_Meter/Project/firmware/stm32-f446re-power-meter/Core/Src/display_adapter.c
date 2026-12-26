#include "display_adapter.h"

#include "stm32f4xx_hal.h"

#include <math.h>
#include <string.h>

#define DISPLAY_REFRESH_PERIOD_MS 100U

static DisplayMeasurementSnapshot latest_snapshot;
static bool snapshot_available;
static uint32_t published_generation;
static uint32_t displayed_generation;
static uint32_t last_refresh_ms;

__weak bool display_platform_init(void)
{
  /* ESP: Punto de enganche: acá va la inicialización del TFT. | ENG: Wrapper point: call the colleague's TFT initialization here. */
  return true;
}

__weak bool display_platform_present(
    const DisplayMeasurementSnapshot *snapshot)
{
  /* ESP: Punto de enganche: acá se pasan los campos de snapshot->measurement al driver del TFT. | ENG: Wrapper point: pass snapshot->measurement fields to the TFT driver. */
  (void)snapshot;
  return true;
}

bool display_adapter_init(void)
{
  memset(&latest_snapshot, 0, sizeof(latest_snapshot));
  snapshot_available = false;
  published_generation = 0U;
  displayed_generation = 0U;
  last_refresh_ms = HAL_GetTick() - DISPLAY_REFRESH_PERIOD_MS;
  return display_platform_init();
}

void display_adapter_publish(const TelemetryPowerMeasurement *measurement,
                             const DisplayPowerQuality *quality,
                             uint32_t timestamp_us)
{
  if (measurement == NULL)
  {
    return;
  }
  latest_snapshot.measurement = *measurement;
  if (quality != NULL)
  {
    latest_snapshot.quality = *quality;
  }
  else
  {
    display_power_quality_unavailable(&latest_snapshot.quality);
  }
  latest_snapshot.timestamp_us = timestamp_us;
  latest_snapshot.generation = ++published_generation;
  snapshot_available = true;
}

void display_power_quality_unavailable(DisplayPowerQuality *quality)
{
  uint32_t index;

  if (quality == NULL)
  {
    return;
  }
  quality->fundamental_power_factor = NAN;
  quality->voltage_crest_factor = NAN;
  quality->current_crest_factor = NAN;
  for (index = 0U; index < DISPLAY_HARMONIC_COUNT; index++)
  {
    quality->current_harmonic_ratio[index] = NAN;
  }
}

bool display_adapter_get_snapshot(DisplayMeasurementSnapshot *snapshot)
{
  if ((snapshot == NULL) || !snapshot_available)
  {
    return false;
  }
  *snapshot = latest_snapshot;
  return true;
}

void display_adapter_poll(void)
{
  DisplayMeasurementSnapshot snapshot;
  uint32_t now_ms;

  if (!snapshot_available ||
      (displayed_generation == published_generation))
  {
    return;
  }
  now_ms = HAL_GetTick();
  if ((uint32_t)(now_ms - last_refresh_ms) < DISPLAY_REFRESH_PERIOD_MS)
  {
    return;
  }
  snapshot = latest_snapshot;
  if (display_platform_present(&snapshot))
  {
    displayed_generation = snapshot.generation;
    last_refresh_ms = now_ms;
  }
}
