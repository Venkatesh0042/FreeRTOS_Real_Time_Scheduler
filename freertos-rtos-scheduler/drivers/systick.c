/**
 * @file systick.c
 * @brief DWT cycle counter init for FreeRTOS run-time stats.
 *
 * FreeRTOS run-time stats require a high-resolution timer faster than
 * the RTOS tick (1 ms). ARM Cortex-M4 DWT (Data Watchpoint and Trace)
 * provides a free-running 32-bit cycle counter at CPU clock speed (168 MHz).
 *
 * Wraps every ~25.6 seconds at 168 MHz — sufficient for relative stats.
 */

#include <stdint.h>
#include "systick.h"
#include "config.h"

/* =========================================================================
 * DWT register addresses (Cortex-M4 architecture constants)
 * ========================================================================= */
#if !ENABLE_QEMU_STUB
#define DWT_CTRL    (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT  (*(volatile uint32_t *)0xE0001004)
#define DEMCR       (*(volatile uint32_t *)0xE000EDFC)
#define TRCENA      (1UL << 24)
#define CYCCNTENA   (1UL << 0)
#endif

/* =========================================================================
 * systick_dwt_init — enable DWT cycle counter
 * ========================================================================= */
void systick_dwt_init(void)
{
#if !ENABLE_QEMU_STUB
    DEMCR     |= TRCENA;    /* Enable trace */
    DWT_CYCCNT = 0;         /* Reset counter */
    DWT_CTRL  |= CYCCNTENA; /* Start counting */
#endif
}

/* =========================================================================
 * FreeRTOS run-time stats callbacks (declared in FreeRTOSConfig.h macros)
 * ========================================================================= */
void vConfigureTimerForRunTimeStats(void)
{
    systick_dwt_init();
}

unsigned long ulGetRunTimeCounterValue(void)
{
#if ENABLE_QEMU_STUB
    /* In QEMU: approximate with tick count scaled to CPU cycles */
    extern uint32_t xTaskGetTickCount(void);
    return xTaskGetTickCount() * (SYSTEM_CORE_CLOCK_HZ / RTOS_TICK_RATE_HZ);
#else
    return DWT_CYCCNT;
#endif
}
