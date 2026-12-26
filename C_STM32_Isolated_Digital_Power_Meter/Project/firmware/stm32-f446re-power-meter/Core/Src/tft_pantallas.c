/*
 * tft_pantallas.c
 *
 * Implementacion de las tres paginas del vatimetro.
 * Ver tft_pantallas.h para el diseño general y el presupuesto de una
 * etapa del redibujado.
 *
 * Geometria (portrait 240x320):
 *   y   0..16   barra de estado (7x10) — persistente
 *   y  17       linea separadora
 *   y  20..305  area de contenido de la pagina activa
 *   y 308..317  pie: indicador de pagina + rango + ayuda — persistente
 *
 * El pie reparte sus 240 columnas asi, todo en 7x10:
 *   x   2.. 22  "Pag"          x  58.. 99  "Rango:"
 *   x  30.. 50  f_pag  (3)     x 104..131  f_rango (4)
 *   x 146..236  f_boton (13): estado del pulsador (issue #33)
 *
 * Nota sobre acentos: las fuentes del driver solo tienen ASCII 0x20..0x7E,
 * por eso todos los textos van sin tildes ni enie.
 *
 * Nota sobre los formatos: el ancho de cada campo se le pasa al
 * formateador desde el propio campo (f->len), de modo que un cambio de
 * layout no pueda dejar un formato desalineado. Los anchos se eligieron
 * para cubrir todo el rango del instrumento sin desbordar: 400 V, 100 A
 * y 40 kW con la calibracion vigente, y valores del orden de 0.5 cuando
 * la calibracion esta pendiente y las lecturas son volts en el pin del
 * ADC. Ver medidas_fmt.h.
 *
 * Nota sobre el redibujado por etapas: cada pagina declara en que pasos
 * se dibujan sus rotulos y cuales son sus campos, y la maquina de etapas
 * ejecuta UN paso o UN campo por iteracion del lazo. El reparto no es
 * decorativo: es lo que mantiene cada etapa por debajo de
 * PANTALLAS_ETAPA_PIXELES_MAX, que es lo que impide que un cambio de
 * pagina le robe ancho de banda a la telemetria. Al agregar o mover un
 * rotulo hay que respetar ese tope; test_tft_layout.c lo verifica etapa
 * por etapa y falla si una se pasa.
 */

#include "tft_pantallas.h"

#include "ili9341_gfx.h"
#include "ili9341_font.h"
#include "medidas_fmt.h"
#include "tft_barras.h"
#include "tft_ui.h"

#include <stdio.h>
#include <string.h>

/* Una barra por armonico de medidas_t, del 2 al 15. */
_Static_assert(PANTALLAS_BARRAS == MEDIDAS_ARMONICOS,
               "una barra por cada armonico de medidas_t");

/* ------------------------------------------------------------------ */
/* Estado del modulo                                                   */
/* ------------------------------------------------------------------ */

/* Pasos de rotulos de cada pagina. No pueden salir de la tabla de
 * paginas porque la tabla se declara despues de las funciones. */
#define PASOS_ROTULOS_P1   5u
#define PASOS_ROTULOS_P2   3u
#define PASOS_ROTULOS_P3   5u

/* Indice de la pagina de calidad, la unica con barras. */
#define PAGINA_CALIDAD     2u

/* Zona de armonicos de la pagina 3: el marco, la fila del encabezado
 * (canal, armonico mayor y escala) y la de los rotulos de los impares,
 * entre el eje y el borde inferior del marco. */
#define ZONA_X              4u
#define ZONA_Y            200u
#define ZONA_W            232u
#define ZONA_H             96u
#define ZONA_ENCABEZADO_Y 204u
#define ZONA_ROTULOS_Y    285u
#define ZONA_EJE_X0         8u
#define ZONA_EJE_X1       231u

/* Ancho del valor del armonico mayor: "100.0". */
#define ARMONICO_VALOR_ANCHO  5u

static ili9341_t *s_lcd = NULL;
static uint8_t s_pagina = 0u;            /* 0..PANTALLAS_CANTIDAD-1    */

/* Etapa del redibujado de pagina en curso y total de etapas de la
 * pagina entrante. Iguales cuando no queda nada pendiente. */
static uint8_t s_etapa = 0u;
static uint8_t s_etapas = 0u;

/* Ultimas medidas vistas. Las necesitan las etapas que repintan los
 * campos de la pagina entrante: sin ellas habria que pintar el campo en
 * blanco y volver a pintarlo con su valor en el tick siguiente, es
 * decir el doble de SPI por campo. */
static medidas_t s_ultimas;

/* Barra de estado y pie (persistentes) */
static ui_field_t f_adq, f_cal, f_sat, f_clp, f_pm, f_pag, f_rango, f_boton;

/* Pagina 1: principal */
static ui_field_t f1_v, f1_i, f1_p, f1_fp, f1_fptag, f1_f;

/* Pagina 2: potencias */
static ui_field_t f2_p, f2_q, f2_s, f2_d, f2_fp, f2_fptag;

/* Pagina 3: calidad */
static ui_field_t f3_thdu, f3_thdi, f3_fp1, f3_fp1tag, f3_fcu, f3_fci;
static ui_field_t f3_hmax, f3_escala;

/* Barras de armonicos de la pagina 3: lo que muestra cada una y lo que
 * tiene que mostrar. pantallas_avanzar_barras() lleva una por llamada de
 * lo uno a lo otro, pintando solo la diferencia. */
