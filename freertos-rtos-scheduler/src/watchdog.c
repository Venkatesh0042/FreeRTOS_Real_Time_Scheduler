/**
 * @file watchdog.c
 * @brief Software watchdog using FreeRTOS tick timestamps.
 *
 * Each monitored task records its last kick timestamp.
 * WatchdogTask calls watchdog_check_all() every PERIOD_WATCHDOG_MS.
 * If any task has not kicked within WATCHDOG_TIMEOUT_MS, it is flagged
 * as hung and a system reset would be triggered in production
 * (NVIC_SystemReset() on Cortex-M4).
 *
 * This pattern is common in safety-critical embedded software (ISO 26262,
 * DO-178C) and on Qualcomm's modem/connectivity firmware.
 */

#include <stdint.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "config.h"
#include "watchdog.h"
#include "logger.h"

/* =========================================================================
 * Internal state
 * ========================================================================= */
static struct {
    const char  *name;
    TickType_t   last_kick;
    uint32_t     miss_count;
} s_wdt[TASK_ID_COUNT] = {
    [TASK_ID_SENSOR]  = { .name = "SensorTask"  },
    [TASK_ID_PROCESS] = { .name = "ProcessTask" },
    [TASK_ID_LOGGER]  = { .name = "LoggerTask"  },
};

/* =========================================================================
 * watchdog_kick — called by each monitored task after completing its work
 * ========================================================================= */
void watchdog_kick(TaskId_t task_id)
{
    if (task_id >= TASK_ID_COUNT) return;

    taskENTER_CRITICAL();
    s_wdt[task_id].last_kick = xTaskGetTickCount();
    taskEXIT_CRITICAL();
}

/* =========================================================================
 * watchdog_check_all — called by WatchdogTask every PERIOD_WATCHDOG_MS
 * ========================================================================= */
void watchdog_check_all(void)
{
    TickType_t now     = xTaskGetTickCount();
    TickType_t timeout = pdMS_TO_TICKS(WATCHDOG_TIMEOUT_MS);

    for (int i = 0; i < TASK_ID_COUNT; i++)
    {
        TickType_t last_kick;
        taskENTER_CRITICAL();
        last_kick = s_wdt[i].last_kick;
        taskEXIT_CRITICAL();

        TickType_t elapsed = (now >= last_kick)
                             ? (now - last_kick)
                             : (portMAX_DELAY - last_kick + now);

        if (elapsed > timeout)
        {
            s_wdt[i].miss_count++;
            LOG_ERROR("WDT",
                      "TASK HANG DETECTED: %s — last kick %lu ms ago (timeout=%u ms). Miss #%lu",
                      s_wdt[i].name,
                      (unsigned long)pdTICKS_TO_MS(elapsed),
                      WATCHDOG_TIMEOUT_MS,
                      (unsigned long)s_wdt[i].miss_count);

            /*
             * In production: assert a hardware watchdog output or call
             * NVIC_SystemReset() after logging to non-volatile memory.
             *
             * NVIC_SystemReset();
             */
        }
    }
}
