/*! @file medidas_adaptador.c
 *  @brief Conversión de los resultados de la medición al modelo de pantalla.
 */
#include "medidas_adaptador.h"

#include <math.h>
#include <string.h>

/*! @brief Escala de volts, amperes y watts a mili-unidades. */
#define ESCALA_MILI        1000.0f

/*! @brief Escala del factor de potencia: x1000. */
#define ESCALA_FP          1000.0f

/*! @brief Escala de la frecuencia: x100. */
#define ESCALA_FRECUENCIA   100.0f

/*! @brief Escala del THD: de fracción a porcentaje por diez. */
#define ESCALA_THD         1000.0f

/*! @brief Escala de los armónicos: de fracción de I1 a porcentaje por diez,
 *         como el THD. */
#define ESCALA_ARMONICO    1000.0f

/*! @brief Escala del factor de cresta: x100. */
#define ESCALA_CRESTA       100.0f

/*! @brief Tope para no desbordar un int32_t al convertir.
 *
 *  Un valor por encima de este tope se recorta y el formateador lo muestra
 *  con '#': el campo no puede representarlo, y eso hay que verlo.
 */
#define TOPE_FIJO    2147483000.0f

/*! @brief Retención de una alarma: cuándo se activó por última vez.
 *
 *  `ultima_ms` es el instante de la última ventana que la activó y `activa`
 *  dice si hay algo que retener. No alcanza con guardar sólo el instante:
 *  con `ultima_ms` en cero, la ventana de retención quedaría abierta durante
 *  los dos primeros segundos de funcionamiento.
 */
typedef struct
{
  uint32_t ultima_ms;
  bool activa;
} retencion_t;

static medidas_t estado_actual;
static uint32_t estado_ms;
static bool hubo_datos;
static retencion_t clip_retenido;
static retencion_t perdida_retenida;
static retencion_t sobre_rango_retenido;

/*! @brief Rango con el que se midió el sobre-rango que se está reteniendo.
 *
 *  La retención del sobre-rango no es como las otras: `CLP` y `PM` hablan de
 *  la cadena de medición, pero el sobre-rango habla de un rango en
 *  particular, y deja de ser cierto en cuanto la llave pasa a otro.
 */
static med_rango_t sobre_rango_rango;

/*! @brief Convierte un flotante a punto fijo redondeando al más cercano.
 *  @param valor Magnitud en unidades SI.
 *  @param escala Factor de escala del campo de destino.
 *  @param destino Salida en punto fijo, recortada si no entra en int32_t.
 *  @return true si el valor era finito y se pudo convertir.
 */
static bool a_punto_fijo(float valor, float escala, int32_t *destino)
{
  float escalado;

  if (!isfinite(valor))
  {
    *destino = 0;
    return false;
  }

  escalado = valor * escala;

  if (escalado >= TOPE_FIJO)
  {
    *destino = INT32_MAX;
    return true;
  }
  if (escalado <= -TOPE_FIJO)
  {
    *destino = INT32_MIN;
    return true;
  }

  /* Redondeo al más cercano, con el empate alejándose de cero. */
  if (escalado < 0.0f)
  {
    *destino = (int32_t)(escalado - 0.5f);
  }
  else
  {
    *destino = (int32_t)(escalado + 0.5f);
  }

  return true;
}