typedef struct {
  uint16_t alto;      /* filas pintadas sobre el eje                    */
  bool recortada;     /* en rojo: el armonico supera el 100 %           */
  bool guion;         /* sin THD valido: un guion en lugar de la barra  */
} barra_t;

static barra_t s_barras_vistas[PANTALLAS_BARRAS];
static barra_t s_barras_pedidas[PANTALLAS_BARRAS];

/* Escala de las barras. Se actualiza en cada tick, en cualquier pagina,
 * para que al entrar en la 3 ya este al dia y para que su histeresis
 * cuente refrescos de verdad. */
static barras_escala_t s_escala;

/* Trackers para no repintar estado/alarmas si no cambiaron */
static med_adq_t s_adq_ant;
static med_cal_t s_cal_ant;
static med_alarma_t s_sat_ant, s_clp_ant, s_pm_ant, s_sobre_ant;
static med_rango_t s_rango_ant;
static bool s_estado_valido = false;

/* Estado del pulsador de cambio de pagina, el que llega y el que se pinto */
static PageButtonStatus s_boton = PAGE_BUTTON_OK;
static PageButtonStatus s_boton_ant = PAGE_BUTTON_OK;

/* ------------------------------------------------------------------ */
/* Ayudantes                                                           */
/* ------------------------------------------------------------------ */

static void rotulo(const ili9341_font_t *font, ili9341_color_t color,
                   uint16_t x, uint16_t y, const char *txt)
{
  ili9341_text_attr_t a = {
    .font = font, .fg_color = color, .bg_color = ILI9341_BLACK,
    .origin_x = x, .origin_y = y
  };
  ili9341_draw_string(s_lcd, a, (char *)txt);
}

/* Volca un valor en mili-unidades al campo, con su ancho y su validez.
 * con_signo reserva la columna del signo para que el valor no cambie de
 * resolucion al cruzar el cero. */
static void campo_mili(ui_field_t *f, int32_t mili, bool con_signo,
                       bool valido)
{
  char txt[MEDIDAS_FMT_ANCHO_MAX + 1u];

  medidas_fmt_mili(txt, f->len, mili, con_signo, valido);
  ui_field_printf(f, "%s", txt);
}

/* Volca un valor de escala fija (FP, frecuencia, THD) al campo. */
static void campo_escalado(ui_field_t *f, int32_t valor, uint8_t decimales,
                           bool con_signo, bool valido)
{
  char txt[MEDIDAS_FMT_ANCHO_MAX + 1u];

  medidas_fmt_escalado(txt, f->len, valor, decimales, con_signo, valido);
  ui_field_printf(f, "%s", txt);
}

/* Caracter de la carga. Con la fase sin calibrar el signo de Q no es
 * confiable y no hay otra magnitud de la que deducirlo: en ese caso no
 * se afirma ninguno de los dos. */
static void campo_tipo_fp(ui_field_t *f, med_fp_tipo_t tipo)
{
  char txt[MEDIDAS_FMT_ANCHO_MAX + 1u];

  switch (tipo) {
    case MED_FP_INDUCTIVO:
      ui_field_printf(f, "ind");
      break;
    case MED_FP_CAPACITIVO:
      ui_field_printf(f, "cap");
      break;
    case MED_FP_DESCONOCIDO:
    default:
      medidas_fmt_guiones(txt, f->len);
      ui_field_printf(f, "%s", txt);
      break;
  }
}

/* Badge de alarma. Apagada vive en gris tenue y activa pasa a video
 * inverso rojo. El tercer caso son los guiones: una alarma apagada
 * afirma que no hay anomalia, y eso no se puede afirmar mientras el
 * detector no exista. */
static void badge(ui_field_t *f, med_alarma_t estado, const char *sigla)
{
  char txt[MEDIDAS_FMT_ANCHO_MAX + 1u];

  switch (estado) {
    case MED_ALARMA_ACTIVA:
      ui_field_printf(f, "%s", sigla);
      ui_field_set_colors(f, ILI9341_BLACK, ILI9341_RED);
      break;
    case MED_ALARMA_SIN_DETECTOR:
      medidas_fmt_guiones(txt, f->len);
      ui_field_printf(f, "%s", txt);
      ui_field_set_colors(f, ILI9341_DARKGREY, ILI9341_BLACK);
      break;
    case MED_ALARMA_INACTIVA:
    default:
      ui_field_printf(f, "%s", sigla);
      ui_field_set_colors(f, ILI9341_DARKGREY, ILI9341_BLACK);
      break;
  }
}

/* Rotulo de cada posicion del selector fisico de tension. El campo mide
 * cuatro caracteres, que es lo que mide el rotulo mas largo. */
static const char *texto_rango(med_rango_t rango)
{
  switch (rango) {
    case MED_RANGO_0V1:  return "0.1V";
    case MED_RANGO_1V:   return "1V";
    case MED_RANGO_10V:  return "10V";
    case MED_RANGO_100V: return "100V";
    case MED_RANGO_220V: return "220V";
    case MED_RANGO_INVALIDO:
    default:             return NULL;
  }
}

/* Indicador de rango del pie. Tres estados, igual que un badge, pero con
 * el rotulo del rango en vez de una sigla:
 *
 *  - Sin posicion valida, guiones en gris tenue. No se afirma ningun
 *    rango: con la llave entre dos contactos el instrumento no sabe con
 *    que escala esta midiendo, y un rango plausible pero falso haria
 *    leer mal todos los numeros de la pantalla.
 *  - En rango, el rotulo en blanco.
 *  - En sobre-rango, video inverso rojo, igual que CLP y PM. Es la unica
 *    alarma que no vive en la barra de estado, y vive aca porque lo que
 *    esta mal no es la medicion sino el rango elegido: el aviso tiene
 *    que leerse sobre el dato que hay que cambiar. */
