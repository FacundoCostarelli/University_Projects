/*! @file test_medidas_adaptador.c
 *  @brief Pruebas en host de la conversión de resultados a `medidas_t`.
 *
 *  Verifica unidades y escalas campo por campo, el redondeo, el fondo de
 *  escala del instrumento, la derivación de validez a partir de las banderas
 *  de la telemetría y la detección de datos viejos.
 */
#include "medidas_adaptador.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*! @brief Instante arbitrario de publicación usado en las pruebas. */
#define T0_MS   10000U

/*! @brief Banderas que la medición activa hoy de forma permanente: la
 *         calibración es identidad y la fase no está compensada. */
#define FLAGS_HOY                                                          \
  (MEDIDAS_FLAG_CALIBRATION_IDENTITY | MEDIDAS_FLAG_PHASE_UNCALIBRATED |   \
   MEDIDAS_FLAG_INVALID)

/*! @brief Las banderas conocidas que el adaptador sabe interpretar. */
#define FLAGS_CONOCIDAS_TODAS   MEDIDAS_FLAGS_REGISTRADAS

/*! @brief Construye una vista coherente de una carga de 230 V y 1.224 A. */
static MeasurementView view_nominal(void)
{
  MeasurementView view;

  memset(&view, 0, sizeof(view));
  view.voltage_ac_rms_v = 230.1f;
  view.current_ac_rms_a = 1.224f;
  view.frequency_hz = 50.02f;
  view.active_power_w = 281.4f;
  view.apparent_power_va = 281.6f;
  view.power_factor = 0.982f;
  view.voltage_thd = 0.024f;  /* fracción: 2.4 % */
  view.current_thd = 0.087f;  /* fracción: 8.7 % */
  view.fundamental_reactive_power_var = 53.6f;
  view.distortion_power_var = 12.5f;
  /* Página 3 (issue #31): con 8,7 % de THDi, FP1 = FP·raíz(1 + THDi²);
     el h3 y el h5 dan ese THD. */
  view.fundamental_power_factor = 0.986f;
  view.voltage_crest_factor = 1.414f;
  view.current_crest_factor = 1.6f;
  view.current_harmonic_ratio[1] = 0.07f;   /* h3 */
  view.current_harmonic_ratio[3] = 0.05f;   /* h5 */
  view.flags = 0U;
  return view;
}

/*! @brief Publica una vista y devuelve el estado inmediato. */
static medidas_t convert(const MeasurementView *view)
{
  medidas_t measurements;

  medidas_adaptador_reset();
  medidas_adaptador_publish(view, T0_MS);
  medidas_adaptador_state(T0_MS, &measurements);
  return measurements;
}

/*! @brief Cada campo llega con su unidad y su escala. */
static void test_unidades_y_escalas(void)
{
  MeasurementView view = view_nominal();
  medidas_t m = convert(&view);

  assert(m.v_rms_mv == 230100);
  assert(m.i_rms_ma == 1224);
  assert(m.p_mw == 281400);
  assert(m.q_mvar == 53600);
  assert(m.s_mva == 281600);
  assert(m.d_mvar == 12500);
  assert(m.fp_x1000 == 982);
  assert(m.f_hz_x100 == 5002);

  /* El THD viaja como fracción y se muestra en porcentaje por diez. */
  assert(m.thd_u_x10 == 24);
  assert(m.thd_i_x10 == 87);

  assert(m.adq == MED_ADQ_RUN);
  assert(m.cal == MED_CAL_OK);
  assert(m.validez.v_rms && m.validez.i_rms && m.validez.p);
  assert(m.validez.q && m.validez.s && m.validez.d);
  assert(m.validez.fp && m.validez.f);
  assert(m.validez.thd_u && m.validez.thd_i);
}

/*! @brief V e I salen del RMS de alterna, el mismo de P, S y FP.
 *
 *  Decisión de Enzo del 20/10/2026. Con el RMS de alterna en V e I la
 *  pantalla cierra consigo misma: V · I = S y P / S = FP. El caso es el del
 *  banco con 2 Vpp sobre 1,65 V de continua en el rango de 10 V, donde la
 *  medición entrega V_AC = 4,2855 V e I_AC = 0,7071 A (identidad).
 */
static void test_v_e_i_son_de_alterna(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;
  int64_t producto_mva;

  view.voltage_ac_rms_v = 4.2855f;
  view.current_ac_rms_a = 0.7071f;
  view.active_power_w = 3.0303f;
  view.apparent_power_va = 3.0303f;
  view.power_factor = 1.0f;
  m = convert(&view);

  assert(m.v_rms_mv == 4286);
  assert(m.i_rms_ma == 707);

  /* V · I reproduce S dentro del redondeo de la pantalla: 4,286 V por
     0,707 A son 3030 mVA, los mismos que informa la medición. El RMS total
     no cerraría: suma la continua que quede después del offset del
     acondicionamiento, que no entra en P ni en S. Con la entrada abierta,
     el ensayo 1 del selector midió 5,34 V de continua en el rango de 10 V
     para 0,025 V de alterna. */
  producto_mva = ((int64_t)m.v_rms_mv * m.i_rms_ma + 500) / 1000;
  assert(llabs(producto_mva - m.s_mva) <= 1);
  assert(m.fp_x1000 == 1000);
}

/*! @brief El redondeo es al más cercano, no truncamiento. */
static void test_redondeo(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.voltage_ac_rms_v = 230.1004f;
  m = convert(&view);
  assert(m.v_rms_mv == 230100);

  view.voltage_ac_rms_v = 230.1006f;
  m = convert(&view);
  assert(m.v_rms_mv == 230101);

  view.active_power_w = -0.0005f;
  m = convert(&view);
  assert(m.p_mw == -1);
}

