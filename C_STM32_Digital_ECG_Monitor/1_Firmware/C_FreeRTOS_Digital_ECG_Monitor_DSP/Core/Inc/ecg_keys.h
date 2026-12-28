/**
 ******************************************************************************
 * @file    ecg_keys.h
 * @brief   ESP: Teclado de membrana 1x4: lectura con antirrebote (etapa ESCRUTAR).
 *
 * @details Conexionado: la ficha de 5 pines del teclado se enchufa directo en
 *          5 pines seguidos de la fila de pines pares del conector morpho
 *          CN10 de la Nucleo (libre del shield), con el comun sobre GND:
 *          | Teclado | Pin MCU | CN10 |
 *          |---------|---------|------|
 *          | comun   | GND     | 20   |
 *          | tecla 3 | PB2     | 22   |
 *          | tecla 4 | PB1     | 24   |
 *          | tecla 1 | PB15    | 26   |
 *          | tecla 2 | PB14    | 28   |
 *          (las pistas del teclado vienen en orden 3-4-1-2 desde el comun)
 *          (PB2 tambien es BOOT1, pero solo se lee al arrancar si BOOT0 = 1;
 *          en la Nucleo BOOT0 esta a GND, asi que se usa como GPIO normal.)
 *
 *          Entradas con pull-up interno: sin apretar se lee 1, apretando 0
 *          (la tecla une el pin con el comun = GND). No hacen falta
 *          componentes externos.
 *
 *          Una tarea lee las 4 teclas cada 10 ms. Una tecla cambia de estado
 *          solo si se lee igual 3 veces seguidas (30 ms): asi se filtran los
 *          rebotes mecanicos del contacto. Cada pulsacion genera un evento en
 *          una cola de FreeRTOS; si se mantiene apretada mas de 0,6 s genera
 *          eventos de repeticion cada 0,15 s (para subir/bajar valores rapido).
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: 1x4 membrane keypad: debounced reading (SCAN stage).
 * Wiring: the 5-pin plug goes directly into 5 consecutive pins of the even row of the CN10 morpho
 * connector (free of the shield), with the common on GND: common -> GND (CN10-20), key 3 -> PB2
 * (22), key 4 -> PB1 (24), key 1 -> PB15 (26), key 2 -> PB14 (28). The keypad tracks come in the
 * order 3-4-1-2 from the common.
 * PB2 is also BOOT1, but it is only read at start-up if BOOT0 = 1; on the Nucleo BOOT0 is tied to
 * GND, so it works as a normal GPIO.
 * Inputs with internal pull-up: 1 = released, 0 = pressed (the key joins the pin to GND). No
 * external parts are needed.
 * A task reads the 4 keys every 10 ms. A key only changes state after 3 equal readings (30 ms),
 * which filters the mechanical bounce. Each press puts an event in a FreeRTOS queue; if held for
 * more than 0.6 s it repeats every 0.15 s (to change values quickly).
 ******************************************************************************
 */
#ifndef ECG_KEYS_H
#define ECG_KEYS_H

#include <stdint.h>

/** ESP: Tipo de evento (nibble alto); el nibble bajo es la tecla, 1 a 4.
 * ENG: Event type (high nibble); the low nibble is the key, 1 to 4. */
#define KEY_EV_PRESS    0x10u   /**< ESP: La tecla se acaba de apretar. | ENG: The key has just been pressed. */
#define KEY_EV_REPEAT   0x20u   /**< ESP: La tecla sigue apretada (repeticion). | ENG: The key is still pressed (repeat). */

/** ESP: Arma un evento: tipo | numero de tecla. | ENG: Builds an event: type | key number. */
#define KEY_EV_TYPE(ev) ((uint8_t)((ev) & 0xF0u))
#define KEY_EV_KEY(ev)  ((uint8_t)((ev) & 0x0Fu))

/**
 * @brief  ESP: Configura los pines, crea la cola de eventos y la tarea de lectura.
 * @note   Llamar antes de osKernelStart().
 * ENG: Configures the pins and creates the event queue and the reading task.
 * Note: call it before osKernelStart().
 */
void ECG_Keys_Start(void);

/**
 * @brief  ESP: Saca un evento de la cola sin esperar.
 * @param  ev  Salida: evento (tipo | tecla).
 * @return 1 si habia un evento, 0 si la cola estaba vacia.
 * ENG: Takes one event from the queue without waiting.
 * ev: output, event (type | key). Returns 1 if there was an event, 0 if the queue was empty.
 */
uint8_t ECG_Keys_Get(uint8_t *ev);

/** ESP: Teclas apretadas en este momento (bit 0 = tecla 1), para depuracion.
 * ENG: Keys pressed right now (bit 0 = key 1), for debugging. */
extern volatile uint8_t keys_state;

#endif /* ECG_KEYS_H */
