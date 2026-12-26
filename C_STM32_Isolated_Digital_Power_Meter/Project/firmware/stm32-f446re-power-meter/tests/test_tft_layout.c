/*! @file test_tft_layout.c
 *  @brief ESP: Pruebas en host de la geometría y el redibujado de las páginas.
 *
 *  Usa el sustituto de `tests/host_stubs` para registrar qué celdas dibujaría
 *  el display, sin hardware. Verifica lo que una prueba en placa no puede
 *  comprobar de forma exhaustiva: que todo entre en los 240x320 del panel,
 *  que ningún campo pise a otro ni a un rótulo con los anchos nuevos, que el
 *  redibujado parcial no transmita celdas que no cambiaron, que un valor
 *  inválido se vea con guiones y nunca como número, y que **ninguna etapa
 *  del redibujado de página pase del presupuesto de píxeles**, que es la
 *  propiedad que impide que un cambio de página le robe ancho de banda a la
 *  telemetría (ver el encabezado de `tft_pantallas.h`).
 * ENG: Host tests of the geometry and redraw of the pages.
 * It uses the stub of `tests/host_stubs` to record which cells the display would draw. It checks
 * that everything fits in the 240x320 panel, that no field overlaps another field or label, that
 * the partial redraw sends no unchanged cells, that an invalid value is shown as dashes, and that
 * **no stage of the page redraw exceeds the pixel budget**, which keeps page changes from taking
 * bandwidth from the telemetry.
 */
#include "ili9341_stub.h"
#include "medidas.h"
#include "medidas_adaptador.h"
#include "tft_barras.h"
#include "tft_pantallas.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/*! @brief ESP: Tope de píxeles de un tick de refresco, el caso en que las once
 *         magnitudes cambian a la vez (por ejemplo al pasar todas a
 *         guiones). No se reparte en etapas porque un tick así es raro y
 *         aislado, pero tiene que quedar holgadamente por debajo de los
 *         12,8 ms de un bloque del ADC: 14000 píxeles son 5,3 ms.
 * ENG: Pixel limit of a refresh tick when all eleven quantities change at once. It is not split
 * into stages because it is rare, but it must be well below the 12.8 ms of an ADC block: 14000
 * pixels are 5.3 ms. */
#define TICK_PIXELES_MAX   14000U

/*! @brief ESP: Primera fila del pie: todo lo que cae en ella o debajo es pie.
 * ENG: First row of the footer. */
#define PIE_Y   (PANTALLAS_CONTENIDO_Y + PANTALLAS_CONTENIDO_H)

/*! @brief ESP: Columna y ancho del estado del pulsador en el pie (issue #33).
 * ENG: Column and width of the button state in the footer. */
#define PULSADOR_X        146U
#define PULSADOR_CELDAS   13U

/*! @brief ESP: Capacidad del acumulado de celdas del pie de `test_pie`.
 * ENG: Capacity of the footer cells of `test_pie`. */
#define PIE_CELDAS_MAX   64U

static ili9341_t panel;

/*! @brief ESP: Medidas coherentes y válidas de una carga de 230 V y 1.224 A.
 * ENG: Consistent and valid measurements of a 230 V, 1.224 A load. */
static medidas_t medidas_nominales(void)
{
  medidas_t m;

  memset(&m, 0, sizeof(m));
  m.v_rms_mv = 230100;
  m.i_rms_ma = 1224;
  m.p_mw = 281400;
  m.q_mvar = 53600;
  m.s_mva = 281600;
  m.d_mvar = 12500;
  m.fp_x1000 = 982;
  m.fp_tipo = MED_FP_INDUCTIVO;
  m.f_hz_x100 = 5002;
  m.thd_u_x10 = 24;
  m.thd_i_x10 = 87;
  m.adq = MED_ADQ_RUN;
  m.cal = MED_CAL_PEND;
  m.rango = MED_RANGO_10V;
  m.alarma_sat = MED_ALARMA_SIN_DETECTOR;
  m.alarma_clip = MED_ALARMA_INACTIVA;
  m.alarma_perdida = MED_ALARMA_INACTIVA;
  m.alarma_sobre_rango = MED_ALARMA_INACTIVA;
  m.validez.v_rms = true;
  m.validez.i_rms = true;
  m.validez.p = true;
  m.validez.q = true;
  m.validez.s = true;
  m.validez.d = true;
  m.validez.fp = true;
  m.validez.f = true;
  m.validez.thd_u = true;
  m.validez.thd_i = true;
  m.validez.q_con_signo = true;
  /* ESP: Página 3 (issue #31): el 8,7 % de THDi sale del h3 y el h5.
   * ENG: Page 3: the 8.7 % of THDi comes from h3 and h5. */
  m.fp1_x1000 = 986;
  m.fc_u_x100 = 141;
  m.fc_i_x100 = 160;
  m.armonicos_i_x10[1] = 70;     /* ESP: h3: 7,0 % | ENG: h3: 7.0 % */
  m.armonicos_i_x10[3] = 50;     /* ESP: h5: 5,0 % | ENG: h5: 5.0 % */
  m.validez.fp1 = true;
  m.validez.fc_u = true;
  m.validez.fc_i = true;
  m.validez.armonicos_i = true;
  return m;
}

/*! @brief ESP: Medidas en el fondo de escala del instrumento.
 * ENG: Measurements at the full scale of the instrument. */
static medidas_t medidas_fondo_de_escala(void)
{
  medidas_t m = medidas_nominales();

  m.rango = MED_RANGO_220V; /* ESP: el rotulo de rango mas largo | ENG: the longest range label */
  m.v_rms_mv = 400000;      /* ESP: 400 V, rango de 220 Vrms del selector | ENG: 400 V, 220 Vrms range of the selector */
  m.i_rms_ma = 100000;      /* ESP: 100 A, pinza de 100 A / 1 V | ENG: 100 A, 100 A / 1 V clamp */
  m.p_mw = -40000000;       /* -40 kW                                */
  m.q_mvar = -40000000;
  m.s_mva = 40000000;
  m.d_mvar = 40000000;
  m.fp_x1000 = -1000;
  m.f_hz_x100 = 10000;      /* ESP: 100.00 Hz | ENG: 100.00 Hz */
  m.thd_u_x10 = 9999;       /* ESP: 999.9 % | ENG: 999.9 % */
  m.thd_i_x10 = 9999;
  m.fp1_x1000 = -1000;
  m.fc_u_x100 = 9999;       /* ESP: 99.99: una ventana con un solo pico | ENG: 99.99: a window with a single peak */
  m.fc_i_x100 = 9999;
  m.armonicos_i_x10[13] = 9999;   /* ESP: h15 en 999,9 % | ENG: h15 at 999.9 % */
  return m;
}

/*! @brief ESP: Verifica que dos celdas no compartan ningún píxel.
 *  @param a Primera celda.
 *  @param b Segunda celda.
 *  @return true si se solapan.
 * ENG: Tells whether two cells overlap.
 */
static bool se_solapan(const StubCell *a, const StubCell *b)
{
  bool separadas_en_x = ((a->x + a->width) <= b->x) ||
                        ((b->x + b->width) <= a->x);
  bool separadas_en_y = ((a->y + a->height) <= b->y) ||
                        ((b->y + b->height) <= a->y);

  return !separadas_en_x && !separadas_en_y;
}

/*! @brief ESP: Comprueba que todo lo dibujado entre en el panel y no se solape.
 * ENG: Checks that everything drawn fits in the panel and does not overlap. */
static void verificar_registro(const char *contexto)
{
  size_t total = stub_cell_count();
  size_t i;
  size_t j;

  assert(total > 0U);

  for (i = 0U; i < total; i++)
  {
    const StubCell *a = stub_cell(i);

    if (((size_t)a->x + a->width) > STUB_SCREEN_WIDTH ||
        ((size_t)a->y + a->height) > STUB_SCREEN_HEIGHT)
    {
      printf("%s: celda '%c' en (%u,%u) de %ux%u sale del panel\n", contexto,
             a->character, (unsigned)a->x, (unsigned)a->y,
             (unsigned)a->width, (unsigned)a->height);
      assert(0);
    }

    for (j = i + 1U; j < total; j++)
    {
      const StubCell *b = stub_cell(j);

      if (se_solapan(a, b))
      {
        printf("%s: '%c' en (%u,%u) %ux%u pisa a '%c' en (%u,%u) %ux%u\n",
               contexto, a->character, (unsigned)a->x, (unsigned)a->y,
               (unsigned)a->width, (unsigned)a->height, b->character,
               (unsigned)b->x, (unsigned)b->y, (unsigned)b->width,
               (unsigned)b->height);
        assert(0);
      }
    }
  }
}

/*! @brief ESP: Comprueba que la página no invada la barra de estado ni el pie.
 *  @param contexto Texto para el mensaje de error.
 *
 *  Es más fuerte que buscar solapamientos contra la barra: el área de
 *  contenido es exactamente lo que se limpia al cambiar de página, así que
 *  cualquier cosa dibujada fuera de ella sobreviviría al cambio y quedaría
 *  como un fantasma de la página anterior.
 * ENG: Checks that the page does not enter the status bar or the footer. The content area is
 * exactly what is cleared when the page changes, so anything outside it would remain as a ghost.
 * contexto: text for the error message.
 */