/*! @brief Decide si `flags` trae una invalidez que no se puede atribuir.
 *  @param flags Banderas del resultado de la medición.
 *  @return true si hay que invalidar TODAS las magnitudes.
 *
 *  Dos reglas complementarias, porque ninguna de las dos alcanza sola:
 *
 *  1. Un bit que este módulo no conoce. Es la regla que cubre una causa
 *     futura con bandera propia sin tener que tocar el display. Vale incluso
 *     sin `MEDIDAS_FLAG_INVALID`: si no se sabe qué significa el bit, tampoco
 *     se sabe si los números siguen valiendo.
 *  2. `MEDIDAS_FLAG_INVALID` sin ninguna causa atribuible. Cubre una causa
 *     que invalide usando sólo la bandera global, sin bit propio.
 *
 *  La regla 2 por sí sola no sirve hoy: `MEDIDAS_FLAG_CALIBRATION_IDENTITY`
 *  está activa de forma permanente mientras no haya calibración, así que la
 *  condición nunca se cumpliría y una causa nueva pasaría inadvertida.
 *
 *  Atención al agregar una causa nueva: tiene que traer su propio bit además
 *  de `MEDIDAS_FLAG_INVALID`, porque dos causas que comparten bandera son
 *  indistinguibles desde acá, y entrar en `MEDIDAS_FLAGS_CAUSAS`. Un bit que
 *  transporte datos o avisos, como el rango o el sobre-rango, entra sólo en
 *  `MEDIDAS_FLAGS_REGISTRADAS`. Olvidarse de registrarlo ya no deja la
 *  pantalla en guiones en el banco: no compila. Ver
 *  docs/status/2026-10-20-banderas-sobre-rango-y-reloj.md.
 */
static bool invalidez_no_atribuible(uint32_t flags)
{
  bool bit_desconocido;
  bool invalid_sin_causa;

  bit_desconocido = ((flags & ~(uint32_t)MEDIDAS_FLAGS_REGISTRADAS) != 0UL);
  invalid_sin_causa = ((flags & MEDIDAS_FLAG_INVALID) != 0UL) &&
                      ((flags & MEDIDAS_FLAGS_CAUSAS) == 0UL);

  return bit_desconocido || invalid_sin_causa;
}

/*! @brief Deriva el carácter de la carga del signo de Q1.
 *  @param q_mvar Potencia reactiva fundamental en mvar.
 *  @param signo_confiable true si la fase está calibrada.
 *  @param q_valida true si Q1 es utilizable.
 *  @return El tipo de carga, o MED_FP_DESCONOCIDO si no se puede afirmar.
 *
 *  Sin calibración de fase el signo de Q1 es provisorio (así lo documenta
 *  telemetry.h), y no hay otra magnitud de la que deducir el carácter de la
 *  carga: en ese caso no se afirma ni inductivo ni capacitivo. Un Q1
 *  exactamente nulo tampoco permite afirmar ninguno de los dos.
 */
static med_fp_tipo_t tipo_de_carga(int32_t q_mvar, bool signo_confiable,
                                   bool q_valida)
{
  med_fp_tipo_t tipo = MED_FP_DESCONOCIDO;

  if (q_valida && signo_confiable)
  {
    if (q_mvar > 0)
    {
      tipo = MED_FP_INDUCTIVO;
    }
    else if (q_mvar < 0)
    {
      tipo = MED_FP_CAPACITIVO;
    }
  }

  return tipo;
}

/*! @brief Carga las magnitudes de la página 3 (issue #31).
 *  @param view Resultado de la medición en unidades SI.
 *  @param destino Estructura de salida.
 *  @param finito Recibe la validez de estos campos según su conversión. Los
 *         armónicos se leen juntos, así que uno no finito invalida la fila.
 */
static void convertir_calidad(const MeasurementView *view, medidas_t *destino,
                              medidas_validez_t *finito)
{
  uint32_t i;

  finito->fp1 = a_punto_fijo(view->fundamental_power_factor, ESCALA_FP,
                             &destino->fp1_x1000);
  finito->fc_u = a_punto_fijo(view->voltage_crest_factor, ESCALA_CRESTA,
                              &destino->fc_u_x100);
  finito->fc_i = a_punto_fijo(view->current_crest_factor, ESCALA_CRESTA,
                              &destino->fc_i_x100);
  finito->armonicos_i = true;
  for (i = 0U; i < MEDIDAS_ARMONICOS; i++)
  {
    if (!a_punto_fijo(view->current_harmonic_ratio[i], ESCALA_ARMONICO,
                      &destino->armonicos_i_x10[i]))
    {
      finito->armonicos_i = false;
    }
  }
}