static void indicador_rango(ui_field_t *f, med_rango_t rango,
                            med_alarma_t sobre)
{
  const char *txt = texto_rango(rango);
  char guiones[MEDIDAS_FMT_ANCHO_MAX + 1u];

  if (NULL == txt) {
    medidas_fmt_guiones(guiones, f->len);
    ui_field_printf(f, "%s", guiones);
  } else {
    ui_field_printf(f, "%s", txt);
  }

  if (MED_ALARMA_ACTIVA == sobre) {
    ui_field_set_colors(f, ILI9341_BLACK, ILI9341_RED);
  } else if (NULL == txt) {
    ui_field_set_colors(f, ILI9341_DARKGREY, ILI9341_BLACK);
  } else {
    ui_field_set_colors(f, ILI9341_WHITE, ILI9341_BLACK);
  }
}

/* Estado del pulsador en el pie (issue #33). En servicio, la ayuda en
 * gris tenue, como el rotulo que reemplaza. En falla, video inverso rojo
 * como las alarmas: el pulsador no cambia de pagina hasta que se arregle
 * el cable, y eso tiene que leerse en el lugar donde se explica como
 * cambiarla. */
static void estado_boton(ui_field_t *f, PageButtonStatus estado)
{
  switch (estado) {
    case PAGE_BUTTON_FAULT_OPEN:
      ui_field_printf(f, "BOTON: CABLE");
      ui_field_set_colors(f, ILI9341_BLACK, ILI9341_RED);
      break;
    case PAGE_BUTTON_FAULT_SHORT:
      ui_field_printf(f, "BOTON: CORTO");
      ui_field_set_colors(f, ILI9341_BLACK, ILI9341_RED);
      break;
    case PAGE_BUTTON_OK:
    default:
      ui_field_printf(f, "Boton: pagina");
      ui_field_set_colors(f, ILI9341_DARKGREY, ILI9341_BLACK);
      break;
  }
}

/* ------------------------------------------------------------------ */
/* Barra de estado y pie (se dibujan UNA vez)                          */
/* ------------------------------------------------------------------ */

static void layout_comun(void)
{
  ili9341_fill_screen(s_lcd, ILI9341_BLACK);

  rotulo(&ili9341_font_7x10, ILI9341_LIGHTGREY,  2, 4, "ADQ:");
  rotulo(&ili9341_font_7x10, ILI9341_LIGHTGREY, 66, 4, "CAL:");
  ili9341_draw_line(s_lcd, ILI9341_DARKGREY, 0, 17, 239, 17);

  rotulo(&ili9341_font_7x10, ILI9341_LIGHTGREY,   2, 308, "Pag");
  rotulo(&ili9341_font_7x10, ILI9341_LIGHTGREY,  58, 308, "Rango:");

  ui_field_init(&f_adq, 30, 4, 4, &ili9341_font_7x10,
                ILI9341_YELLOW, ILI9341_BLACK);
  ui_field_init(&f_cal, 94, 4, 4, &ili9341_font_7x10,
                ILI9341_YELLOW, ILI9341_BLACK);

  /* El texto y el color de los tres badges los fija badge() en el
   * primer tick, segun el estado real de cada detector. */
  ui_field_init(&f_sat, 160, 4, 3, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);
  ui_field_init(&f_clp, 188, 4, 3, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);
  ui_field_init(&f_pm,  216, 4, 2, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);

  ui_field_init(&f_pag, 30, 308, 3, &ili9341_font_7x10,
                ILI9341_LIGHTGREY, ILI9341_BLACK);

  /* El texto y el color del indicador de rango los fija indicador_rango()
   * en el primer tick, segun la posicion real de la llave. */
  ui_field_init(&f_rango, 104, 308, 4, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);

  /* El estado del pulsador se pinta ya, como el rotulo que reemplaza: la
   * ayuda tiene que verse desde el arranque, antes del primer tick. */
  ui_field_init(&f_boton, 146, 308, 13, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);
  estado_boton(&f_boton, s_boton);
  ui_field_render(s_lcd, &f_boton);
  s_boton_ant = s_boton;

  s_estado_valido = false;   /* fuerza el primer volcado completo */
}

static void render_comun(void)
{
  ui_field_render(s_lcd, &f_adq);
  ui_field_render(s_lcd, &f_cal);
  ui_field_render(s_lcd, &f_sat);
  ui_field_render(s_lcd, &f_clp);
  ui_field_render(s_lcd, &f_pm);
  ui_field_render(s_lcd, &f_pag);
  ui_field_render(s_lcd, &f_rango);
  ui_field_render(s_lcd, &f_boton);
}

