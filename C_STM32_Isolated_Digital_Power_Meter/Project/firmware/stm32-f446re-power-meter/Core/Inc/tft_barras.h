/*! @file tft_barras.h
 *  @brief Lógica de las barras de armónicos de la página 3 (issue #31): la
 *         escala automática por pasos y la altura de cada barra.
 *
 *  No dibuja: decide, y `tft_pantallas.c` pinta lo que esto decide. No
 *  incluye nada del HAL ni del panel, así que se prueba en host
 *  (`test_tft_barras.c`).
 *
 *  La escala tiene que cumplir dos cosas a la vez:
 *
 *  - Contener siempre al armónico mayor. Por eso sube en el acto: una barra
 *    que se sale de la zona se leería mal, y no hay razón para esperar.
 *  - No saltar en cada refresco cuando el armónico mayor queda cerca de un
 *    paso. Por eso baja con histéresis: sólo cuando el mayor entra en el
 *    paso inferior con un 20 % de holgura, durante varios refrescos
 *    seguidos. Un mayor que oscila alrededor del 20 % sube la escala al
 *    50 % una vez y la deja ahí, porque para volver al 20 % tendría que
 *    quedarse por debajo del 16 %.
 *
 *  Los valores van en porcentaje de la fundamental por diez, como el THD de
 *  `medidas_t`: 333 es 33,3 %.
 */
#ifndef POWERMETER_CORE_INC_TFT_BARRAS_H_
#define POWERMETER_CORE_INC_TFT_BARRAS_H_

#include <stdint.h>

/*! @brief Cantidad de fondos de escala: 5, 10, 20, 50 y 100 %. */
#define BARRAS_PASOS  5U

/*! @brief El fondo de escala más grande, en % x10. Un armónico que lo supera
 *         no entra en ninguna escala: su barra se recorta y va en rojo. */
#define BARRAS_FONDO_MAX_X10  1000

/*! @brief Holgura para bajar: el mayor tiene que quedar en el 80 % del paso
 *         inferior o menos. */
#define BARRAS_BAJADA_PORCENTAJE  80

/*! @brief Refrescos seguidos que el mayor tiene que entrar con holgura en un
 *         paso más chico antes de bajar: cinco refrescos de 250 ms, 1,25 s. */
#define BARRAS_BAJADA_REFRESCOS  5U

/*! @brief Estado de la escala de las barras. */
typedef struct
{
  uint8_t paso;      /*!< Índice del fondo de escala vigente. */
  uint8_t bajadas;   /*!< Refrescos seguidos que pidieron bajar. */
} barras_escala_t;

/*! @brief Deja la escala en el paso más chico, el 5 %.
 *  @param e Escala a iniciar.
 */
void barras_escala_init(barras_escala_t *e);

/*! @brief Actualiza la escala con el armónico mayor de un refresco.
 *  @param e Escala.
 *  @param mayor_x10 Armónico mayor del refresco, en % x10.
 *  @return El fondo de escala vigente, en % x10. Un mayor que supera el
 *          100 % deja la escala en el 100 %: su barra se recorta.
 */
int32_t barras_escala_actualizar(barras_escala_t *e, int32_t mayor_x10);

/*! @brief Un refresco sin armónicos válidos: no cambia la escala, para que
 *         las barras no salten al volver, pero corta la cuenta para bajar,
 *         que pide refrescos seguidos.
 *  @param e Escala.
 */
void barras_escala_sin_datos(barras_escala_t *e);

/*! @brief Fondo de escala vigente.
 *  @param e Escala.
 *  @return El fondo, en % x10.
 */
int32_t barras_escala_fondo(const barras_escala_t *e);

/*! @brief Altura de una barra, redondeada al píxel más cercano.
 *  @param valor_x10 Valor del armónico, en % x10.
 *  @param fondo_x10 Fondo de escala, en % x10.
 *  @param alto_max Alto de una barra a fondo de escala, en píxeles.
 *  @return La altura en píxeles, recortada a `alto_max`. Un valor negativo
 *          o un fondo no positivo dan 0.
 */
uint16_t barras_altura(int32_t valor_x10, int32_t fondo_x10,
                       uint16_t alto_max);

/*! @brief Índice del mayor de varios valores.
 *  @param valores_x10 Valores, en % x10.
 *  @param cantidad Cuántos valores hay.
 *  @return El índice del mayor; si empatan, el de menor índice, que es el
 *          armónico de menor orden.
 */
uint8_t barras_mayor(const int32_t *valores_x10, uint8_t cantidad);

#endif /* POWERMETER_CORE_INC_TFT_BARRAS_H_ */
