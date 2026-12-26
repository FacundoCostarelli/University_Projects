/*! @file tft_barras.h
 *  @brief ESP: Lógica de las barras de armónicos de la página 3 (issue #31): la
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
 * ENG: Logic of the harmonic bars of page 3: automatic scale in steps and height of each bar.
 * It does not draw: it decides, and `tft_pantallas.c` paints. It includes neither the HAL nor the
 * panel (`test_tft_barras.c`).
 * The scale always contains the largest harmonic, so it goes up at once. It goes down with
 * hysteresis, only when the largest one fits in the lower step with 20 % of margin during several
 * refreshes in a row, so it does not jump around a step.
 * Values are a percentage of the fundamental times ten: 333 is 33.3 %.
 */
#ifndef POWERMETER_CORE_INC_TFT_BARRAS_H_
#define POWERMETER_CORE_INC_TFT_BARRAS_H_

#include <stdint.h>

/*! @brief ESP: Cantidad de fondos de escala: 5, 10, 20, 50 y 100 %.
 * ENG: Number of full scales: 5, 10, 20, 50 and 100 %. */
#define BARRAS_PASOS  5U

/*! @brief ESP: El fondo de escala más grande, en % x10. Un armónico que lo supera
 *         no entra en ninguna escala: su barra se recorta y va en rojo.
 * ENG: Largest full scale, in % x10. A harmonic above it is clipped and drawn in red. */
#define BARRAS_FONDO_MAX_X10  1000

/*! @brief ESP: Holgura para bajar: el mayor tiene que quedar en el 80 % del paso
 *         inferior o menos.
 * ENG: Margin to go down: the largest one must be at 80 % of the lower step or less. */
#define BARRAS_BAJADA_PORCENTAJE  80

/*! @brief ESP: Refrescos seguidos que el mayor tiene que entrar con holgura en un
 *         paso más chico antes de bajar: cinco refrescos de 250 ms, 1,25 s.
 * ENG: Refreshes in a row needed before going down: five of 250 ms, 1.25 s. */
#define BARRAS_BAJADA_REFRESCOS  5U

/*! @brief ESP: Estado de la escala de las barras. | ENG: State of the bar scale. */
typedef struct
{
  uint8_t paso;      /*!< ESP: Índice del fondo de escala vigente. | ENG: Index of the current full scale. */
  uint8_t bajadas;   /*!< ESP: Refrescos seguidos que pidieron bajar. | ENG: Refreshes in a row that asked to go down. */
} barras_escala_t;

/*! @brief ESP: Deja la escala en el paso más chico, el 5 %.
 *  @param e Escala a iniciar.
 * ENG: Sets the scale to the smallest step, 5 %.
 */
void barras_escala_init(barras_escala_t *e);

/*! @brief ESP: Actualiza la escala con el armónico mayor de un refresco.
 *  @param e Escala.
 *  @param mayor_x10 Armónico mayor del refresco, en % x10.
 *  @return El fondo de escala vigente, en % x10. Un mayor que supera el
 *          100 % deja la escala en el 100 %: su barra se recorta.
 * ENG: Updates the scale with the largest harmonic of a refresh.
 * mayor_x10: largest harmonic, in % x10. Returns the current full scale, in % x10. A value above
 * 100 % leaves the scale at 100 %.
 */
int32_t barras_escala_actualizar(barras_escala_t *e, int32_t mayor_x10);

/*! @brief ESP: Un refresco sin armónicos válidos: no cambia la escala, para que
 *         las barras no salten al volver, pero corta la cuenta para bajar,
 *         que pide refrescos seguidos.
 *  @param e Escala.
 * ENG: A refresh without valid harmonics: it does not change the scale, but it resets the count to
 * go down.
 */
void barras_escala_sin_datos(barras_escala_t *e);

/*! @brief ESP: Fondo de escala vigente.
 *  @param e Escala.
 *  @return El fondo, en % x10.
 * ENG: Current full scale, in % x10.
 */
int32_t barras_escala_fondo(const barras_escala_t *e);

/*! @brief ESP: Altura de una barra, redondeada al píxel más cercano.
 *  @param valor_x10 Valor del armónico, en % x10.
 *  @param fondo_x10 Fondo de escala, en % x10.
 *  @param alto_max Alto de una barra a fondo de escala, en píxeles.
 *  @return La altura en píxeles, recortada a `alto_max`. Un valor negativo
 *          o un fondo no positivo dan 0.
 * ENG: Height of a bar, rounded to the nearest pixel.
 * valor_x10: harmonic, in % x10. fondo_x10: full scale, in % x10. alto_max: height at full scale,
 * in pixels. The result is limited to `alto_max`; a negative value or a non-positive full scale
 * gives 0.
 */
uint16_t barras_altura(int32_t valor_x10, int32_t fondo_x10,
                       uint16_t alto_max);

/*! @brief ESP: Índice del mayor de varios valores.
 *  @param valores_x10 Valores, en % x10.
 *  @param cantidad Cuántos valores hay.
 *  @return El índice del mayor; si empatan, el de menor índice, que es el
 *          armónico de menor orden.
 * ENG: Index of the largest of several values. In a tie, the lowest index (the lowest harmonic
 * order).
 */
uint8_t barras_mayor(const int32_t *valores_x10, uint8_t cantidad);

#endif /* POWERMETER_CORE_INC_TFT_BARRAS_H_ */
