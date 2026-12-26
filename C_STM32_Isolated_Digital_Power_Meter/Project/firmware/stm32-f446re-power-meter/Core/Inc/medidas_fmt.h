/*
 * ESP: medidas_fmt.h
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
 * ENG: Formatting of fixed-point quantities for FIXED width fields.
 * 1) Sign: it is built from the whole value, before splitting integer and decimals, so -0.5 does
 * not lose its sign.
 * 2) Range: medidas_fmt_mili() chooses the largest number of decimals that fits in the width, like
 * any autoranging multimeter.
 * 3) Rounding: always to the nearest, ties away from zero.
 * All functions write EXACTLY `ancho` characters plus the terminator. A value that is not valid
 * fills the field with '-'; one that does not fit fills it with '#'. They never write a truncated
 * number. It does not include the HAL and is tested on the host.
 */

#ifndef _MEDIDAS_FMT_H_
#define _MEDIDAS_FMT_H_

#include <stdbool.h>
#include <stdint.h>

/* ESP: Ancho maximo admitido, igual al de un campo de tft_ui.
 * ENG: Maximum width, equal to that of a tft_ui field. */
#define MEDIDAS_FMT_ANCHO_MAX   12u

/* ESP: Maxima cantidad de decimales que puede mostrar medidas_fmt_mili():
 * la entrada tiene resolucion de una mili-unidad, mas decimales serian
 * precision inventada.
 * ENG: Maximum number of decimals of medidas_fmt_mili(): the input has a resolution of one
 * milli-unit. */
#define MEDIDAS_FMT_DECIMALES_MAX  3u

/*
 * ESP: Formatea un valor en mili-unidades (mV, mA, mW, mvar, mVA) eligiendo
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
 * ENG: Formats a value in milli-units (mV, mA, mW, mvar, mVA) with as many decimals, up to three,
 * as fit in `ancho`.
 * destino: buffer of at least ancho + 1 bytes. ancho: field width, 1..MEDIDAS_FMT_ANCHO_MAX. mili:
 * value in milli-units. con_signo: true reserves a column for the sign; with false, a negative
 * value is an error and fills the field with '#'. valido: false fills the field with dashes.
 */
void medidas_fmt_mili(char *destino, uint8_t ancho, int32_t mili,
                      bool con_signo, bool valido);

/*
 * ESP: Formatea un valor de escala fija, ya multiplicado por 10^decimales.
 * Pensado para las magnitudes cuyo rango es conocido y acotado, donde
 * la cantidad de decimales no debe moverse: FP (x1000, 3 decimales),
 * frecuencia (x100, 2) y THD (x10, 1).
 *
 * Ejemplos:
 *   (ancho 6, valor -982, decimales 3, con_signo true)  -> "-0.982"
 *   (ancho 6, valor 10000, decimales 2, con_signo false) -> "100.00"
 * ENG: Formats a fixed-scale value, already multiplied by 10^decimales. For quantities with a known
 * range: PF (x1000, 3 decimals), frequency (x100, 2) and THD (x10, 1).
 */
void medidas_fmt_escalado(char *destino, uint8_t ancho, int32_t valor,
                          uint8_t decimales, bool con_signo, bool valido);

/*
 * ESP: Llena el campo de guiones. Es lo que se muestra cuando un valor no es
 * valido o esta desactualizado.
 * ENG: Fills the field with dashes: value not valid or out of date.
 */
void medidas_fmt_guiones(char *destino, uint8_t ancho);

#endif /* _MEDIDAS_FMT_H_ */
