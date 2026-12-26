/**
 ******************************************************************************
 * @file    ecg_menu.h
 * @brief   ESP: Menu de usuario: maquina de estados manejada con el teclado 1x4
 *          (etapa PROCESAR de la interfaz).
 *
 * @details Las teclas cambian de funcion segun la pantalla ("teclas de
 *          funcion variable"); la barra inferior de la pantalla muestra que
 *          hace cada una en cada momento.
 *
 *          MONITOR (como pide el anteproyecto):
 *          | 1: APAGAR/ENCENDER | 2: PAUSA | 3: PLAY | 4: MENU |
 *          - APAGAR pone el AD8232 en reposo (SDN) y cierra el archivo de la
 *            SD (la tarjeta se puede retirar). ENCENDER abre un archivo nuevo.
 *          - PAUSA congela el trazo (la medicion y el registro siguen).
 *
 *          MENU y submenus:   | 1: ATRAS | 2: SUBIR | 3: BAJAR | 4: OK |
 *          @verbatim
 *          MENU -> GANANCIA      AUTO / X0.5 / X1 / X2 / X4
 *               -> FILTRO        FIR FASE LINEAL / NOTCH + IIR (cambio en vivo)
 *               -> GRABACION SD  grabar si/no, marcar evento, archivo y tiempo
 *               -> ALARMAS FC    activar, FC minima y maxima
 *               -> DIAGNOSTICO   CPU, calidad de senal, SD, memoria
 *               -> VOLVER
 *          @endverbatim
 *
 *          El modulo no dibuja: arma una "vista" (titulo, renglones y
 *          etiquetas de las teclas) que ecg_display.c muestra. Lo llama
 *          la tarea de pantalla, que es la duena del display.
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: User menu: state machine driven by the 1x4 keypad (PROCESS stage of the interface).
 * The keys change function with the screen ("soft keys"); the bottom bar shows what each one does
 * at every moment.
 * MONITOR: 1 OFF/ON, 2 PAUSE, 3 PLAY, 4 MENU. OFF puts the AD8232 to sleep (SDN) and closes the SD
 * file, so the card can be removed. ON opens a new file. PAUSE freezes the trace (measurement and
 * recording go on).
 * MENU and submenus: 1 BACK, 2 UP, 3 DOWN, 4 OK. Options: GANANCIA (gain: AUTO / X0.5 / X1 / X2 /
 * X4), FILTRO (filter: linear-phase FIR / notch + IIR, changed live), GRABACION SD (recording
 * on/off, mark event, file and time), ALARMAS FC (heart rate alarms: enable, minimum and maximum),
 * DIAGNOSTICO (CPU, signal quality, SD, memory) and VOLVER (back).
 * The module does not draw: it builds a "view" (title, rows and key labels) that ecg_display.c
 * shows. It is called by the display task, which owns the screen.
 ******************************************************************************
 */
#ifndef ECG_MENU_H
#define ECG_MENU_H

#include <stdint.h>

#define MENU_COLS        20u    /**< ESP: Caracteres por renglon (tamano 2). | ENG: Characters per row (size 2). */
#define MENU_LINES        7u    /**< ESP: Renglones bajo el titulo. | ENG: Rows below the title. */

/** ESP: Que ocupa la zona del grafico. | ENG: What fills the graph area. */
typedef enum
{
    MENU_SCR_MONITOR = 0,       /**< ESP: Trazo de ECG (medicion o pausa). | ENG: ECG trace (measuring or paused). */
    MENU_SCR_LIST               /**< ESP: Titulo + renglones (menu, detenido, info). | ENG: Title + rows (menu, stopped, info). */
} menu_scr_t;

/** ESP: Lo que la pantalla tiene que mostrar. | ENG: What the display has to show. */
typedef struct
{
    menu_scr_t  scr;
    char        title[MENU_COLS + 1u];
    char        line[MENU_LINES][MENU_COLS + 1u];
    uint8_t     n_lines;
    int8_t      sel;              /**< ESP: Renglon seleccionado, -1 = ninguno. | ENG: Selected row, -1 = none. */
    const char *keys[4];          /**< ESP: Etiquetas de las teclas 1 a 4. | ENG: Labels of keys 1 to 4. */
    uint8_t     keys_hl;          /**< ESP: Bit k = 1: tecla k+1 resaltada. | ENG: Bit k = 1: key k+1 highlighted. */
    uint32_t    version;          /**< ESP: Cambia cada vez que hay que redibujar. | ENG: Changes every time a redraw is needed. */
} menu_view_t;

/**
 * @brief  ESP: Procesa un evento del teclado (ver ecg_keys.h).
 * @param  ev  Tipo | tecla.
 * ENG: Processes one keypad event (see ecg_keys.h).
 * ev: type | key.
 */
void ECG_Menu_HandleKey(uint8_t ev);

/** @brief ESP: Llamar 1 vez por segundo: refresca las pantallas con datos en vivo.
 * ENG: Call it once per second: refreshes the screens with live data. */
void ECG_Menu_Tick1s(void);

/** @brief ESP: Vista actual para la pantalla. | ENG: Current view for the display. */
const menu_view_t *ECG_Menu_View(void);

/* ---- Configuracion elegida por el usuario (la leen las otras tareas)
        Configuration chosen by the user (read by the other tasks) ---- */
uint8_t  ECG_Menu_Measuring(void);   /**< ESP: 1 = midiendo, 0 = apagado. | ENG: 1 = measuring, 0 = off. */
uint8_t  ECG_Menu_Paused(void);      /**< ESP: 1 = trazo congelado. | ENG: 1 = trace frozen. */
uint8_t  ECG_Menu_GainFixed(void);   /**< ESP: Indice de ganancia fija; 0xFF = auto. | ENG: Fixed gain index; 0xFF = auto. */
uint8_t  ECG_Menu_FilterIir(void);   /**< ESP: 1 = notch + IIR, 0 = FIR. | ENG: 1 = notch + IIR, 0 = FIR. */
uint8_t  ECG_Menu_Recording(void);   /**< ESP: 1 = grabar en la SD. | ENG: 1 = record to the SD. */
uint32_t ECG_Menu_MarkCount(void);   /**< ESP: Eventos marcados (contador creciente). | ENG: Marked events (increasing counter). */

/**
 * @brief  ESP: Estado de la alarma de FC con la ultima medicion valida.
 * @return 0 = sin alarma, 1 = FC baja, 2 = FC alta.
 * ENG: State of the heart rate alarm with the last valid measurement.
 * Returns 0 = no alarm, 1 = low heart rate, 2 = high heart rate.
 */
uint8_t  ECG_Menu_Alarm(void);

#endif /* ECG_MENU_H */
