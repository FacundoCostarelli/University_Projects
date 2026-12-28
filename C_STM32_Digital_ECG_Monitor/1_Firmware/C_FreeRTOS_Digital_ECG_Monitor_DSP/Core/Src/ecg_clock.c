/**
 ******************************************************************************
 * @file    ecg_clock.c
 * @brief   ESP: Respaldo HSE -> HSI del reloj del sistema (ver ecg_clock.h).
 * @author  Grupo TD II - UTN FRBA
 * ENG: HSE -> HSI backup of the system clock (see ecg_clock.h).
 ******************************************************************************
 */
#include "ecg_clock.h"
#include "main.h"

volatile uint8_t clk_hse_ok = 0u;

static volatile uint8_t s_in_config = 0u;   /**< ESP: 1 = dentro de SystemClock_Config(). | ENG: 1 = inside SystemClock_Config(). */
static volatile uint8_t s_fallback  = 0u;   /**< ESP: 1 = ya se paso al HSI. | ENG: 1 = already switched to the HSI. */

void ECG_Clock_BeginConfig(void)
{
    s_in_config = 1u;
}

void ECG_Clock_EndConfig(void)
{
    s_in_config = 0u;
    /* ESP: Fuente real de la entrada del PLL (registro PLLCFGR, bit PLLSRC).
     * ENG: Real source of the PLL input (PLLCFGR register, PLLSRC bit). */
    clk_hse_ok = ((RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) != 0u) ? 1u : 0u;
}

uint8_t ECG_Clock_HandleError(void)
{
    RCC_OscInitTypeDef osc = { 0 };

    if ((s_in_config == 0u) || (s_fallback != 0u)) { return 0u; }
    s_fallback = 1u;

    /* ESP: El HSE no arranco: se apaga para que no quede intentando.
     * ENG: The HSE did not start: it is turned off so that it stops trying. */
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    /* ESP: Mismo arbol que con HSE, pero desde el HSI de 16 MHz:
       16 MHz /16 = 1 MHz  x336 = 336 MHz  /4 = 84 MHz  /7 = 48 MHz.
       ENG: Same tree as with the HSE, but from the 16 MHz HSI: 16 MHz /16 = 1 MHz  x336 = 336 MHz
       /4 = 84 MHz  /7 = 48 MHz. */
    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM            = 16u;
    osc.PLL.PLLN            = 336u;
    osc.PLL.PLLP            = RCC_PLLP_DIV4;
    osc.PLL.PLLQ            = 7u;
    osc.PLL.PLLR            = 2u;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) { return 0u; }   /* ESP: no hay nada mas que hacer | ENG: nothing else can be done */

    /* ESP: SystemClock_Config() sigue con HAL_RCC_ClockConfig(): el PLL ya esta
       listo, asi que el cambio a 84 MHz se completa normalmente.
       ENG: SystemClock_Config() continues with HAL_RCC_ClockConfig(): the PLL is ready, so the
       change to 84 MHz completes normally. */
    return 1u;
}