/*! @brief Carga las magnitudes de la vista en la estructura de pantalla.
 *  @param view Resultado de la medición en unidades SI.
 *  @param destino Estructura de salida.
 *  @return Validez por campo según los valores convertidos.
 */
static medidas_validez_t convertir_magnitudes(const MeasurementView *view,
                                              medidas_t *destino)
{
  medidas_validez_t finito;

  finito.v_rms = a_punto_fijo(view->voltage_ac_rms_v, ESCALA_MILI,
                              &destino->v_rms_mv);
  finito.i_rms = a_punto_fijo(view->current_ac_rms_a, ESCALA_MILI,
                              &destino->i_rms_ma);
  finito.p = a_punto_fijo(view->active_power_w, ESCALA_MILI, &destino->p_mw);
  finito.q = a_punto_fijo(view->fundamental_reactive_power_var, ESCALA_MILI,
                          &destino->q_mvar);
  finito.s = a_punto_fijo(view->apparent_power_va, ESCALA_MILI,
                          &destino->s_mva);
  finito.d = a_punto_fijo(view->distortion_power_var, ESCALA_MILI,
                          &destino->d_mvar);
  finito.fp = a_punto_fijo(view->power_factor, ESCALA_FP, &destino->fp_x1000);
  finito.f = a_punto_fijo(view->frequency_hz, ESCALA_FRECUENCIA,
                          &destino->f_hz_x100);
  finito.thd_u = a_punto_fijo(view->voltage_thd, ESCALA_THD,
                              &destino->thd_u_x10);
  finito.thd_i = a_punto_fijo(view->current_thd, ESCALA_THD,
                              &destino->thd_i_x10);
  finito.q_con_signo = true;
  convertir_calidad(view, destino, &finito);

  return finito;
}

/*! @brief Deriva la validez de cada magnitud de las banderas y los valores.
 *  @param view Resultado de la medición, por sus banderas.
 *  @param destino Estructura con las magnitudes ya convertidas.
 *  @param finito Validez parcial surgida de la conversión.
 */
