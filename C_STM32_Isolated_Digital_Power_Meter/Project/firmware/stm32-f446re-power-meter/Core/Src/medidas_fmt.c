/*
 * medidas_fmt.c
 *
 * Formateo de magnitudes en punto fijo para campos de ancho fijo.
 */

#include "medidas_fmt.h"

#include <string.h>

/* Caracteres de relleno. */
#define FMT_CHAR_INVALIDO   '-'
#define FMT_CHAR_DESBORDE   '#'
#define FMT_CHAR_ESPACIO    ' '

/* Base decimal, para no dejar el 10 suelto en el codigo. */
#define FMT_BASE            10u

/* ------------------------------------------------------------------ */
/* Auxiliares                                                          */
/* ------------------------------------------------------------------ */

/* 10^exponente, con exponente acotado por el llamador. */
static uint32_t fmt_potencia_de_diez(uint8_t exponente)
{
  uint32_t resultado = 1u;
  uint8_t i;

  for (i = 0u; i < exponente; i++) {
    resultado *= FMT_BASE;
  }

  return resultado;
}

/* Cantidad de digitos decimales de un entero (el cero tiene uno). */
static uint8_t fmt_cantidad_de_digitos(uint32_t valor)
{
  uint8_t digitos = 1u;

  while (valor >= FMT_BASE) {
    valor /= FMT_BASE;
    digitos++;
  }

  return digitos;
}

/* Llena el campo entero con un mismo caracter. */
static void fmt_rellenar(char *destino, uint8_t ancho, char relleno)
{
  memset(destino, relleno, ancho);
  destino[ancho] = '\0';
}

/* Magnitud de un int32_t sin desbordar en INT32_MIN. */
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
 * Escribe el numero alineado a la derecha del campo, de atras hacia
 * adelante: decimales, punto, parte entera, signo y espacios. El
 * llamador ya verifico que entra.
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

/* Largo que ocuparia el numero, sin contar la columna del signo. */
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

  /* V, I, S y D no pueden ser negativas. Si llegan asi es un error de la
   * cadena de medicion, y se muestra como tal en lugar de ocultarlo. */
  if (negativo && !con_signo) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  /* Con signo se reserva la columna siempre, tambien para los positivos,
   * para que el valor no cambie de resolucion al cruzar el cero. */
  util = con_signo ? (uint8_t)(ancho - 1u) : ancho;
  if (util == 0u) {
    fmt_rellenar(destino, ancho, FMT_CHAR_DESBORDE);
    return;
  }

  magnitud = fmt_magnitud(mili);

  for (decimales = MEDIDAS_FMT_DECIMALES_MAX; ; decimales--) {
    escala = fmt_potencia_de_diez(MEDIDAS_FMT_DECIMALES_MAX - decimales);

    /* Redondeo al mas cercano; el empate se aleja de cero. */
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
