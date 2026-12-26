/*! @file display_tft.c
 *  @brief ESP: Unión entre la cadena de medición y el display TFT ILI9341.
 * ENG: Link between the measurement chain and the ILI9341 TFT display.
 */
#include "display_tft.h"

#include "display_adapter.h"
#include "ili9341.h"
#include "main.h"
#include "medidas.h"
#include "medidas_adaptador.h"
#include "page_button.h"
#include "telemetry.h"
#include "tft_pantallas.h"
#include "tft_platform.h"

#include <string.h>

/* ESP: La página 3 recibe del adaptador los mismos armónicos de la corriente
 * que publica main.c (issue #31).
 * ENG: Page 3 receives from the adapter the same current harmonics published by main.c. */
_Static_assert(DISPLAY_HARMONIC_FIRST == MEDIDAS_ARMONICO_PRIMERO,
               "primer armonico distinto en display_adapter.h y medidas.h");
_Static_assert(DISPLAY_HARMONIC_COUNT == MEDIDAS_ARMONICOS,
               "cantidad de armonicos distinta en display_adapter.h y medidas.h");

/* ESP: `medidas_adaptador` duplica las banderas de `telemetry.h` para no
 * arrastrar el HAL y poder probarse en host. Este archivo incluye los dos
 * encabezados, así que es el lugar donde verificar que la duplicación no se
 * haya desincronizado.
 * ENG: `medidas_adaptador` duplicates the flags of `telemetry.h` to avoid the HAL and be tested on
 * the host. This file includes both headers, so the duplication is checked here. */
_Static_assert(MEDIDAS_FLAG_VOLTAGE_CLIPPED == MEAS_FLAG_VOLTAGE_CLIPPED,
               "MEDIDAS_FLAG_VOLTAGE_CLIPPED difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_CURRENT_CLIPPED == MEAS_FLAG_CURRENT_CLIPPED,
               "MEDIDAS_FLAG_CURRENT_CLIPPED difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_ADC_DISCONTINUITY == MEAS_FLAG_ADC_DISCONTINUITY,
               "MEDIDAS_FLAG_ADC_DISCONTINUITY difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_CALIBRATION_IDENTITY ==
                   MEAS_FLAG_CALIBRATION_IDENTITY,
               "MEDIDAS_FLAG_CALIBRATION_IDENTITY difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_PHASE_UNCALIBRATED == MEAS_FLAG_PHASE_UNCALIBRATED,
               "MEDIDAS_FLAG_PHASE_UNCALIBRATED difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_VOLTAGE_THD_INVALID ==
                   MEAS_FLAG_VOLTAGE_THD_INVALID,
               "MEDIDAS_FLAG_VOLTAGE_THD_INVALID difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_CURRENT_THD_INVALID ==
                   MEAS_FLAG_CURRENT_THD_INVALID,
               "MEDIDAS_FLAG_CURRENT_THD_INVALID difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_FUNDAMENTAL_INVALID ==
                   MEAS_FLAG_FUNDAMENTAL_INVALID,
               "MEDIDAS_FLAG_FUNDAMENTAL_INVALID difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_RANGE_UNSTABLE == MEAS_FLAG_RANGE_UNSTABLE,
               "MEDIDAS_FLAG_RANGE_UNSTABLE difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_VOLTAGE_OVER_RANGE == MEAS_FLAG_VOLTAGE_OVER_RANGE,
               "MEDIDAS_FLAG_VOLTAGE_OVER_RANGE difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_CLOCK_HSI_FALLBACK == MEAS_FLAG_CLOCK_HSI_FALLBACK,
               "MEDIDAS_FLAG_CLOCK_HSI_FALLBACK difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_VOLTAGE_RANGE_MASK == MEAS_FLAG_VOLTAGE_RANGE_MASK,
               "MEDIDAS_FLAG_VOLTAGE_RANGE_MASK difiere de telemetry.h");
_Static_assert(MEDIDAS_FLAG_INVALID == MEAS_FLAG_INVALID,
               "MEDIDAS_FLAG_INVALID difiere de telemetry.h");

/* ESP: Registro de bits. Las verificaciones de arriba comparan los bits que el
 * adaptador conoce; ésta impide que telemetry.h defina uno que el adaptador
 * no conoce. Sin ella, el bit nuevo llegaría a la pantalla como desconocido
 * y la dejaría entera en guiones, y eso se descubriría recién en el banco.
 * Al agregar un bit: definirlo en telemetry.h y sumarlo a
 * MEAS_FLAG_DEFINED_MASK, duplicarlo en medidas_adaptador.h, sumarlo a
 * MEDIDAS_FLAGS_REGISTRADAS (y a MEDIDAS_FLAGS_CAUSAS si invalida algo),
 * agregar su _Static_assert de arriba y documentarlo en PROTOCOL.md.
 * ENG: Register of bits. The checks above compare the bits known by the adapter; this one prevents
 * telemetry.h from defining an unknown bit, which would turn the whole screen into dashes.
 * To add a bit: define it in telemetry.h and in MEAS_FLAG_DEFINED_MASK, duplicate it in
 * medidas_adaptador.h, add it to MEDIDAS_FLAGS_REGISTRADAS (and to MEDIDAS_FLAGS_CAUSAS if it
 * invalidates something), add its _Static_assert above and document it in PROTOCOL.md. */
