/*! @file test_tft_barras.c
 *  @brief Pruebas en host de la escala y las alturas de las barras de
 *         armónicos de la página 3 (issue #31).
 *
 *  La escala tiene que contener siempre al armónico mayor y no saltar en
 *  cada refresco cuando ese armónico queda cerca de un paso: sube en el acto
 *  y baja sólo después de varios refrescos seguidos con margen.
 */
#include "tft_barras.h"

#include <assert.h>
#include <stdio.h>

/*! @brief Alto de una barra a fondo de escala en la página 3. */
#define ALTO   64u

/*! @brief Lleva la escala a un fondo dado subiendo desde el inicial. */
static barras_escala_t escala_en(int32_t mayor_x10)
{
  barras_escala_t e;

  barras_escala_init(&e);
  (void)barras_escala_actualizar(&e, mayor_x10);
  return e;
}

/*! @brief Arranca en el paso más chico, el de una senoidal limpia. */
static void test_escala_inicial(void)
{
  barras_escala_t e;

  barras_escala_init(&e);
  assert(barras_escala_fondo(&e) == 50);
}

/*! @brief Sube en el acto al paso más chico que contiene al mayor. */
static void test_sube_en_el_acto(void)
{
  barras_escala_t e;

  barras_escala_init(&e);
  assert(barras_escala_actualizar(&e, 333) == 500);    /* cuadrada: H3  */
  assert(barras_escala_actualizar(&e, 999) == 1000);
  /* Un armónico mayor que la fundamental se queda en el 100 %: la barra
     se recorta y se dibuja en rojo. Tampoco desborda con el tope del
     adaptador. */
  assert(barras_escala_actualizar(&e, 2500) == 1000);
  assert(barras_escala_actualizar(&e, INT32_MAX) == 1000);
  assert(barras_altura(INT32_MAX, 1000, ALTO) == ALTO);

  barras_escala_init(&e);
  assert(barras_escala_actualizar(&e, 111) == 200);    /* triangular: H3 */
  barras_escala_init(&e);
  assert(barras_escala_actualizar(&e, 50) == 50);      /* justo el fondo */
  assert(barras_escala_actualizar(&e, 51) == 100);
}

/*! @brief Cerca de un paso no salta: oscilando entre 19,5 y 20,5 % se
 *         queda en 50 % después de la primera subida. */
static void test_no_salta_cerca_de_un_paso(void)
{
  barras_escala_t e = escala_en(205);
  unsigned i;

  assert(barras_escala_fondo(&e) == 500);
  for (i = 0u; i < 40u; i++)
  {
    int32_t mayor = ((i % 2u) == 0u) ? 195 : 205;

    assert(barras_escala_actualizar(&e, mayor) == 500);
  }

  /* Y quieto en 19,5 % tampoco vuelve al 20 %: sin la holgura bajaría, y
     la primera ventana de 20,5 % la haría subir de nuevo. */
  e = escala_en(205);
  for (i = 0u; i < (4u * BARRAS_BAJADA_REFRESCOS); i++)
  {
    assert(barras_escala_actualizar(&e, 195) == 500);
  }
}

/*! @brief Baja después de BARRAS_BAJADA_REFRESCOS seguidos con margen, al
 *         paso que contiene al mayor con el 20 % de holgura. */
static void test_baja_con_paciencia(void)
{
  barras_escala_t e = escala_en(333);
  unsigned i;

  for (i = 1u; i < BARRAS_BAJADA_REFRESCOS; i++)
  {
    assert(barras_escala_actualizar(&e, 150) == 500);
  }
  /* 15 % entra en el 20 % con holgura: 15 <= 0,8 · 20 = 16. */
  assert(barras_escala_actualizar(&e, 150) == 200);

  /* 17 % no entra con holgura en el 20 %: no hay a dónde bajar. */
  e = escala_en(333);
  for (i = 0u; i < (3u * BARRAS_BAJADA_REFRESCOS); i++)
  {
    assert(barras_escala_actualizar(&e, 170) == 500);
  }
}