static void verificar_dentro_del_contenido(const char *contexto)
{
  size_t total = stub_cell_count();
  size_t i;

  for (i = 0U; i < total; i++)
  {
    const StubCell *a = stub_cell(i);

    if ((a->y < PANTALLAS_CONTENIDO_Y) ||
        (((size_t)a->y + a->height) >
         (PANTALLAS_CONTENIDO_Y + PANTALLAS_CONTENIDO_H)))
    {
      printf("%s: celda '%c' en (%u,%u) sale del area de contenido\n",
             contexto, a->character, (unsigned)a->x, (unsigned)a->y);
      assert(0);
    }
  }
}

/*! @brief ESP: Busca una cadena entre las celdas dibujadas en una misma fila.
 *  @param texto Secuencia de caracteres contiguos a buscar.
 *  @return true si aparece como celdas consecutivas del registro.
 * ENG: Looks for a string among the cells drawn in the same row. Returns true if it appears as
 * consecutive cells.
 */
static bool aparece(const char *texto)
{
  size_t total = stub_cell_count();
  size_t largo = strlen(texto);
  size_t i;
  size_t k;

  for (i = 0U; (largo <= total) && (i + largo <= total); i++)
  {
    bool coincide = true;

    for (k = 0U; k < largo; k++)
    {
      if (stub_cell(i + k)->character != texto[k])
      {
        coincide = false;
        break;
      }
    }
    if (coincide)
    {
      return true;
    }
  }
  return false;
}

/*! @brief ESP: Completa el redibujado de página pendiente, etapa por etapa.
 *  @return Cantidad de etapas que hizo falta ejecutar.
 * ENG: Completes the pending page redraw, stage by stage. Returns the number of stages.
 */
static unsigned completar_dibujo(void)
{
  unsigned etapas = 0U;

  while (pantallas_dibujo_pendiente())
  {
    pantallas_avanzar_dibujo();
    etapas++;
    assert(etapas <= PANTALLAS_ETAPAS_MAX);
  }
  return etapas;
}

/*! @brief ESP: Deja en el registro el redibujado completo de una página.
 *  @param pagina Página a dibujar, 1..PANTALLAS_CANTIDAD.
 *  @param m Medidas con las que pintarla.
 *
 *  El tick inicial fija las medidas que el redibujado por etapas usa para
 *  pintar los campos, y después se da la vuelta completa de páginas si hace
 *  falta, de modo que la página pedida se dibuje entera con el registro
 *  limpio. No hace falta un tick posterior: el redibujado ya deja la página
 *  pintada con esas medidas, y así en el registro queda exactamente el área
 *  de contenido, sin la barra de estado ni el indicador de página.
 * ENG: Leaves the complete redraw of a page in the record.
 * pagina: 1..PANTALLAS_CANTIDAD. m: measurements to paint. The initial tick sets the measurements
 * used by the staged redraw; the record then has exactly the content area.
 */
static void dibujar_pagina(uint8_t pagina, const medidas_t *m)
{
  uint8_t pasos;
  uint8_t i;

  pantallas_init(&panel);
  pantallas_tick(m);

  pasos = (uint8_t)(((pagina + PANTALLAS_CANTIDAD) - 1u) %
                    PANTALLAS_CANTIDAD);
  if (0u == pasos)
  {
    pasos = PANTALLAS_CANTIDAD;
  }

  for (i = 0u; i < pasos; i++)
  {
    pantallas_siguiente();
    if ((i + 1u) == pasos)
    {
      stub_reset();
    }
    (void)completar_dibujo();
  }
  assert(pantallas_actual() == pagina);
}

/*! @brief ESP: Deja en el registro la barra de estado y el pie recién pintados.
 * ENG: Leaves the freshly painted status bar and footer in the record. */
static void dibujar_barra(const medidas_t *m)
{
  pantallas_init(&panel);
  stub_reset();
  pantallas_tick(m);   /* ESP: el primer tick tras init pinta la barra entera | ENG: the first tick after init paints the whole bar */
}

/*! @brief ESP: Las tres páginas entran en el panel y no se solapan.
 * ENG: The three pages fit in the panel and do not overlap. */
static void test_geometria(void)
{
  medidas_t m = medidas_nominales();
  uint8_t pagina;

  for (pagina = 1u; pagina <= PANTALLAS_CANTIDAD; pagina++)
  {
    char contexto[32];

    dibujar_pagina(pagina, &m);
    snprintf(contexto, sizeof(contexto), "pagina %u nominal", pagina);
    verificar_registro(contexto);
    verificar_dentro_del_contenido(contexto);
  }
}

/*! @brief ESP: Ninguna celda cruza la frontera entre la barra y el contenido.
 *
 *  La pantalla tiene tres bandas: la barra de estado, el área de contenido
 *  (lo único que se limpia al cambiar de página) y el pie. Una celda que
 *  cruzara una frontera quedaría medio borrada en el primer cambio de
 *  página, así que cada una tiene que caer entera en una sola banda.
 * ENG: No cell crosses the limit between the bar and the content: it would be half erased at the
 * first page change. The screen has three bands: status bar, content area and footer.
 */
static void test_bandas(void)
{
  medidas_t m = medidas_nominales();
  size_t total;
  size_t i;

  dibujar_barra(&m);
  verificar_registro("barra y primera pagina");

  total = stub_cell_count();
  assert(total > 0U);
  for (i = 0U; i < total; i++)
  {
    const StubCell *a = stub_cell(i);
    size_t fin = (size_t)a->y + a->height;
    bool en_la_barra = (fin <= PANTALLAS_CONTENIDO_Y);
    bool en_el_contenido =
        (a->y >= PANTALLAS_CONTENIDO_Y) &&
        (fin <= (PANTALLAS_CONTENIDO_Y + PANTALLAS_CONTENIDO_H));
    bool en_el_pie = (a->y >= (PANTALLAS_CONTENIDO_Y +
                               PANTALLAS_CONTENIDO_H));

    if (!en_la_barra && !en_el_contenido && !en_el_pie)
    {
      printf("bandas: celda '%c' en (%u,%u) de alto %u cruza una frontera\n",
             a->character, (unsigned)a->x, (unsigned)a->y,
             (unsigned)a->height);
      assert(0);
    }
  }

  /* ESP: La barra y el pie se dibujaron: ADQ, CAL y el indicador de página.
   * ENG: The bar and the footer were drawn: ADQ, CAL and the page indicator. */
  assert(aparece("RUN"));
  assert(aparece("PEND"));
  assert(aparece("1/3"));
}

/*! @brief ESP: El fondo de escala no desborda ningún campo ni sale del panel.
 * ENG: Full scale does not overflow any field or leave the panel. */
static void test_fondo_de_escala(void)
{
  medidas_t m = medidas_fondo_de_escala();
  uint8_t pagina;

  for (pagina = 1u; pagina <= PANTALLAS_CANTIDAD; pagina++)
  {
    char contexto[32];

    dibujar_pagina(pagina, &m);
    snprintf(contexto, sizeof(contexto), "pagina %u fondo", pagina);
    verificar_registro(contexto);

    /* ESP: Un '#' significaría que el valor no entró en el campo.
     * ENG: A '#' would mean that the value did not fit. */
    if (aparece("#"))
    {
      printf("%s: hay un campo desbordado\n", contexto);
      assert(0);
    }
  }

  /* ESP: Los valores del fondo de escala, tal como se leen en pantalla.
   * ENG: The full-scale values, as they are read on the screen. */
  dibujar_pagina(1u, &m);
  assert(aparece("400.00"));
  assert(aparece("100.00"));
  assert(aparece("-40000"));
  assert(aparece("-1.000"));

  /* ESP: La página 3 ya no muestra la f, que repetía la de la página 1: su
     lugar es de cos phi1 (issue #31).
     ENG: Page 3 no longer shows f: its place is for cos phi1. */
  dibujar_pagina(3u, &m);
  assert(aparece("999.9"));
  assert(aparece("-1.000"));
  assert(aparece("99.99"));
  assert(aparece("H15 999.9%"));
  assert(!aparece("100.00"));
}

/*! @brief ESP: Un valor inválido se ve con guiones, nunca como número.
 * ENG: An invalid value is shown as dashes, never as a number. */
static void test_invalidos_con_guiones(void)
{
  medidas_t m = medidas_nominales();

  memset(&m.validez, 0, sizeof(m.validez));
  m.fp_tipo = MED_FP_DESCONOCIDO;

  dibujar_pagina(1u, &m);
  verificar_registro("pagina 1 invalida");
  assert(aparece("------"));   /* ESP: V, con su ancho de 6 | ENG: V, width 6 */
  assert(aparece("-------"));  /* ESP: P, con su ancho de 7 | ENG: P, width 7 */
  assert(aparece("---"));      /* ESP: el indicador ind/cap | ENG: the ind/cap indicator */
  assert(!aparece("230"));
  assert(!aparece("50.02"));

  dibujar_pagina(2u, &m);
  verificar_registro("pagina 2 invalida");
  assert(!aparece("281"));

  dibujar_pagina(3u, &m);
  verificar_registro("pagina 3 invalida");
  assert(aparece("-----"));    /* ESP: THD, con su ancho de 5 | ENG: THD, width 5 */
  assert(!aparece("2.4"));
  assert(aparece("------"));   /* ESP: cos phi1, con su ancho de 6 | ENG: cos phi1, width 6 */
  assert(!aparece("0.986"));
  assert(!aparece("1.41"));
  assert(aparece("H-- -----%"));
}

