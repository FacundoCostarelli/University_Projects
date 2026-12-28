/**
 ******************************************************************************
 * @file    ecg_keys.c
 * @brief   ESP: Lectura del teclado 1x4 con antirrebote y repeticion.
 * @details Ver ecg_keys.h para el conexionado.
 * @author  Grupo TD II - UTN FRBA
 * ENG: Reading of the 1x4 keypad with debounce and repeat. See ecg_keys.h for the wiring.
 ******************************************************************************
 */
#include "ecg_keys.h"
#include "ecg_config.h"
#include "main.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

/* ---------------------------------------------------------------------------
 * ESP: Pines. Si en CubeMX se etiquetan como KEY_1..KEY_4 se usan esos nombres;
 * si no, estos valores por defecto. En ambos casos la configuracion
 * (entrada con pull-up) la hace ECG_Keys_Start().
 * ENG: Pins. If CubeMX labels them KEY_1..KEY_4 those names are used; if not,
 * these default values. ECG_Keys_Start() configures them (input, pull-up).
 * ------------------------------------------------------------------------- */
/* ESP: Ficha de 5 pines enchufada en CN10, fila de pines pares 20-22-24-26-28.
   Las pistas del teclado no siguen el orden de los numeros impresos: el
   orden real (verificado en la placa) es 3-4-1-2 a partir del comun.
   ENG: 5-pin plug on CN10, even row, pins 20-22-24-26-28. The keypad tracks do not follow the
   printed numbers: the real order (checked on the board) is 3-4-1-2 from the common. */
#ifndef KEY_1_Pin
#define KEY_1_Pin        GPIO_PIN_15    /* PB15, CN10 pin 26 */
#define KEY_1_GPIO_Port  GPIOB
#endif
#ifndef KEY_2_Pin
#define KEY_2_Pin        GPIO_PIN_14    /* PB14, CN10 pin 28 */
#define KEY_2_GPIO_Port  GPIOB
#endif
#ifndef KEY_3_Pin
#define KEY_3_Pin        GPIO_PIN_2     /* ESP: PB2,  CN10 pin 22 (al lado de GND) | ENG: PB2, CN10 pin 22 (next to GND) */
#define KEY_3_GPIO_Port  GPIOB
#endif
#ifndef KEY_4_Pin
#define KEY_4_Pin        GPIO_PIN_1     /* PB1,  CN10 pin 24 */
#define KEY_4_GPIO_Port  GPIOB
#endif

#define KEYS_N              4u
#define KEYS_PERIOD_MS     10u     /**< ESP: Periodo de lectura. | ENG: Reading period. */
#define KEYS_DEBOUNCE       3u     /**< ESP: Lecturas iguales para aceptar (30 ms). | ENG: Equal readings to accept a change (30 ms). */
#define KEYS_REPEAT_DELAY  60u     /**< ESP: Inicio de la repeticion: 60 x 10 = 600 ms. | ENG: Start of the repeat: 60 x 10 = 600 ms. */
#define KEYS_REPEAT_EVERY  15u     /**< ESP: Periodo de repeticion: 150 ms. | ENG: Repeat period: 150 ms. */
#define KEYS_QUEUE_LEN      8u

/* ---------------------------------------------------------------------------
 * Variables
 * ------------------------------------------------------------------------- */
volatile uint8_t keys_state = 0u;

static GPIO_TypeDef *const s_port[KEYS_N] = { KEY_1_GPIO_Port, KEY_2_GPIO_Port,
                                              KEY_3_GPIO_Port, KEY_4_GPIO_Port };
static const uint16_t      s_pin[KEYS_N]  = { KEY_1_Pin, KEY_2_Pin, KEY_3_Pin, KEY_4_Pin };
static QueueHandle_t       s_queue = NULL;

/* ---------------------------------------------------------------------------
 * ESP: Funciones privadas
 * ENG: Private functions
 * ------------------------------------------------------------------------- */

/** @brief ESP: Lee las 4 teclas: bit k = 1 si la tecla k+1 esta apretada (pin en 0).
 * ENG: Reads the 4 keys: bit k = 1 if key k+1 is pressed (pin at 0). */
