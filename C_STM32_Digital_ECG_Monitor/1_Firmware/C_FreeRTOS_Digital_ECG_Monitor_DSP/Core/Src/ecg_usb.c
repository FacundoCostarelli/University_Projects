/**
 ******************************************************************************
 * @file    ecg_usb.c
 * @brief   ESP: Tarea de transmision a la PC por USB CDC (ver ecg_usb.h).
 *
 * @details Doble buffer: CDC_Transmit_FS() no copia los datos, los envia
 *          desde el buffer recibido mientras la PC los va leyendo de a
 *          paquetes de 64 bytes. Por eso se arma el mensaje siguiente en el
 *          OTRO buffer, y solo se alterna cuando un envio fue aceptado.
 *
 *          No usa sprintf (no es reentrante en newlib y ya lo usa la tarea
 *          de registro): los numeros se convierten a texto a mano.
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: Transmission task to the PC by USB CDC (see ecg_usb.h).
 * Double buffer: CDC_Transmit_FS() does not copy the data, it sends them from the given buffer
 * while the PC reads them in 64-byte packets. So the next message is built in the OTHER buffer, and
 * they only swap when a transmission is accepted.
 * It does not use sprintf (not reentrant in newlib and already used by the logging task): the
 * numbers are converted to text by hand.
 ******************************************************************************
 */
#include "ecg_usb.h"
#include "ecg_qrs.h"
#include "ecg_dsp.h"
#include "ecg_menu.h"
#include "ecg_logger.h"
#include "usbd_cdc_if.h"
#include "FreeRTOS.h"
#include "stream_buffer.h"
#include "task.h"

/* ---------------------------------------------------------------------------
 * ESP: Configuracion
 * ENG: Configuration
 * ------------------------------------------------------------------------- */
#define USB_QUEUE_MSGS      8u     /**< ESP: Capacidad de la cola en bloques (800 ms). | ENG: Queue capacity in blocks (800 ms). */
#define USB_BUF_LEN       400u     /**< ESP: Peor caso de un mensaje: ~330 caracteres. | ENG: Worst case of a message: ~330 characters. */
#define USB_TX_TIMEOUT_MS  20u     /**< ESP: Espera maxima a que la PC lea el anterior. | ENG: Maximum wait for the PC to read the previous one. */
#define USB_ID_EVERY       20u     /**< ESP: Linea I cada 20 bloques = 2 s. | ENG: Line I every 20 blocks = 2 s. */
#define USB_WAIT_MS       500u     /**< ESP: Espera maxima de un bloque. | ENG: Maximum wait for a block. */

/* ---------------------------------------------------------------------------
 * Variables
 * ------------------------------------------------------------------------- */
volatile uint32_t usb_tx_blocks  = 0u;
volatile uint32_t usb_drop_count = 0u;

extern USBD_HandleTypeDef hUsbDeviceFS;        /* ESP: definido en usb_device.c (CubeMX) | ENG: defined in usb_device.c (CubeMX) */
static StreamBufferHandle_t s_stream = NULL;    /**< DSP -> USB. */

/* ---------------------------------------------------------------------------
 * ESP: Texto sin printf
 * ENG: Text without printf
 * ------------------------------------------------------------------------- */

/** @brief ESP: Agrega un entero con signo en decimal; devuelve el nuevo final.
 * ENG: Appends a signed integer in decimal; returns the new end. */
static char *put_int(char *w, int32_t v)
{
    char    t[11];
    uint8_t n = 0u;
    uint32_t u;
    if (v < 0) { *w++ = '-'; u = (uint32_t)(-v); } else { u = (uint32_t)v; }
    do { t[n++] = (char)('0' + (u % 10u)); u /= 10u; } while ((u != 0u) && (n < sizeof(t)));
    while (n != 0u) { *w++ = t[--n]; }
    return w;
}

