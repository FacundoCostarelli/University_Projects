/*! @file tft_barras.c
 *  @brief ESP: Escala por pasos con histéresis y altura de las barras de
 *         armónicos de la página 3. Ver `tft_barras.h`.
 * ENG: Step scale with hysteresis and height of the harmonic bars of page 3. See `tft_barras.h`.
 */
#include "tft_barras.h"

#include <stddef.h>

/*! @brief ESP: Fondos de escala, en % x10: 5, 10, 20, 50 y 100 %.
 * ENG: Full scales, in % x10: 5, 10, 20, 50 and 100 %. */
static const int32_t s_fondos[BARRAS_PASOS] = {
  50, 100, 200, 500, BARRAS_FONDO_MAX_X10
};

/*! @brief ESP: El fondo entero, en porcentaje: la holgura para contener al mayor
 *         y la base de las holguras.
 * ENG: The whole full scale, as a percentage: base of the margins. */
#define BARRAS_FONDO_PORCENTAJE  100

/*! @brief ESP: Paso más chico que contiene a un valor con una holgura dada.
 *  @param mayor_x10 Valor a contener, en % x10.
 *  @param porcentaje Parte del fondo que el valor puede ocupar:
 *         BARRAS_FONDO_PORCENTAJE para contenerlo,
 *         BARRAS_BAJADA_PORCENTAJE para bajar.
 *  @return El índice del paso; si ninguno alcanza, el último.
 * ENG: Smallest step that contains a value with a given margin.
 * porcentaje: part of the full scale that the value can use: BARRAS_FONDO_PORCENTAJE to contain it,
 * BARRAS_BAJADA_PORCENTAJE to go down. Returns the index of the step, or the last one if none is
 * enough.
 */
static uint8_t paso_para(int32_t mayor_x10, int32_t porcentaje)
{
  uint8_t paso;

  /* ESP: Antes de multiplicar: el adaptador recorta los valores enormes a
     INT32_MAX, y por cien desbordarían.
     ENG: Before multiplying: the adapter limits huge values to INT32_MAX, which would overflow when
     multiplied by one hundred. */
  if (mayor_x10 > s_fondos[BARRAS_PASOS - 1U])
  {
    return (uint8_t)(BARRAS_PASOS - 1U);
  }
  for (paso = 0U; paso < (BARRAS_PASOS - 1U); paso++)
  {
    if ((mayor_x10 * BARRAS_FONDO_PORCENTAJE) <=
        (s_fondos[paso] * porcentaje))
    {
      return paso;
    }
  }
  return (uint8_t)(BARRAS_PASOS - 1U);
}

void barras_escala_init(barras_escala_t *e)
{
  if (e == NULL)
  {
    return;
  }
  e->paso = 0U;
  e->bajadas = 0U;
}

int32_t barras_escala_actualizar(barras_escala_t *e, int32_t mayor_x10)
{
  uint8_t contiene;
  uint8_t con_holgura;
  int32_t mayor;

  if (e == NULL)
  {
    return 0;
  }
  mayor = (mayor_x10 < 0) ? 0 : mayor_x10;

  contiene = paso_para(mayor, BARRAS_FONDO_PORCENTAJE);
  if (contiene > e->paso)
  {
    /* ESP: Sube en el acto: una barra fuera de la zona se leería mal.
     * ENG: It goes up at once: a bar outside its area would be misread. */
    e->paso = contiene;
    e->bajadas = 0U;
    return s_fondos[e->paso];
  }

  con_holgura = paso_para(mayor, BARRAS_BAJADA_PORCENTAJE);
  if (con_holgura < e->paso)
  {
    e->bajadas++;
    if (e->bajadas >= BARRAS_BAJADA_REFRESCOS)
    {
      e->paso = con_holgura;
      e->bajadas = 0U;
    }
  }
  else
  {
    e->bajadas = 0U;
  }
  return s_fondos[e->paso];
}

void barras_escala_sin_datos(barras_escala_t *e)
{
  if (e == NULL)
  {
    return;
  }
  e->bajadas = 0U;
}

int32_t barras_escala_fondo(const barras_escala_t *e)
{
  return (e == NULL) ? 0 : s_fondos[e->paso];
}

uint16_t barras_altura(int32_t valor_x10, int32_t fondo_x10,
                       uint16_t alto_max)
{
  int32_t alto;

  if ((valor_x10 <= 0) || (fondo_x10 <= 0))
  {
    return 0U;
  }
  if (valor_x10 >= fondo_x10)
  {
    return alto_max;
  }

  /* ESP: Redondeo al más cercano en enteros. Acá el valor es menor que el
     fondo: por el alto de la barra entra holgado en un int32_t.
     ENG: Rounding to the nearest with integers. The value is below the full scale here, so the
     product fits in an int32_t. */
  alto = ((valor_x10 * (int32_t)alto_max) + (fondo_x10 / 2)) / fondo_x10;
  return (uint16_t)alto;
}

uint8_t barras_mayor(const int32_t *valores_x10, uint8_t cantidad)
{
  uint8_t mayor = 0U;
  uint8_t i;

  if (valores_x10 == NULL)
  {
    return 0U;
  }
  for (i = 1U; i < cantidad; i++)
  {
    if (valores_x10[i] > valores_x10[mayor])
    {
      mayor = i;
    }
  }
  return mayor;
}
