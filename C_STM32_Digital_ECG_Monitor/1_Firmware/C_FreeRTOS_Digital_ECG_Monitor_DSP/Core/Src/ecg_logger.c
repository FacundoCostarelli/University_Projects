/**
 ******************************************************************************
 * @file    ecg_logger.c
 * @brief   ESP: Tarea de registro del ECG en microSD (CSV sobre FatFs).
 *
 * @details Maquina de estados de la tarea:
 *          @verbatim
 *          CERRADO --(medicion encendida y "GRABAR = SI")--> abre ECG_nnnn.CSV --> GRABANDO
 *          GRABANDO --(APAGAR o "GRABAR = NO")--> f_close --> CERRADO
 *          @endverbatim
 *          Cada vez que se enciende la medicion se crea un archivo nuevo. Al
 *          apagarla el archivo se cierra y la tarjeta se puede retirar.
 * @author  Grupo TD II - UTN FRBA
 * ENG: ECG recording task on microSD (CSV over FatFs).
 * State machine: CLOSED --(measurement on and "GRABAR = SI", record = yes)--> opens ECG_nnnn.CSV
 * --> RECORDING; RECORDING --(OFF or "GRABAR = NO")--> f_close --> CLOSED.
 * Each time the measurement is turned on a new file is created. When it is turned off the file is
 * closed and the card can be removed.
 ******************************************************************************
 */
#include "ecg_logger.h"
#include "ecg_qrs.h"
#include "ecg_menu.h"
#include "fatfs.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "stream_buffer.h"
#include "task.h"
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * ESP: Configuracion
 * ENG: Configuration
 * ------------------------------------------------------------------------- */
#define LOG_LINE_MAX      52u    /**< ESP: Peor caso de una fila del CSV [caracteres]. | ENG: Worst case of a CSV row [characters]. */
#define LOG_SYNC_BLOCKS   10u    /**< ESP: f_sync cada 10 bloques = ~1 s. | ENG: f_sync every 10 blocks = ~1 s. */
#define LOG_QUEUE_BLOCKS   4u    /**< ESP: Capacidad de la cola en bloques (400 ms). | ENG: Queue capacity in blocks (400 ms). */
#define LOG_RETRY_MS    2000u    /**< ESP: Reintento de montaje si no hay tarjeta. | ENG: Mount retry if there is no card. */
#define LOG_WAIT_MS      200u    /**< ESP: Espera maxima de un bloque antes de revisar
                                      el estado pedido por el menu.
                                      ENG: Maximum wait for a block before checking the state
                                      requested by the menu. */
#define LOG_MAX_FILES   9999u    /**< ECG_0001.CSV ... ECG_9999.CSV.              */
#define LOG_ERR_RESET      5u    /**< ESP: Escrituras fallidas seguidas para remontar. | ENG: Consecutive failed writes before remounting. */

/* ---------------------------------------------------------------------------
 * Variables
 * ------------------------------------------------------------------------- */
volatile uint8_t  sd_logging_ok   = 0u;
volatile int      sd_fresult      = 0;
volatile uint32_t sd_write_errors = 0u;
volatile uint16_t sd_file_num     = 0u;
volatile uint32_t sd_rec_samples  = 0u;
volatile uint16_t sd_events       = 0u;

static StreamBufferHandle_t s_stream = NULL;   /**< ESP: DSP -> registro. | ENG: DSP -> logger. */
static FIL                  s_file;            /**< ESP: Archivo abierto. | ENG: Open file. */

/* ---------------------------------------------------------------------------
 * ESP: Funciones privadas
 * ENG: Private functions
 * ------------------------------------------------------------------------- */

/**
 * @brief  ESP: Crea el proximo archivo libre ECG_nnnn.CSV y escribe el encabezado.
 * @return FR_OK si quedo abierto.
 * @details FA_CREATE_NEW falla con FR_EXIST si el nombre ya esta usado: asi
 *          nunca se pisa un registro anterior. La busqueda arranca en el
 *          numero siguiente al ultimo usado.
 * ENG: Creates the next free file ECG_nnnn.CSV and writes the header.
 * Returns FR_OK if it was opened.
 * FA_CREATE_NEW fails with FR_EXIST if the name is already used, so a previous recording is never
 * overwritten. The search starts at the number after the last one used.
 */
static FRESULT ECG_Logger_OpenNext(void)
{
    static const char header[] = "muestra,ecg,bpm,rr_ms,qrs_ms,r_mv,sqi,evento\r\n";
    static char fname[13];   /* ESP: "ECG_0001.CSV" + '\0' (formato 8.3, sin LFN) | ENG: "ECG_0001.CSV" + '\0' (8.3 format, no LFN) */
    FRESULT r = FR_EXIST;
    UINT bw;

    for (uint16_t k = (uint16_t)(sd_file_num + 1u); k <= LOG_MAX_FILES; k++)
    {
        (void)sprintf(fname, "ECG_%04u.CSV", (unsigned)k);
        r = f_open(&s_file, fname, FA_CREATE_NEW | FA_WRITE);
        if (r != FR_EXIST) { if (r == FR_OK) { sd_file_num = k; } break; }
    }
    if (r == FR_OK)
    {
        r = f_write(&s_file, header, sizeof(header) - 1u, &bw);
        (void)f_sync(&s_file);
    }
    return r;
}

/**
 * @brief  ESP: Cuerpo de la tarea de registro (no retorna).
 * @param  argument  No usado.
 * ENG: Body of the logging task (it does not return).
 * argument: not used.
 */
