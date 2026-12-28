/**
 ******************************************************************************
 * @file    ecg_menu.c
 * @brief   ESP: Maquina de estados del menu de usuario (ver ecg_menu.h).
 *
 * @details Estados y transiciones:
 *          @verbatim
 *                 1:APAGAR                      4:MENU
 *          MONITOR ---------> DETENIDO   MONITOR / DETENIDO ---> MENU
 *             ^   <--------- 1:ENCENDER                           |
 *             |                                    4:OK sobre un item
 *             +---- 1:ATRAS (desde MENU) <---- MENU <------> SUBMENU
 *                                                    1:ATRAS
 *          @endverbatim
 *          No usa printf: los numeros se convierten a texto a mano, porque
 *          printf de newlib no es reentrante y ya lo usa la tarea de registro.
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: State machine of the user menu (see ecg_menu.h).
 * States: MONITOR <-> DETENIDO (stopped) with key 1 (OFF / ON); from both, key 4 opens MENU; key 4
 * (OK) on an item opens its SUBMENU; key 1 (BACK) returns one level.
 * It does not use printf: the numbers are converted to text by hand, because newlib printf is not
 * reentrant and the logging task already uses it.
 ******************************************************************************
 */
#include "ecg_menu.h"
#include "ecg_keys.h"
#include "ecg_qrs.h"
#include "ecg_dsp.h"
#include "ecg_display.h"
#include "ecg_logger.h"
#include "ad8232.h"
#include "ecg_usb.h"
#include "ecg_clock.h"
#include "FreeRTOS.h"
#include <string.h>

/* ---------------------------------------------------------------------------
 * ESP: Configuracion
 * ENG: Configuration
 * ------------------------------------------------------------------------- */
#define KV_W             18u    /**< ESP: Ancho de un renglon "etiqueta  valor". | ENG: Width of a "label  value" row. */
#define FC_MIN_LO        30u    /**< ESP: Limites de los umbrales de alarma [lpm]. | ENG: Limits of the alarm thresholds [bpm]. */
#define FC_MAX_HI       220u
#define FC_STEP           5u
#define FC_GAP           10u    /**< ESP: Separacion minima entre minimo y maximo. | ENG: Minimum gap between minimum and maximum. */

typedef enum { S_MON = 0, S_STOP, S_MENU, S_GAIN, S_FILTER, S_REC, S_ALARM, S_DIAG } state_t;

static const char *const K_MON[4]  = { "APAGAR", "PAUSA", "PLAY", "MENU" };
static const char *const K_STOP[4] = { "ENCENDER", "", "", "MENU" };
static const char *const K_LIST[4] = { "ATRAS", "SUBIR", "BAJAR", "OK" };
static const char *const K_EDIT[4] = { "ATRAS", "+5", "-5", "OK" };

static const char *const MENU_ITEMS[] = { "GANANCIA", "FILTRO", "GRABACION SD",
                                          "ALARMAS FC", "DIAGNOSTICO", "VOLVER" };
static const char *const GAIN_TXT[]   = { "AUTO", "X0.5", "X1", "X2", "X4" };
static const uint8_t     GAIN_IDX[]   = { 0xFFu, 0u, 1u, 3u, 5u };  /* ESP: indices de la tabla de ecg_display.c | ENG: indexes of the table in ecg_display.c */
#define N_MENU   ((uint8_t)(sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0])))
#define N_GAIN   ((uint8_t)(sizeof(GAIN_TXT) / sizeof(GAIN_TXT[0])))

/* ---------------------------------------------------------------------------
 * ESP: Estado
 * ENG: State
 * ------------------------------------------------------------------------- */
static state_t s_st = S_MON;
static int8_t  s_sel = 0;           /* ESP: renglon elegido en el submenu actual | ENG: row selected in the current submenu */
static int8_t  s_menu_sel = 0;      /* ESP: renglon elegido en el menu principal | ENG: row selected in the main menu */
static uint8_t s_edit = 0u;         /* ESP: alarma: 0 = nada, 1 = FC min, 2 = max | ENG: alarm: 0 = none, 1 = minimum, 2 = maximum */
static menu_view_t s_v;