/*! @brief El fondo de escala del instrumento entra en int32_t. */
static void test_fondo_de_escala(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.voltage_ac_rms_v = 400.0f;   /* rango de 220 Vrms del selector */
  view.current_ac_rms_a = 100.0f;   /* pinza de 100 A / 1 V           */
  view.frequency_hz = 100.0f;       /* frontera superior del estimador */
  view.active_power_w = 40000.0f;   /* 40 kW                          */
  view.apparent_power_va = 40000.0f;
  view.fundamental_reactive_power_var = 40000.0f;
  view.distortion_power_var = 40000.0f;
  m = convert(&view);

  assert(m.v_rms_mv == 400000);
  assert(m.i_rms_ma == 100000);
  assert(m.f_hz_x100 == 10000);
  assert(m.p_mw == 40000000);
  assert(m.s_mva == 40000000);
  assert(m.q_mvar == 40000000);
  assert(m.d_mvar == 40000000);
  assert(m.validez.f);

  /* Valores negativos de P y Q1. */
  view.active_power_w = -40000.0f;
  view.fundamental_reactive_power_var = -40000.0f;
  m = convert(&view);
  assert(m.p_mw == -40000000);
  assert(m.q_mvar == -40000000);
  assert(m.validez.p && m.validez.q);
  assert(m.fp_tipo == MED_FP_CAPACITIVO);
}

/*! @brief Un valor no finito invalida su campo y no se muestra. */
static void test_no_finitos(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.voltage_ac_rms_v = NAN;
  view.current_ac_rms_a = INFINITY;
  view.power_factor = -INFINITY;
  m = convert(&view);

  assert(!m.validez.v_rms);
  assert(!m.validez.i_rms);
  assert(!m.validez.fp);

  /* Los demás campos siguen siendo utilizables. */
  assert(m.validez.f);
  assert(m.validez.thd_u);
}

/*! @brief La frecuencia sólo es válida entre 30 y 100 Hz. */
static void test_frecuencia_fuera_de_rango(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.frequency_hz = 0.0f;
  m = convert(&view);
  assert(!m.validez.f);

  view.frequency_hz = 29.9f;
  m = convert(&view);
  assert(!m.validez.f);

  view.frequency_hz = 30.0f;
  m = convert(&view);
  assert(m.validez.f);

  view.frequency_hz = 100.01f;
  m = convert(&view);
  assert(!m.validez.f);
}

/*! @brief Cada bandera invalida exactamente las magnitudes que afecta. */
static void test_banderas(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  /* Recorte del canal de tensión: cae V, caen las potencias y el THD de
     tensión; la corriente y su THD sobreviven. */
  view = view_nominal();
  view.flags = MEDIDAS_FLAG_VOLTAGE_CLIPPED | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(!m.validez.v_rms && m.validez.i_rms);
  assert(!m.validez.p && !m.validez.q && !m.validez.s && !m.validez.d);
  assert(!m.validez.fp);
  assert(!m.validez.thd_u && m.validez.thd_i);
  assert(!m.validez.fp1 && !m.validez.fc_u);
  assert(m.validez.fc_i && m.validez.armonicos_i);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);
  assert(m.alarma_perdida == MED_ALARMA_INACTIVA);

  /* Recorte del canal de corriente: el espejo del caso anterior. */
  view = view_nominal();
  view.flags = MEDIDAS_FLAG_CURRENT_CLIPPED | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(m.validez.v_rms && !m.validez.i_rms);
  assert(m.validez.thd_u && !m.validez.thd_i);
  assert(!m.validez.fp1 && m.validez.fc_u);
  assert(!m.validez.fc_i && !m.validez.armonicos_i);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);

  /* Pérdida de muestras: no queda nada confiable en la ventana. */
  view = view_nominal();
  view.flags = MEDIDAS_FLAG_ADC_DISCONTINUITY | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(!m.validez.v_rms && !m.validez.i_rms && !m.validez.p);
  assert(!m.validez.q && !m.validez.s && !m.validez.d && !m.validez.fp);
  assert(!m.validez.f && !m.validez.thd_u && !m.validez.thd_i);
  assert(!m.validez.fp1 && !m.validez.fc_u && !m.validez.fc_i);
  assert(!m.validez.armonicos_i);
  assert(m.alarma_perdida == MED_ALARMA_ACTIVA);

  /* Fundamental no determinable: Q1 y D se transmiten como 0.0, así que no
     se pueden mostrar como número, y el factor de potencia tampoco. P y S
     siguen siendo válidas: son el valor medio y el producto de los RMS
     totales de lo que hay en el pin, medidos sin suponer una fundamental. */
  view = view_nominal();
  view.flags = MEDIDAS_FLAG_FUNDAMENTAL_INVALID | MEDIDAS_FLAG_INVALID;
  view.fundamental_reactive_power_var = 0.0f;
  view.distortion_power_var = 0.0f;
  m = convert(&view);
  assert(!m.validez.q && !m.validez.d && !m.validez.fp);
  assert(m.validez.p && m.validez.s);
  assert(m.fp_tipo == MED_FP_DESCONOCIDO);
  /* cos phi1 sale de la fundamental; el factor de cresta, no. */
  assert(!m.validez.fp1 && m.validez.fc_u && m.validez.fc_i);

  /* THD inválido por canal. */
  view = view_nominal();
  view.flags = MEDIDAS_FLAG_VOLTAGE_THD_INVALID | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(!m.validez.thd_u && m.validez.thd_i);

  view = view_nominal();
  view.flags = MEDIDAS_FLAG_CURRENT_THD_INVALID | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(m.validez.thd_u && !m.validez.thd_i);

  /* Calibración identidad: no invalida números, sólo avisa en la barra. */
  view = view_nominal();
  view.flags = MEDIDAS_FLAG_CALIBRATION_IDENTITY | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(m.cal == MED_CAL_PEND);
  assert(m.validez.v_rms && m.validez.i_rms && m.validez.p);
  assert(m.validez.q && m.validez.s && m.validez.d && m.validez.fp);
  assert(m.validez.f && m.validez.thd_u && m.validez.thd_i);
  assert(m.validez.fp1 && m.validez.fc_u && m.validez.fc_i);
  assert(m.validez.armonicos_i);
}

/*! @brief Sin potencia aparente el factor de potencia no está definido. */
static void test_fp_sin_potencia(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.apparent_power_va = 0.0f;
  m = convert(&view);
  assert(!m.validez.fp);
}