/** @brief ESP: Agrega ",<v>". | ENG: Appends ",<v>". */
static char *put_field(char *w, int32_t v)
{
    *w++ = ',';
    return put_int(w, v);
}

/** @brief ESP: Agrega una cadena constante. | ENG: Appends a constant string. */
static char *put_str(char *w, const char *s)
{
    while (*s != '\0') { *w++ = *s++; }
    return w;
}

/** @brief ESP: Cierra la linea con CR LF. | ENG: Ends the line with CR LF. */
static char *put_eol(char *w)
{
    *w++ = '\r';
    *w++ = '\n';
    return w;
}

/**
 * @brief  ESP: Arma el mensaje de un bloque: [I], E, [B] y P.
 * @param  w        Destino (USB_BUF_LEN bytes).
 * @param  m        Bloque de muestras.
 * @param  with_id  1 = agregar la linea de identificacion.
 * @param  beat     1 = hay un latido valido nuevo en r_abs.
 * @param  r_abs    Indice absoluto de la onda R.
 * @return Cantidad de bytes escritos.
 * ENG: Builds the message of one block: [I], E, [B] and P.
 * w: destination (USB_BUF_LEN bytes). m: block of samples. with_id: 1 = add the identification
 * line. beat: 1 = there is a new valid beat in r_abs. r_abs: absolute index of the R wave.
 * Returns the number of bytes written.
 */
static uint16_t ECG_USB_Format(char *w, const ecg_msg_t *m, uint8_t with_id,
                               uint8_t beat, uint32_t r_abs)
{
    char *p = w;

    if (with_id != 0u)
    {
        p = put_str(p, "I,ECG_TD2");
        p = put_field(p, (int32_t)ECG_USB_PROTO_VERSION);
        p = put_field(p, (int32_t)ECG_FS_HZ);
        p = put_field(p, (int32_t)ECG_COUNTS_PER_MV);
        p = put_eol(p);
    }

    /* ESP: E: muestras | ENG: E: samples */
    *p++ = 'E';
    p = put_field(p, (int32_t)m->base);
    for (uint16_t i = 0u; i < ECG_BLOCK_LEN; i++) { p = put_field(p, m->s[i]); }
    p = put_eol(p);

    /* ESP: B: latido | ENG: B: beat */
    if (beat != 0u)
    {
        *p++ = 'B';
        p = put_field(p, (int32_t)r_abs);
        p = put_eol(p);
    }

    /* ESP: P: parametros (los mismos que muestra la pantalla)
     * ENG: P: parameters (the same ones shown on the screen) */
    *p++ = 'P';
    p = put_field(p, ecg_bpm);
    p = put_field(p, ecg_rr_ms);
    p = put_field(p, ecg_qrs_ms);
    p = put_field(p, (int32_t)((ecg_r_mv * 100.0f) + 0.5f));
    p = put_field(p, ecg_rr_var_pct);
    p = put_field(p, ecg_regular);
    p = put_field(p, ecg_sqi_ok);
    p = put_field(p, ecg_sqi_cc);
    p = put_field(p, ecg_lead_status);
    p = put_field(p, ECG_Menu_Measuring());
    p = put_field(p, ECG_Menu_Paused());
    p = put_field(p, sd_logging_ok);
    p = put_field(p, ECG_Menu_Alarm());
    p = put_field(p, ECG_Menu_FilterIir());
    p = put_eol(p);

    return (uint16_t)(p - w);
}

/**
 * @brief  ESP: Cuerpo de la tarea USB (no retorna).
 * @param  argument  No usado.
 * ENG: Body of the USB task (it does not return).
 * argument: not used.
 */