static void actualizar_estado(const medidas_t *m)
{
  if (!s_estado_valido || (m->adq != s_adq_ant)) {
    switch (m->adq) {
      case MED_ADQ_INIT:
        ui_field_printf(&f_adq, "INIT");
        ui_field_set_colors(&f_adq, ILI9341_YELLOW, ILI9341_BLACK);
        break;
      case MED_ADQ_RUN:
        ui_field_printf(&f_adq, "RUN");
        ui_field_set_colors(&f_adq, ILI9341_GREEN, ILI9341_BLACK);
        break;
      case MED_ADQ_SIN_DATOS:
        /* Dejaron de llegar resultados: no es un estado de reposo, es
         * una falla, y se muestra como tal. */
        ui_field_printf(&f_adq, "----");
        ui_field_set_colors(&f_adq, ILI9341_RED, ILI9341_BLACK);
        break;
      case MED_ADQ_HOLD:
      default:
        ui_field_printf(&f_adq, "HOLD");
        ui_field_set_colors(&f_adq, ILI9341_CYAN, ILI9341_BLACK);
        break;
    }
    s_adq_ant = m->adq;
  }

  if (!s_estado_valido || (m->cal != s_cal_ant)) {
    if (MED_CAL_OK == m->cal) {
      ui_field_printf(&f_cal, "OK");
      ui_field_set_colors(&f_cal, ILI9341_GREEN, ILI9341_BLACK);
    } else {
      ui_field_printf(&f_cal, "PEND");
      ui_field_set_colors(&f_cal, ILI9341_YELLOW, ILI9341_BLACK);
    }
    s_cal_ant = m->cal;
  }

  if (!s_estado_valido || (m->alarma_sat != s_sat_ant)) {
    badge(&f_sat, m->alarma_sat, "SAT");
    s_sat_ant = m->alarma_sat;
  }
  if (!s_estado_valido || (m->alarma_clip != s_clp_ant)) {
    badge(&f_clp, m->alarma_clip, "CLP");
    s_clp_ant = m->alarma_clip;
  }
  if (!s_estado_valido || (m->alarma_perdida != s_pm_ant)) {
    badge(&f_pm, m->alarma_perdida, "PM");
    s_pm_ant = m->alarma_perdida;
  }

  /* El indicador de rango depende de dos cosas, asi que se repinta si
   * cambia cualquiera de las dos. */
  if (!s_estado_valido || (m->rango != s_rango_ant) ||
      (m->alarma_sobre_rango != s_sobre_ant)) {
    indicador_rango(&f_rango, m->rango, m->alarma_sobre_rango);
    s_rango_ant = m->rango;
    s_sobre_ant = m->alarma_sobre_rango;
  }

  if (!s_estado_valido || (s_boton != s_boton_ant)) {
    estado_boton(&f_boton, s_boton);
    s_boton_ant = s_boton;
  }

  s_estado_valido = true;
}

/* ------------------------------------------------------------------ */
/* Pagina 1: principal                                                 */
/* ------------------------------------------------------------------ */

/* Los rotulos de la pagina 1 en cinco pasos. El paso mas caro es el 3:
 * "Potencia activa" son 15 celdas de 11x18, 2970 pixeles. */
static void rotulos_p1(uint8_t paso)
{
  switch (paso) {
    case 0u:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY,   4,  32, "Tension");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 220,  32, "V");
      break;
    case 1u:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY,   4,  74, "Corriente");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 220,  74, "A");
      break;
    case 2u:
      ili9341_draw_line(s_lcd, ILI9341_DARKGREY, 4, 108, 235, 108);
      ili9341_draw_line(s_lcd, ILI9341_DARKGREY, 4, 188, 235, 188);
      break;
    case 3u:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 4, 120,
             "Potencia activa");
      break;
    case 4u:
    default:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 214, 152, "W");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY,   4, 204, "FP");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 130, 204, "f");
      /* "Hz" corrido de 206 a 214: f1_f paso de 5 a 6 caracteres para
       * poder mostrar 100.00 Hz, y ahora termina en x = 212. */
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 214, 204, "Hz");
      break;
  }
}

static void init_campos_p1(void)
{
  ui_field_init(&f1_v,     118,  28, 6, &ili9341_font_16x26,
                ILI9341_GREEN, ILI9341_BLACK);
  ui_field_init(&f1_i,     118,  70, 6, &ili9341_font_16x26,
                ILI9341_CYAN, ILI9341_BLACK);
  /* Slot reservado para los futuros digitos grandes: hoy 16x26 */
  ui_field_init(&f1_p,      96, 148, 7, &ili9341_font_16x26,
                ILI9341_YELLOW, ILI9341_BLACK);
  ui_field_init(&f1_fp,     32, 204, 6, &ili9341_font_11x18,
                ILI9341_WHITE, ILI9341_BLACK);
  /* Corrido de 92 a 102: f1_fp paso de 5 a 6 caracteres (signo + 3
   * decimales) y ahora termina en x = 98. */
  ui_field_init(&f1_fptag, 102, 209, 3, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);
  ui_field_init(&f1_f,     146, 204, 6, &ili9341_font_11x18,
                ILI9341_WHITE, ILI9341_BLACK);
}

static void actualizar_p1(const medidas_t *m)
{
  campo_mili(&f1_v, m->v_rms_mv, false, m->validez.v_rms);
  campo_mili(&f1_i, m->i_rms_ma, false, m->validez.i_rms);
  campo_mili(&f1_p, m->p_mw, true, m->validez.p);
  campo_escalado(&f1_fp, m->fp_x1000, 3u, true, m->validez.fp);
  campo_tipo_fp(&f1_fptag, m->fp_tipo);
  campo_escalado(&f1_f, m->f_hz_x100, 2u, false, m->validez.f);
}

static ui_field_t *const campos_p1[] = {
  &f1_v, &f1_i, &f1_p, &f1_fp, &f1_fptag, &f1_f
};

/* ------------------------------------------------------------------ */
/* Pagina 2: potencias                                                 */
/* ------------------------------------------------------------------ */

