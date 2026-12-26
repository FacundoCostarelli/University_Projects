/*
 * medidas_fmt.h
 *
 * Formateo de magnitudes en punto fijo para campos de ancho FIJO.
 * Cierra el pendiente de CONTEXTO.md §12.2 (formateador con signo).
 *
 * Que resuelve, y por que no alcanzaba el truco de "%4ld.%ld":
 *
 *  1) El signo. Con el truco del cociente, un valor de -0.5 se parte en
 *     (-5/10) = 0 y labs(-5%10) = 5, y la pantalla muestra " 0.5": el
 *     signo desaparece. Aca el signo se construye a partir del valor
 *     completo, antes de separar parte entera y decimal.
 *
 *  2) El rango. El instrumento tiene que mostrar desde los 0.5 V del pin
 *     del ADC sin calibrar hasta los 400 V, 100 A y 40 kW de fondo de
 *     escala, y los campos miden 5 o 6 caracteres. Ningun formato fijo
 *     cubre las dos puntas: con una decimal, lo chico se lee "0.5"; con
 *     tres, lo grande no entra. medidas_fmt_mili() elige la mayor
 *     cantidad de decimales que entre en el ancho pedido, igual que
 *     cualquier multimetro de rango automatico.
 *
 *  3) El redondeo. Siempre al mas cercano, con el empate alejandose de
 *     cero. Truncar sesga todas las lecturas hacia abajo.
 *
 * Todas las funciones escriben EXACTAMENTE `ancho` caracteres mas el
 * terminador, asi que el destino necesita ancho + 1 bytes. Nunca
 * escriben un numero recortado:
 *
 *    - valor no valido           -> el campo se llena de '-'
 *    - no entra en el ancho      -> el campo se llena de '#'
 *
 * El '#' mantiene la convencion de tft_ui: un error evidente es mejor
 * que un valor plausible y falso. El guion es el hueco honesto de un
 * dato que no se puede afirmar.
 *
 * No incluye nada del HAL: se compila y se prueba en host.
 */

#ifndef _MEDIDAS_FMT_H_
#define _MEDIDAS_FMT_H_

#include <stdbool.h>
#include <stdint.h>

/* Ancho maximo admitido, igual al de un campo de tft_ui. */
#define MEDIDAS_FMT_ANCHO_MAX   12u

/* Maxima cantidad de decimales que puede mostrar medidas_fmt_mili():
 * la entrada tiene resolucion de una mili-unidad, mas decimales serian
 * precision inventada. */
#define MEDIDAS_FMT_DECIMALES_MAX  3u

/*
 * Formatea un valor en mili-unidades (mV, mA, mW, mvar, mVA) eligiendo
 * la mayor cantidad de decimales, hasta tres, que entre en `ancho`.
 *
 *   destino    buffer de al menos ancho + 1 bytes
 *   ancho      ancho del campo en caracteres, 1..MEDIDAS_FMT_ANCHO_MAX
 *   mili       valor en mili-unidades
 *   con_signo  true reserva una columna para el signo, de modo que el
 *              valor no cambie de resolucion al cruzar el cero. Con
 *              false, un valor negativo se considera un error y el
 *              campo se llena de '#' (V, I, S y D no pueden ser
 *              negativas; si llegan asi, hay que verlo, no esconderlo).
 *   valido     false llena el campo de guiones
 *
 * Ejemplos con ancho 6 y con_signo false:
 *       500 mV  -> " 0.500"      230100 mV -> "230.10"
 *    100000 mA  -> "100.00"    40000000 mW -> " 40000"
 */
void medidas_fmt_mili(char *destino, uint8_t ancho, int32_t mili,
                      bool con_signo, bool valido);

/*
 * Formatea un valor de escala fija, ya multiplicado por 10^decimales.
 * Pensado para las magnitudes cuyo rango es conocido y acotado, donde
 * la cantidad de decimales no debe moverse: FP (x1000, 3 decimales),
 * frecuencia (x100, 2) y THD (x10, 1).
 *
 * Ejemplos:
 *   (ancho 6, valor -982, decimales 3, con_signo true)  -> "-0.982"
 *   (ancho 6, valor 10000, decimales 2, con_signo false) -> "100.00"
 */
void medidas_fmt_escalado(char *destino, uint8_t ancho, int32_t valor,
                          uint8_t decimales, bool con_signo, bool valido);

/*
 * Llena el campo de guiones. Es lo que se muestra cuando un valor no es
 * valido o esta desactualizado.
 */
void medidas_fmt_guiones(char *destino, uint8_t ancho);

#endif /* _MEDIDAS_FMT_H_ */