/* ESP: Configuracion: la leen otras tareas (8 o 32 bits: lectura atomica).
 * ENG: Settings: read by other tasks (8 or 32 bits: atomic read). */
static volatile uint8_t  s_meas = 1u, s_pause = 0u, s_gain = 0xFFu, s_iir = 0u, s_rec = 1u;
static volatile uint8_t  s_alarm_on = 0u, s_fc_min = 50u, s_fc_max = 120u;
static volatile uint32_t s_marks = 0u;

/* ---------------------------------------------------------------------------
 * ESP: Texto sin printf
 * ENG: Text without printf
 * ------------------------------------------------------------------------- */

/** @brief ESP: Escribe v en decimal en p; devuelve el puntero al '\0' final.
 * ENG: Writes v in decimal at p; returns the pointer to the final '\0'. */
static char *u2s(char *p, uint32_t v)
{
    char t[10];
    uint8_t n = 0u;
    do { t[n++] = (char)('0' + (v % 10u)); v /= 10u; } while ((v != 0u) && (n < sizeof(t)));
    while (n != 0u) { *p++ = t[--n]; }
    *p = '\0';
    return p;
}

/** @brief ESP: Renglon "ETIQUETA      valor" de KV_W caracteres.
 * ENG: Row "LABEL         value" of KV_W characters. */
static void kv(char *dst, const char *k, const char *val)
{
    size_t lk = strlen(k), lv = strlen(val);
    memset(dst, ' ', KV_W);
    dst[KV_W] = '\0';
    memcpy(dst, k, (lk > KV_W) ? KV_W : lk);
    if (lv <= KV_W) { memcpy(&dst[KV_W - lv], val, lv); }
}

/** @brief ESP: Igual que kv() con un numero y una unidad opcional.
 * ENG: Same as kv() with a number and an optional unit. */
static void kvn(char *dst, const char *k, uint32_t v, const char *unit)
{
    char b[16];
    char *p = u2s(b, v);
    if (unit != NULL) { strcpy(p, unit); }
    kv(dst, k, b);
}

/** @brief ESP: Nombre del archivo actual: "ECG 0004" (la fuente no tiene '_').
 * ENG: Name of the current file: "ECG 0004" (the font has no '_'). */
static void file_name(char *b)
{
    uint32_t n = sd_file_num;
    strcpy(b, "ECG ");
    b[4] = (char)('0' + ((n / 1000u) % 10u)); b[5] = (char)('0' + ((n / 100u) % 10u));
    b[6] = (char)('0' + ((n / 10u) % 10u));   b[7] = (char)('0' + (n % 10u));
    b[8] = '\0';
}

/* ---------------------------------------------------------------------------
 * ESP: Armado de la vista
 * ENG: Building the view
 * ------------------------------------------------------------------------- */
static void set_list(const char *title, const char *const *keys, int8_t sel)
{
    s_v.scr = MENU_SCR_LIST;
    strncpy(s_v.title, title, MENU_COLS); s_v.title[MENU_COLS] = '\0';
    for (uint8_t i = 0u; i < 4u; i++) { s_v.keys[i] = keys[i]; }
    s_v.keys_hl = 0u;
    s_v.sel = sel;
    s_v.n_lines = 0u;
}

static void add(const char *txt)
{
    if (s_v.n_lines < MENU_LINES)
    {
        strncpy(s_v.line[s_v.n_lines], txt, MENU_COLS);
        s_v.line[s_v.n_lines][MENU_COLS] = '\0';
        s_v.n_lines++;
    }
}

