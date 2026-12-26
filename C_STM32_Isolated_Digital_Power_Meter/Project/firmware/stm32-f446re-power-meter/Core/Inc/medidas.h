/*
 * ESP: medidas.h
 *
 * Modelo de datos del instrumento, en punto fijo y sin floats. Es la
 * interfaz entre la cadena de medicion y la capa de pantallas.
 *
 * Vivia dentro de tft_pantallas.h mientras los datos eran sinteticos;
 * ahora que existe la medicion real se muda a su propio modulo, como
 * anticipaba CONTEXTO.md §9. No incluye nada del HAL a proposito: asi
 * se puede probar en host.
 *
 * Escalas: V, I, P, Q, S y D van en MILI-unidades (mV, mA, mW, mvar,
 * mVA). No es capricho. Mientras la calibracion este pendiente las
 * ganancias son 1.0 y los valores que entrega la medicion son volts en
 * el pin del ADC, del orden de 0.5, con potencias del orden de 0.25.
 * Con una sola decimal se leerian como "0.5" y "0.2" y no habria con
 * que comparar contra el visor de la PC. En mili-unidades el mismo
 * campo muestra "0.500" sin calibrar y "230.10" calibrado, eligiendo
 * los decimales segun la magnitud (ver medidas_fmt.h).
 *
 * Un int32_t en mili-unidades llega hasta 2147483 unidades: cubre los
 * 400 V y los 100 A del instrumento y los 40 kW de fondo de escala con
 * mas de cincuenta veces de margen.
 *
 * Validez: ningun campo se muestra como numero si su bandera de validez
 * esta en false; en su lugar se ven guiones. Un numero plausible pero
 * falso es peor que un hueco evidente.
 * ENG: Data model of the instrument in fixed point, without floats: the interface between the
 * measurement chain and the screens. It does not include the HAL, so it can be tested on the host.
 * Scales: V, I, P, Q, S and D are in MILLI-units (mV, mA, mW, mvar, mVA). The same field shows
 * "0.500" uncalibrated and "230.10" calibrated, choosing the decimals by magnitude (see
 * medidas_fmt.h). An int32_t in milli-units covers the 400 V, 100 A and 40 kW of full scale with a
 * margin above 50.
 * Validity: a field whose flag is false is shown as dashes, never as a number.
 */

#ifndef _MEDIDAS_H_
#define _MEDIDAS_H_

#include <stdbool.h>
#include <stdint.h>

/* ESP: Estado de la adquisicion. | ENG: Acquisition state. */
typedef enum {
  MED_ADQ_INIT = 0,     /* ESP: arrancando: aun no cerro la primera ventana | ENG: starting: the first window has not closed yet */
  MED_ADQ_RUN,          /* ESP: adquiriendo normalmente | ENG: acquiring normally */
  MED_ADQ_HOLD,         /* ESP: congelado (reservado para un modo HOLD) | ENG: frozen (reserved for a HOLD mode) */
  MED_ADQ_SIN_DATOS     /* ESP: dejaron de llegar resultados | ENG: results stopped arriving */
} med_adq_t;

/* ESP: Estado de la calibracion. | ENG: Calibration state. */
typedef enum {
  MED_CAL_PEND = 0,     /* ESP: calibración no validada para el rango activo | ENG: calibration not validated for the active range */
  MED_CAL_OK            /* ESP: calibracion vigente | ENG: calibration in force */
} med_cal_t;

/* ESP: Caracter de la carga. MED_FP_DESCONOCIDO no afirma ninguno de los dos:
 * es lo que corresponde mientras la fase no este calibrada, porque el
 * signo de Q no es confiable y no hay otra forma de deducirlo.
 * ENG: Type of load. MED_FP_DESCONOCIDO (unknown) states neither of them: it is used while the
 * phase is not calibrated, because the sign of Q is not reliable. */
typedef enum {
  MED_FP_DESCONOCIDO = 0,
  MED_FP_INDUCTIVO,
  MED_FP_CAPACITIVO
} med_fp_tipo_t;

/* ESP: Rango de tension del selector fisico, tal como se rotula en el pie.
 * MED_RANGO_INVALIDO es el caso en que la llave no esta en una posicion
 * unica y estable: no se afirma ningun rango y el pie muestra guiones.
 * Los valores 1..5 coinciden a proposito con VoltageRangeId, pero este
 * encabezado no incluye range_selector.h: la capa de pantallas no
 * depende del modulo del selector, y medidas_adaptador traduce.
 * ENG: Voltage range. MED_RANGO_INVALIDO is used when the switch is not in a single stable
 * position: the footer shows dashes. Values 1..5 match VoltageRangeId on purpose, but the display
 * layer does not depend on range_selector.h; medidas_adaptador translates. */
typedef enum {
  MED_RANGO_INVALIDO = 0,
  MED_RANGO_0V1,        /* ESP: 0.1 V de fondo de escala | ENG: 0.1 V full scale */
  MED_RANGO_1V,
  MED_RANGO_10V,
  MED_RANGO_100V,
  MED_RANGO_220V        /* ESP: 220 Vrms: 400 V de fondo de escala de pico | ENG: 220 Vrms: 400 V peak full scale */
} med_rango_t;

/* ESP: Estado de una alarma. El tercer valor existe porque una alarma
 * apagada afirma "no hay anomalia", y eso no se puede afirmar cuando el
 * detector todavia no existe: en ese caso se muestran guiones.
 * ENG: State of an alarm. The third value exists because an alarm that is off states "no anomaly",
 * which is not true if there is no detector: in that case dashes are shown. */