_Static_assert(MEAS_FLAG_DEFINED_MASK == MEDIDAS_FLAGS_REGISTRADAS,
               "hay bits de flags definidos en telemetry.h que el adaptador "
               "de la pantalla no registra, o al reves: ver "
               "MEDIDAS_FLAGS_REGISTRADAS en medidas_adaptador.h");

static bool display_ready;
/* ESP: Pulsador externo de cambio de página (issue #33). | ENG: External page button. */
static PageButton page_button;
static uint32_t tick_last_ms;

/*! @brief ESP: Copia el resultado de la telemetría a la vista del adaptador.
 *  @param measurement Resultado publicado por la cadena de medición.
 *  @param quality Calidad de la misma ventana que sólo usa la pantalla.
 *  @param view Vista plana que consume `medidas_adaptador`.
 * ENG: Copies the telemetry result to the view of the adapter.
 * measurement: result published by the measurement chain. quality: quality of the same window, used
 * only by the display. view: flat view used by `medidas_adaptador`.
 */
static void load_view(const TelemetryPowerMeasurement *measurement,
                      const DisplayPowerQuality *quality,
                      MeasurementView *view)
{
  view->voltage_ac_rms_v = measurement->voltage_ac_rms_v;
  view->current_ac_rms_a = measurement->current_ac_rms_a;
  view->frequency_hz = measurement->frequency_hz;
  view->active_power_w = measurement->active_power_w;
  view->apparent_power_va = measurement->apparent_power_va;
  view->power_factor = measurement->power_factor;
  view->voltage_thd = measurement->voltage_thd;
  view->current_thd = measurement->current_thd;
  view->fundamental_reactive_power_var =
      measurement->fundamental_reactive_power_var;
  view->distortion_power_var = measurement->distortion_power_var;
  view->flags = measurement->flags;
  view->fundamental_power_factor = quality->fundamental_power_factor;
  view->voltage_crest_factor = quality->voltage_crest_factor;
  view->current_crest_factor = quality->current_crest_factor;
  memcpy(view->current_harmonic_ratio, quality->current_harmonic_ratio,
         sizeof(view->current_harmonic_ratio));
}

/*! @brief ESP: Lee el pulsador externo y le pasa su estado al pie.
 *  @return true si corresponde cambiar de página.
 *
 *  Sondeo, no interrupción: son un acceso a GPIOB->IDR por vuelta del lazo,
 *  así que no toca las prioridades del ADC ni del DMA, y la falla del
 *  cable, que es un estado y no un flanco, se ve igual. Una pulsación dura
 *  más de 50 ms y una vuelta del lazo, unos pocos ms (issue #33).
 * ENG: Reads the external button and passes its state to the footer. Returns true if the page must
 * change.
 * Polling, not interrupt: one access to GPIOB->IDR per iteration, which does not touch the ADC or
 * DMA priorities. A press lasts more than 50 ms and an iteration a few ms.
 */
static bool button_pressed(void)
{
  bool na_high;
  bool nc_high;
  bool pressed;

  tft_platform_read_button(&na_high, &nc_high);
  pressed = page_button_update(&page_button, na_high, nc_high, HAL_GetTick());
  pantallas_set_pulsador(page_button_status(&page_button));
  return pressed;
}

bool display_tft_ready(void)
{
  return display_ready;
}

/*! @brief ESP: Inicializa el SPI, el panel y las páginas del instrumento.
 *  @return true si el display quedó listo para dibujar.
 *
 *  Reemplaza el enganche `__weak` de `display_adapter.c`. Se ejecuta desde
 *  `display_adapter_init()`, antes de `adc_acquisition_start()`, así que el
 *  dibujado completo de la plantilla todavía es gratis: no hay muestras que
 *  perder.
 * ENG: Initializes the SPI, the panel and the pages. Returns true if the display is ready.
 * It replaces the `__weak` hook of `display_adapter.c`. It runs before `adc_acquisition_start()`,
 * so drawing the whole template costs no samples.
 */