static void fila_potencia(uint16_t y, const char *letra, const char *desc,
                          const char *unidad)
{
  rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 4, y, letra);
  rotulo(&ili9341_font_7x10,  ILI9341_DARKGREY,  4, (uint16_t)(y + 20u), desc);
  rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 202, (uint16_t)(y + 2u), unidad);
}

/* Dos filas por paso: la mas cara es "D"/"distorsion"/"var", 1492
 * pixeles, y el paso 1 suma 2646. Q y D van en var, la unidad que fijo
 * el repositorio para las potencias no activas de la IEEE 1459. */
static void rotulos_p2(uint8_t paso)
{
  switch (paso) {
    case 0u:
      fila_potencia( 30, "P", "activa",   "W");
      fila_potencia( 84, "Q", "reactiva", "var");
      break;
    case 1u:
      fila_potencia(138, "S", "aparente",   "VA");
      fila_potencia(192, "D", "distorsion", "var");
      break;
    case 2u:
    default:
      ili9341_draw_line(s_lcd, ILI9341_DARKGREY, 4, 246, 235, 246);
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 4, 262, "FP");
      break;
  }
}

static void init_campos_p2(void)
{
  ui_field_init(&f2_p,  100,  28, 6, &ili9341_font_16x26,
                ILI9341_YELLOW, ILI9341_BLACK);
  ui_field_init(&f2_q,  100,  82, 6, &ili9341_font_16x26,
                ILI9341_WHITE, ILI9341_BLACK);
  ui_field_init(&f2_s,  100, 136, 6, &ili9341_font_16x26,
                ILI9341_WHITE, ILI9341_BLACK);
  ui_field_init(&f2_d,  100, 190, 6, &ili9341_font_16x26,
                ILI9341_WHITE, ILI9341_BLACK);
  ui_field_init(&f2_fp,  48, 258, 6, &ili9341_font_16x26,
                ILI9341_WHITE, ILI9341_BLACK);
  /* Corrido de 136 a 148: f2_fp paso de 5 a 6 caracteres y ahora
   * termina en x = 144. */
  ui_field_init(&f2_fptag, 148, 266, 3, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);
}

static void actualizar_p2(const medidas_t *m)
{
  campo_mili(&f2_p, m->p_mw, true, m->validez.p);
  /* Si el signo de Q no es confiable, el adaptador ya entrego su valor
     absoluto y el campo se muestra sin signo. */
  campo_mili(&f2_q, m->q_mvar, m->validez.q_con_signo, m->validez.q);
  campo_mili(&f2_s, m->s_mva, false, m->validez.s);
  campo_mili(&f2_d, m->d_mvar, false, m->validez.d);
  campo_escalado(&f2_fp, m->fp_x1000, 3u, true, m->validez.fp);
  campo_tipo_fp(&f2_fptag, m->fp_tipo);
}

static ui_field_t *const campos_p2[] = {
  &f2_p, &f2_q, &f2_s, &f2_d, &f2_fp, &f2_fptag
};

/* ------------------------------------------------------------------ */
/* Pagina 3: calidad                                                   */
/* ------------------------------------------------------------------ */

/* Columna izquierda de la barra de indice i (armonico i + 2). */
static int16_t barra_x(uint8_t i)
{
  return (int16_t)(PANTALLAS_BARRAS_X0 + (uint16_t)i * PANTALLAS_BARRAS_PASO);
}

/* Numeros de los armonicos impares, centrados debajo de sus barras. Los
 * pares quedan sin numero: con el paso de 16 columnas, los de dos cifras
 * se tocarian. */
static void rotulos_armonicos(void)
{
  char txt[4];
  uint8_t h;
  uint16_t ancho;
  uint16_t centro;

  for (h = MEDIDAS_ARMONICO_PRIMERO + 1u;
       h < (MEDIDAS_ARMONICO_PRIMERO + PANTALLAS_BARRAS); h += 2u) {
    (void)snprintf(txt, sizeof txt, "%u", (unsigned)h);
    ancho = (uint16_t)(strlen(txt) * ili9341_font_7x10.width);
    centro = (uint16_t)(barra_x((uint8_t)(h - MEDIDAS_ARMONICO_PRIMERO)) +
                        (PANTALLAS_BARRAS_ANCHO / 2u));
    rotulo(&ili9341_font_7x10, ILI9341_DARKGREY,
           (uint16_t)(centro - (ancho / 2u)), ZONA_ROTULOS_Y, txt);
  }
}

/* El paso mas caro es el 4, la zona de armonicos: el marco (656 pixeles
 * de perimetro), el eje (223), el canal y "esc" (4 celdas de 7x10) y los
 * numeros de los impares (10 celdas), unos 1900 en total. */
