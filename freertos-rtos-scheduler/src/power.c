/**
 * @file power.c
 * @brief Low-power hooks for FreeRTOS tickless idle.
 *
 * On Cortex-M4, WFI (Wait For Interrupt) stalls the CPU clock until an
 * interrupt fires. Combined with FreeRTOS tickless idle (configUSE_TICKLESS_IDLE=1),
 * the SysTick interrupt is suppressed during idle, dramatically reducing
 * dynamic power consumption.
 *
 * The port-layer vPortSuppressTicksAndSleep() handles the SysTick math.
 * This file provides the application-level idle hook and power init.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "config.h"
#include "power.h"
#include "logger.h"

/* =========================================================================
 * power_init — called from system_init()
 * ========================================================================= */
void power_init(void)
{
#if ENABLE_TICKLESS_IDLE
    LOG_INFO("PWR", "Tickless idle enabled (configUSE_TICKLESS_IDLE=%d)",
             configUSE_TICKLESS_IDLE);
#else
    LOG_INFO("PWR", "Tickless idle disabled");
#endif
}

/* =========================================================================
 * power_idle_hook — called from vApplicationIdleHook()
 *
 * Keep this as short as possible — it runs in the idle task context.
 * No blocking, no long computations. On real HW: WFI here.
 * ========================================================================= */
void power_idle_hook(void)
{
#if !ENABLE_QEMU_STUB
    /*
     * WFI — suspend CPU until next interrupt (SysTick, DMA, UART, etc.)
     * Reduces dynamic power to ~10 mA on STM32F4 @ 168 MHz.
     * With clock gating this drops further to ~3 mA in Stop mode.
     */
    __WFI();
#endif
}