bool display_platform_init(void)
{
  ili9341_t *lcd;

  display_ready = false;
  page_button_init(&page_button);

  /* ESP: Vencido desde el arranque, para que la primera iteracion del lazo
     refresque sin esperar. Si no, el primer refresco llega 250 ms despues y
     la adquisicion ya cerro su primera ventana a los 200 ms: el estado
     ADQ:INIT con todos los campos en guiones no se alcanza a ver nunca, que
     es lo que paso en el ensayo B7.
     ENG: Expired since start-up, so that the first iteration refreshes at once. Otherwise the first
     refresh comes after 250 ms, the first window has already closed at 200 ms and the ADQ:INIT
     state is never seen. */
  tick_last_ms = HAL_GetTick() - DISPLAY_TFT_TICK_MS;

  medidas_adaptador_reset();

  if (tft_platform_init() != HAL_OK)
  {
    return false;
  }

  lcd = ili9341_new(tft_platform_spi(),
                    TFT_PLATFORM_RST_PORT, TFT_PLATFORM_RST_PIN,
                    TFT_PLATFORM_CS_PORT, TFT_PLATFORM_CS_PIN,
                    TFT_PLATFORM_DC_PORT, TFT_PLATFORM_DC_PIN,
                    isoPortrait,
                    NULL, 0U, NULL, 0U,
                    itsNotSupported, itnNONE);
  if (lcd == NULL)
  {
    return false;
  }

  pantallas_init(lcd);
  display_ready = true;
  return true;
}

/*! @brief ESP: Publica un resultado nuevo en el adaptador de medidas.
 *  @param snapshot Resultado más reciente de la cadena de medición.
 *  @return true si el resultado quedó aceptado, false para reintentar.
 *
 *  Reemplaza el enganche `__weak` de `display_adapter.c`. No toca el SPI:
 *  sólo convierte y publica, de modo que el lazo principal no se bloquea.
 *  El dibujado ocurre después, en `display_tft_poll()`.
 *
 *  Acepta SIEMPRE, incluso con un redibujado de página en curso. Pedir el
 *  reintento mientras la página se redibuja parecía prudente, pero publicar
 *  sólo escribe RAM: no dibuja nada. Y tenía una consecuencia: el adaptador
 *  guarda un único resultado, así que si durante el redibujado cerraban dos
 *  ventanas, la primera se perdía sin llegar nunca a `medidas_adaptador`. Con
 *  eso se perdía también su alarma, que es justamente lo que la retención de
 *  alarmas tiene que poder acumular.
 * ENG: Publishes a new result in the measurement adapter. Returns true if it was accepted.
 * It replaces the `__weak` hook of `display_adapter.c`. It does not use the SPI: it only converts
 * and publishes; `display_tft_poll()` draws later.
 * It ALWAYS accepts, even during a page redraw. Otherwise, if two windows closed during the redraw,
 * the first one and its alarm would be lost.
 */
bool display_platform_present(const DisplayMeasurementSnapshot *snapshot)
{
  MeasurementView view;

  if (snapshot == NULL)
  {
    return true;
  }
  if (!display_ready)
  {
    /* ESP: Sin display no hay nada que reintentar: se acepta el resultado para
       que el adaptador no quede reintentando para siempre.
       ENG: Without a display there is nothing to retry: the result is accepted so that the adapter
       does not retry forever. */
    return true;
  }

  load_view(&snapshot->measurement, &snapshot->quality, &view);
  medidas_adaptador_publish(&view, HAL_GetTick());
  return true;
}

void display_tft_poll(void)
{
  medidas_t measurements;
  uint32_t now_ms;

  if (!display_ready)
  {
    return;
  }

  if (button_pressed())
  {
    pantallas_siguiente();
  }

  /* ESP: Una sola etapa por iteración: entre una y otra el lazo vuelve a drenar
     los bloques del ADC y a mantener la UART transmitiendo. Sin cambio de
     página pendiente, la etapa es una barra de armónicos de la página 3
     (issue #31): nunca las dos en la misma vuelta.
     ENG: A single stage per iteration, so that the loop serves the ADC blocks and the UART in
     between. Without a pending page change, the stage is one harmonic bar of page 3: never both in
     the same iteration. */
  if (pantallas_dibujo_pendiente())
  {
    pantallas_avanzar_dibujo();
  }
  else if (pantallas_barras_pendientes())
  {
    pantallas_avanzar_barras();
  }

  /* ESP: Sin return: el refresco sigue corriendo durante el redibujado. Con la
     página a medio dibujar, pantallas_tick() sólo toca la barra de estado,
     que vive fuera del área de contenido, así que una alarma no espera a
     que el redibujado termine para verse. Son como máximo 36 celdas de
     7x10 sobre la etapa de esta misma iteración: las 19 de la barra de
     estado y el indicador de página, más las 4 del indicador de rango y
     las 13 del estado del pulsador, en el pie, que vive fuera del área de
     contenido por la misma razón.
     ENG: No return: the refresh continues during the redraw. With the page half drawn,
     pantallas_tick() only touches the status bar and the footer, at most 36 cells of 7x10, so an
     alarm does not wait for the end of the redraw. */
  now_ms = HAL_GetTick();
  if ((uint32_t)(now_ms - tick_last_ms) < DISPLAY_TFT_TICK_MS)
  {
    return;
  }
  tick_last_ms = now_ms;

  /* ESP: El estado se consulta en cada refresco, aunque no haya llegado un
     resultado nuevo: es así como la pantalla refleja que dejaron de
     llegar.
     ENG: The state is read in every refresh, even without a new result: that is how the display
     shows that results stopped arriving. */
  medidas_adaptador_state(now_ms, &measurements);
  pantallas_tick(&measurements);
}