/*! @brief Sin fundamental, el FP va a guiones por más que P y S existan.
 *
 *  Es el caso de la entrada abierta (ensayo B5): P y S salen de dos ruidos
 *  y su cociente da un número plausible que cambia en cada ventana. El
 *  ensayo en placa leyó 0.874 y 0.851 en la pantalla mientras el visor
 *  informaba entre 0.52 y 0.78, con la misma señal.
 */
static void test_fp_sin_fundamental(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  /* Un cociente P/S perfectamente formado, pero sin fundamental. */
  view.active_power_w = 0.874f;
  view.apparent_power_va = 1.0f;
  view.power_factor = 0.874f;
  view.flags = FLAGS_HOY | MEDIDAS_FLAG_FUNDAMENTAL_INVALID;
  m = convert(&view);
  assert(m.fp_x1000 == 874);     /* el valor se convierte igual... */
  assert(!m.validez.fp);         /* ...pero no se puede mostrar     */
  assert(m.validez.p && m.validez.s);

  /* Con fundamental válida, el mismo cociente sí se muestra. */
  view.flags = FLAGS_HOY;
  m = convert(&view);
  assert(m.validez.fp);
}

/*! @brief cos phi1, el factor de cresta y los armónicos llegan con su escala
 *         (issue #31). */
static void test_calidad_escalas(void)
{
  MeasurementView view = view_nominal();
  medidas_t m = convert(&view);

  assert(m.fp1_x1000 == 986);
  assert(m.fc_u_x100 == 141);
  assert(m.fc_i_x100 == 160);
  /* De fracción de la fundamental a porcentaje por diez, del h2 al h15. */
  assert(m.armonicos_i_x10[0] == 0);
  assert(m.armonicos_i_x10[1] == 70);
  assert(m.armonicos_i_x10[3] == 50);
  assert(m.validez.fp1 && m.validez.fc_u && m.validez.fc_i);
  assert(m.validez.armonicos_i);

  /* Redondeo al más cercano, como el THD. */
  view.current_harmonic_ratio[1] = 1.0f / 3.0f;
  view.current_harmonic_ratio[MEDIDAS_ARMONICOS - 1U] = 1.0f / 15.0f;
  m = convert(&view);
  assert(m.armonicos_i_x10[1] == 333);
  assert(m.armonicos_i_x10[MEDIDAS_ARMONICOS - 1U] == 67);
}

/*! @brief Los armónicos de la corriente valen lo mismo que su THD: salen de
 *         la misma FFT. */
static void test_armonicos_siguen_al_thd_i(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_CURRENT_THD_INVALID;
  m = convert(&view);
  assert(!m.validez.thd_i);
  assert(!m.validez.armonicos_i);
  assert(m.validez.thd_u);

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_CURRENT_CLIPPED;
  m = convert(&view);
  assert(!m.validez.armonicos_i);

  /* Un armónico no finito invalida la fila entera: las barras se leen
     juntas, y una sola en guiones haría creer que las otras valen. */
  view = view_nominal();
  view.current_harmonic_ratio[6] = NAN;
  m = convert(&view);
  assert(!m.validez.armonicos_i);
  assert(m.validez.thd_i);
}

/*! @brief cos phi1 va a guiones sin fundamental y con un recorte en
 *         cualquier canal, como Q1. No depende de la calibración de fase:
 *         su rótulo ind/cap sí. */
static void test_fp1_sin_fundamental(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_FUNDAMENTAL_INVALID;
  m = convert(&view);
  assert(!m.validez.fp1);

  view.flags = FLAGS_HOY;
  m = convert(&view);
  assert(m.validez.fp1);
  assert(m.fp_tipo == MED_FP_DESCONOCIDO);

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_VOLTAGE_CLIPPED;
  m = convert(&view);
  assert(!m.validez.fp1);
}

/*! @brief El factor de cresta de cada canal va a guiones con el recorte de
 *         ese canal, que achata el pico, y cuando el procesador lo deja en 0
 *         porque el canal no tiene señal. */
static void test_cresta_con_recorte(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_VOLTAGE_CLIPPED;
  m = convert(&view);
  assert(!m.validez.fc_u);
  assert(m.validez.fc_i);

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_CURRENT_CLIPPED;
  m = convert(&view);
  assert(m.validez.fc_u);
  assert(!m.validez.fc_i);

  view.flags = FLAGS_HOY;
  view.current_crest_factor = 0.0f;
  m = convert(&view);
  assert(!m.validez.fc_i);
  assert(m.validez.fc_u);

  view = view_nominal();
  view.voltage_crest_factor = 0.0f;
  m = convert(&view);
  assert(!m.validez.fc_u);
  assert(m.validez.fc_i);

  view.voltage_crest_factor = INFINITY;
  m = convert(&view);
  assert(!m.validez.fc_u);
}

/*! @brief Cada alarma se retiene encendida un tiempo mínimo.
 *
 *  Una alarma que dure una sola ventana de 200 ms puede caer entre dos
 *  refrescos de 250 ms de la pantalla y no verse nunca.
 */