static void rotulos_p3(uint8_t paso)
{
  switch (paso) {
    case 0u:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 4,  30, "THDu");
      rotulo(&ili9341_font_7x10,  ILI9341_DARKGREY,  4,  50, "tension");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 196, 32, "%");
      break;
    case 1u:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 4,  84, "THDi");
      rotulo(&ili9341_font_7x10,  ILI9341_DARKGREY,  4, 104, "corriente");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 196, 86, "%");
      break;
    case 2u:
      /* Hasta el issue #31 esta fila era la f, la misma de la pagina 1. */
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 4, 138, "FP1");
      rotulo(&ili9341_font_7x10,  ILI9341_DARKGREY,  4, 158,
             "desplazamiento");
      break;
    case 3u:
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY,   4, 174, "FC");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY,  40, 174, "V");
      rotulo(&ili9341_font_11x18, ILI9341_LIGHTGREY, 124, 174, "I");
      break;
    case 4u:
    default:
      ili9341_draw_rect(s_lcd, ILI9341_DARKGREY, ZONA_X, ZONA_Y, ZONA_W,
                        ZONA_H);
      rotulo(&ili9341_font_7x10, ILI9341_CYAN, 8, ZONA_ENCABEZADO_Y, "I");
      rotulo(&ili9341_font_7x10, ILI9341_DARKGREY, 172, ZONA_ENCABEZADO_Y,
             "esc");
      ili9341_draw_line(s_lcd, ILI9341_DARKGREY, ZONA_EJE_X0,
                        PANTALLAS_BARRAS_BASE_Y, ZONA_EJE_X1,
                        PANTALLAS_BARRAS_BASE_Y);
      rotulos_armonicos();
      break;
  }
}

static void init_campos_p3(void)
{
  ui_field_init(&f3_thdu, 110,  28, 5, &ili9341_font_16x26,
                ILI9341_GREEN, ILI9341_BLACK);
  ui_field_init(&f3_thdi, 110,  82, 5, &ili9341_font_16x26,
                ILI9341_CYAN, ILI9341_BLACK);
  /* Con signo, como el FP: un FP1 negativo es potencia entregada. */
  ui_field_init(&f3_fp1,  110, 136, 6, &ili9341_font_16x26,
                ILI9341_WHITE, ILI9341_BLACK);
  ui_field_init(&f3_fp1tag, 210, 144, 3, &ili9341_font_7x10,
                ILI9341_DARKGREY, ILI9341_BLACK);
  ui_field_init(&f3_fcu,   54, 174, 5, &ili9341_font_11x18,
                ILI9341_GREEN, ILI9341_BLACK);
  ui_field_init(&f3_fci,  138, 174, 5, &ili9341_font_11x18,
                ILI9341_CYAN, ILI9341_BLACK);
  ui_field_init(&f3_hmax,  22, ZONA_ENCABEZADO_Y, 10, &ili9341_font_7x10,
                ILI9341_WHITE, ILI9341_BLACK);
  ui_field_init(&f3_escala, 200, ZONA_ENCABEZADO_Y, 4, &ili9341_font_7x10,
                ILI9341_LIGHTGREY, ILI9341_BLACK);
}

/* El armonico mayor, como "H3   33.3%". Sin THD valido, "H-- -----%". */
static void campo_armonico_mayor(ui_field_t *f, const medidas_t *m)
{
  char valor[MEDIDAS_FMT_ANCHO_MAX + 1u];
  uint8_t mayor;

  if (!m->validez.armonicos_i) {
    medidas_fmt_guiones(valor, ARMONICO_VALOR_ANCHO);
    ui_field_printf(f, "H-- %s%%", valor);
    return;
  }
  mayor = barras_mayor(m->armonicos_i_x10, MEDIDAS_ARMONICOS);
  medidas_fmt_escalado(valor, ARMONICO_VALOR_ANCHO, m->armonicos_i_x10[mayor],
                       1u, false, true);
  ui_field_printf(f, "H%-2u %s%%",
                  (unsigned)(mayor + MEDIDAS_ARMONICO_PRIMERO), valor);
}

/* El fondo de escala vigente, como " 50%", o guiones. */
static void campo_escala(ui_field_t *f, bool valido)
{
  char txt[MEDIDAS_FMT_ANCHO_MAX + 1u];

  if (!valido) {
    medidas_fmt_guiones(txt, f->len);
    ui_field_printf(f, "%s", txt);
    return;
  }
  ui_field_printf(f, "%3ld%%", (long)(barras_escala_fondo(&s_escala) / 10));
}

/* Fija lo que tiene que mostrar cada barra. No dibuja nada. */
static void pedir_barras(const medidas_t *m)
{
  int32_t fondo = barras_escala_fondo(&s_escala);
  barra_t *b;
  uint8_t i;

  for (i = 0u; i < PANTALLAS_BARRAS; i++) {
    b = &s_barras_pedidas[i];
    b->guion = !m->validez.armonicos_i;
    b->recortada = !b->guion &&
                   (m->armonicos_i_x10[i] > BARRAS_FONDO_MAX_X10);
    b->alto = b->guion ? 0u
                       : barras_altura(m->armonicos_i_x10[i], fondo,
                                       PANTALLAS_BARRAS_ALTO);
  }
}

static void actualizar_p3(const medidas_t *m)
{
  campo_escalado(&f3_thdu, m->thd_u_x10, 1u, false, m->validez.thd_u);
  campo_escalado(&f3_thdi, m->thd_i_x10, 1u, false, m->validez.thd_i);
  campo_escalado(&f3_fp1, m->fp1_x1000, 3u, true, m->validez.fp1);
  campo_tipo_fp(&f3_fp1tag, m->fp_tipo);
  campo_escalado(&f3_fcu, m->fc_u_x100, 2u, false, m->validez.fc_u);
  campo_escalado(&f3_fci, m->fc_i_x100, 2u, false, m->validez.fc_i);
  campo_armonico_mayor(&f3_hmax, m);
  campo_escala(&f3_escala, m->validez.armonicos_i);
  pedir_barras(m);
}

static ui_field_t *const campos_p3[] = {
  &f3_thdu, &f3_thdi, &f3_fp1, &f3_fp1tag, &f3_fcu, &f3_fci, &f3_hmax,
  &f3_escala
};

