/*! @file test_medidas_fmt.c
 *  @brief Pruebas en host del formateador de punto fijo del display.
 *
 *  Cubre las tres propiedades que exige un instrumento: el signo nunca se
 *  pierde, el redondeo es al mas cercano y un valor que no entra se ve como
 *  error evidente ('#') y no como un numero plausible pero falso.
 */
#include "medidas_fmt.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE (MEDIDAS_FMT_ANCHO_MAX + 1u)

/*! @brief Compara el formateo en mili-unidades contra el texto esperado. */
static void check_mili(uint8_t width, int32_t milli, bool signed_field,
                       const char *expected)
{
  char buffer[BUFFER_SIZE];

  memset(buffer, 0, sizeof(buffer));
  medidas_fmt_mili(buffer, width, milli, signed_field, true);
  if (strcmp(buffer, expected) != 0)
  {
    printf("mili(ancho=%u, %ld, signo=%d): [%s] esperaba [%s]\n",
           (unsigned)width, (long)milli, (int)signed_field, buffer, expected);
    assert(0);
  }
  assert(strlen(buffer) == (size_t)width);
}

/*! @brief Compara el formateo de escala fija contra el texto esperado. */
static void check_escalado(uint8_t width, int32_t value, uint8_t decimals,
                           bool signed_field, const char *expected)
{
  char buffer[BUFFER_SIZE];

  memset(buffer, 0, sizeof(buffer));
  medidas_fmt_escalado(buffer, width, value, decimals, signed_field, true);
  if (strcmp(buffer, expected) != 0)
  {
    printf("escalado(ancho=%u, %ld, dec=%u): [%s] esperaba [%s]\n",
           (unsigned)width, (long)value, (unsigned)decimals, buffer, expected);
    assert(0);
  }
  assert(strlen(buffer) == (size_t)width);
}

/*! @brief El signo sobrevive a los valores menores que la unidad.
 *
 *  Es el caso que fallaba con el truco de "%4ld.%ld": -0.5 se partia en
 *  (-5/10) = 0 y labs(-5%10) = 5, y la pantalla mostraba " 0.5".
 */
static void test_signo_de_valores_chicos(void)
{
  check_mili(7u, -500L, true, " -0.500");
  check_mili(7u, 500L, true, "  0.500");
  check_mili(7u, -1L, true, " -0.001");
  check_mili(6u, -500L, true, "-0.500");

  /* La columna del signo se reserva tambien para los positivos, para que
     el valor no cambie de resolucion al cruzar el cero. */
  check_mili(6u, 281400L, true, " 281.4");
  check_mili(6u, -281400L, true, "-281.4");
  check_escalado(6u, -982L, 3u, true, "-0.982");
  check_escalado(6u, 982L, 3u, true, " 0.982");
}

/*! @brief La autoescala gana decimales en lo chico y los cede en lo grande. */
static void test_autoescala(void)
{
  /* Sin calibrar: las lecturas son volts en el pin del ADC. */
  check_mili(6u, 0L, false, " 0.000");
  check_mili(6u, 500L, false, " 0.500");
  check_mili(6u, 1224L, false, " 1.224");
  check_mili(6u, 9999L, false, " 9.999");

  /* Calibrado: tension de linea, corriente de la pinza y potencia. */
  check_mili(6u, 230100L, false, "230.10");
  check_mili(6u, 400000L, false, "400.00");
  check_mili(6u, 100000L, false, "100.00");
  check_mili(6u, 40000000L, false, " 40000");

  /* Las fronteras exactas entre escalones: el ultimo valor que entra con
     N decimales y el primero que ya necesita uno menos. */
  check_mili(6u, 99999L, false, "99.999");
  check_mili(6u, 100000L, false, "100.00");
  check_mili(6u, 999990L, false, "999.99");
  check_mili(6u, 1000000L, false, "1000.0");
  check_mili(6u, 9999900L, false, "9999.9");
  check_mili(6u, 10000000L, false, " 10000");
}

/*! @brief El redondeo es al mas cercano y el empate se aleja de cero. */
static void test_redondeo(void)
{
  check_mili(6u, 230104L, false, "230.10");
  check_mili(6u, 230105L, false, "230.11");
  check_mili(6u, 230106L, false, "230.11");
  check_mili(7u, -230105L, true, "-230.11");

  /* El acarreo del redondeo puede agregar un digito y forzar un escalon
     menos. Es el caso que rompe un formateador que elige los decimales
     antes de redondear: 999.9995 no entra con dos decimales, pero una vez
     redondeado a 1000.0 si entra con una. */
  check_mili(6u, 999999L, false, "1000.0");
  check_mili(6u, 999995L, false, "1000.0");
  check_mili(6u, 9999950L, false, " 10000");

  /* Y con signo, donde el acarreo tiene una columna menos de margen. */
  check_mili(6u, -99995L, true, "-100.0");
  check_mili(6u, 99995L, true, " 100.0");

  /* Justo por debajo del acarreo, el escalon no cambia. */
  check_mili(6u, 999994L, false, "999.99");
  check_mili(6u, 9999949L, false, "9999.9");
  check_mili(6u, -99994L, true, "-99.99");
}