static void test_retencion_de_alarmas(void)
{
  MeasurementView sana = view_nominal();
  MeasurementView con_clip = view_nominal();
  medidas_t m;

  con_clip.flags = MEDIDAS_FLAG_VOLTAGE_CLIPPED | MEDIDAS_FLAG_INVALID;

  medidas_adaptador_reset();

  /* Una única ventana con recorte, seguida de ventanas sanas. */
  medidas_adaptador_publish(&con_clip, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);

  medidas_adaptador_publish(&sana, T0_MS + 200U);
  medidas_adaptador_state(T0_MS + 250U, &m);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);   /* sigue retenida       */
  assert(m.validez.v_rms);                      /* la tensión ya vale   */

  /* Justo antes de vencer sigue encendida; al vencer cae al estado de la
     última ventana recibida, que ya es sana. */
  medidas_adaptador_state(
      T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS - 1U, &m);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);
  medidas_adaptador_state(T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS, &m);
  assert(m.alarma_clip == MED_ALARMA_INACTIVA);

  /* Las ventanas se acumulan: la segunda reinicia la cuenta desde su
     propio instante, no desde la primera. */
  medidas_adaptador_reset();
  medidas_adaptador_publish(&con_clip, T0_MS);
  medidas_adaptador_publish(&con_clip, T0_MS + 1000U);
  medidas_adaptador_publish(&sana, T0_MS + 1200U);
  medidas_adaptador_state(
      T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS + 999U, &m);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);
  medidas_adaptador_state(
      T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS + 1000U, &m);
  assert(m.alarma_clip == MED_ALARMA_INACTIVA);

  /* La pérdida de muestras se retiene igual, y sobrevive a que dejen de
     llegar resultados: ADQ:---- no borra la causa. */
  medidas_adaptador_reset();
  con_clip.flags = MEDIDAS_FLAG_ADC_DISCONTINUITY | MEDIDAS_FLAG_INVALID;
  medidas_adaptador_publish(&con_clip, T0_MS);
  medidas_adaptador_publish(&sana, T0_MS + 200U);
  medidas_adaptador_state(T0_MS + 200U + MEDIDAS_ADAPTADOR_TIMEOUT_MS, &m);
  assert(m.adq == MED_ADQ_SIN_DATOS);
  assert(m.alarma_perdida == MED_ALARMA_ACTIVA);
  medidas_adaptador_state(
      T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS, &m);
  assert(m.alarma_perdida == MED_ALARMA_INACTIVA);

  /* Sin ninguna ventana con alarma, nada se enciende: la retención no
     puede inventar una alarma que nunca se activó. */
  medidas_adaptador_reset();
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_clip == MED_ALARMA_INACTIVA);
  assert(m.alarma_perdida == MED_ALARMA_INACTIVA);
  medidas_adaptador_publish(&sana, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_clip == MED_ALARMA_INACTIVA);
  assert(m.alarma_perdida == MED_ALARMA_INACTIVA);
}

/*! @brief La retención se apaga al vencer, sin revivir en la vuelta del
 *         contador de milisegundos. */
static void test_retencion_en_la_vuelta_del_contador(void)
{
  MeasurementView con_clip = view_nominal();
  MeasurementView sana = view_nominal();
  medidas_t m;

  con_clip.flags = MEDIDAS_FLAG_VOLTAGE_CLIPPED | MEDIDAS_FLAG_INVALID;

  medidas_adaptador_reset();
  medidas_adaptador_publish(&con_clip, 0xFFFFFF00UL);
  medidas_adaptador_publish(&sana, 0xFFFFFF00UL + 200U);
  medidas_adaptador_state(0xFFFFFF00UL + 100U, &m);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);

  /* El vencimiento cae del otro lado de la vuelta del contador. */
  medidas_adaptador_state(
      0xFFFFFF00UL + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS, &m);
  assert(m.alarma_clip == MED_ALARMA_INACTIVA);
}

/*! @brief Sin fase calibrada no se afirma ind ni cap, y Q va sin signo.
 *
 *  `telemetry.h` documenta que con `MEAS_FLAG_PHASE_UNCALIBRATED` el signo
 *  de Q1 es provisorio pero su módulo sigue siendo utilizable.
 */
static void test_fase_sin_calibrar(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = MEDIDAS_FLAG_PHASE_UNCALIBRATED | MEDIDAS_FLAG_INVALID;
  view.fundamental_reactive_power_var = -53.6f;
  m = convert(&view);

  assert(!m.validez.q_con_signo);
  assert(m.fp_tipo == MED_FP_DESCONOCIDO);

  /* El valor absoluto: si el indicador no afirma el carácter de la carga,
     el signo del número tampoco puede afirmarlo. */
  assert(m.q_mvar == 53600);
  assert(m.validez.q);

  /* Con la fase calibrada sí se afirma, y el signo vuelve. */
  view.flags = 0U;
  m = convert(&view);
  assert(m.validez.q_con_signo);
  assert(m.q_mvar == -53600);
  assert(m.fp_tipo == MED_FP_CAPACITIVO);

  view.fundamental_reactive_power_var = 53.6f;
  m = convert(&view);
  assert(m.fp_tipo == MED_FP_INDUCTIVO);

  /* Un Q1 exactamente nulo no permite afirmar ninguno de los dos. */
  view.fundamental_reactive_power_var = 0.0f;
  m = convert(&view);
  assert(m.fp_tipo == MED_FP_DESCONOCIDO);
}

/*! @brief La combinación de banderas de hoy deja la pantalla utilizable.
 *
 *  Es la condición que fijó la decisión D4: `MEAS_FLAG_INVALID` está activa
 *  de forma permanente porque faltan las dos calibraciones. Si se tomara al
 *  pie de la letra, la pantalla estaría siempre en guiones.
 */
static void test_invalid_por_falta_de_calibracion(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = FLAGS_HOY;
  m = convert(&view);

  assert(m.cal == MED_CAL_PEND);
  assert(m.validez.v_rms && m.validez.i_rms);
  assert(m.validez.p && m.validez.q && m.validez.s && m.validez.d);
  assert(m.validez.fp && m.validez.f);
  assert(m.validez.thd_u && m.validez.thd_i);

  /* Lo único que la falta de fase se lleva es el carácter de la carga. */
  assert(!m.validez.q_con_signo);
  assert(m.fp_tipo == MED_FP_DESCONOCIDO);
}

/*! @brief Comprueba que no quede ninguna magnitud en pantalla. */
static void assert_todo_invalido(const medidas_t *m, const char *caso)
{
  if (m->validez.v_rms || m->validez.i_rms || m->validez.p || m->validez.q ||
      m->validez.s || m->validez.d || m->validez.fp || m->validez.f ||
      m->validez.thd_u || m->validez.thd_i || m->validez.fp1 ||
      m->validez.fc_u || m->validez.fc_i || m->validez.armonicos_i ||
      (m->fp_tipo != MED_FP_DESCONOCIDO))
  {
    printf("%s: quedo alguna magnitud valida en pantalla\n", caso);
    assert(0);
  }
}

/*! @brief Una invalidez que no se puede atribuir invalida todo.
 *
 *  Es la otra mitad de la decisión D4, y tiene dos reglas porque ninguna de
 *  las dos alcanza sola.
 */