/* Actualiza la escala con el armonico mayor del refresco. Sin armonicos
 * validos la deja como esta, para que al volver las barras no salten, pero
 * corta la cuenta para bajar, que pide refrescos seguidos. */
static void actualizar_escala(const medidas_t *m)
{
  uint8_t mayor;

  if (!m->validez.armonicos_i) {
    barras_escala_sin_datos(&s_escala);
    return;
  }
  mayor = barras_mayor(m->armonicos_i_x10, MEDIDAS_ARMONICOS);
  (void)barras_escala_actualizar(&s_escala, m->armonicos_i_x10[mayor]);
}

/* Pinta las filas desde..hasta-1 por encima del eje de la barra en x. */
static void tramo(int16_t x, uint16_t desde, uint16_t hasta,
                  ili9341_color_t color)
{
  if (hasta <= desde)
    return;
  ili9341_fill_rect(s_lcd, color, x,
                    (int16_t)(PANTALLAS_BARRAS_BASE_Y - hasta),
                    PANTALLAS_BARRAS_ANCHO, (uint16_t)(hasta - desde));
}

/* El guion de una barra sin THD valido, en gris o en negro para borrarlo. */
static void guion(int16_t x, ili9341_color_t color)
{
  ili9341_fill_rect(s_lcd, color,
                    (int16_t)(x + ((PANTALLAS_BARRAS_ANCHO -
                                    PANTALLAS_GUION_ANCHO) / 2u)),
                    (int16_t)PANTALLAS_GUION_Y, PANTALLAS_GUION_ANCHO,
                    PANTALLAS_GUION_ALTO);
}

/* Lleva una barra de lo que muestra a lo que tiene que mostrar pintando
 * solo la diferencia: a lo sumo la barra entera y un guion. */
static void pintar_barra(uint8_t i, const barra_t *vista,
                         const barra_t *pedida)
{
  int16_t x = barra_x(i);
  ili9341_color_t color = pedida->recortada ? ILI9341_RED : ILI9341_CYAN;

  if (pedida->guion) {
    tramo(x, 0u, vista->alto, ILI9341_BLACK);
    guion(x, ILI9341_DARKGREY);
    return;
  }
  if (vista->guion)
    guion(x, ILI9341_BLACK);
  if (vista->guion || (vista->recortada != pedida->recortada)) {
    /* Otro color: se repinta entera y se borra lo que sobre. */
    tramo(x, 0u, pedida->alto, color);
    tramo(x, pedida->alto, vista->alto, ILI9341_BLACK);
    return;
  }
  tramo(x, vista->alto, pedida->alto, color);
  tramo(x, pedida->alto, vista->alto, ILI9341_BLACK);
}

static bool barra_distinta(const barra_t *a, const barra_t *b)
{
  return (a->alto != b->alto) || (a->recortada != b->recortada) ||
         (a->guion != b->guion);
}

/* Al cambiar de pagina las franjas borran la zona: no queda ninguna barra
 * pintada ni pedida. */
static void olvidar_barras(void)
{
  memset(s_barras_vistas, 0, sizeof(s_barras_vistas));
  memset(s_barras_pedidas, 0, sizeof(s_barras_pedidas));
}

/* ------------------------------------------------------------------ */
/* Tabla de paginas y navegacion                                       */
/* ------------------------------------------------------------------ */

typedef struct {
  uint8_t pasos_rotulos;                 /* etapas de rotulos y trazos */
  void (*rotulos)(uint8_t paso);
  void (*init_campos)(void);             /* solo RAM: cero SPI         */
  ui_field_t *const *campos;             /* uno por etapa de repintado */
  uint8_t n_campos;
  void (*actualizar)(const medidas_t *m);
} pantalla_t;

static const pantalla_t s_pantallas[PANTALLAS_CANTIDAD] = {
  { PASOS_ROTULOS_P1, rotulos_p1, init_campos_p1,
    campos_p1, (uint8_t)(sizeof campos_p1 / sizeof campos_p1[0]),
    actualizar_p1 },
  { PASOS_ROTULOS_P2, rotulos_p2, init_campos_p2,
    campos_p2, (uint8_t)(sizeof campos_p2 / sizeof campos_p2[0]),
    actualizar_p2 },
  { PASOS_ROTULOS_P3, rotulos_p3, init_campos_p3,
    campos_p3, (uint8_t)(sizeof campos_p3 / sizeof campos_p3[0]),
    actualizar_p3 },
};

/* Etapas que necesita un cambio a esta pagina: las franjas de limpieza,
 * sus pasos de rotulos, la etapa sin SPI que inicializa los campos, y
 * un campo por etapa. */
static uint8_t etapas_de(const pantalla_t *p)
{
  return (uint8_t)(PANTALLAS_FRANJAS + p->pasos_rotulos + 1u + p->n_campos);
}

/* Limpia una franja del area de contenido. Solo el contenido: la barra
 * de estado y el pie sobreviven al cambio de pagina. */
static void limpiar_franja(uint8_t indice)
{
  uint16_t y = (uint16_t)(PANTALLAS_CONTENIDO_Y +
                          (uint16_t)indice * PANTALLAS_FRANJA_H);
  uint16_t alto = PANTALLAS_FRANJA_H;
  uint16_t fin = (uint16_t)(PANTALLAS_CONTENIDO_Y + PANTALLAS_CONTENIDO_H);

  if (y >= fin)
    return;
  if ((uint16_t)(y + alto) > fin)
    alto = (uint16_t)(fin - y);

  ili9341_fill_rect(s_lcd, ILI9341_BLACK, PANTALLAS_CONTENIDO_X, (int16_t)y,
                    PANTALLAS_CONTENIDO_W, alto);
}