static void derivar_validez(const MeasurementView *view, medidas_t *destino,
                            const medidas_validez_t *finito)
{
  const uint32_t flags = view->flags;
  bool clip_v;
  bool clip_i;
  bool perdida;
  bool causa_desconocida;
  bool canales_sanos;
  bool frecuencia_en_rango;

  bool range_unstable;
  bool reloj_de_respaldo;

  clip_v = ((flags & MEDIDAS_FLAG_VOLTAGE_CLIPPED) != 0UL);
  clip_i = ((flags & MEDIDAS_FLAG_CURRENT_CLIPPED) != 0UL);
  perdida = ((flags & MEDIDAS_FLAG_ADC_DISCONTINUITY) != 0UL);
  range_unstable = ((flags & MEDIDAS_FLAG_RANGE_UNSTABLE) != 0UL);
  reloj_de_respaldo = ((flags & MEDIDAS_FLAG_CLOCK_HSI_FALLBACK) != 0UL);

  /* La falta de calibración no invalida ningún número: se informa con
     CAL:PEND. Lo que sí invalida todo es una invalidez que no se puede
     atribuir a ninguna magnitud concreta o un rango inestable. */
  causa_desconocida = invalidez_no_atribuible(flags);

  /* Las potencias y el factor de potencia salen de los dos canales, así que
     el recorte de cualquiera de ellos las invalida. */
  canales_sanos = !clip_v && !clip_i && !perdida && !causa_desconocida &&
                  !range_unstable;

  frecuencia_en_rango =
      (destino->f_hz_x100 >= MEDIDAS_ADAPTADOR_FREQ_MIN_X100) &&
      (destino->f_hz_x100 <= MEDIDAS_ADAPTADOR_FREQ_MAX_X100);

  destino->validez.v_rms =
      finito->v_rms && !clip_v && !perdida && !causa_desconocida &&
      !range_unstable;
  destino->validez.i_rms =
      finito->i_rms && !clip_i && !perdida && !causa_desconocida &&
      !range_unstable;
  destino->validez.p = finito->p && canales_sanos;
  destino->validez.s = finito->s && canales_sanos;
  destino->validez.q = finito->q && canales_sanos &&
                       ((flags & MEDIDAS_FLAG_FUNDAMENTAL_INVALID) == 0UL);
  destino->validez.d = finito->d && canales_sanos &&
                       ((flags & MEDIDAS_FLAG_FUNDAMENTAL_INVALID) == 0UL);

  /* cos phi1 sale de los fasores de la fundamental de los dos canales, como
     Q1, y vale lo mismo que ella (issue #31). Su rótulo ind/cap es fp_tipo,
     que sí depende de la calibración de fase. */
  destino->validez.fp1 = finito->fp1 && canales_sanos &&
                         ((flags & MEDIDAS_FLAG_FUNDAMENTAL_INVALID) == 0UL);

  /* Sin potencia aparente el factor de potencia no está definido. Tampoco
     lo está sin fundamental: FP = P/S sale de las magnitudes totales, así
     que con la entrada abierta el cociente de dos ruidos da un número
     plausible y distinto en cada ventana (se midieron 0.874 y 0.851 en la
     placa contra 0.52 a 0.78 en el visor, en la misma corrida). Con
     MEDIDAS_FLAG_FUNDAMENTAL_INVALID no hay fundamental detectable, y sin
     fundamental "factor de potencia" no se refiere a nada. */
  destino->validez.fp = finito->fp && canales_sanos &&
                        (destino->s_mva > 0) &&
                        ((flags & MEDIDAS_FLAG_FUNDAMENTAL_INVALID) == 0UL);

  /* Con el HSI de respaldo la frecuencia de muestreo, y con ella la de
     línea, hereda el error del oscilador, ±1 % a 25 °C y hasta ±4 % en
     temperatura: a 50 Hz son de 0,5 a 2 Hz, cincuenta veces o más la última
     cifra que se muestra. El resto de las magnitudes no
     depende de la escala de tiempo y sigue valiendo. */
  destino->validez.f =
      finito->f && !perdida && !causa_desconocida && !range_unstable &&
      !reloj_de_respaldo && frecuencia_en_rango;

  destino->validez.thd_u = finito->thd_u && !clip_v && !perdida &&
                           !causa_desconocida && !range_unstable &&
                           ((flags & MEDIDAS_FLAG_VOLTAGE_THD_INVALID) == 0UL);
  destino->validez.thd_i = finito->thd_i && !clip_i && !perdida &&
                           !causa_desconocida && !range_unstable &&
                           ((flags & MEDIDAS_FLAG_CURRENT_THD_INVALID) == 0UL);

  /* Los armónicos de la corriente salen de la misma FFT que su THD y valen
     lo mismo que él (issue #31). */
  destino->validez.armonicos_i = finito->armonicos_i &&
                                 destino->validez.thd_i;

  /* El factor de cresta es de un solo canal: lo invalida, como al RMS de ese
     canal, el recorte, que además achata el pico. Un valor nulo es como el
     procesador avisa que el canal no tiene señal (issue #31). */
  destino->validez.fc_u = finito->fc_u && (destino->fc_u_x100 > 0) &&
                          !clip_v && !perdida && !causa_desconocida &&
                          !range_unstable;
  destino->validez.fc_i = finito->fc_i && (destino->fc_i_x100 > 0) &&
                          !clip_i && !perdida && !causa_desconocida &&
                          !range_unstable;

  destino->validez.q_con_signo =
      ((flags & MEDIDAS_FLAG_PHASE_UNCALIBRATED) == 0UL);
}

