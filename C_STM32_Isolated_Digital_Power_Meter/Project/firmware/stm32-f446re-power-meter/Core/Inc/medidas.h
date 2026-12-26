/*
 * medidas.h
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
 */

#ifndef _MEDIDAS_H_
#define _MEDIDAS_H_

#include <stdbool.h>
#include <stdint.h>

/* Estado de la adquisicion. */
typedef enum {
  MED_ADQ_INIT = 0,     /* arrancando: aun no cerro la primera ventana */
  MED_ADQ_RUN,          /* adquiriendo normalmente                     */
  MED_ADQ_HOLD,         /* congelado (reservado para un modo HOLD)     */
  MED_ADQ_SIN_DATOS     /* dejaron de llegar resultados                */
} med_adq_t;

/* Estado de la calibracion. */
typedef enum {
  MED_CAL_PEND = 0,     /* calibración no validada para el rango activo */
  MED_CAL_OK            /* calibracion vigente                        */
} med_cal_t;

/* Caracter de la carga. MED_FP_DESCONOCIDO no afirma ninguno de los dos:
 * es lo que corresponde mientras la fase no este calibrada, porque el
 * signo de Q no es confiable y no hay otra forma de deducirlo. */
typedef enum {
  MED_FP_DESCONOCIDO = 0,
  MED_FP_INDUCTIVO,
  MED_FP_CAPACITIVO
} med_fp_tipo_t;

/* Rango de tension del selector fisico, tal como se rotula en el pie.
 * MED_RANGO_INVALIDO es el caso en que la llave no esta en una posicion
 * unica y estable: no se afirma ningun rango y el pie muestra guiones.
 * Los valores 1..5 coinciden a proposito con VoltageRangeId, pero este
 * encabezado no incluye range_selector.h: la capa de pantallas no
 * depende del modulo del selector, y medidas_adaptador traduce. */
typedef enum {
  MED_RANGO_INVALIDO = 0,
  MED_RANGO_0V1,        /* 0.1 V de fondo de escala                   */
  MED_RANGO_1V,
  MED_RANGO_10V,
  MED_RANGO_100V,
  MED_RANGO_220V        /* 220 Vrms: 400 V de fondo de escala de pico */
} med_rango_t;

/* Estado de una alarma. El tercer valor existe porque una alarma
 * apagada afirma "no hay anomalia", y eso no se puede afirmar cuando el
 * detector todavia no existe: en ese caso se muestran guiones. */
typedef enum {
  MED_ALARMA_INACTIVA = 0,  /* detector real, sin anomalia             */
  MED_ALARMA_ACTIVA,        /* detector real, anomalia presente        */
  MED_ALARMA_SIN_DETECTOR   /* no hay detector: no se afirma nada      */
} med_alarma_t;

/* Armonicos de la corriente que muestra la pagina 3, del 2 al 15
 * (issue #31). Coinciden con SIGNAL_HARMONIC_RATIO_FIRST y _COUNT del
 * procesador, sin incluir su encabezado: display_tft.c lo verifica. */
#define MEDIDAS_ARMONICO_PRIMERO   2u
#define MEDIDAS_ARMONICOS         14u

/* Validez campo por campo. */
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
  bool q_con_signo;     /* el signo de Q es confiable (fase calibrada) */
  bool fp1;             /* cos phi1                                   */
  bool fc_u;            /* factor de cresta de la tension             */
  bool fc_i;            /* factor de cresta de la corriente           */
  bool armonicos_i;     /* la fila entera de armonicos de I           */
} medidas_validez_t;

typedef struct {
  int32_t v_rms_mv;     /* 230100  = 230.100 V                        */
  int32_t i_rms_ma;     /* 1224    = 1.224 A                          */
  int32_t p_mw;         /* 281400  = 281.400 W   (activa)             */
  int32_t q_mvar;       /* mvar                  (reactiva fundamental) */
  int32_t s_mva;        /* mVA                   (aparente)           */
  int32_t d_mvar;       /* mvar                  (distorsion)         */
  int32_t fp_x1000;     /* 982     = 0.982                            */
  med_fp_tipo_t fp_tipo;
  int32_t f_hz_x100;    /* 5002    = 50.02 Hz                         */
  int32_t thd_u_x10;    /* 24      = 2.4 %                            */
  int32_t thd_i_x10;    /* 87      = 8.7 %                            */

  /* Pagina 3 (issue #31). cos phi1 es el FP de desplazamiento: su
   * caracter ind/cap es fp_tipo, el mismo del FP, porque los dos salen
   * del signo de Q1. */
  int32_t fp1_x1000;    /* 986     = 0.986                            */
  int32_t fc_u_x100;    /* 141     = 1.41 (factor de cresta de V)     */
  int32_t fc_i_x100;    /* 160     = 1.60 (factor de cresta de I)     */
  int32_t armonicos_i_x10[MEDIDAS_ARMONICOS]; /* % de I1 por diez, del h2 */

  med_adq_t adq;
  med_cal_t cal;

  med_rango_t rango;            /* posicion del selector de tension   */

  med_alarma_t alarma_sat;      /* saturacion de la cadena analogica  */
  med_alarma_t alarma_clip;     /* clipping del ADC                   */
  med_alarma_t alarma_perdida;  /* perdida de muestras                */

  /* Sobre-rango de tension: el RMS de alterna supero el 95 % del fondo
   * de escala eficaz del rango activo, es decir que el rango elegido se
   * queda chico. No es lo mismo que alarma_sat, que se refiere a la
   * saturacion del front-end analogico y hoy no tiene detector. Vale
   * MED_ALARMA_SIN_DETECTOR cuando no hay posicion valida contra la que
   * comparar. Se dibuja sobre el indicador de rango del pie, no como un
   * badge de la barra. */
  med_alarma_t alarma_sobre_rango;

  medidas_validez_t validez;
} medidas_t;

#endif /* _MEDIDAS_H_ */