static void ECG_USB_Task(void *argument)
{
    static char      buf[2][USB_BUF_LEN];
    static ecg_msg_t msg;
    uint8_t  cur = 0u;                 /* ESP: buffer libre para armar el proximo mensaje | ENG: free buffer to build the next message */
    uint32_t nblk = 0u;
    uint32_t seen_seq = ecg_beat_seq;
    (void)argument;

    for (;;)
    {
        if (xStreamBufferReceive(s_stream, &msg, sizeof(msg), pdMS_TO_TICKS(USB_WAIT_MS)) != sizeof(msg))
        {
            continue;
        }

        /* ESP: Latido valido nuevo (mismo mecanismo que la pantalla).
         * ENG: New valid beat (same mechanism as the display). */
        uint8_t  beat = 0u;
        uint32_t r_abs = 0u;
        uint32_t seq = ecg_beat_seq;
        if (seq != seen_seq)
        {
            seen_seq = seq;
            __DMB();                      /* ESP: leer la posicion despues del contador | ENG: read the position after the counter */
            r_abs = ecg_beat_r_abs;
            beat  = 1u;
        }

        if (ECG_USB_Connected() == 0u) { nblk = 0u; continue; }   /* ESP: sin PC: nada que hacer | ENG: no PC: nothing to do */

        uint16_t len = ECG_USB_Format(buf[cur], &msg, (uint8_t)((nblk % USB_ID_EVERY) == 0u),
                                      beat, r_abs);
        nblk++;

        /* ESP: Envio: si el anterior todavia se esta transmitiendo, se reintenta
           cada 1 ms hasta USB_TX_TIMEOUT_MS.
           ENG: Send: if the previous one is still being transmitted, retry every 1 ms up to
           USB_TX_TIMEOUT_MS. */
        TickType_t t0 = xTaskGetTickCount();
        uint8_t    r  = USBD_BUSY;
        while ((ECG_USB_Connected() != 0u) &&
               ((xTaskGetTickCount() - t0) < pdMS_TO_TICKS(USB_TX_TIMEOUT_MS)))
        {
            r = CDC_Transmit_FS((uint8_t *)buf[cur], len);
            if (r == USBD_OK) { break; }
            vTaskDelay(pdMS_TO_TICKS(1));
        }

        if (r == USBD_OK)
        {
            cur ^= 1u;                    /* ESP: el enviado queda "en vuelo"; se usa el otro | ENG: the one sent is "in flight"; the other is used */
            usb_tx_blocks++;
        }
        else
        {
            usb_drop_count++;             /* ESP: PC sin leer: se descarta este bloque | ENG: PC not reading: this block is dropped */
        }
    }
}

/* ---------------------------------------------------------------------------
 * ESP: Funciones publicas
 * ENG: Public functions
 * ------------------------------------------------------------------------- */
void ECG_USB_CreateQueue(void)
{
    s_stream = xStreamBufferCreate(sizeof(ecg_msg_t) * USB_QUEUE_MSGS, sizeof(ecg_msg_t));
    configASSERT(s_stream != NULL);
}

void ECG_USB_Start(void)
{
    configASSERT(xTaskCreate(ECG_USB_Task, "USB", ECG_USB_TASK_STACK, NULL,
                             ECG_USB_TASK_PRIO, NULL) == pdPASS);
}

void ECG_USB_Push(const ecg_msg_t *msg)
{
    if ((s_stream != NULL) &&
        (xStreamBufferSpacesAvailable(s_stream) >= sizeof(ecg_msg_t)))
    {
        (void)xStreamBufferSend(s_stream, msg, sizeof(ecg_msg_t), 0u);
    }
}

uint8_t ECG_USB_Connected(void)
{
    /* ESP: CONFIGURED = la PC termino de enumerar el dispositivo. pClassData se
       crea en ese momento: sin el, CDC_Transmit_FS() no se puede llamar.
       ENG: CONFIGURED = the PC finished enumerating the device. pClassData is created at that
       moment: without it, CDC_Transmit_FS() cannot be called. */
    return ((hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED) &&
            (hUsbDeviceFS.pClassData != NULL)) ? 1u : 0u;
}