/*! @brief Traduce el identificador de rango de la telemetría al del modelo.
 *  @param range_id Campo `voltage_range_id` de `flags`, 0..7.
 *  @param posicion_valida true si la llave está en una posición estable.
 *  @return El rango a mostrar, o MED_RANGO_INVALIDO si no se puede afirmar.
 *
 *  `range_id` es el rango cuya calibración se aplicó, y la bandera de rango
 *  inestable dice si corresponde a una posición leída (ver `telemetry.h`).
 *  Sin posición válida no se afirma ningún rango, aunque la medición siga
 *  transportando el último aplicado: el pie muestra guiones, igual que
 *  cualquier otro valor que no se pueda sostener. El identificador 0, el modo
 *  ADC directo, no es una posición de la llave y también va a guiones.
 */
static med_rango_t rango_de(uint8_t range_id, bool posicion_valida)
{
  med_rango_t rango = MED_RANGO_INVALIDO;

  if (posicion_valida && (range_id >= 1U) && (range_id <= 5U))
  {
    rango = (med_rango_t)range_id;
  }

  return rango;
}

/*! @brief Traduce la bandera de sobre-rango al estado de la alarma.
 *  @param rango Rango de tensión activo, ya validado.
 *  @param flags Banderas del resultado de la medición.
 *  @return ACTIVA o INACTIVA según la bandera, o SIN_DETECTOR si no hay un
 *          rango que se pueda afirmar.
 *
 *  El umbral lo evalúa el firmware (`range_selector_is_over_range()`), y lo
 *  hace sólo con posición válida. Sin un rango que mostrar, la ausencia de la
 *  bandera no afirma que la tensión esté en rango: no se evaluó.
 */
static med_alarma_t sobre_rango_de(med_rango_t rango, uint32_t flags)
{
  if (rango == MED_RANGO_INVALIDO)
  {
    return MED_ALARMA_SIN_DETECTOR;
  }

  return ((flags & MEDIDAS_FLAG_VOLTAGE_OVER_RANGE) != 0UL)
             ? MED_ALARMA_ACTIVA
             : MED_ALARMA_INACTIVA;
}

/*! @brief Deriva el carácter de la carga, el estado y las alarmas.
 *  @param view Resultado completo de la medición.
 *  @param destino Estructura con las magnitudes y la validez ya resueltas.
 */
static void derivar_estado(const MeasurementView *view, medidas_t *destino)
{
  uint32_t flags = view->flags;
  uint8_t range_id;
  bool posicion_valida;
  bool clip_v = ((flags & MEDIDAS_FLAG_VOLTAGE_CLIPPED) != 0UL);
  bool clip_i = ((flags & MEDIDAS_FLAG_CURRENT_CLIPPED) != 0UL);
  bool perdida = ((flags & MEDIDAS_FLAG_ADC_DISCONTINUITY) != 0UL);

  /* Si el signo de Q1 no es confiable se muestra su valor absoluto: con el
     indicador ind/cap en guiones, el signo no puede afirmar por otra vía lo
     que el indicador no afirma. */
  if (!destino->validez.q_con_signo && (destino->q_mvar < 0))
  {
    destino->q_mvar = -destino->q_mvar;
  }

  destino->fp_tipo = tipo_de_carga(destino->q_mvar,
                                   destino->validez.q_con_signo,
                                   destino->validez.q);

  destino->cal = ((flags & MEDIDAS_FLAG_CALIBRATION_IDENTITY) != 0UL)
                     ? MED_CAL_PEND
                     : MED_CAL_OK;

  destino->alarma_clip =
      (clip_v || clip_i) ? MED_ALARMA_ACTIVA : MED_ALARMA_INACTIVA;
  destino->alarma_perdida = perdida ? MED_ALARMA_ACTIVA : MED_ALARMA_INACTIVA;

  /* `SAT` se refiere al front-end analógico y no hay detector: guiones. Ver
     el encabezado del módulo y el punto 4 de pendientes-enzo. */
  destino->alarma_sat = MED_ALARMA_SIN_DETECTOR;

  range_id = (uint8_t)((flags & MEDIDAS_FLAG_VOLTAGE_RANGE_MASK) >>
                       MEDIDAS_FLAG_VOLTAGE_RANGE_SHIFT);
  posicion_valida = ((flags & MEDIDAS_FLAG_RANGE_UNSTABLE) == 0UL);
  destino->rango = rango_de(range_id, posicion_valida);
  destino->alarma_sobre_rango = sobre_rango_de(destino->rango, flags);
}