static void test_invalidez_no_atribuible(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  /* Regla 2: MEAS_FLAG_INVALID sin ninguna causa conocida. */
  view.flags = MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert_todo_invalido(&m, "INVALID sin causa");

  /* Regla 1: un bit que el adaptador no conoce, solo. Vale incluso sin
     MEAS_FLAG_INVALID: si no se sabe que significa el bit, tampoco se sabe
     si los numeros siguen valiendo. */
  view.flags = (1UL << 16);
  m = convert(&view);
  assert_todo_invalido(&m, "bit desconocido solo");

  /* El hueco que la regla 2 no cubre: con la calibracion pendiente,
     MEAS_FLAG_CALIBRATION_IDENTITY esta siempre activa, de modo que
     "INVALID sin causa conocida" nunca se cumple y una causa nueva pasaria
     inadvertida. Con la regla 1, el bit desconocido invalida igual. */
  view.flags = MEDIDAS_FLAG_CALIBRATION_IDENTITY | (1UL << 16);
  m = convert(&view);
  assert_todo_invalido(&m, "bit desconocido con CALIBRATION_IDENTITY");

  /* Y con todas las banderas que la medicion activa hoy, mas el bit nuevo:
     es el caso real del selector fisico de rango durante un cambio. */
  view.flags = FLAGS_HOY | (1UL << 16);
  m = convert(&view);
  assert_todo_invalido(&m, "bit desconocido con las banderas de hoy");

  /* El bit mas alto que no es MEAS_FLAG_INVALID tambien cuenta. */
  view.flags = (1UL << 30);
  m = convert(&view);
  assert_todo_invalido(&m, "bit 30 desconocido");

  /* Control: todas las banderas registradas juntas NO caen en esta regla.
     Cada una invalida lo que le corresponde, pero la frecuencia, que solo
     depende de la perdida de muestras, sigue el camino normal. */
  view.flags = FLAGS_CONOCIDAS_TODAS;
  m = convert(&view);
  assert(m.cal == MED_CAL_PEND);
  assert(m.alarma_clip == MED_ALARMA_ACTIVA);
  assert(m.alarma_perdida == MED_ALARMA_ACTIVA);
}

/*! @brief Con el HSI de respaldo la frecuencia va a guiones, y nada más.
 *
 *  El error del HSI (±1 % a 25 °C y hasta ±4 % en temperatura, de 0,5 a
 *  2 Hz a 50 Hz) supera las centésimas que muestra la pantalla. El firmware acompaña la bandera con
 *  MEAS_FLAG_INVALID, y como es una causa conocida no se lleva el resto de
 *  los números: V, I, potencias y THD no dependen de la escala de tiempo.
 */