static void ECG_Logger_Task(void *argument)
{
    static char line[ECG_BLOCK_LEN * LOG_LINE_MAX];
    int16_t  block[ECG_BLOCK_LEN];
    UINT     bw;
    uint8_t  mounted = 0u, open = 0u, sync_div = 0u, err_run = 0u;
    uint32_t idx = 0u, marks_seen = 0u;
    (void)argument;

    for (;;)
    {
        uint8_t want = (uint8_t)((ECG_Menu_Recording() != 0u) && (ECG_Menu_Measuring() != 0u));

        /* ---- abrir un archivo nuevo / open a new file ---- */
        if ((want != 0u) && (open == 0u))
        {
            if (mounted == 0u)
            {
                sd_fresult = f_mount(&USERFatFS, USERPath, 1);
                mounted = (sd_fresult == FR_OK) ? 1u : 0u;
            }
            if (mounted != 0u)
            {
                sd_fresult = ECG_Logger_OpenNext();
            }
            if ((mounted == 0u) || (sd_fresult != FR_OK))
            {
                /* ESP: Sin tarjeta o error: se desmonta y se reintenta en 2 s.
                 * ENG: No card or error: it is unmounted and retried in 2 s. */
                (void)f_mount(NULL, USERPath, 0);
                mounted = 0u;
                osDelay(LOG_RETRY_MS);
                continue;
            }
            open = 1u; idx = 0u; sync_div = 0u;
            sd_rec_samples = 0u; sd_events = 0u;
            marks_seen = ECG_Menu_MarkCount();
            (void)xStreamBufferReset(s_stream);    /* ESP: el archivo arranca limpio | ENG: the file starts clean */
            sd_logging_ok = 1u;
        }
        /* ---- cerrar el archivo (APAGAR o GRABAR = NO)
                close the file (APAGAR or GRABAR = NO) ---- */
        else if ((want == 0u) && (open != 0u))
        {
            sd_fresult = f_close(&s_file);
            open = 0u;
            sd_logging_ok = 0u;
        }

        size_t n = xStreamBufferReceive(s_stream, block, sizeof(block), pdMS_TO_TICKS(LOG_WAIT_MS));
        if ((n != sizeof(block)) || (open == 0u)) { continue; }

        /* ESP: Evento marcado desde el menu: se anota en la primera fila del bloque.
         * ENG: Event marked from the menu: it is written in the first row of the block. */
        uint32_t marks = ECG_Menu_MarkCount();
        uint8_t  evento = (marks != marks_seen) ? 1u : 0u;
        if (evento != 0u) { marks_seen = marks; sd_events++; }

        /* ESP: 25 filas de texto en RAM y una sola escritura por bloque.
         * ENG: 25 rows of text in RAM and a single write per block. */
        char *w = line;
        for (uint16_t i = 0u; i < ECG_BLOCK_LEN; i++)
        {
            w += sprintf(w, "%lu,%d,%u,%u,%u,%.2f,%u,%u\r\n",
                         (unsigned long)(idx++), block[i],
                         ecg_bpm, ecg_rr_ms, ecg_qrs_ms, ecg_r_mv, ecg_sqi_ok,
                         (i == 0u) ? evento : 0u);
        }
        sd_rec_samples = idx;

        UINT len = (UINT)(w - line);
        if ((f_write(&s_file, line, len, &bw) != FR_OK) || (bw != len))
        {
            sd_write_errors++;
            /* ESP: Varias fallas seguidas = tarjeta retirada o danada: se cierra todo
               y se vuelve a montar (al reinsertarla se abre un archivo nuevo).
               ENG: Several failures in a row = card removed or damaged: everything is closed and
               mounted again (when it is reinserted a new file is opened). */
            if (++err_run >= LOG_ERR_RESET)
            {
                (void)f_close(&s_file);
                (void)f_mount(NULL, USERPath, 0);
                open = 0u; mounted = 0u; err_run = 0u;
                sd_logging_ok = 0u;
                continue;
            }
        }
        else
        {
            err_run = 0u;
        }

        /* ESP: f_sync ~1 vez por segundo: si se corta la alimentacion se pierde
           como maximo el ultimo segundo, sin reescribir la FAT cada 100 ms.
           ENG: f_sync ~once per second: if the power fails, at most the last second is lost,
           without rewriting the FAT every 100 ms. */
        if (++sync_div >= LOG_SYNC_BLOCKS)
        {
            (void)f_sync(&s_file);
            sync_div = 0u;
        }
    }
}

/* ---------------------------------------------------------------------------
 * ESP: Funciones publicas
 * ENG: Public functions
 * ------------------------------------------------------------------------- */
void ECG_Logger_CreateQueue(void)
{
    s_stream = xStreamBufferCreate(ECG_BLOCK_LEN * sizeof(int16_t) * LOG_QUEUE_BLOCKS,
                                   ECG_BLOCK_LEN * sizeof(int16_t));
    configASSERT(s_stream != NULL);
}

void ECG_Logger_Start(void)
{
    configASSERT(xTaskCreate(ECG_Logger_Task, "LOG", ECG_LOG_TASK_STACK, NULL,
                             ECG_LOG_TASK_PRIO, NULL) == pdPASS);
}

void ECG_Logger_Push(const int16_t *block)
{
    const size_t bytes = ECG_BLOCK_LEN * sizeof(int16_t);
    if ((s_stream != NULL) && (xStreamBufferSpacesAvailable(s_stream) >= bytes))
    {
        (void)xStreamBufferSend(s_stream, block, bytes, 0u);
    }
}