static uint8_t ECG_Keys_ReadRaw(void)
{
    uint8_t m = 0u;
    for (uint8_t k = 0u; k < KEYS_N; k++)
    {
        if ((s_port[k]->IDR & s_pin[k]) == 0u) { m |= (uint8_t)(1u << k); }
    }
    return m;
}

/**
 * @brief  ESP: Tarea de lectura (no retorna). Corre cada 10 ms exactos
 *         (vTaskDelayUntil) y publica eventos en la cola.
 * @param  argument  No usado.
 * ENG: Reading task (it does not return). It runs exactly every 10 ms (vTaskDelayUntil) and puts
 * events in the queue.
 * argument: not used.
 */
static void ECG_Keys_Task(void *argument)
{
    uint8_t  stable = 0u;              /* ESP: estado aceptado (sin rebotes) | ENG: accepted state (no bounce) */
    uint8_t  count[KEYS_N] = { 0u };   /* ESP: lecturas distintas seguidas | ENG: consecutive different readings */
    uint16_t held[KEYS_N]  = { 0u };   /* ESP: tiempo apretada, en periodos | ENG: time pressed, in periods */
    TickType_t t = xTaskGetTickCount();
    (void)argument;

    for (;;)
    {
        vTaskDelayUntil(&t, pdMS_TO_TICKS(KEYS_PERIOD_MS));
        uint8_t raw = ECG_Keys_ReadRaw();

        for (uint8_t k = 0u; k < KEYS_N; k++)
        {
            uint8_t bit = (uint8_t)(1u << k);
            uint8_t ev  = 0u;

            /* ESP: Antirrebote: el cambio se acepta tras KEYS_DEBOUNCE lecturas.
             * ENG: Debounce: the change is accepted after KEYS_DEBOUNCE readings. */
            if ((raw & bit) != (stable & bit))
            {
                if (++count[k] >= KEYS_DEBOUNCE)
                {
                    count[k] = 0u;
                    stable ^= bit;
                    held[k] = 0u;
                    if ((stable & bit) != 0u) { ev = (uint8_t)(KEY_EV_PRESS | (k + 1u)); }
                }
            }
            else
            {
                count[k] = 0u;
                /* ESP: Repeticion mientras se mantiene apretada.
                 * ENG: Repeat while it is held down. */
                if ((stable & bit) != 0u)
                {
                    held[k]++;
                    if ((held[k] >= KEYS_REPEAT_DELAY) &&
                        (((held[k] - KEYS_REPEAT_DELAY) % KEYS_REPEAT_EVERY) == 0u))
                    {
                        ev = (uint8_t)(KEY_EV_REPEAT | (k + 1u));
                    }
                }
            }
            if (ev != 0u) { (void)xQueueSend(s_queue, &ev, 0u); }   /* ESP: cola llena: se pierde | ENG: queue full: it is lost */
        }
        keys_state = stable;
    }
}

/* ---------------------------------------------------------------------------
 * ESP: Funciones publicas
 * ENG: Public functions
 * ------------------------------------------------------------------------- */
void ECG_Keys_Start(void)
{
    GPIO_InitTypeDef g = { 0 };
    g.Mode  = GPIO_MODE_INPUT;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    for (uint8_t k = 0u; k < KEYS_N; k++)
    {
        g.Pin = s_pin[k];
        HAL_GPIO_Init(s_port[k], &g);
    }

    s_queue = xQueueCreate(KEYS_QUEUE_LEN, sizeof(uint8_t));
    configASSERT(s_queue != NULL);
    configASSERT(xTaskCreate(ECG_Keys_Task, "KEYS", ECG_KEYS_TASK_STACK, NULL,
                             ECG_KEYS_TASK_PRIO, NULL) == pdPASS);
}

uint8_t ECG_Keys_Get(uint8_t *ev)
{
    return (s_queue != NULL) && (xQueueReceive(s_queue, ev, 0u) == pdTRUE) ? 1u : 0u;
}