static void test_frecuencia_con_reloj_de_respaldo(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = FLAGS_HOY | (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
               MEDIDAS_FLAG_CLOCK_HSI_FALLBACK;
  m = convert(&view);
  assert(m.f_hz_x100 == 5002);   /* el valor llega...           */
  assert(!m.validez.f);          /* ...pero no se puede mostrar */
  assert(m.validez.v_rms && m.validez.i_rms && m.validez.p);
  assert(m.validez.q && m.validez.s && m.validez.d && m.validez.fp);
  assert(m.validez.thd_u && m.validez.thd_i);
  assert(m.rango == MED_RANGO_10V);

  /* Sola con MEAS_FLAG_INVALID tampoco es una invalidez no atribuible. */
  view.flags = MEDIDAS_FLAG_CLOCK_HSI_FALLBACK | MEDIDAS_FLAG_INVALID;
  m = convert(&view);
  assert(!m.validez.f);
  assert(m.validez.v_rms && m.validez.p && m.validez.thd_u);

  /* Con HSE, la misma ventana muestra la frecuencia. */
  view.flags = FLAGS_HOY;
  m = convert(&view);
  assert(m.validez.f);
}

/*! @brief Si dejan de llegar resultados, la pantalla lo refleja. */
static void test_datos_viejos(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();

  /* Antes del primer resultado: ADQ en INIT y ningún número. */
  medidas_adaptador_state(T0_MS, &m);
  assert(m.adq == MED_ADQ_INIT);
  assert(!m.validez.v_rms && !m.validez.p && !m.validez.f);

  medidas_adaptador_publish(&view, T0_MS);

  /* Dentro del umbral el dato sigue vigente. */
  medidas_adaptador_state(T0_MS + MEDIDAS_ADAPTADOR_TIMEOUT_MS - 1U, &m);
  assert(m.adq == MED_ADQ_RUN);
  assert(m.validez.v_rms);

  /* Al alcanzarlo, todos los campos pasan a guiones. */
  medidas_adaptador_state(T0_MS + MEDIDAS_ADAPTADOR_TIMEOUT_MS, &m);
  assert(m.adq == MED_ADQ_SIN_DATOS);
  assert(!m.validez.v_rms && !m.validez.i_rms && !m.validez.p);
  assert(!m.validez.q && !m.validez.s && !m.validez.d && !m.validez.fp);
  assert(!m.validez.f && !m.validez.thd_u && !m.validez.thd_i);
  assert(m.fp_tipo == MED_FP_DESCONOCIDO);

  /* Un resultado nuevo la devuelve a RUN. */
  medidas_adaptador_publish(&view, T0_MS + 5000U);
  medidas_adaptador_state(T0_MS + 5000U, &m);
  assert(m.adq == MED_ADQ_RUN);
  assert(m.validez.v_rms);
}

/*! @brief La antigüedad se mide bien cuando HAL_GetTick() da la vuelta. */
static void test_vuelta_del_contador(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();
  medidas_adaptador_publish(&view, 0xFFFFFF00UL);

  medidas_adaptador_state(0xFFFFFF00UL + 100U, &m);
  assert(m.adq == MED_ADQ_RUN);

  medidas_adaptador_state(0xFFFFFF00UL + MEDIDAS_ADAPTADOR_TIMEOUT_MS, &m);
  assert(m.adq == MED_ADQ_SIN_DATOS);
}

/*! @brief `SAT` no tiene detector: muestra guiones pase lo que pase.
 *
 *  `SAT` se refiere a la saturación del front-end analógico anterior al ADC,
 *  y no hay nada en el firmware que la mida. Comparar el RMS contra el fondo
 *  de escala del rango no es ese detector: es el sobre-rango, que afirma otra
 *  cosa y vive en `alarma_sobre_rango`. Mientras el detector no exista,
 *  `alarma_sat` no puede valer nada más que SIN_DETECTOR, ni siquiera con un
 *  rango conocido y la tensión por las nubes.
 */
static void test_saturacion_sin_detector(void)
{
  MeasurementView view = view_nominal();
  medidas_t m = convert(&view);
  uint8_t range_id;

  assert(m.alarma_sat == MED_ALARMA_SIN_DETECTOR);

  medidas_adaptador_reset();
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_sat == MED_ALARMA_SIN_DETECTOR);

  for (range_id = 0U; range_id <= 5U; range_id++)
  {
    view = view_nominal();
    view.flags = ((uint32_t)range_id << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
                 MEDIDAS_FLAG_VOLTAGE_OVER_RANGE;
    view.voltage_ac_rms_v = 1000.0f;
    m = convert(&view);
    assert(m.alarma_sat == MED_ALARMA_SIN_DETECTOR);
  }
}

/*! @brief Cada posición de la llave llega al modelo con su rango. */
static void test_rango_por_posicion(void)
{
  static const med_rango_t esperado[6] = {
    MED_RANGO_INVALIDO, MED_RANGO_0V1, MED_RANGO_1V,
    MED_RANGO_10V, MED_RANGO_100V, MED_RANGO_220V
  };
  uint8_t range_id;

  for (range_id = 0U; range_id <= 5U; range_id++)
  {
    MeasurementView view = view_nominal();
    medidas_t m;

    view.flags = ((uint32_t)range_id << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT);
    view.voltage_ac_rms_v = 0.0f;
    m = convert(&view);
    assert(m.rango == esperado[range_id]);
  }
}

/*! @brief Sin posición válida no se afirma ningún rango.
 *
 *  Son dos caminos: la bandera de rango inestable, y un identificador que no
 *  corresponde a ninguna posición de la llave. Los dos terminan en guiones.
 */
static void test_rango_sin_posicion_valida(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;
  uint8_t range_id;

  /* Posición estable en 10 V, pero la bandera dice que está en rebote. */
  view.voltage_ac_rms_v = 0.0f;
  view.flags = (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
               MEDIDAS_FLAG_RANGE_UNSTABLE;
  m = convert(&view);
  assert(m.rango == MED_RANGO_INVALIDO);
  assert(m.alarma_sobre_rango == MED_ALARMA_SIN_DETECTOR);

  /* Identificadores que la llave no puede producir: 6 y 7 caben en la
     máscara de tres bits, así que llegan hasta acá sin invalidar nada. */
  for (range_id = 6U; range_id <= 7U; range_id++)
  {
    view = view_nominal();
    view.voltage_ac_rms_v = 0.0f;
    view.flags = ((uint32_t)range_id << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT);
    m = convert(&view);
    assert(m.rango == MED_RANGO_INVALIDO);
    assert(m.alarma_sobre_rango == MED_ALARMA_SIN_DETECTOR);
  }
}

/*! @brief El sobre-rango sale de la bandera del firmware, no de la tensión.
 *
 *  Desde el 20/10/2026 el umbral vive en `range_selector_is_over_range()` y
 *  lo prueba `test_signal_tools.c`. La pantalla no lo recalcula: con la
 *  bandera apagada no hay sobre-rango por grande que sea la tensión, y con
 *  la bandera encendida lo hay aunque la tensión sea cero. Si la pantalla
 *  volviera a comparar por su cuenta, este caso lo delataría.
 */
static void test_sobre_rango_sale_de_la_bandera(void)
{
  uint8_t range_id;

  for (range_id = 1U; range_id <= 5U; range_id++)
  {
    MeasurementView view = view_nominal();
    medidas_t m;
    uint32_t rango = ((uint32_t)range_id << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT);

    view.flags = FLAGS_HOY | rango;
    view.voltage_ac_rms_v = 1000.0f;
    m = convert(&view);
    assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);

    view.flags = FLAGS_HOY | rango | MEDIDAS_FLAG_VOLTAGE_OVER_RANGE;
    view.voltage_ac_rms_v = 0.0f;
    m = convert(&view);
    assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);
  }
}

/*! @brief La bandera de sobre-rango no invalida ninguna magnitud.
 *
 *  Afirma que el rango elegido se queda chico, no que los números estén
 *  mal: si la señal llega a recortar, eso lo dice `VOLTAGE_CLIPPED`. Por eso
 *  el firmware no la acompaña con `MEAS_FLAG_INVALID`, y tampoco es un bit
 *  desconocido que deje la pantalla en guiones.
 */
static void test_sobre_rango_no_invalida(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = FLAGS_HOY | (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
               MEDIDAS_FLAG_VOLTAGE_OVER_RANGE;
  m = convert(&view);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);
  assert(m.validez.v_rms && m.validez.i_rms && m.validez.p);
  assert(m.validez.q && m.validez.s && m.validez.d && m.validez.fp);
  assert(m.validez.f && m.validez.thd_u && m.validez.thd_i);
  assert(m.alarma_clip == MED_ALARMA_INACTIVA);
  assert(m.alarma_sat == MED_ALARMA_SIN_DETECTOR);
}

/*! @brief Sin un rango que mostrar, la bandera no se afirma.
 *
 *  El firmware sólo la evalúa con posición válida, pero la pantalla no
 *  depende de eso: sin rango en el pie, ni encendida ni apagada.
 */
static void test_sobre_rango_sin_rango(void)
{
  static const uint32_t sin_rango[3] = {
    (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) | MEDIDAS_FLAG_RANGE_UNSTABLE,
    (0UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT),
    (6UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT)
  };
  uint8_t caso;

  for (caso = 0U; caso < 3U; caso++)
  {
    MeasurementView view = view_nominal();
    medidas_t m;

    view.flags = sin_rango[caso] | MEDIDAS_FLAG_VOLTAGE_OVER_RANGE;
    m = convert(&view);
    assert(m.rango == MED_RANGO_INVALIDO);
    assert(m.alarma_sobre_rango == MED_ALARMA_SIN_DETECTOR);
  }
}