/*! @brief Un valor que no entra se muestra como error, no recortado. */
static void test_desborde(void)
{
  char buffer[BUFFER_SIZE];

  check_mili(4u, 40000000L, false, "####");
  check_mili(6u, 2000000000L, false, "######");

  /* V, I, S y D no pueden ser negativas: si llegan asi hay que verlo. */
  check_mili(6u, -1L, false, "######");
  check_escalado(6u, -1L, 2u, false, "######");

  /* THD por encima de 999.9 %. */
  check_escalado(5u, 9999L, 1u, false, "999.9");
  check_escalado(5u, 10000L, 1u, false, "#####");

  /* Sin ancho util para el numero. */
  medidas_fmt_mili(buffer, 1u, 0L, true, true);
  assert(strcmp(buffer, "#") == 0);
}

/*! @brief Un valor no valido se muestra con guiones, nunca como numero. */
static void test_invalido(void)
{
  char buffer[BUFFER_SIZE];

  memset(buffer, 0, sizeof(buffer));
  medidas_fmt_mili(buffer, 6u, 230100L, false, false);
  assert(strcmp(buffer, "------") == 0);

  memset(buffer, 0, sizeof(buffer));
  medidas_fmt_escalado(buffer, 5u, 24L, 1u, false, false);
  assert(strcmp(buffer, "-----") == 0);

  memset(buffer, 0, sizeof(buffer));
  medidas_fmt_guiones(buffer, 3u);
  assert(strcmp(buffer, "---") == 0);
}

/*! @brief Formatos de escala fija: FP, frecuencia y THD. */
static void test_escala_fija(void)
{
  check_escalado(6u, 1000L, 3u, true, " 1.000");
  check_escalado(6u, -1000L, 3u, true, "-1.000");
  check_escalado(6u, 0L, 3u, true, " 0.000");

  /* La frecuencia tiene que llegar a 100.00 Hz sin desbordar. */
  check_escalado(6u, 5002L, 2u, false, " 50.02");
  check_escalado(6u, 10000L, 2u, false, "100.00");
  check_escalado(6u, 3000L, 2u, false, " 30.00");

  check_escalado(5u, 24L, 1u, false, "  2.4");
  check_escalado(5u, 870L, 1u, false, " 87.0");
}

/*! @brief Ningun campo del instrumento desborda en su fondo de escala.
 *
 *  Es la verificacion que exigia el plan: los anchos elegidos cubren todo
 *  el rango declarado en el repositorio, con negativos incluidos.
 */
static void test_fondo_de_escala(void)
{
  /* Tension hasta 400 V (rango de 220 Vrms del selector), ancho 6.
     Corriente hasta 100 A (pinza de 100 A / 1 V), ancho 6.
     Potencias hasta 40 kW y su opuesto, ancho 7 en pagina 1 y 6 en 2. */
  const int32_t voltages[] = {0L, 500L, 230100L, 400000L};
  const int32_t currents[] = {0L, 500L, 1224L, 100000L};
  const int32_t powers[] = {0L, 250L, -250L, 281400L, -281400L,
                            40000000L, -40000000L};
  char buffer[BUFFER_SIZE];
  size_t i;

  for (i = 0u; i < (sizeof(voltages) / sizeof(voltages[0])); i++)
  {
    medidas_fmt_mili(buffer, 6u, voltages[i], false, true);
    assert(strchr(buffer, '#') == NULL);
  }
  for (i = 0u; i < (sizeof(currents) / sizeof(currents[0])); i++)
  {
    medidas_fmt_mili(buffer, 6u, currents[i], false, true);
    assert(strchr(buffer, '#') == NULL);
  }
  for (i = 0u; i < (sizeof(powers) / sizeof(powers[0])); i++)
  {
    medidas_fmt_mili(buffer, 7u, powers[i], true, true);
    assert(strchr(buffer, '#') == NULL);
    medidas_fmt_mili(buffer, 6u, powers[i], true, true);
    assert(strchr(buffer, '#') == NULL);
  }
}

int main(void)
{
  test_signo_de_valores_chicos();
  test_autoescala();
  test_redondeo();
  test_desborde();
  test_invalido();
  test_escala_fija();
  test_fondo_de_escala();
  printf("test_medidas_fmt: todas las comprobaciones pasaron\n");
  return 0;
}