static void build_view(void)
{
    char b[MENU_COLS + 1u], f[12];
    uint32_t secs = sd_rec_samples / ECG_FS_HZ;

    switch (s_st)
    {
    case S_MON:
        s_v.scr = MENU_SCR_MONITOR;
        for (uint8_t i = 0u; i < 4u; i++) { s_v.keys[i] = K_MON[i]; }
        s_v.keys_hl = (s_pause != 0u) ? 0x02u : 0u;        /* ESP: PAUSA resaltada | ENG: PAUSA highlighted */
        s_v.n_lines = 0u; s_v.sel = -1; s_v.title[0] = '\0';
        break;

    case S_STOP:
        set_list("MEDICION DETENIDA", K_STOP, -1);
        add(""); add("PULSE 1 PARA"); add("ENCENDER"); add("");
        add("TARJETA SD:");
        add((sd_logging_ok != 0u) ? "CERRANDO ARCHIVO..." : "SE PUEDE RETIRAR");
        break;

    case S_MENU:
        set_list("MENU", K_LIST, s_sel);
        for (uint8_t i = 0u; i < N_MENU; i++) { add(MENU_ITEMS[i]); }
        break;

    case S_GAIN:
        set_list("GANANCIA", K_LIST, s_sel);
        for (uint8_t i = 0u; i < N_GAIN; i++) { kv(b, GAIN_TXT[i], (GAIN_IDX[i] == s_gain) ? "*" : ""); add(b); }
        break;

    case S_FILTER:
        set_list("FILTRO PASA-BAJOS", K_LIST, s_sel);
        kv(b, "FIR FASE LINEAL", (s_iir == 0u) ? "*" : ""); add(b);
        kv(b, "NOTCH + IIR",     (s_iir != 0u) ? "*" : ""); add(b);
        add(""); add("AL CAMBIAR, EL"); add("DETECTOR VUELVE A"); add("APRENDER (2 S)");
        break;

    case S_REC:
        set_list("GRABACION SD", K_LIST, s_sel);
        kv(b, "GRABAR", (s_rec != 0u) ? "SI" : "NO"); add(b);
        add("MARCAR EVENTO");
        add("");
        if (sd_logging_ok != 0u)      { file_name(f); kv(b, "ARCHIVO", f); }
        else if (s_meas == 0u)        { kv(b, "ARCHIVO", "APAGADO"); }
        else if (s_rec != 0u)         { kv(b, "ARCHIVO", "SIN TARJETA"); }
        else                          { kv(b, "ARCHIVO", "CERRADO"); }
        add(b);
        kvn(b, "TIEMPO", secs, " S"); add(b);
        kvn(b, "EVENTOS", sd_events, NULL); add(b);
        break;

    case S_ALARM:
        set_list("ALARMAS FC", (s_edit != 0u) ? K_EDIT : K_LIST, s_sel);
        kv(b, "ACTIVA", (s_alarm_on != 0u) ? "SI" : "NO"); add(b);
        {
            char v[8], *p = v;
            if (s_edit == 1u) { *p++ = '<'; } p = u2s(p, s_fc_min); if (s_edit == 1u) { *p++ = '>'; *p = '\0'; }
            kv(b, "FC MINIMA", v); add(b);
            p = v;
            if (s_edit == 2u) { *p++ = '<'; } p = u2s(p, s_fc_max); if (s_edit == 2u) { *p++ = '>'; *p = '\0'; }
            kv(b, "FC MAXIMA", v); add(b);
        }
        add(""); add("FUERA DE RANGO:"); add("AVISO EN PANTALLA");
        break;

    case S_DIAG:
    default:
        set_list("DIAGNOSTICO", K_LIST, -1);
        {
            /* ESP: CPU: ciclos del peor bloque / ciclos disponibles en 100 ms, en
               decimas de %. Un bloque son SystemCoreClock / 10 ciclos.
               ENG: CPU: cycles of the worst block / cycles available in 100 ms, in tenths of %. One
               block is SystemCoreClock / 10 cycles. */
            uint32_t pm = dsp_cycles_max / (SystemCoreClock / 10000u);
            char v[12], *p = u2s(v, pm / 10u);
            *p++ = '.'; p = u2s(p, pm % 10u); strcpy(p, " %");
            kv(b, "CPU MAX", v); add(b);
        }
        if (ecg_sqi_ok != 0u) { kvn(b, "CALIDAD (SQI)", ecg_sqi_cc, NULL); } else { kv(b, "CALIDAD (SQI)", "---"); }
        add(b);
        kv(b, "RELOJ", (clk_hse_ok != 0u) ? "HSE ST-LINK" : "HSI INTERNO"); add(b);
        kv(b, "USB PC", (ECG_USB_Connected() != 0u) ? "CONECTADA" : "NO"); add(b);
        if (sd_logging_ok != 0u) { file_name(f); kv(b, "SD", f); } else { kv(b, "SD", "SIN GRABAR"); }
        add(b);
        kvn(b, "HEAP LIBRE", (uint32_t)xPortGetFreeHeapSize() / 1024u, " KB"); add(b);
        kvn(b, "BLOQ. PERDIDOS", dsp_overrun_count + disp_gap_count, NULL); add(b);
        break;
    }
    s_v.version++;
}

