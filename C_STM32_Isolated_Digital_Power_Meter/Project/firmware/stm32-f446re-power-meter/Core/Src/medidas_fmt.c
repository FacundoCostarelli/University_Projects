/*
 * ESP: medidas_fmt.c
 *
 * Formateo de magnitudes en punto fijo para campos de ancho fijo.
 * ENG: Formatting of fixed-point quantities for fixed width fields.
 */

#include "medidas_fmt.h"

#include <string.h>

/* ESP: Caracteres de relleno. | ENG: Fill characters. */
#define FMT_CHAR_INVALIDO   '-'
#define FMT_CHAR_DESBORDE   '#'
#define FMT_CHAR_ESPACIO    ' '

/* ESP: Base decimal, para no dejar el 10 suelto en el codigo. | ENG: Decimal base. */
#define FMT_BASE            10u

/* ------------------------------------------------------------------ */
/* ESP: Auxiliares | ENG: Helpers */
/* ------------------------------------------------------------------ */

/* ESP: 10^exponente, con exponente acotado por el llamador.
 * ENG: 10^exponente, with the exponent limited by the caller. */
static uint32_t fmt_potencia_de_diez(uint8_t exponente)
{
  uint32_t resultado = 1u;
  uint8_t i;

  for (i = 0u; i < exponente; i++) {
    resultado *= FMT_BASE;
  }

  return resultado;
}

/* ESP: Cantidad de digitos decimales de un entero (el cero tiene uno).
 * ENG: Number of decimal digits of an integer (zero has one). */
static uint8_t fmt_cantidad_de_digitos(uint32_t valor)
{
  uint8_t digitos = 1u;

  while (valor >= FMT_BASE) {
    valor /= FMT_BASE;
    digitos++;
  }

  return digitos;
}

/* ESP: Llena el campo entero con un mismo caracter.
 * ENG: Fills the whole field with one character. */
static void fmt_rellenar(char *destino, uint8_t ancho, char relleno)
{
  memset(destino, relleno, ancho);
  destino[ancho] = '\0';
}

/* ESP: Magnitud de un int32_t sin desbordar en INT32_MIN.
 * ENG: Magnitude of an int32_t without overflow at INT32_MIN. */
static uint32_t fmt_magnitud(int32_t valor)
{
  uint32_t magnitud;

  if (valor < 0) {
    magnitud = (uint32_t)0 - (uint32_t)valor;
  } else {
    magnitud = (uint32_t)valor;
  }

  return magnitud;
}

/*
 * ESP: Escribe el numero alineado a la derecha del campo, de atras hacia
 * adelante: decimales, punto, parte entera, signo y espacios. El
 * llamador ya verifico que entra.
 * ENG: Writes the number aligned to the right of the field, from back to front: decimals, point,
 * integer part, sign and spaces. The caller has already checked that it fits.
 */
static void fmt_componer(char *destino, uint8_t ancho, uint32_t entero,
                         uint32_t fraccion, uint8_t decimales, bool negativo)
{
  int indice = (int)ancho - 1;
  uint8_t i;

  for (i = 0u; i < decimales; i++) {
    destino[indice] = (char)('0' + (fraccion % FMT_BASE));
    fraccion /= FMT_BASE;
    indice--;
  }

  if (decimales > 0u) {
    destino[indice] = '.';
    indice--;
  }

  do {
    destino[indice] = (char)('0' + (entero % FMT_BASE));
    entero /= FMT_BASE;
    indice--;
  } while (entero > 0u);

  if (negativo) {
    destino[indice] = '-';
    indice--;
  }

  while (indice >= 0) {
    destino[indice] = FMT_CHAR_ESPACIO;
    indice--;
  }

  destino[ancho] = '\0';
}

/* ESP: Largo que ocuparia el numero, sin contar la columna del signo.
 * ENG: Length of the number, without the sign column. */
static uint8_t fmt_largo(uint32_t entero, uint8_t decimales)
{
  uint8_t largo = fmt_cantidad_de_digitos(entero);

  if (decimales > 0u) {
    largo += 1u + decimales;
  }

  return largo;
}

/* ------------------------------------------------------------------ */
/* API                                                                 */
/* ------------------------------------------------------------------ */

void medidas_fmt_guiones(char *destino, uint8_t ancho)
{
  if ((destino != NULL) && (ancho > 0u) && (ancho <= MEDIDAS_FMT_ANCHO_MAX)) {
    fmt_rellenar(destino, ancho, FMT_CHAR_INVALIDO);
  }
}

void medidas_fmt_mili(char *destino, uint8_t ancho, int32_t mili,
                      bool con_signo, bool valido)
{
  uint32_t magnitud;
  uint32_t escala;
  uint32_t redondeado;
  uint32_t entero;
  uint8_t util;
  uint8_t decimales;
  bool negativo;

  if ((destino == NULL) || (ancho == 0u) || (ancho > MEDIDAS_FMT_ANCHO_MAX)) {
    return;
  }

  if (!valido) {
    fmt_rellenar(destino, ancho, FMT_CHAR_INVALIDO);
    return;
  }

  negativo = (mili < 0);

  /* ESP: V, I, S y D no pueden ser negativas. Si llegan asi es un error de la
   * cadena de medicion, y se muestra como tal en lugar de ocultarlo.
   * ENG: V, I, S and D cannot be negative. If they are, it is an error of the measurement chain and
   * is shown as such. */
  if (negativo && !con_signo) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  /* ESP: Con signo se reserva la columna siempre, tambien para los positivos,
   * para que el valor no cambie de resolucion al cruzar el cero.
   * ENG: With sign, the column is always reserved, also for positive values, so that the resolution
   * does not change when crossing zero. */
  util = con_signo ? (uint8_t)(ancho - 1u) : ancho;
  if (util == 0u) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  magnitud = fmt_magnitud(mili);

  for (decimales = MEDIDAS_FMT_DECIMALES_MAX; ; decimales--) {
    escala = fmt_potencia_de_diez(MEDIDAS_FMT_DECIMALES_MAX - decimales);

    /* ESP: Redondeo al mas cercano; el empate se aleja de cero.
     * ENG: Rounding to the nearest; ties away from zero. */
    redondeado = (magnitud + (escala / 2u)) / escala;
    entero = redondeado / fmt_potencia_de_diez(decimales);

    if (fmt_largo(entero, decimales) <= util) {
      fmt_componer(destino, ancho, entero,
                   redondeado % fmt_potencia_de_diez(decimales),
                   decimales, negativo);
      return;
    }

    if (decimales == 0u) {
      fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
      return;
    }
  }
}

void medidas_fmt_escalado(char *destino, uint8_t ancho, int32_t valor,
                          uint8_t decimales, bool con_signo, bool valido)
{
  uint32_t magnitud;
  uint32_t escala;
  uint32_t entero;
  uint8_t util;
  bool negativo;

  if ((destino == NULL) || (ancho == 0u) || (ancho > MEDIDAS_FMT_ANCHO_MAX) ||
      (decimales > MEDIDAS_FMT_DECIMALES_MAX)) {
    return;
  }

  if (!valido) {
    fmt_rellenar(destino, ancho, FMT_CHAR_INVALIDO);
    return;
  }

  negativo = (valor < 0);

  if (negativo && !con_signo) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  util = con_signo ? (uint8_t)(ancho - 1u) : ancho;
  if (util == 0u) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  magnitud = fmt_magnitud(valor);
  escala = fmt_potencia_de_diez(decimales);
  entero = magnitud / escala;

  if (fmt_largo(entero, decimales) > util) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  fmt_componer(destino, ancho, entero, magnitud % escala, decimales, negativo);
}