/*! @brief Banderas de una ventana en el rango pedido, con o sin sobre-rango. */
static uint32_t flags_rango(uint32_t range_id, bool sobre_rango)
{
  return (range_id << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
         (sobre_rango ? MEDIDAS_FLAG_VOLTAGE_OVER_RANGE : 0UL);
}

/*! @brief El sobre-rango se retiene dos segundos, igual que CLP y PM. */
static void test_sobre_rango_retenido(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();

  /* Una sola ventana en sobre-rango. */
  view.flags = flags_rango(3U, true);
  medidas_adaptador_publish(&view, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  /* Las ventanas siguientes vuelven a estar en rango: la alarma se retiene
     igual, porque lo que afirma es que el rango se quedó chico. */
  view.flags = flags_rango(3U, false);
  medidas_adaptador_publish(&view, T0_MS + 200U);
  medidas_adaptador_state(T0_MS + 200U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);
  assert(m.rango == MED_RANGO_10V);

  medidas_adaptador_state(
      T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS - 1U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  medidas_adaptador_state(T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);
}

/*! @brief Cambiar de rango borra la retención de sobre-rango.
 *
 *  El aviso se refiere al rango con el que se midió: una vez que la llave
 *  pasó a otro rango, seguir mostrándolo en rojo lo afirma del rango nuevo,
 *  que es falso, y puede llevar al operador a subir de rango de más.
 */
static void test_sobre_rango_se_borra_al_cambiar_de_rango(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();

  /* Sobre-rango en 10 V. */
  view.flags = flags_rango(3U, true);
  medidas_adaptador_publish(&view, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.rango == MED_RANGO_10V);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  /* La llave pasa a 100 V dentro de los dos segundos de retención, y el
     firmware ya no ve sobre-rango en el rango nuevo. */
  view.flags = flags_rango(4U, false);
  medidas_adaptador_publish(&view, T0_MS + 200U);
  medidas_adaptador_state(T0_MS + 200U, &m);
  assert(m.rango == MED_RANGO_100V);
  assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);

  /* Y no reaparece al refrescar la pantalla sin datos nuevos. */
  medidas_adaptador_state(T0_MS + 400U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);
}

/*! @brief El rango nuevo puede estar en sobre-rango por su propio mérito.
 *
 *  Borrar la retención no es lo mismo que silenciar el aviso: si la señal
 *  también pasa el umbral del rango nuevo, el aviso le corresponde a éste y
 *  tiene que quedar encendido.
 */
static void test_sobre_rango_vuelve_con_el_rango_nuevo(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();

  view.flags = flags_rango(3U, true);
  medidas_adaptador_publish(&view, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  /* El rango de 100 V también está en sobre-rango. */
  view.flags = flags_rango(4U, true);
  medidas_adaptador_publish(&view, T0_MS + 200U);
  medidas_adaptador_state(T0_MS + 200U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  /* Y la retención cuenta desde esa ventana, la del rango nuevo, no desde
     la del rango anterior. */
  view.flags = flags_rango(4U, false);
  medidas_adaptador_publish(&view, T0_MS + 400U);
  medidas_adaptador_state(T0_MS + 400U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  medidas_adaptador_state(
      T0_MS + 200U + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS - 1U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);
  medidas_adaptador_state(
      T0_MS + 200U + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);
}

/*! @brief Una posición inválida no borra la retención.
 *
 *  Pasar de un rango a otro hace que la llave cruce por posiciones que no
 *  afirman nada —ningún cable a masa, o dos a la vez—, y eso no es un rango
 *  nuevo contra el que el aviso resulte falso: mientras no llegue un rango
 *  distinto y válido, la retención sigue, como la documenta
 *  `medidas_adaptador_state()`.
 */
static void test_sobre_rango_sobrevive_a_la_posicion_invalida(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();

  view.flags = flags_rango(3U, true);
  medidas_adaptador_publish(&view, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  /* La llave en tránsito: la posición no es válida, el firmware no evalúa
     el sobre-rango y el rango va a guiones. */
  view.flags = flags_rango(3U, false) | MEDIDAS_FLAG_RANGE_UNSTABLE;
  medidas_adaptador_publish(&view, T0_MS + 200U);
  medidas_adaptador_state(T0_MS + 200U, &m);
  assert(m.rango == MED_RANGO_INVALIDO);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  /* Al apoyarse en el rango nuevo, el aviso del anterior se borra. */
  view.flags = flags_rango(4U, false);
  medidas_adaptador_publish(&view, T0_MS + 400U);
  medidas_adaptador_state(T0_MS + 400U, &m);
  assert(m.rango == MED_RANGO_100V);
  assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);
}

/*! @brief Volver al mismo rango no reinicia ni borra la retención. */
static void test_sobre_rango_mismo_rango_conserva_la_retencion(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  medidas_adaptador_reset();

  view.flags = flags_rango(3U, true);
  medidas_adaptador_publish(&view, T0_MS);

  /* Ventanas siguientes en el mismo rango y ya en rango: se retiene. */
  view.flags = flags_rango(3U, false);
  medidas_adaptador_publish(&view, T0_MS + 200U);
  medidas_adaptador_publish(&view, T0_MS + 400U);
  medidas_adaptador_state(
      T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS - 1U, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_ACTIVA);

  medidas_adaptador_state(T0_MS + MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS, &m);
  assert(m.alarma_sobre_rango == MED_ALARMA_INACTIVA);
}

/*! @brief Un resultado viejo deja el rango en guiones.
 *
 *  El rango viaja en las banderas de la medición: si dejaron de llegar
 *  resultados, lo último que se supo de la llave es igual de viejo que los
 *  números, y la llave pudo haberse movido. No se afirma.
 */
static void test_rango_con_datos_viejos(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = (4UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT);
  view.voltage_ac_rms_v = 10.0f;

  medidas_adaptador_reset();
  medidas_adaptador_publish(&view, T0_MS);
  medidas_adaptador_state(T0_MS, &m);
  assert(m.rango == MED_RANGO_100V);

  medidas_adaptador_state(T0_MS + MEDIDAS_ADAPTADOR_TIMEOUT_MS, &m);
  assert(m.adq == MED_ADQ_SIN_DATOS);
  assert(m.rango == MED_RANGO_INVALIDO);

  /* Y antes del primer resultado tampoco hay rango que afirmar. */
  medidas_adaptador_reset();
  medidas_adaptador_state(T0_MS, &m);
  assert(m.rango == MED_RANGO_INVALIDO);
  assert(m.alarma_sobre_rango == MED_ALARMA_SIN_DETECTOR);
}

/*! @brief Cada bit registrado es interpretado, y cada uno fuera del registro
 *         deja la pantalla entera en guiones.
 *
 *  Recorre los 32 bits uno por uno, cada uno junto con las banderas de hoy.
 *  Es la regla 1 sin excepciones: el registro de compilación garantiza que
 *  el firmware no transmita un bit que la pantalla no conoce, y esta prueba
 *  que lo que la pantalla no conoce no se muestra nunca como número.
 */
static void test_registro_de_bits(void)
{
  uint8_t bit;

  for (bit = 0U; bit < 32U; bit++)
  {
    MeasurementView view = view_nominal();
    uint32_t mascara = (1UL << bit);
    medidas_t m;

    view.flags = FLAGS_HOY | (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT) |
                 mascara;
    m = convert(&view);

    if ((mascara & MEDIDAS_FLAGS_REGISTRADAS) == 0UL)
    {
      assert_todo_invalido(&m, "bit fuera del registro");
    }
    else
    {
      /* Un bit registrado puede invalidar lo suyo, pero nunca todo: la
         tensión sólo cae con lo que afecta al canal de tensión. */
      bool afecta_tension =
          (mascara & (MEDIDAS_FLAG_VOLTAGE_CLIPPED |
                      MEDIDAS_FLAG_ADC_DISCONTINUITY |
                      MEDIDAS_FLAG_RANGE_UNSTABLE)) != 0UL;

      assert(m.validez.v_rms == !afecta_tension);
    }
  }
}

/*! @brief Rango inestable invalida todas las magnitudes. */
static void test_rango_inestable(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  view.flags = MEDIDAS_FLAG_RANGE_UNSTABLE;
  m = convert(&view);
  assert_todo_invalido(&m, "rango inestable solo");

  view.flags = FLAGS_HOY | MEDIDAS_FLAG_RANGE_UNSTABLE;
  m = convert(&view);
  assert_todo_invalido(&m, "rango inestable con banderas de hoy");
}

/*! @brief Los bits de voltage_range_id son datos y no invalidan la medición. */
static void test_rango_conocido_no_invalida(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  /* Rango 10 V (ID=3) codificado en bits 8..10 */
  view.flags = (3UL << MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT);
  m = convert(&view);
  assert(m.validez.v_rms && m.validez.i_rms && m.validez.p);
  assert(m.validez.q && m.validez.s && m.validez.d && m.validez.fp);
  assert(m.validez.f && m.validez.thd_u && m.validez.thd_i);
}

/*! @brief Calibración por rango (D6 del plan): las banderas que da
 *         calibration_table_flags() para un rango con tensión y sensor
 *         validados pero sin fase, y para uno con todo validado.
 *
 *  Con un registro que valide 10 V y el sensor, la pantalla muestra CAL:OK
 *  en esa escala y CAL:PEND en las demás; el código de la pantalla no
 *  cambia, sólo las banderas que recibe.
 */
static void test_calibracion_por_rango(void)
{
  MeasurementView view = view_nominal();
  medidas_t m;

  /* Rango validado sin fase: CAL:OK, Q sin signo. */
  view.flags = MEDIDAS_FLAG_PHASE_UNCALIBRATED | MEDIDAS_FLAG_INVALID;
  view.fundamental_reactive_power_var = 53.6f;
  m = convert(&view);
  assert(m.cal == MED_CAL_OK);
  assert(!m.validez.q_con_signo);
  assert(m.validez.v_rms && m.validez.p && m.validez.q);

  /* Otra escala del mismo registro, sin validar: CAL:PEND. */
  view.flags = FLAGS_HOY;
  m = convert(&view);
  assert(m.cal == MED_CAL_PEND);
  assert(!m.validez.q_con_signo);

  /* Rango con tensión, sensor y fase validados: CAL:OK y Q con signo. */
  view.flags = 0U;
  m = convert(&view);
  assert(m.cal == MED_CAL_OK);
  assert(m.validez.q_con_signo);
  assert(m.fp_tipo == MED_FP_INDUCTIVO);
}

int main(void)
{
  test_calibracion_por_rango();
  test_unidades_y_escalas();
  test_v_e_i_son_de_alterna();
  test_redondeo();
  test_fondo_de_escala();
  test_no_finitos();
  test_frecuencia_fuera_de_rango();
  test_frecuencia_con_reloj_de_respaldo();
  test_banderas();
  test_fp_sin_potencia();
  test_fp_sin_fundamental();
  test_calidad_escalas();
  test_armonicos_siguen_al_thd_i();
  test_fp1_sin_fundamental();
  test_cresta_con_recorte();
  test_retencion_de_alarmas();
  test_retencion_en_la_vuelta_del_contador();
  test_fase_sin_calibrar();
  test_invalid_por_falta_de_calibracion();
  test_invalidez_no_atribuible();
  test_datos_viejos();
  test_vuelta_del_contador();
  test_saturacion_sin_detector();
  test_rango_por_posicion();
  test_rango_sin_posicion_valida();
  test_sobre_rango_sale_de_la_bandera();
  test_sobre_rango_no_invalida();
  test_sobre_rango_sin_rango();
  test_sobre_rango_retenido();
  test_sobre_rango_se_borra_al_cambiar_de_rango();
  test_sobre_rango_vuelve_con_el_rango_nuevo();
  test_sobre_rango_sobrevive_a_la_posicion_invalida();
  test_sobre_rango_mismo_rango_conserva_la_retencion();
  test_rango_con_datos_viejos();
  test_rango_inestable();
  test_registro_de_bits();
  test_rango_conocido_no_invalida();
  printf("test_medidas_adaptador: todas las comprobaciones pasaron\n");
  return 0;
}