/*! @brief ESP: Con el HSI de respaldo la frecuencia se dibuja en guiones.
 *
 *  De punta a punta: la bandera llega en una vista como la que arma
 *  `display_tft.c`, pasa por el adaptador y se dibuja. La frecuencia, que
 *  vale 50,02 Hz, no puede aparecer como número en la página 1, la única
 *  que la muestra desde el issue #31; la tensión, en cambio, sí. La
 *  página 3 sigue mostrando el THD.
 * ENG: With the backup HSI the frequency is drawn as dashes. End to end: the flag arrives in a view
 * like that of `display_tft.c`, goes through the adapter and is drawn. The voltage and the THD are
 * still shown.
 */
static void test_frecuencia_en_guiones_con_hsi(void)
{
  MeasurementView view;
  medidas_t m;

  memset(&view, 0, sizeof(view));
  view.voltage_ac_rms_v = 230.1f;
  view.current_ac_rms_a = 1.224f;
  view.frequency_hz = 50.02f;
  view.active_power_w = 281.4f;
  view.apparent_power_va = 281.6f;
  view.power_factor = 0.982f;
  view.voltage_thd = 0.024f;
  view.current_thd = 0.087f;
  view.flags = MEDIDAS_FLAG_CALIBRATION_IDENTITY |
               MEDIDAS_FLAG_PHASE_UNCALIBRATED |
               (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
               MEDIDAS_FLAG_CLOCK_HSI_FALLBACK | MEDIDAS_FLAG_INVALID;

  medidas_adaptador_reset();
  medidas_adaptador_publish(&view, 1000U);
  medidas_adaptador_state(1000U, &m);

  dibujar_pagina(1u, &m);
  verificar_registro("pagina 1 con HSI");
  assert(!aparece("50.02"));
  assert(aparece("------"));   /* ESP: la frecuencia, con su ancho de 6 | ENG: the frequency, width 6 */
  assert(aparece("230.1"));

  dibujar_pagina(3u, &m);
  verificar_registro("pagina 3 con HSI");
  assert(!aparece("50.02"));
  assert(aparece("2.4"));      /* ESP: el THD de tensión sigue valiendo | ENG: the voltage THD is still valid */

  /* ESP: La misma ventana con HSE sí la muestra. | ENG: The same window with the HSE shows it. */
  view.flags &= ~MEDIDAS_FLAG_CLOCK_HSI_FALLBACK;
  medidas_adaptador_publish(&view, 1200U);
  medidas_adaptador_state(1200U, &m);
  dibujar_pagina(1u, &m);
  assert(aparece("50.02"));
}

/*! @brief ESP: Sin datos, la barra de estado lo dice y no queda ningún número.
 * ENG: Without data, the status bar says so and no number is left. */
static void test_sin_datos(void)
{
  medidas_t m = medidas_nominales();

  m.adq = MED_ADQ_SIN_DATOS;
  memset(&m.validez, 0, sizeof(m.validez));
  m.fp_tipo = MED_FP_DESCONOCIDO;

  dibujar_barra(&m);
  assert(aparece("----"));     /* ESP: ADQ:---- | ENG: ADQ:---- */

  dibujar_pagina(1u, &m);
  verificar_registro("pagina 1 sin datos");
  assert(!aparece("230.10"));
}

/*! @brief ESP: La saturación sin detector se muestra con guiones, no apagada.
 * ENG: Saturation without a detector is shown as dashes, not as off. */
static void test_saturacion_sin_detector(void)
{
  medidas_t m = medidas_nominales();

  dibujar_barra(&m);
  /* ESP: El campo de SAT mide 3 caracteres: con detector mostraría "SAT".
   * ENG: The SAT field has 3 characters: with a detector it would show "SAT". */
  assert(!aparece("SAT"));
  assert(aparece("---"));

  m.alarma_sat = MED_ALARMA_ACTIVA;
  dibujar_barra(&m);
  assert(aparece("SAT"));
}

/*! @brief ESP: Copia al acumulado las celdas del registro que caen en el pie.
 *  @param destino Acumulado de celdas del pie.
 *  @param cantidad Cuántas hay ya en el acumulado; se actualiza.
 *
 *  El pie se dibuja en dos tandas —los rótulos fijos en `pantallas_init()` y
 *  los campos en el primer tick—, así que verificar una sola no alcanza:
 *  un campo mal ubicado pisaría un rótulo sin que ninguna de las dos lo
 *  note. Hay que juntarlas y recién ahí buscar solapamientos.
 * ENG: Copies the cells of the record that fall in the footer.
 * destino: accumulated cells. cantidad: how many there are; it is updated. The footer is drawn in
 * two parts (fixed labels and fields), so they must be joined before looking for overlaps.
 */
static void juntar_celdas_del_pie(StubCell *destino, size_t *cantidad)
{
  size_t total = stub_cell_count();
  size_t i;

  for (i = 0U; i < total; i++)
  {
    const StubCell *a = stub_cell(i);

    if (a->y >= PIE_Y)
    {
      assert(*cantidad < PIE_CELDAS_MAX);
      destino[*cantidad] = *a;
      (*cantidad)++;
    }
  }
}

/*! @brief ESP: El pie entra en su banda y sus tres bloques no se pisan.
 *
 *  El indicador de rango se metió en el hueco que quedaba entre el número de
 *  página y la ayuda del botón. Es el lugar donde tiene que estar —fuera del
 *  área de contenido, para que sobreviva a un cambio de página y para que el
 *  sobre-rango no espere a que el redibujado termine—, pero es también el
 *  lugar más fácil de desbordar: son 240 columnas y ya había dos inquilinos.
 * ENG: The footer fits in its band and its three blocks (page, range and button) do not overlap.
 * They share 240 columns, so it is the easiest place to overflow.
 */
static void test_pie_geometria(void)
{
  medidas_t m = medidas_nominales();
  StubCell pie[PIE_CELDAS_MAX];
  size_t total = 0U;
  size_t i;
  size_t j;

  stub_reset();
  pantallas_init(&panel);      /* ESP: rótulos fijos del pie | ENG: fixed labels of the footer */
  juntar_celdas_del_pie(pie, &total);

  stub_reset();
  pantallas_tick(&m);          /* ESP: campos del pie | ENG: fields of the footer */
  juntar_celdas_del_pie(pie, &total);

  assert(total > 0U);
  for (i = 0U; i < total; i++)
  {
    /* ESP: El pie entero tiene que entrar en el panel y empezar debajo del área
       de contenido: una celda que la invadiera la borraría el primer cambio
       de página.
       ENG: The whole footer must fit in the panel and start below the content area: a cell inside
       it would be erased by the first page change. */
    assert(((size_t)pie[i].x + pie[i].width) <= STUB_SCREEN_WIDTH);
    assert(((size_t)pie[i].y + pie[i].height) <= STUB_SCREEN_HEIGHT);
    assert(pie[i].y >= PIE_Y);

    for (j = i + 1U; j < total; j++)
    {
      if (se_solapan(&pie[i], &pie[j]))
      {
        printf("pie: '%c' en (%u,%u) pisa a '%c' en (%u,%u)\n",
               pie[i].character, (unsigned)pie[i].x, (unsigned)pie[i].y,
               pie[j].character, (unsigned)pie[j].x, (unsigned)pie[j].y);
        assert(0);
      }
    }
  }

  /* ESP: Y los tres bloques están: página, rango y ayuda del botón.
   * ENG: And the three blocks are there: page, range and button help. */
  assert(aparece("10V"));
  stub_reset();
  pantallas_init(&panel);
  assert(aparece("Pag"));
  assert(aparece("Rango:"));
  assert(aparece("Boton: pagina"));
}

/*! @brief ESP: Cada posición de la llave tiene su rótulo, y la inválida guiones.
 * ENG: Each switch position has its label, and the invalid one has dashes. */
static void test_indicador_de_rango(void)
{
  static const struct {
    med_rango_t rango;
    const char *texto;
  } casos[] = {
    { MED_RANGO_0V1,  "0.1V" },
    { MED_RANGO_1V,   "1V"   },
    { MED_RANGO_10V,  "10V"  },
    { MED_RANGO_100V, "100V" },
    { MED_RANGO_220V, "220V" },
  };
  medidas_t m = medidas_nominales();
  size_t i;

  for (i = 0U; i < (sizeof casos / sizeof casos[0]); i++)
  {
    m.rango = casos[i].rango;
    dibujar_barra(&m);
    if (!aparece(casos[i].texto))
    {
      printf("rango: falta el rotulo '%s'\n", casos[i].texto);
      assert(0);
    }
  }

  /* ESP: Sin posición válida no se afirma ningún rango: cuatro guiones, que es
     el ancho del campo, y ni rastro del rótulo anterior.
     ENG: Without a valid position no range is stated: four dashes, the width of the field, and no
     trace of the previous label. */
  m.rango = MED_RANGO_INVALIDO;
  dibujar_barra(&m);
  assert(aparece("----"));
  assert(!aparece("220V"));
  assert(!aparece("10V"));
}

/*! @brief ESP: El sobre-rango pinta el rango en video inverso rojo.
 *
 *  Es la misma regla visual de `CLP` y `PM`, en el único indicador que no
 *  vive en la barra de estado: lo que está mal no es la medición sino el
 *  rango elegido, así que el aviso se lee sobre el dato que hay que cambiar.
 * ENG: The over-range paints the range in red inverse video, like `CLP` and `PM`: what is wrong is
 * the chosen range, so the warning is read on it.
 */
static void test_sobre_rango_en_video_inverso(void)
{
  medidas_t m = medidas_nominales();
  size_t total;
  size_t i;
  size_t invertidas = 0U;

  m.rango = MED_RANGO_10V;
  m.alarma_sobre_rango = MED_ALARMA_ACTIVA;
  dibujar_barra(&m);

  total = stub_cell_count();
  for (i = 0U; i < total; i++)
  {
    const StubCell *a = stub_cell(i);

    if (a->bg == ILI9341_RED)
    {
      /* ESP: El video inverso es del indicador de rango y de nadie más.
       * ENG: Only the range indicator is in inverse video. */
      assert(a->y >= PIE_Y);
      assert(a->fg == ILI9341_BLACK);
      invertidas++;
    }
  }
  assert(invertidas == 4U);    /* ESP: el ancho completo del campo | ENG: the full width of the field */
  assert(aparece("10V"));

  /* ESP: Y vuelve a su color normal cuando el sobre-rango se apaga.
   * ENG: And it returns to its normal color when the over-range ends. */
  m.alarma_sobre_rango = MED_ALARMA_INACTIVA;
  dibujar_barra(&m);
  total = stub_cell_count();
  for (i = 0U; i < total; i++)
  {
    assert(stub_cell(i)->bg == ILI9341_BLACK);
  }
}

/*! @brief ESP: El sobre-rango se ve aunque llegue durante un cambio de página.
 *
 *  Misma razón que la alarma de recorte: el pie vive fuera del área de
 *  contenido, así que el redibujado no lo pisa y no hay por qué esperarlo.
 * ENG: The over-range is seen even if it arrives during a page change: the footer is outside the
 * content area.
 */
static void test_sobre_rango_durante_el_redibujado(void)
{
  medidas_t m = medidas_nominales();

  pantallas_init(&panel);
  pantallas_tick(&m);

  pantallas_siguiente();
  pantallas_avanzar_dibujo();
  assert(pantallas_dibujo_pendiente());

  stub_reset();
  m.alarma_sobre_rango = MED_ALARMA_ACTIVA;
  pantallas_tick(&m);

  /* ESP: Las cuatro celdas del indicador, repintadas en video inverso, y nada
     más: el área de contenido está a medio limpiar y no se toca.
     ENG: The four cells of the indicator, repainted in inverse video, and nothing else. */
  assert(stub_cell_count() == 4U);
  assert(stub_cell(0U)->y >= PIE_Y);
  assert(stub_fill_rect_count() == 0U);
}

/*! @brief ESP: Verifica que todo lo pintado sea el campo del pulsador, en el
 *         pie, con los colores pedidos.
 *  @return Cantidad de celdas pintadas.
 * ENG: Checks that everything painted is the button field, in the footer, with the requested
 * colors. Returns the number of painted cells. */
static size_t celdas_del_pulsador(ili9341_color_t fg, ili9341_color_t bg)
{
  size_t total = stub_cell_count();
  size_t i;

  for (i = 0U; i < total; i++)
  {
    const StubCell *a = stub_cell(i);

    assert(a->y >= PIE_Y);
    assert(a->x >= PULSADOR_X);
    assert(a->fg == fg);
    assert(a->bg == bg);
  }
  return total;
}

/*! @brief ESP: El estado del pulsador en el pie (issue #33).
 *
 *  En servicio, la ayuda en gris tenue desde el arranque. Cada falla pasa
 *  el campo entero a video inverso rojo, y al volver al servicio, de nuevo
 *  a la ayuda: siempre las 13 celdas, porque cambian los colores. Un tick
 *  sin cambio del pulsador no pinta nada.
 * ENG: The button state in the footer. In service, the help in dim grey. Each fault turns the whole
 * field into red inverse video, and returning to service restores the help: always the 13 cells. A
 * tick without a change paints nothing. */
static void test_pulsador_en_el_pie(void)
{
  static const struct {
    PageButtonStatus estado;
    const char *texto;
  } fallas[] = {
    {PAGE_BUTTON_FAULT_OPEN, "BOTON: CABLE"},
    {PAGE_BUTTON_FAULT_SHORT, "BOTON: CORTO"},
  };
  medidas_t m = medidas_nominales();
  size_t k;

  pantallas_set_pulsador(PAGE_BUTTON_OK);
  stub_reset();
  pantallas_init(&panel);
  assert(aparece("Boton: pagina"));
  pantallas_tick(&m);

  for (k = 0U; k < sizeof(fallas) / sizeof(fallas[0]); k++)
  {
    stub_reset();
    pantallas_set_pulsador(fallas[k].estado);
    pantallas_tick(&m);
    assert(aparece(fallas[k].texto));
    assert(celdas_del_pulsador(ILI9341_BLACK, ILI9341_RED) ==
           PULSADOR_CELDAS);

    stub_reset();
    pantallas_tick(&m);                 /* ESP: sin cambios: nada | ENG: no changes: nothing */
    assert(stub_cell_count() == 0U);

    stub_reset();
    pantallas_set_pulsador(PAGE_BUTTON_OK);
    pantallas_tick(&m);
    assert(aparece("Boton: pagina"));
    assert(celdas_del_pulsador(ILI9341_DARKGREY, ILI9341_BLACK) ==
           PULSADOR_CELDAS);
  }
}

/*! @brief ESP: La falla del pulsador se ve aunque llegue durante un cambio de
 *         página: el campo vive en el pie, fuera del área de contenido.
 * ENG: The button fault is seen even if it arrives during a page change. */
static void test_pulsador_durante_el_redibujado(void)
{
  medidas_t m = medidas_nominales();

  pantallas_set_pulsador(PAGE_BUTTON_OK);
  pantallas_init(&panel);
  pantallas_tick(&m);

  pantallas_siguiente();
  pantallas_avanzar_dibujo();
  assert(pantallas_dibujo_pendiente());

  stub_reset();
  pantallas_set_pulsador(PAGE_BUTTON_FAULT_SHORT);
  pantallas_tick(&m);
  assert(celdas_del_pulsador(ILI9341_BLACK, ILI9341_RED) == PULSADOR_CELDAS);
  assert(stub_fill_rect_count() == 0U);

  pantallas_set_pulsador(PAGE_BUTTON_OK);
  (void)completar_dibujo();
}

/*! @brief ESP: Un tick con los mismos datos no transmite ninguna celda.
 * ENG: A tick with the same data sends no cell. */
static void test_redibujado_parcial(void)
{
  medidas_t m = medidas_nominales();

  pantallas_init(&panel);
  pantallas_tick(&m);

  stub_reset();
  pantallas_tick(&m);
  assert(stub_cell_count() == 0U);

  /* ESP: Un cambio en el último dígito de la tensión: 230.10 -> 230.11 V.
     Sólo puede cambiar esa celda.
     ENG: A change in the last digit of the voltage: 230.10 -> 230.11 V. Only that cell can change. */
  m.v_rms_mv = 230105;
  stub_reset();
  pantallas_tick(&m);
  assert(stub_cell_count() == 1U);
  assert(stub_cell(0U)->character == '1');

  /* ESP: Un valor que pasa a inválido repinta las seis celdas del campo.
   * ENG: A value that becomes invalid repaints the six cells of the field. */
  m.validez.v_rms = false;
  stub_reset();
  pantallas_tick(&m);
  assert(stub_cell_count() == 6U);
}

/*! @brief ESP: El cambio de página se hace por etapas acotadas y no bloquea.
 *
 *  Es la propiedad crítica para no perder muestras ni tramas: limpiar el
 *  área de contenido de una sola vez son unos 26 ms de SPI, y pintar la
 *  página entrante otros 8, por encima del margen cómodo de 25 ms del lazo
 *  principal y cerca del límite duro de 38,4 ms de la cola del ADC.
 * ENG: The page change is done in bounded stages and does not block. Clearing the content area at
 * once is about 26 ms of SPI and painting the page another 8, near the hard limit of 38.4 ms of the
 * ADC queue.
 */
static void test_cambio_de_pagina_por_etapas(void)
{
  medidas_t m = medidas_nominales();
  unsigned etapas;
  size_t franjas;
  size_t i;
  uint16_t cubierto = 0U;
  uint16_t esperado_y = PANTALLAS_CONTENIDO_Y;

  pantallas_init(&panel);
  pantallas_tick(&m);

  /* ESP: pantallas_siguiente() no dibuja nada: sólo deja el trabajo pendiente.
   * ENG: pantallas_siguiente() draws nothing: it only leaves the work pending. */
  stub_reset();
  pantallas_siguiente();
  assert(stub_fill_rect_count() == 0U);
  assert(stub_cell_count() == 0U);
  assert(stub_pixel_count() == 0U);
  assert(pantallas_dibujo_pendiente());

  /* ESP: Mientras el redibujado está en curso, un tick sin novedades no
     transmite nada: el área de contenido está a medio limpiar.
     ENG: During the redraw, a tick without news sends nothing: the content area is half cleared. */
  pantallas_tick(&m);
  assert(stub_cell_count() == 0U);

  etapas = completar_dibujo();
  assert(etapas <= PANTALLAS_ETAPAS_MAX);
  assert(etapas > PANTALLAS_FRANJAS);   /* ESP: franjas + rótulos + campos | ENG: strips + labels + fields */
  assert(!pantallas_dibujo_pendiente());

  /* ESP: Las franjas cubren el área de contenido exactamente una vez, en orden,
     sin huecos ni solapamientos, y ninguna excede el alto máximo.
     ENG: The strips cover the content area exactly once, in order, without gaps or overlaps, and
     none exceeds the maximum height. */
  franjas = stub_fill_rect_count();
  assert(franjas == PANTALLAS_FRANJAS);
  for (i = 0U; i < franjas; i++)
  {
    StubRect franja = stub_fill_rect(i);

    assert(franja.x == (int16_t)PANTALLAS_CONTENIDO_X);
    assert(franja.w == PANTALLAS_CONTENIDO_W);
    assert(franja.y == (int16_t)esperado_y);
    assert(franja.h > 0U);
    assert(franja.h <= PANTALLAS_FRANJA_H);
    cubierto = (uint16_t)(cubierto + franja.h);
    esperado_y = (uint16_t)(esperado_y + franja.h);
  }
  assert(cubierto == PANTALLAS_CONTENIDO_H);

  /* ESP: El redibujado deja la página entrante pintada con las medidas que ya
     tenía: si no llegaron otras, al tick siguiente sólo le queda el dígito
     del indicador de página, que el redibujado formateó sin transmitir.
     ENG: The redraw leaves the page painted with the current measurements: the next tick only has
     the digit of the page indicator left. */
  stub_reset();
  pantallas_tick(&m);
  assert(stub_cell_count() == 1U);
  assert(stub_cell(0U)->character == '2');
  assert(pantallas_actual() == 2u);
}

/*! @brief ESP: Ninguna etapa del redibujado pasa del presupuesto de píxeles.
 *
 *  Es la prueba que cierra el hallazgo de los saltos de secuencia del
 *  ensayo B2. El costo de una etapa es proporcional a los píxeles que
 *  transmite, porque el driver espera a que el DMA del SPI termine; con el
 *  SPI1 a 42 MHz y 16 bits por píxel, el tope de PANTALLAS_ETAPA_PIXELES_MAX
 *  son unos 1,15 ms de lazo bloqueado. Imprime el peor caso real para que
 *  quede en el registro de la corrida.
 * ENG: No redraw stage exceeds the pixel budget.
 * The cost of a stage is proportional to its pixels, because the driver waits for the SPI DMA; at
 * 42 MHz and 16 bits per pixel, PANTALLAS_ETAPA_PIXELES_MAX is about 1.15 ms of blocked loop. It
 * prints the real worst case.
 */
static void test_presupuesto_de_etapa(void)
{
  medidas_t m = medidas_fondo_de_escala();   /* ESP: el texto más largo | ENG: the longest text */
  size_t peor_etapa = 0U;
  unsigned peor_pagina = 0U;
  unsigned peor_indice = 0U;
  uint8_t cambio;

  pantallas_init(&panel);
  pantallas_tick(&m);

  for (cambio = 0u; cambio < PANTALLAS_CANTIDAD; cambio++)
  {
    unsigned indice = 0U;

    pantallas_siguiente();
    while (pantallas_dibujo_pendiente())
    {
      size_t pixeles;

      stub_reset();
      pantallas_avanzar_dibujo();
      pixeles = stub_pixel_count();

      if (pixeles > PANTALLAS_ETAPA_PIXELES_MAX)
      {
        printf("pagina %u etapa %u: %u pixeles (%.2f us), tope %u\n",
               (unsigned)pantallas_actual(), indice, (unsigned)pixeles,
               stub_pixels_to_us(pixeles),
               (unsigned)PANTALLAS_ETAPA_PIXELES_MAX);
        assert(0);
      }
      /* ESP: Ninguna página dibuja oblicuas: el driver las haría píxel por
         píxel, con una ventana de direccionamiento por píxel.
         ENG: No page draws oblique lines: the driver would do them pixel by pixel. */
      assert(stub_diagonal_line_count() == 0U);

      if (pixeles > peor_etapa)
      {
        peor_etapa = pixeles;
        peor_pagina = pantallas_actual();
        peor_indice = indice;
      }
      indice++;
    }
  }

  printf("  etapa mas cara: %u pixeles (%.2f us), pagina %u etapa %u\n",
         (unsigned)peor_etapa, stub_pixels_to_us(peor_etapa), peor_pagina,
         peor_indice);
  assert(peor_etapa > 0U);
}

/*! @brief ESP: El tick más caro sigue muy por debajo de un bloque del ADC.
 *
 *  Es el caso en que todas las magnitudes cambian a la vez: por ejemplo la
 *  ventana en que aparece un recorte y los once campos pasan a guiones. El
 *  pulsador entra en falla en el mismo tick, que pinta además sus 13
 *  celdas del pie (issue #33).
 * ENG: The most expensive tick is still far below an ADC block: all eleven fields become dashes at
 * once and the button fails in the same tick (13 more cells).
 */
static void test_presupuesto_del_tick(void)
{
  medidas_t validas = medidas_fondo_de_escala();
  medidas_t invalidas = medidas_fondo_de_escala();
  size_t peor = 0U;
  uint8_t pagina;

  memset(&invalidas.validez, 0, sizeof(invalidas.validez));
  invalidas.fp_tipo = MED_FP_DESCONOCIDO;
  invalidas.rango = MED_RANGO_INVALIDO;   /* ESP: el pie también se va a guiones | ENG: the footer also becomes dashes */

  pantallas_init(&panel);
  for (pagina = 1u; pagina <= PANTALLAS_CANTIDAD; pagina++)
  {
    size_t pixeles;

    pantallas_set_pulsador(PAGE_BUTTON_OK);
    pantallas_tick(&validas);
    stub_reset();
    pantallas_set_pulsador(PAGE_BUTTON_FAULT_OPEN);
    pantallas_tick(&invalidas);
    pixeles = stub_pixel_count();
    if (pixeles > peor)
    {
      peor = pixeles;
    }

    pantallas_siguiente();
    (void)completar_dibujo();
  }

  pantallas_set_pulsador(PAGE_BUTTON_OK);
  printf("  tick mas caro: %u pixeles (%.2f us)\n", (unsigned)peor,
         stub_pixels_to_us(peor));
  assert(peor > 0U);
  assert(peor <= TICK_PIXELES_MAX);
}

/*! @brief ESP: Una alarma se ve aunque llegue durante un cambio de página.
 *
 *  La barra de estado vive fuera del área de contenido, así que el
 *  redibujado de página no la pisa y no hay razón para posponerla: una
 *  alarma que dura una sola ventana tiene que verse igual.
 * ENG: An alarm is seen even if it arrives during a page change: the status bar is outside the
 * content area.
 */
static void test_alarma_durante_el_redibujado(void)
{
  medidas_t m = medidas_nominales();

  pantallas_init(&panel);
  pantallas_tick(&m);

  pantallas_siguiente();
  pantallas_avanzar_dibujo();          /* ESP: redibujado a medio hacer | ENG: redraw half done */
  assert(pantallas_dibujo_pendiente());

  stub_reset();
  m.alarma_clip = MED_ALARMA_ACTIVA;
  pantallas_tick(&m);

  /* ESP: Las tres celdas de "CLP", repintadas en video inverso, y nada más: el
     área de contenido está a medio limpiar y no se toca.
     ENG: The three cells of "CLP", repainted in inverse video, and nothing else. */
  assert(stub_cell_count() == 3U);
  assert(aparece("CLP"));
  assert(((size_t)stub_cell(0U)->y + stub_cell(0U)->height) <=
         PANTALLAS_CONTENIDO_Y);
  assert(stub_fill_rect_count() == 0U);
}

/* ------------------------------------------------------------------ */
/* ESP: Barras de armónicos de la página 3 (issue #31) | ENG: Harmonic bars of page 3 */
/* ------------------------------------------------------------------ */

/*! @brief ESP: Repinta todas las barras pendientes, una por llamada.
 *  @return Cuántas llamadas hicieron falta.
 * ENG: Repaints all the pending bars, one per call. Returns how many calls were needed.
 */
static unsigned completar_barras(void)
{
  unsigned llamadas = 0U;

  while (pantallas_barras_pendientes())
  {
    pantallas_avanzar_barras();
    llamadas++;
    assert(llamadas <= PANTALLAS_BARRAS);
  }
  return llamadas;
}

/*! @brief ESP: Columna izquierda de la barra de un armónico, del 2 al 15.
 * ENG: Left column of the bar of a harmonic, from 2 to 15. */
static int16_t barra_x(unsigned armonico)
{
  return (int16_t)(PANTALLAS_BARRAS_X0 +
                   ((armonico - MEDIDAS_ARMONICO_PRIMERO) *
                    PANTALLAS_BARRAS_PASO));
}

/*! @brief ESP: Medidas de una cuadrada: los impares del 3 al 15.
 * ENG: Measurements of a square wave: the odd harmonics from 3 to 15. */
static medidas_t medidas_cuadrada(void)
{
  static const int32_t impares[] = {333, 200, 143, 111, 91, 77, 67};
  medidas_t m = medidas_nominales();
  unsigned i;

  memset(m.armonicos_i_x10, 0, sizeof(m.armonicos_i_x10));
  for (i = 0U; i < (sizeof impares / sizeof impares[0]); i++)
  {
    m.armonicos_i_x10[1U + (2U * i)] = impares[i];
  }
  m.thd_i_x10 = 470;
  return m;
}

/*! @brief ESP: Comprueba que los rellenos registrados sean de barras o guiones
 *         dentro del marco de la zona y que no pisen ninguna celda.
 *  @return Cuántos rellenos de barra o de guion hubo.
 * ENG: Checks that the recorded fills are bars or dashes inside the frame and do not cover any
 * cell. Returns how many there were.
 */
static size_t verificar_barras_en_la_zona(const char *contexto)
{
  size_t total = stub_fill_rect_count();
  size_t celdas = stub_cell_count();
  size_t barras = 0U;
  size_t i;
  size_t j;

  assert(total <= STUB_MAX_RECTS);
  for (i = 0U; i < total; i++)
  {
    StubRect r = stub_fill_rect(i);

    if (r.w == PANTALLAS_CONTENIDO_W)
    {
      continue;   /* ESP: una franja del cambio de página | ENG: a strip of the page change */
    }
    barras++;
    if ((r.x <= 4) || ((r.x + (int16_t)r.w) >= 235) ||
        (r.y <= 200) ||
        ((r.y + (int16_t)r.h) > (int16_t)PANTALLAS_BARRAS_BASE_Y))
    {
      printf("%s: relleno en (%d,%d) %ux%u fuera de la zona de barras\n",
             contexto, r.x, r.y, (unsigned)r.w, (unsigned)r.h);
      assert(0);
    }
    for (j = 0U; j < celdas; j++)
    {
      const StubCell *c = stub_cell(j);
      bool separados = ((r.x + (int16_t)r.w) <= (int16_t)c->x) ||
                       ((c->x + c->width) <= (uint16_t)r.x) ||
                       ((r.y + (int16_t)r.h) <= (int16_t)c->y) ||
                       ((c->y + c->height) <= (uint16_t)r.y);

      if (!separados)
      {
        printf("%s: relleno en (%d,%d) pisa a '%c' en (%u,%u)\n", contexto,
               r.x, r.y, c->character, (unsigned)c->x, (unsigned)c->y);
        assert(0);
      }
    }
  }
  return barras;
}

/*! @brief ESP: Las barras del 8,7 % de THDi: el h3 y el h5, en la escala de
 *         10 %, dentro de la zona y sin pisar ningún rótulo.
 * ENG: The bars of 8.7 % of THDi: h3 and h5, on the 10 % scale, inside the area and without
 * covering any label. */
static void test_barras_nominales(void)
{
  medidas_t m = medidas_nominales();
  StubRect h3;
  StubRect h5;

  dibujar_pagina(3u, &m);
  verificar_registro("pagina 3 con armonicos");
  assert(aparece("FP1"));
  assert(aparece("desplazamiento"));
  assert(aparece("0.986"));
  assert(aparece("ind"));
  assert(aparece("1.41"));
  assert(aparece("1.60"));
  assert(aparece("H3    7.0%"));
  assert(aparece(" 10%"));

  /* ESP: Sólo cambian el h3 y el h5: las demás barras ya están en cero.
   * ENG: Only h3 and h5 change: the other bars are already zero. */
  assert(pantallas_barras_pendientes());
  assert(completar_barras() == 2U);
  assert(verificar_barras_en_la_zona("barras nominales") == 2U);

  h3 = stub_fill_rect(stub_fill_rect_count() - 2U);
  h5 = stub_last_fill_rect();
  assert(h3.x == barra_x(3U));
  assert(h3.w == PANTALLAS_BARRAS_ANCHO);
  assert(h3.h == 45U);                       /* ESP: 7,0 % de 10 %: 44,8 | ENG: 7.0 % of 10 %: 44.8 */
  assert((h3.y + (int16_t)h3.h) == PANTALLAS_BARRAS_BASE_Y);
  assert(h3.color == ILI9341_CYAN);
  assert(h5.x == barra_x(5U));
  assert(h5.h == 32U);
  assert(!pantallas_barras_pendientes());
}

/*! @brief ESP: Una barra que cambia se repinta sólo en la diferencia: el tramo
 *         que crece en cian, el que se achica en negro.
 * ENG: A bar that changes is repainted only in the difference: the part that grows in cyan, the
 * part that shrinks in black. */
static void test_barras_solo_la_diferencia(void)
{
  medidas_t m = medidas_nominales();
  StubRect r;

  dibujar_pagina(3u, &m);
  (void)completar_barras();

  m.armonicos_i_x10[1] = 75;                 /* ESP: 45 -> 48 píxeles | ENG: 45 -> 48 pixels */
  pantallas_tick(&m);
  stub_reset();
  assert(completar_barras() == 1U);
  assert(stub_fill_rect_count() == 1U);
  r = stub_last_fill_rect();
  assert(r.x == barra_x(3U));
  assert(r.y == (int16_t)(PANTALLAS_BARRAS_BASE_Y - 48U));
  assert(r.h == 3U);
  assert(r.color == ILI9341_CYAN);
  assert(stub_pixel_count() == (3U * PANTALLAS_BARRAS_ANCHO));

  m.armonicos_i_x10[1] = 70;
  pantallas_tick(&m);
  stub_reset();
  assert(completar_barras() == 1U);
  r = stub_last_fill_rect();
  assert(r.y == (int16_t)(PANTALLAS_BARRAS_BASE_Y - 48U));
  assert(r.h == 3U);
  assert(r.color == ILI9341_BLACK);
}

/*! @brief ESP: Las barras se repintan de a una por vuelta del lazo y ninguna
 *         pasa del presupuesto de una etapa, aun cuando cambian todas.
 * ENG: The bars are repainted one per loop iteration and none exceeds the budget of a stage, even
 * if all change. */
static void test_barras_una_por_vuelta(void)
{
  medidas_t m = medidas_nominales();
  medidas_t cuadrada = medidas_cuadrada();
  unsigned llamadas = 0U;

  dibujar_pagina(3u, &m);
  (void)completar_barras();

  /* ESP: La cuadrada sube la escala de 10 a 50 %: cambian los siete impares.
   * ENG: The square wave takes the scale from 10 to 50 %: the seven odd ones change. */
  pantallas_tick(&cuadrada);
  while (pantallas_barras_pendientes())
  {
    size_t i;
    int16_t ranura;
    int16_t izquierda;

    stub_reset();
    pantallas_avanzar_barras();
    llamadas++;
    assert(stub_pixel_count() <= ((size_t)PANTALLAS_BARRAS_ANCHO *
                                  PANTALLAS_BARRAS_ALTO) +
                                     (2U * PANTALLAS_GUION_ANCHO));
    assert(stub_pixel_count() <= PANTALLAS_ETAPA_PIXELES_MAX);
    assert(stub_cell_count() == 0U);
    /* ESP: Todo lo de esta llamada cae en el ancho de una sola barra.
     * ENG: Everything in this call falls within the width of a single bar. */
    assert(stub_fill_rect_count() > 0U);
    ranura = (int16_t)((stub_fill_rect(0U).x - (int16_t)PANTALLAS_BARRAS_X0) /
                       (int16_t)PANTALLAS_BARRAS_PASO);
    izquierda = (int16_t)(PANTALLAS_BARRAS_X0 +
                          ((uint16_t)ranura * PANTALLAS_BARRAS_PASO));
    for (i = 0U; i < stub_fill_rect_count(); i++)
    {
      StubRect r = stub_fill_rect(i);

      assert(r.x >= izquierda);
      assert((r.x + (int16_t)r.w) <=
             (izquierda + (int16_t)PANTALLAS_BARRAS_ANCHO));
    }
  }
  assert(llamadas == 7U);

  /* ESP: Dibujada de cero, la página muestra la escala nueva.
   * ENG: Drawn from scratch, the page shows the new scale. */
  dibujar_pagina(3u, &cuadrada);
  assert(aparece(" 50%"));
  assert(aparece("H3   33.3%"));
}

/*! @brief ESP: Sin THD válido cada barra pasa a un guion gris, y el armónico
 *         mayor y la escala a guiones: una barra vacía se leería 0 %.
 * ENG: Without valid THD each bar becomes a grey dash, and the largest harmonic and the scale
 * become dashes: an empty bar would be read as 0 %. */
static void test_barras_con_thd_invalido(void)
{
  medidas_t m = medidas_nominales();
  size_t i;
  size_t guiones = 0U;
  size_t borrados = 0U;
  size_t barras = 0U;

  dibujar_pagina(3u, &m);
  (void)completar_barras();

  /* ESP: El texto en guiones lo verifica test_invalidos_con_guiones con la
     página dibujada de cero; acá, las barras.
     ENG: test_invalidos_con_guiones checks the text; here, the bars. */
  m.validez.armonicos_i = false;
  pantallas_tick(&m);
  stub_reset();
  assert(completar_barras() == PANTALLAS_BARRAS);
  for (i = 0U; i < stub_fill_rect_count(); i++)
  {
    StubRect r = stub_fill_rect(i);

    if (r.color == ILI9341_DARKGREY)
    {
      assert(r.w == PANTALLAS_GUION_ANCHO);
      guiones++;
    }
    else
    {
      /* ESP: Lo único que se borra son las dos barras que había, enteras.
       * ENG: Only the two existing bars are erased, whole. */
      assert(r.color == ILI9341_BLACK);
      assert(((r.x == barra_x(3U)) && (r.h == 45U)) ||
             ((r.x == barra_x(5U)) && (r.h == 32U)));
      borrados++;
    }
  }
  assert(guiones == PANTALLAS_BARRAS);
  assert(borrados == 2U);

  /* ESP: Y vuelven al volver el THD: los catorce guiones se borran y vuelven las
     dos barras.
     ENG: And they return with the THD: the fourteen dashes are erased and the two bars come back. */
  m.validez.armonicos_i = true;
  pantallas_tick(&m);
  stub_reset();
  assert(completar_barras() == PANTALLAS_BARRAS);
  guiones = 0U;
  for (i = 0U; i < stub_fill_rect_count(); i++)
  {
    StubRect r = stub_fill_rect(i);

    if ((r.color == ILI9341_BLACK) && (r.w == PANTALLAS_GUION_ANCHO))
    {
      guiones++;
    }
    else
    {
      assert(r.color == ILI9341_CYAN);
      barras++;
    }
  }
  assert(guiones == PANTALLAS_BARRAS);
  assert(barras == 2U);
}

/*! @brief ESP: Un armónico de más del 100 % se recorta y su barra va en rojo.
 * ENG: A harmonic above 100 % is clipped and its bar is red. */
static void test_barra_recortada_en_rojo(void)
{
  medidas_t m = medidas_nominales();

  m.armonicos_i_x10[13] = 1500;              /* ESP: h15 en 150 % | ENG: h15 at 150 % */
  dibujar_pagina(3u, &m);
  assert(aparece("100%"));
  assert(aparece("H15 150.0%"));
  stub_reset();
  (void)completar_barras();
  assert(stub_last_fill_rect().x == barra_x(15U));
  assert(stub_last_fill_rect().h == PANTALLAS_BARRAS_ALTO);
  assert(stub_last_fill_rect().color == ILI9341_RED);

  /* ESP: Justo el 100 % no es recorte: barra entera, en cian.
   * ENG: Exactly 100 % is not clipping: full bar, in cyan. */
  m.armonicos_i_x10[13] = 1000;
  dibujar_pagina(3u, &m);
  stub_reset();
  (void)completar_barras();
  assert(stub_last_fill_rect().x == barra_x(15U));
  assert(stub_last_fill_rect().h == PANTALLAS_BARRAS_ALTO);
  assert(stub_last_fill_rect().color == ILI9341_CYAN);
}

/*! @brief ESP: Las barras no se dibujan fuera de la página 3 ni durante un
 *         cambio de página, y salir de la página 3 cancela las pendientes.
 * ENG: The bars are not drawn outside page 3 or during a page change, and leaving page 3 cancels
 * the pending ones. */
static void test_barras_solo_en_la_pagina_3(void)
{
  medidas_t m = medidas_nominales();
  medidas_t cuadrada = medidas_cuadrada();

  pantallas_init(&panel);
  pantallas_tick(&m);
  assert(pantallas_actual() == 1u);
  assert(!pantallas_barras_pendientes());

  pantallas_siguiente();
  (void)completar_dibujo();
  pantallas_tick(&cuadrada);
  assert(!pantallas_barras_pendientes());    /* ESP: página 2 | ENG: page 2 */

  pantallas_siguiente();                     /* ESP: a la página 3 | ENG: to page 3 */
  assert(!pantallas_barras_pendientes());    /* ESP: la zona está a medio limpiar | ENG: the area is half cleared */
  pantallas_avanzar_dibujo();
  assert(!pantallas_barras_pendientes());
  (void)completar_dibujo();
  assert(pantallas_barras_pendientes());

  pantallas_avanzar_barras();
  assert(pantallas_barras_pendientes());
  pantallas_siguiente();                     /* ESP: sale con barras a medias | ENG: leaves with half-drawn bars */
  assert(!pantallas_barras_pendientes());
  (void)completar_dibujo();
  assert(!pantallas_barras_pendientes());    /* ESP: página 1 | ENG: page 1 */
}

/*! @brief ESP: Con el armónico mayor oscilando alrededor del 20 % la escala no
 *         salta: después de subir a 50 % se repinta sólo esa barra. Si la
 *         escala cambiara, cambiaría también la barra del h5.
 * ENG: With the largest harmonic oscillating around 20 % the scale does not jump: after going up to
 * 50 % only that bar is repainted. */
static void test_escala_sin_saltos(void)
{
  medidas_t m = medidas_nominales();
  unsigned i;

  m.armonicos_i_x10[1] = 205;
  dibujar_pagina(3u, &m);
  assert(aparece(" 50%"));
  (void)completar_barras();
  pantallas_tick(&m);
  assert(!pantallas_barras_pendientes());

  for (i = 0U; i < 20U; i++)
  {
    m.armonicos_i_x10[1] = ((i % 2U) == 0U) ? 195 : 205;
    pantallas_tick(&m);
    stub_reset();
    assert(completar_barras() <= 1U);
    if (stub_fill_rect_count() > 0U)
    {
      assert(stub_last_fill_rect().x == barra_x(3U));
    }
  }
}

/*! @brief ESP: B2 sobre la página 3: con B1 cada ~300 ms y las barras cambiando,
 *         ninguna vuelta del lazo pasa del presupuesto de una etapa, ni
 *         con el tick que le caiga encima del de un tick; ninguna barra se
 *         pinta fuera de la página 3, y en cada visita a la página 3 las
 *         barras se vuelven a pintar.
 *
 *  Simula el lazo de `display_tft_poll()`: una etapa del cambio de página o,
 *  si no hay, una barra; y un tick cada 250 ms, con las medidas alternadas
 *  en cada uno. A ~1 ms por vuelta, 300 vueltas son una pulsación.
 * ENG: Fast page changes with the bars changing: no loop iteration exceeds the budget of a stage;
 * no bar is painted outside page 3, and each visit to page 3 paints the bars again.
 * It simulates the loop of `display_tft_poll()`: one stage of the page change or one bar, and a
 * tick every 250 ms with alternating measurements. 300 iterations of ~1 ms are one press.
 */
static void test_b2_con_la_pagina_3(void)
{
  medidas_t nominal = medidas_nominales();
  medidas_t cuadrada = medidas_cuadrada();
  unsigned pulsacion;
  unsigned vuelta;
  unsigned ticks = 0U;
  unsigned visitas = 0U;
  size_t peor_vuelta = 0U;
  size_t peor_tick = 0U;

  pantallas_init(&panel);
  pantallas_tick(&nominal);
  for (pulsacion = 0U; pulsacion < 30U; pulsacion++)
  {
    unsigned barras_en_la_visita = 0U;

    pantallas_siguiente();
    for (vuelta = 0U; vuelta < 300U; vuelta++)
    {
      bool barra = false;
      size_t etapa;

      /* ESP: Nunca barras pendientes con la zona a medio limpiar.
       * ENG: Never pending bars with the area half cleared. */
      assert(!(pantallas_dibujo_pendiente() &&
               pantallas_barras_pendientes()));
      stub_reset();
      if (pantallas_dibujo_pendiente())
      {
        pantallas_avanzar_dibujo();
      }
      else if (pantallas_barras_pendientes())
      {
        assert(pantallas_actual() == 3u);
        pantallas_avanzar_barras();
        barra = true;
        barras_en_la_visita++;
      }
      if (!barra && (stub_fill_rect_count() > 0U))
      {
        /* ESP: Fuera de una vuelta de barra, sólo franjas de limpieza.
         * ENG: Outside a bar iteration, only clearing strips. */
        assert(stub_last_fill_rect().w == PANTALLAS_CONTENIDO_W);
      }
      etapa = stub_pixel_count();
      assert(etapa <= PANTALLAS_ETAPA_PIXELES_MAX);

      if ((vuelta % 250U) == 0U)
      {
        size_t antes = stub_pixel_count();

        ticks++;
        pantallas_tick(((ticks % 2U) == 0U) ? &nominal : &cuadrada);
        if ((stub_pixel_count() - antes) > peor_tick)
        {
          peor_tick = stub_pixel_count() - antes;
        }
      }
      /* ESP: La vuelta entera, con el tick si le tocó, dentro de un tick.
       * ENG: The whole iteration, with the tick if there was one, within a tick. */
      assert(stub_pixel_count() <= TICK_PIXELES_MAX);
      if (stub_pixel_count() > peor_vuelta)
      {
        peor_vuelta = stub_pixel_count();
      }
    }
    if (pantallas_actual() == 3u)
    {
      /* ESP: Al entrar se pintan las barras de la medida vigente, y el tick de
         la vuelta 250 trae la otra: al menos las dos del 8,7 % de THDi.
         ENG: On entering, the bars of the current measurement are painted, and the tick of
         iteration 250 brings the other one: at least the two of 8.7 % of THDi. */
      assert(barras_en_la_visita >= 2U);
      visitas++;
    }
  }

  printf("  B2 con la pagina 3: %u visitas, vuelta mas cara %u pixeles, "
         "tick mas caro %u\n", visitas, (unsigned)peor_vuelta,
         (unsigned)peor_tick);
  assert(visitas == 10U);
}

/* ------------------------------------------------------------------ */
/* ESP: La zona de barras, píxel por píxel (revisión del PR #32)
 * ENG: The bar area, pixel by pixel */
/* ------------------------------------------------------------------ */

/*! @brief ESP: Estado del generador pseudoaleatorio de la prueba.
 * ENG: State of the pseudorandom generator of the test. */
static uint32_t azar_estado;

/*! @brief ESP: Generador congruencial lineal: determinista y repetible.
 * ENG: Linear congruential generator: deterministic and repeatable. */
static uint32_t azar(void)
{
  azar_estado = (azar_estado * 1664525UL) + 1013904223UL;
  return azar_estado >> 8;
}

/*! @brief ESP: La escala que tiene que tener la página, llevada con las mismas
 *         reglas en cada tick de la prueba.
 * ENG: The scale that the page must have, kept with the same rules in each tick. */
static barras_escala_t escala_espejo;

/*! @brief ESP: Un tick que además lleva la escala espejo.
 * ENG: A tick that also updates the mirror scale. */
static void tick_con_espejo(const medidas_t *m)
{
  uint8_t mayor;

  if (m->validez.armonicos_i)
  {
    mayor = barras_mayor(m->armonicos_i_x10, MEDIDAS_ARMONICOS);
    (void)barras_escala_actualizar(&escala_espejo, m->armonicos_i_x10[mayor]);
  }
  else
  {
    barras_escala_sin_datos(&escala_espejo);
  }
  pantallas_tick(m);
}

/*! @brief ESP: Medidas al azar: espectros, recortes de más de 100 %, la escala
 *         al borde de un paso y THD inválido.
 * ENG: Random measurements: spectra, clipping above 100 %, the scale at the edge of a step and
 * invalid THD. */
static medidas_t medidas_al_azar(void)
{
  medidas_t m = medidas_nominales();
  unsigned i;

  switch (azar() % 6U)
  {
    case 0U:
      m = medidas_cuadrada();
      break;
    case 1U:
      memset(m.armonicos_i_x10, 0, sizeof(m.armonicos_i_x10));
      break;
    case 2U:
      m.validez.armonicos_i = false;
      break;
    case 3U:
      m.armonicos_i_x10[azar() % MEDIDAS_ARMONICOS] =
          1000 + (int32_t)(azar() % 2000U);
      break;
    case 4U:
      for (i = 0U; i < MEDIDAS_ARMONICOS; i++)
      {
        m.armonicos_i_x10[i] = (int32_t)(azar() % 60U);
      }
      break;
    default:
      m.armonicos_i_x10[1] = 190 + (int32_t)(azar() % 25U);
      break;
  }
  return m;
}

/*! @brief ESP: Una vuelta del lazo de `display_tft_poll()`, sin el tick.
 * ENG: One iteration of the `display_tft_poll()` loop, without the tick. */
static void una_vuelta(void)
{
  assert(!(pantallas_dibujo_pendiente() && pantallas_barras_pendientes()));
  stub_reset();
  if (pantallas_dibujo_pendiente())
  {
    pantallas_avanzar_dibujo();
  }
  else if (pantallas_barras_pendientes())
  {
    assert(pantallas_actual() == 3u);
    pantallas_avanzar_barras();
  }
  assert(stub_pixel_count() <= PANTALLAS_ETAPA_PIXELES_MAX);
}

/*! @brief ESP: Color que tiene que tener un píxel de la zona de barras.
 * ENG: Color that a pixel of the bar area must have. */
static ili9341_color_t pixel_esperado(const medidas_t *m, int32_t fondo,
                                      uint16_t x, uint16_t y)
{
  unsigned i;
  uint16_t izquierda;
  uint16_t guion;
  uint16_t alto;

  for (i = 0U; i < PANTALLAS_BARRAS; i++)
  {
    izquierda = (uint16_t)barra_x(i + MEDIDAS_ARMONICO_PRIMERO);
    if ((x < izquierda) || (x >= (izquierda + PANTALLAS_BARRAS_ANCHO)))
    {
      continue;
    }
    if (!m->validez.armonicos_i)
    {
      guion = (uint16_t)(izquierda + ((PANTALLAS_BARRAS_ANCHO -
                                       PANTALLAS_GUION_ANCHO) / 2U));
      return ((x >= guion) && (x < (guion + PANTALLAS_GUION_ANCHO)) &&
              (y >= PANTALLAS_GUION_Y) &&
              (y < (PANTALLAS_GUION_Y + PANTALLAS_GUION_ALTO)))
                 ? ILI9341_DARKGREY
                 : ILI9341_BLACK;
    }
    alto = barras_altura(m->armonicos_i_x10[i], fondo, PANTALLAS_BARRAS_ALTO);
    if (y < (PANTALLAS_BARRAS_BASE_Y - alto))
    {
      return ILI9341_BLACK;
    }
    return (m->armonicos_i_x10[i] > BARRAS_FONDO_MAX_X10) ? ILI9341_RED
                                                          : ILI9341_CYAN;
  }
  return ILI9341_BLACK;   /* ESP: entre barras | ENG: between bars */
}

/*! @brief ESP: Compara la zona de barras con lo esperado, píxel por píxel, desde
 *         tres columnas antes de la primera barra hasta tres después de la
 *         última y desde el tope de las barras hasta el eje.
 * ENG: Compares the bar area with the expected one, pixel by pixel, from three columns before the
 * first bar to three after the last one. */
static void verificar_zona_de_barras(const medidas_t *m, unsigned paso)
{
  int32_t fondo = barras_escala_fondo(&escala_espejo);
  uint16_t ultima = (uint16_t)(barra_x(15U) + PANTALLAS_BARRAS_ANCHO);
  uint16_t x;
  uint16_t y;

  for (y = PANTALLAS_BARRAS_BASE_Y - PANTALLAS_BARRAS_ALTO;
       y < PANTALLAS_BARRAS_BASE_Y; y++)
  {
    for (x = PANTALLAS_BARRAS_X0 - 3U; x < (ultima + 3U); x++)
    {
      if (stub_pixel(x, y) != pixel_esperado(m, fondo, x, y))
      {
        printf("paso %u: pixel (%u,%u) = %04X, esperado %04X\n", paso,
               (unsigned)x, (unsigned)y, (unsigned)stub_pixel(x, y),
               (unsigned)pixel_esperado(m, fondo, x, y));
        assert(0);
      }
    }
  }
}

/*! @brief ESP: La zona de barras converge siempre a lo que tiene que mostrar.
 *
 *  Una secuencia al azar, pero repetible, de ticks con medidas variadas,
 *  cambios de página y vueltas sueltas del lazo, incluso a mitad de un
 *  cambio de página o de las barras. Cada tanto se deja terminar el
 *  redibujado, llega el tick siguiente, como en la placa, y se repintan las
 *  barras pendientes. Si la página 3 está en pantalla, la zona de barras se
 *  compara píxel por píxel con lo que tiene que mostrar: barras de su alto
 *  y color, guiones o negro, sin restos de lo anterior.
 * ENG: The bar area always converges to what it must show.
 * A random but repeatable sequence of ticks with varied measurements, page changes and loose loop
 * iterations, even in the middle of a redraw. From time to time the redraw is left to finish and
 * the area is compared pixel by pixel: bars with their height and color, dashes or black.
 */
static void test_barras_pixel_a_pixel(void)
{
  medidas_t m = medidas_nominales();
  unsigned paso;
  unsigned verificaciones = 0U;
  unsigned vueltas;

  azar_estado = 31U;
  barras_escala_init(&escala_espejo);
  pantallas_init(&panel);
  tick_con_espejo(&m);
  for (paso = 0U; paso < 6000U; paso++)
  {
    uint32_t accion = azar() % 10U;

    if (accion < 4U)
    {
      m = medidas_al_azar();
      tick_con_espejo(&m);
    }
    else if (accion == 4U)
    {
      pantallas_siguiente();
    }
    else
    {
      for (vueltas = azar() % 30U; vueltas > 0U; vueltas--)
      {
        una_vuelta();
      }
    }

    if ((paso % 40U) == 39U)
    {
      for (vueltas = 0U; pantallas_dibujo_pendiente(); vueltas++)
      {
        assert(vueltas <= PANTALLAS_ETAPAS_MAX);
        una_vuelta();
      }
      tick_con_espejo(&m);
      (void)completar_barras();
      if (pantallas_actual() == 3u)
      {
        verificar_zona_de_barras(&m, paso);
        verificaciones++;
      }
    }
  }

  printf("  barras pixel a pixel: %u verificaciones de la zona\n",
         verificaciones);
  assert(verificaciones >= 20U);
}

/*! @brief ESP: Una barra que cambia de color se repinta entera: de roja,
 *         recortada, a cian más baja, y de vuelta. Ida y vuelta, la zona
 *         queda píxel por píxel como tiene que quedar.
 * ENG: A bar that changes color is repainted whole: from red and clipped to a lower cyan one, and
 * back. */
static void test_barra_cambia_de_color(void)
{
  medidas_t m = medidas_nominales();
  static const int32_t h15[] = {1500, 50, 1500, 900, 1200, 0};
  unsigned i;

  barras_escala_init(&escala_espejo);
  pantallas_init(&panel);
  tick_con_espejo(&m);
  pantallas_siguiente();
  pantallas_siguiente();
  (void)completar_dibujo();
  assert(pantallas_actual() == 3u);

  for (i = 0U; i < (sizeof h15 / sizeof h15[0]); i++)
  {
    m.armonicos_i_x10[13] = h15[i];
    tick_con_espejo(&m);
    (void)completar_barras();
    verificar_zona_de_barras(&m, i);
  }
}

int main(void)
{
  test_geometria();
  test_bandas();
  test_fondo_de_escala();
  test_invalidos_con_guiones();
  test_frecuencia_en_guiones_con_hsi();
  test_sin_datos();
  test_saturacion_sin_detector();
  test_pie_geometria();
  test_indicador_de_rango();
  test_sobre_rango_en_video_inverso();
  test_sobre_rango_durante_el_redibujado();
  test_pulsador_en_el_pie();
  test_pulsador_durante_el_redibujado();
  test_redibujado_parcial();
  test_cambio_de_pagina_por_etapas();
  test_presupuesto_de_etapa();
  test_presupuesto_del_tick();
  test_alarma_durante_el_redibujado();
  test_barras_nominales();
  test_barras_solo_la_diferencia();
  test_barras_una_por_vuelta();
  test_barras_con_thd_invalido();
  test_barra_recortada_en_rojo();
  test_barras_solo_en_la_pagina_3();
  test_escala_sin_saltos();
  test_b2_con_la_pagina_3();
  test_barras_pixel_a_pixel();
  test_barra_cambia_de_color();
  printf("test_tft_layout: todas las comprobaciones pasaron\n");
  return 0;
}