/*! @brief Anota que una alarma se activó en la ventana que se publica.
 *  @param retencion Estado de retención de esa alarma.
 *  @param activa true si la ventana recién publicada la activó.
 *  @param now_ms Instante de la publicación.
 *
 *  Cada ventana que la activa reinicia la cuenta, así que varias ventanas
 *  entre dos refrescos de la pantalla se acumulan en vez de perderse.
 */
static void anotar_alarma(retencion_t *retencion, bool activa, uint32_t now_ms)
{
  if (activa)
  {
    retencion->ultima_ms = now_ms;
    retencion->activa = true;
  }
}

/*! @brief Anota el sobre-rango atándolo al rango en que se midió.
 *  @param rango Rango de la ventana que se publica.
 *  @param activa true si esa ventana superó el umbral de su rango.
 *  @param now_ms Instante de la publicación.
 *
 *  Un cambio de rango descarta la retención pendiente: el aviso se refiere
 *  al rango con el que se midió, y afirmarlo del rango nuevo es falso.
 *  Mostrar "100V" en rojo por un sobre-rango que ocurrió en "10V" empuja al
 *  operador a seguir subiendo de rango sin necesidad, que es justo lo que el
 *  indicador tendría que evitar.
 *
 *  Una posición inválida no cuenta como cambio de rango: la llave cruza por
 *  ahí cada vez que se mueve —sin ningún cable a masa, o con dos a la vez— y
 *  mientras no se apoye en un rango distinto no hay nada nuevo contra lo
 *  cual el aviso sea falso.
 */
static void anotar_sobre_rango(med_rango_t rango, bool activa,
                               uint32_t now_ms)
{
  if (sobre_rango_retenido.activa && (rango != MED_RANGO_INVALIDO) &&
      (rango != sobre_rango_rango))
  {
    sobre_rango_retenido.activa = false;
  }

  anotar_alarma(&sobre_rango_retenido, activa, now_ms);

  if (activa)
  {
    sobre_rango_rango = rango;
  }
}

/*! @brief Aplica la retención mínima al estado de una alarma.
 *  @param retencion Estado de retención de esa alarma.
 *  @param instantanea Estado que corresponde a la última ventana recibida.
 *  @param now_ms Instante actual.
 *  @return MED_ALARMA_ACTIVA mientras la retención siga vigente.
 *
 *  La retención se apaga al vencer, para que la resta sin signo no la
 *  reviva cuando `HAL_GetTick()` dé la vuelta.
 */
static med_alarma_t alarma_retenida(retencion_t *retencion,
                                    med_alarma_t instantanea, uint32_t now_ms)
{
  if (retencion->activa)
  {
    if ((uint32_t)(now_ms - retencion->ultima_ms) <
        MEDIDAS_ADAPTADOR_ALARMA_RETENCION_MS)
    {
      return MED_ALARMA_ACTIVA;
    }
    retencion->activa = false;
  }

  return instantanea;
}

/*! @brief Invalida todas las magnitudes conservando el estado de la barra.
 *  @param destino Estructura a invalidar.
 */
static void invalidar_todo(medidas_t *destino)
{
  memset(&destino->validez, 0, sizeof(destino->validez));
  destino->fp_tipo = MED_FP_DESCONOCIDO;

  /* El rango llega en las banderas de la medición, así que un resultado
     viejo trae un rango igual de viejo: la llave pudo haberse movido desde
     entonces y no hay forma de saberlo. Se muestra con guiones, como el
     resto. La alarma de sobre-rango no se toca acá: su retención la
     resuelve `medidas_adaptador_state()`, y lo que afirma es que hubo
     sobre-rango en los últimos dos segundos, no cómo está la ventana. */
  destino->rango = MED_RANGO_INVALIDO;
}