/*! @brief Un refresco que no pide bajar reinicia la cuenta. */
static void test_la_cuenta_se_reinicia(void)
{
  barras_escala_t e = escala_en(333);
  unsigned i;

  for (i = 1u; i < BARRAS_BAJADA_REFRESCOS; i++)
  {
    assert(barras_escala_actualizar(&e, 150) == 500);
  }
  assert(barras_escala_actualizar(&e, 300) == 500);
  for (i = 1u; i < BARRAS_BAJADA_REFRESCOS; i++)
  {
    assert(barras_escala_actualizar(&e, 150) == 500);
  }
  assert(barras_escala_actualizar(&e, 150) == 200);
}

/*! @brief Un refresco sin armónicos válidos también corta la cuenta: los
 *         refrescos que piden bajar tienen que ser seguidos (revisión del
 *         PR #32). */
static void test_sin_datos_corta_la_cuenta(void)
{
  barras_escala_t e = escala_en(333);
  unsigned i;

  for (i = 1u; i < BARRAS_BAJADA_REFRESCOS; i++)
  {
    assert(barras_escala_actualizar(&e, 150) == 500);
  }
  barras_escala_sin_datos(&e);
  assert(barras_escala_fondo(&e) == 500);
  assert(barras_escala_actualizar(&e, 150) == 500);
  for (i = 2u; i < BARRAS_BAJADA_REFRESCOS; i++)
  {
    assert(barras_escala_actualizar(&e, 150) == 500);
  }
  assert(barras_escala_actualizar(&e, 150) == 200);
}

/*! @brief Puede bajar varios pasos de una vez: si los armónicos se van, la
 *         escala vuelve al 5 % sin pasar por cada paso intermedio. */
static void test_baja_varios_pasos(void)
{
  barras_escala_t e = escala_en(999);
  unsigned i;

  for (i = 1u; i < BARRAS_BAJADA_REFRESCOS; i++)
  {
    assert(barras_escala_actualizar(&e, 1) == 1000);
  }
  assert(barras_escala_actualizar(&e, 1) == 50);
}

/*! @brief La altura se redondea al píxel más cercano y no pasa del fondo. */
static void test_altura(void)
{
  assert(barras_altura(500, 500, ALTO) == ALTO);
  assert(barras_altura(333, 500, ALTO) == 43);   /* 42,6 */
  assert(barras_altura(200, 500, ALTO) == 26);   /* 25,6 */
  assert(barras_altura(4, 500, ALTO) == 1);      /* 0,51 */
  assert(barras_altura(3, 500, ALTO) == 0);      /* 0,38 */
  assert(barras_altura(0, 500, ALTO) == 0);
  assert(barras_altura(-5, 500, ALTO) == 0);
  assert(barras_altura(2500, 1000, ALTO) == ALTO);
  assert(barras_altura(100, 0, ALTO) == 0);      /* sin escala, nada */
}

/*! @brief El mayor es el de valor más alto y, si empatan, el de menor
 *         orden. */
static void test_mayor(void)
{
  const int32_t cuadrada[] = {2, 333, 1, 200, 0, 143, 0, 111,
                              0, 91, 0, 77, 0, 67};
  const int32_t empate[] = {100, 100, 50};
  const int32_t ceros[] = {0, 0, 0};

  assert(barras_mayor(cuadrada, 14u) == 1u);
  assert(barras_mayor(empate, 3u) == 0u);
  assert(barras_mayor(ceros, 3u) == 0u);
}

int main(void)
{
  test_escala_inicial();
  test_sube_en_el_acto();
  test_no_salta_cerca_de_un_paso();
  test_baja_con_paciencia();
  test_la_cuenta_se_reinicia();
  test_sin_datos_corta_la_cuenta();
  test_baja_varios_pasos();
  test_altura();
  test_mayor();
  printf("test_tft_barras: todas las comprobaciones pasaron\n");
  return 0;
}