typedef enum {
  MED_ALARMA_INACTIVA = 0,  /* ESP: detector real, sin anomalia | ENG: real detector, no anomaly */
  MED_ALARMA_ACTIVA,        /* ESP: detector real, anomalia presente | ENG: real detector, anomaly present */
  MED_ALARMA_SIN_DETECTOR   /* ESP: no hay detector: no se afirma nada | ENG: no detector: nothing is stated */
} med_alarma_t;

/* ESP: Armonicos de la corriente que muestra la pagina 3, del 2 al 15
 * (issue #31). Coinciden con SIGNAL_HARMONIC_RATIO_FIRST y _COUNT del
 * procesador, sin incluir su encabezado: display_tft.c lo verifica.
 * ENG: Current harmonics shown on page 3, from 2 to 15. They match SIGNAL_HARMONIC_RATIO_FIRST and
 * _COUNT of the processor; display_tft.c checks it. */
#define MEDIDAS_ARMONICO_PRIMERO   2u
#define MEDIDAS_ARMONICOS         14u

/* ESP: Validez campo por campo. | ENG: Validity of each field. */
typedef struct {
  bool v_rms;
  bool i_rms;
  bool p;
  bool q;
  bool s;
  bool d;
  bool fp;
  bool f;
  bool thd_u;
  bool thd_i;
  bool q_con_signo;     /* ESP: el signo de Q es confiable (fase calibrada) | ENG: the sign of Q is reliable (calibrated phase) */
  bool fp1;             /* ESP: cos phi1 | ENG: cos phi1 */
  bool fc_u;            /* ESP: factor de cresta de la tension | ENG: voltage crest factor */
  bool fc_i;            /* ESP: factor de cresta de la corriente | ENG: current crest factor */
  bool armonicos_i;     /* ESP: la fila entera de armonicos de I | ENG: the whole row of harmonics of I */
} medidas_validez_t;

typedef struct {
  int32_t v_rms_mv;     /* ESP: 230100  = 230.100 V | ENG: 230100  = 230.100 V */
  int32_t i_rms_ma;     /* ESP: 1224    = 1.224 A | ENG: 1224    = 1.224 A */
  int32_t p_mw;         /* ESP: 281400  = 281.400 W   (activa) | ENG: 281400  = 281.400 W   (active) */
  int32_t q_mvar;       /* ESP: mvar                  (reactiva fundamental) | ENG: mvar                  (fundamental reactive) */
  int32_t s_mva;        /* ESP: mVA                   (aparente) | ENG: mVA                   (apparent) */
  int32_t d_mvar;       /* ESP: mvar                  (distorsion) | ENG: mvar                  (distortion) */
  int32_t fp_x1000;     /* ESP: 982     = 0.982 | ENG: 982     = 0.982 */
  med_fp_tipo_t fp_tipo;
  int32_t f_hz_x100;    /* ESP: 5002    = 50.02 Hz | ENG: 5002    = 50.02 Hz */
  int32_t thd_u_x10;    /* ESP: 24      = 2.4 % | ENG: 24      = 2.4 % */
  int32_t thd_i_x10;    /* ESP: 87      = 8.7 % | ENG: 87      = 8.7 % */

  /* ESP: Pagina 3 (issue #31). cos phi1 es el FP de desplazamiento: su
   * caracter ind/cap es fp_tipo, el mismo del FP, porque los dos salen
   * del signo de Q1.
   * ENG: Page 3. cos phi1 is the displacement PF; its ind/cap type is fp_tipo, the same as the PF,
   * because both come from the sign of Q1. */
  int32_t fp1_x1000;    /* ESP: 986     = 0.986 | ENG: 986     = 0.986 */
  int32_t fc_u_x100;    /* ESP: 141     = 1.41 (factor de cresta de V) | ENG: 141     = 1.41 (crest factor of V) */
  int32_t fc_i_x100;    /* ESP: 160     = 1.60 (factor de cresta de I) | ENG: 160     = 1.60 (crest factor of I) */
  int32_t armonicos_i_x10[MEDIDAS_ARMONICOS]; /* ESP: % de I1 por diez, del h2 | ENG: % of I1 times ten, from h2 */

  med_adq_t adq;
  med_cal_t cal;

  med_rango_t rango;            /* ESP: posicion del selector de tension | ENG: position of the voltage selector */

  med_alarma_t alarma_sat;      /* ESP: saturacion de la cadena analogica | ENG: saturation of the analog chain */
  med_alarma_t alarma_clip;     /* ESP: clipping del ADC | ENG: ADC clipping */
  med_alarma_t alarma_perdida;  /* ESP: perdida de muestras | ENG: loss of samples */

  /* ESP: Sobre-rango de tension: el RMS de alterna supero el 95 % del fondo
   * de escala eficaz del rango activo, es decir que el rango elegido se
   * queda chico. No es lo mismo que alarma_sat, que se refiere a la
   * saturacion del front-end analogico y hoy no tiene detector. Vale
   * MED_ALARMA_SIN_DETECTOR cuando no hay posicion valida contra la que
   * comparar. Se dibuja sobre el indicador de rango del pie, no como un
   * badge de la barra.
   * ENG: Voltage over-range: the AC RMS exceeded 95 % of the RMS full scale of the active range, so
   * the chosen range is too small. It is not alarma_sat, which refers to the analog front end and
   * has no detector yet. It is MED_ALARMA_SIN_DETECTOR when there is no valid position to compare
   * with. It is drawn over the range indicator of the footer. */
  med_alarma_t alarma_sobre_rango;

  medidas_validez_t validez;
} medidas_t;

#endif /* _MEDIDAS_H_ */