void medidas_adaptador_reset(void)
{
  memset(&estado_actual, 0, sizeof(estado_actual));
  estado_actual.adq = MED_ADQ_INIT;
  estado_actual.cal = MED_CAL_PEND;
  estado_actual.fp_tipo = MED_FP_DESCONOCIDO;
  estado_actual.rango = MED_RANGO_INVALIDO;
  estado_actual.alarma_sat = MED_ALARMA_SIN_DETECTOR;
  estado_actual.alarma_clip = MED_ALARMA_INACTIVA;
  estado_actual.alarma_perdida = MED_ALARMA_INACTIVA;
  estado_actual.alarma_sobre_rango = MED_ALARMA_SIN_DETECTOR;
  estado_ms = 0U;
  hubo_datos = false;
  memset(&clip_retenido, 0, sizeof(clip_retenido));
  memset(&perdida_retenida, 0, sizeof(perdida_retenida));
  memset(&sobre_rango_retenido, 0, sizeof(sobre_rango_retenido));
  sobre_rango_rango = MED_RANGO_INVALIDO;
}

void medidas_adaptador_publish(const MeasurementView *view, uint32_t now_ms)
{
  medidas_validez_t finito;

  if (view == NULL)
  {
    return;
  }

  finito = convertir_magnitudes(view, &estado_actual);
  derivar_validez(view, &estado_actual, &finito);
  derivar_estado(view, &estado_actual);
  anotar_alarma(&clip_retenido,
                estado_actual.alarma_clip == MED_ALARMA_ACTIVA, now_ms);
  anotar_alarma(&perdida_retenida,
                estado_actual.alarma_perdida == MED_ALARMA_ACTIVA, now_ms);
  anotar_sobre_rango(estado_actual.rango,
                     estado_actual.alarma_sobre_rango == MED_ALARMA_ACTIVA,
                     now_ms);
  estado_actual.adq = MED_ADQ_RUN;
  estado_ms = now_ms;
  hubo_datos = true;
}

void medidas_adaptador_state(uint32_t now_ms, medidas_t *measurements)
{
  if (measurements == NULL)
  {
    return;
  }

  *measurements = estado_actual;

  /* Las alarmas se retienen un tiempo mínimo, incluso sin datos nuevos: lo
     que afirman es que algo ocurrió, no cómo está la ventana actual. */
  measurements->alarma_clip = alarma_retenida(
      &clip_retenido, estado_actual.alarma_clip, now_ms);
  measurements->alarma_perdida = alarma_retenida(
      &perdida_retenida, estado_actual.alarma_perdida, now_ms);

  /* El sobre-rango se retiene como `CLP` y `PM`: con el rango al límite, la
     ventana que lo supera puede caer entre dos refrescos, y lo que hay que
     poder ver es que el rango elegido se quedó chico, no si lo está en este
     instante. Mientras la retención dure, el indicador queda en rojo aunque
     la posición haya dejado de ser válida: afirma que hubo sobre-rango en
     los últimos dos segundos, y eso sigue siendo cierto. Lo que sí la
     descarta es apoyarse en otro rango, porque el aviso se refiere al rango
     con el que se midió: ver `anotar_sobre_rango()`. */
  measurements->alarma_sobre_rango = alarma_retenida(
      &sobre_rango_retenido, estado_actual.alarma_sobre_rango, now_ms);

  if (!hubo_datos)
  {
    measurements->adq = MED_ADQ_INIT;
    invalidar_todo(measurements);
    return;
  }

  if ((uint32_t)(now_ms - estado_ms) >= MEDIDAS_ADAPTADOR_TIMEOUT_MS)
  {
    measurements->adq = MED_ADQ_SIN_DATOS;
    invalidar_todo(measurements);
  }
}