/* ---------------------------------------------------------------------------
 * ESP: Acciones
 * ENG: Actions
 * ------------------------------------------------------------------------- */
static void set_measuring(uint8_t on)
{
    s_meas  = on;
    s_pause = 0u;
    AD8232_SetShutdown((uint8_t)((on != 0u) ? 0u : 1u));   /* ESP: apagado: < 1 uA | ENG: off: < 1 uA */
    s_st = (on != 0u) ? S_MON : S_STOP;
}

static void back_to_monitor(void)
{
    s_edit = 0u;
    s_st = (s_meas != 0u) ? S_MON : S_STOP;
}

static uint8_t selectable(void)
{
    switch (s_st)
    {
    case S_MENU:   return N_MENU;
    case S_GAIN:   return N_GAIN;
    case S_FILTER: return 2u;
    case S_REC:    return 2u;
    case S_ALARM:  return 3u;
    default:       return 0u;
    }
}

static void enter(state_t st)
{
    s_st = st;
    s_edit = 0u;
    switch (st)
    {
    case S_GAIN:
        s_sel = 0;
        for (uint8_t i = 0u; i < N_GAIN; i++) { if (GAIN_IDX[i] == s_gain) { s_sel = (int8_t)i; } }
        break;
    case S_FILTER: s_sel = (int8_t)s_iir; break;
    case S_DIAG:   s_sel = -1; break;
    default:       s_sel = 0; break;
    }
}

static void ok_pressed(void)
{
    switch (s_st)
    {
    case S_MENU:
        s_menu_sel = s_sel;
        if (s_sel == 0)      { enter(S_GAIN); }
        else if (s_sel == 1) { enter(S_FILTER); }
        else if (s_sel == 2) { enter(S_REC); }
        else if (s_sel == 3) { enter(S_ALARM); }
        else if (s_sel == 4) { enter(S_DIAG); }
        else                 { back_to_monitor(); }
        break;
    case S_GAIN:   s_gain = GAIN_IDX[s_sel]; break;
    case S_FILTER: s_iir = (uint8_t)s_sel;   break;
    case S_REC:
        if (s_sel == 0)                      { s_rec ^= 1u; }
        else if (sd_logging_ok != 0u)        { s_marks++; }       /* ESP: lo escribe la tarea de registro | ENG: written by the logging task */
        break;
    case S_ALARM:
        if (s_edit != 0u)    { s_edit = 0u; }
        else if (s_sel == 0) { s_alarm_on ^= 1u; }
        else                 { s_edit = (uint8_t)s_sel; }          /* ESP: 1 = minima, 2 = maxima | ENG: 1 = minimum, 2 = maximum */
        break;
    default: break;
    }
}