/* Inicializa los campos de la pagina entrante y les volca las ultimas
 * medidas. Las etapas que siguen pintan un campo cada una, ya con su
 * valor, en vez de pintarlo en blanco y repintarlo en el tick siguiente.
 * No toca el SPI: el indicador de pagina del pie queda formateado y lo
 * transmite el primer tick, que llega como maximo 250 ms despues. */
static void preparar_campos(const pantalla_t *p)
{
  p->init_campos();
  p->actualizar(&s_ultimas);
  ui_field_printf(&f_pag, "%u/%u",
                  (unsigned)(s_pagina + 1u), (unsigned)PANTALLAS_CANTIDAD);
}

bool pantallas_dibujo_pendiente(void)
{
  return (s_etapa < s_etapas);
}

void pantallas_avanzar_dibujo(void)
{
  const pantalla_t *p;
  uint8_t etapa;

  if ((NULL == s_lcd) || !pantallas_dibujo_pendiente())
    return;

  p = &s_pantallas[s_pagina];
  etapa = s_etapa++;

  if (etapa < PANTALLAS_FRANJAS) {
    limpiar_franja(etapa);
    return;
  }
  etapa = (uint8_t)(etapa - PANTALLAS_FRANJAS);

  if (etapa < p->pasos_rotulos) {
    p->rotulos(etapa);
    return;
  }
  etapa = (uint8_t)(etapa - p->pasos_rotulos);

  if (0u == etapa) {
    preparar_campos(p);
    return;
  }

  ui_field_render(s_lcd, p->campos[etapa - 1u]);
}

void pantallas_init(ili9341_t *lcd)
{
  if (NULL == lcd)
    return;
  s_lcd = lcd;

  /* Sin ninguna medida todavia: validez en cero, es decir guiones. Es
   * lo que corresponde ver antes del primer resultado. */
  memset(&s_ultimas, 0, sizeof(s_ultimas));
  s_ultimas.adq = MED_ADQ_INIT;
  s_ultimas.cal = MED_CAL_PEND;
  s_ultimas.alarma_sat = MED_ALARMA_SIN_DETECTOR;
  s_ultimas.rango = MED_RANGO_INVALIDO;
  s_ultimas.alarma_sobre_rango = MED_ALARMA_SIN_DETECTOR;
  barras_escala_init(&s_escala);
  olvidar_barras();

  layout_comun();
  s_pagina = 0u;
  s_etapa = 0u;
  s_etapas = etapas_de(&s_pantallas[s_pagina]);

  /* En el arranque el redibujado completo es gratis: la adquisicion
   * todavia no arranco, asi que no hay muestras que perder. */
  while (pantallas_dibujo_pendiente())
    pantallas_avanzar_dibujo();
}

void pantallas_siguiente(void)
{
  if (NULL == s_lcd)
    return;

  s_pagina = (uint8_t)((s_pagina + 1u) % PANTALLAS_CANTIDAD);
  s_etapa = 0u;
  s_etapas = etapas_de(&s_pantallas[s_pagina]);
  olvidar_barras();
}

bool pantallas_barras_pendientes(void)
{
  uint8_t i;

  if ((NULL == s_lcd) || (PAGINA_CALIDAD != s_pagina) ||
      pantallas_dibujo_pendiente())
    return false;

  for (i = 0u; i < PANTALLAS_BARRAS; i++) {
    if (barra_distinta(&s_barras_vistas[i], &s_barras_pedidas[i]))
      return true;
  }
  return false;
}

void pantallas_avanzar_barras(void)
{
  uint8_t i;

  if (!pantallas_barras_pendientes())
    return;

  /* De a una por llamada: entre una y otra el lazo vuelve a drenar los
   * bloques del ADC y a mantener la UART transmitiendo. */
  for (i = 0u; i < PANTALLAS_BARRAS; i++) {
    if (barra_distinta(&s_barras_vistas[i], &s_barras_pedidas[i])) {
      pintar_barra(i, &s_barras_vistas[i], &s_barras_pedidas[i]);
      s_barras_vistas[i] = s_barras_pedidas[i];
      return;
    }
  }
}

void pantallas_tick(const medidas_t *m)
{
  const pantalla_t *p;
  uint8_t i;

  if ((NULL == s_lcd) || (NULL == m))
    return;

  s_ultimas = *m;
  actualizar_escala(m);

  /* La barra de estado y el pie viven fuera del area de contenido, asi
   * que el redibujado de pagina no los pisa y se refrescan igual: una
   * alarma que se enciende tiene que verse en el acto, no cuando
   * termine el redibujado. */
  actualizar_estado(m);
  render_comun();

  /* Con un redibujado en curso el area de contenido esta a medio
   * limpiar: dibujar los campos ahora los borraria la franja siguiente,
   * y ademas el campo todavia puede no existir en su posicion final. */
  if (pantallas_dibujo_pendiente())
    return;

  p = &s_pantallas[s_pagina];
  p->actualizar(m);
  for (i = 0u; i < p->n_campos; ++i)
    ui_field_render(s_lcd, p->campos[i]);
}

void pantallas_set_pulsador(PageButtonStatus estado)
{
  s_boton = estado;
}

uint8_t pantallas_actual(void)
{
  return (uint8_t)(s_pagina + 1u);
}