static void adjust(int8_t dir)
{
    if (s_edit == 1u)
    {
        int32_t v = (int32_t)s_fc_min + (dir * (int32_t)FC_STEP);
        if ((v >= (int32_t)FC_MIN_LO) && (v <= ((int32_t)s_fc_max - (int32_t)FC_GAP))) { s_fc_min = (uint8_t)v; }
    }
    else
    {
        int32_t v = (int32_t)s_fc_max + (dir * (int32_t)FC_STEP);
        if ((v <= (int32_t)FC_MAX_HI) && (v >= ((int32_t)s_fc_min + (int32_t)FC_GAP))) { s_fc_max = (uint8_t)v; }
    }
}

/* ---------------------------------------------------------------------------
 * ESP: Funciones publicas
 * ENG: Public functions
 * ------------------------------------------------------------------------- */
void ECG_Menu_HandleKey(uint8_t ev)
{
    uint8_t k   = KEY_EV_KEY(ev);
    uint8_t rep = (KEY_EV_TYPE(ev) == KEY_EV_REPEAT) ? 1u : 0u;

    if ((rep != 0u) && (k != 2u) && (k != 3u)) { return; }   /* ESP: solo SUBIR/BAJAR repiten | ENG: only UP/DOWN repeat */

    if (s_st == S_MON)
    {
        if (rep != 0u) { return; }
        if (k == 1u)      { set_measuring(0u); }
        else if (k == 2u) { s_pause = 1u; }
        else if (k == 3u) { s_pause = 0u; }
        else              { s_st = S_MENU; s_sel = s_menu_sel; }
    }
    else if (s_st == S_STOP)
    {
        if (rep != 0u) { return; }
        if (k == 1u)      { set_measuring(1u); }
        else if (k == 4u) { s_st = S_MENU; s_sel = s_menu_sel; }
        else              { return; }
    }
    else
    {
        uint8_t n = selectable();
        if (k == 1u)
        {
            if (s_edit != 0u)      { s_edit = 0u; }
            else if (s_st == S_MENU) { back_to_monitor(); }
            else                   { s_st = S_MENU; s_sel = s_menu_sel; }
        }
        else if ((k == 2u) || (k == 3u))
        {
            int8_t dir = (k == 2u) ? -1 : 1;                   /* ESP: SUBIR = renglon anterior | ENG: UP = previous row */
            if (s_edit != 0u)  { adjust((int8_t)-dir); }      /* +5 / -5 */
            else if (n != 0u)  { s_sel = (int8_t)((s_sel + dir + (int8_t)n) % (int8_t)n); }
            else               { return; }
        }
        else
        {
            ok_pressed();
        }
    }
    build_view();
}

void ECG_Menu_Tick1s(void)
{
    if ((s_st == S_STOP) || (s_st == S_REC) || (s_st == S_DIAG)) { build_view(); }
}

const menu_view_t *ECG_Menu_View(void)
{
    if (s_v.version == 0u) { build_view(); }   /* ESP: primera llamada | ENG: first call */
    return &s_v;
}

uint8_t  ECG_Menu_Measuring(void) { return s_meas; }
uint8_t  ECG_Menu_Paused(void)    { return s_pause; }
uint8_t  ECG_Menu_GainFixed(void) { return s_gain; }
uint8_t  ECG_Menu_FilterIir(void) { return s_iir; }
uint8_t  ECG_Menu_Recording(void) { return s_rec; }
uint32_t ECG_Menu_MarkCount(void) { return s_marks; }

uint8_t ECG_Menu_Alarm(void)
{
    if ((s_alarm_on == 0u) || (ecg_sqi_ok == 0u) || (s_meas == 0u)) { return 0u; }
    if (ecg_bpm < s_fc_min) { return 1u; }
    if (ecg_bpm > s_fc_max) { return 2u; }
    return 0u;
}
