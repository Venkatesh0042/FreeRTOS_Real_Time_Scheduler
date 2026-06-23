/**
 * @file main.c
 * @brief FreeRTOS Real-Time Scheduler — Entry Point
 *
 * Initialises BSP, creates all RTOS tasks and IPC objects, then
 * hands control to the FreeRTOS scheduler.
 *
 * Task hierarchy (Rate-Monotonic priority assignment):
 *
 *   Priority 5 (highest) — WatchdogTask   : liveness monitor
 *   Priority 4           — SensorTask     : 10 ms IMU acquisition
 *   Priority 3           — ProcessTask    : 20 ms sensor fusion
 *   Priority 2           — LoggerTask     : 50 ms UART flush
 *   Priority 1 (lowest)  — MonitorTask    : 1 s stats report
 *
 * @author  Chenna Sainath
 * @date    2025
 */

#include <stdint.h>
#include <stdio.h>

/* FreeRTOS */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

/* Application */
#include "config.h"
#include "scheduler.h"
#include "ipc.h"
#include "monitor.h"
#include "watchdog.h"
#include "logger.h"
#include "power.h"

/* BSP / drivers */
#include "uart.h"
#include "systick.h"

/* =========================================================================
 * Private prototypes
 * ========================================================================= */
static void system_init(void);
static void create_ipc_objects(void);
static void create_tasks(void);

/* =========================================================================
 * main()
 * ========================================================================= */
int main(void)
{
    /* 1. Hardware & BSP initialisation */
    system_init();

    LOG_INFO("BOOT", "FreeRTOS Real-Time Scheduler v1.0");
    LOG_INFO("BOOT", "Core clock: %lu Hz, Tick rate: %u Hz",
             SYSTEM_CORE_CLOCK_HZ, RTOS_TICK_RATE_HZ);

    /* 2. Create shared IPC objects (queues, semaphores, mutexes) */
    create_ipc_objects();

    /* 3. Create application tasks */
    create_tasks();

    LOG_INFO("SCHED", "All tasks created — starting FreeRTOS scheduler");

    /* 4. Start scheduler — never returns */
    vTaskStartScheduler();

    /* Should never reach here. Indicates heap exhaustion. */
    LOG_ERROR("BOOT", "Scheduler returned! Heap exhausted.");
    for (;;) {}
}

/* =========================================================================
 * system_init — Hardware bring-up
 * ========================================================================= */
static void system_init(void)
{
#if !ENABLE_QEMU_STUB
    /* Configure NVIC priority grouping — must match FreeRTOSConfig.h */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    /* Configure system clock to 168 MHz via PLL */
    SystemClock_Config();

    /* Enable DWT cycle counter for run-time stats */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
#endif

    /* UART for logging (115200 8N1) */
    uart_init(115200);

    /* SysTick configured by FreeRTOS — do not call SysTick_Config here */
    systick_dwt_init();

    /* Power management hooks */
    power_init();
}

/* =========================================================================
 * create_ipc_objects — Queues, semaphores, mutexes
 * ========================================================================= */
static void create_ipc_objects(void)
{
    ipc_init();   /* See ipc.c — creates all shared objects + validates them */
}

/* =========================================================================
 * create_tasks
 * ========================================================================= */
static void create_tasks(void)
{
    BaseType_t result;

    /* --- Sensor Task (highest application priority) ------------------- */
    result = xTaskCreate(
        vSensorTask,
        "SensorTask",
        STACK_SENSOR_WORDS,
        NULL,
        PRIORITY_SENSOR,
        &xSensorTaskHandle
    );
    configASSERT(result == pdPASS);

    /* --- Process Task -------------------------------------------------- */
    result = xTaskCreate(
        vProcessTask,
        "ProcessTask",
        STACK_PROCESS_WORDS,
        NULL,
        PRIORITY_PROCESS,
        &xProcessTaskHandle
    );
    configASSERT(result == pdPASS);

    /* --- Logger Task --------------------------------------------------- */
    result = xTaskCreate(
        vLoggerTask,
        "LoggerTask",
        STACK_LOGGER_WORDS,
        NULL,
        PRIORITY_LOGGER,
        &xLoggerTaskHandle
    );
    configASSERT(result == pdPASS);

    /* --- Monitor Task -------------------------------------------------- */
    result = xTaskCreate(
        vMonitorTask,
        "MonitorTask",
        STACK_MONITOR_WORDS,
        NULL,
        PRIORITY_MONITOR,
        &xMonitorTaskHandle
    );
    configASSERT(result == pdPASS);

    /* --- Watchdog Task (highest priority — must always run) ------------ */
    result = xTaskCreate(
        vWatchdogTask,
        "WatchdogTask",
        STACK_WATCHDOG_WORDS,
        NULL,
        PRIORITY_WATCHDOG,
        &xWatchdogTaskHandle
    );
    configASSERT(result == pdPASS);

    LOG_INFO("BOOT", "5 tasks created successfully.");
}

/* =========================================================================
 * FreeRTOS hook implementations
 * ========================================================================= */

/**
 * @brief Called when pvPortMalloc() fails. System cannot continue.
 */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    LOG_ERROR("HEAP", "malloc failed — out of FreeRTOS heap (%d bytes config)",
              configTOTAL_HEAP_SIZE);
    for (;;) {}
}

/**
 * @brief Called when stack overflow is detected (configCHECK_FOR_STACK_OVERFLOW = 2).
 *        pcTaskName may be corrupted if overflow was severe; log handle too.
 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    taskDISABLE_INTERRUPTS();
    LOG_ERROR("STACK", "OVERFLOW detected in task: %s", pcTaskName);
    /* In production: trigger safe-state, log to non-volatile memory */
    for (;;) {}
}

/**
 * @brief Idle hook — entered when no other task is ready.
 *        vTaskStepTick() called by port layer for tickless idle.
 *        Keep this short and never block.
 */
void vApplicationIdleHook(void)
{
    power_idle_hook();
}

/* =========================================================================
 * Run-time stats timer (DWT cycle counter, 168 MHz resolution)
 * ========================================================================= */
void vConfigureTimerForRunTimeStats(void)
{
    /* DWT already enabled in system_init() */
}

uint32_t ulGetRunTimeCounterValue(void)
{
#if ENABLE_QEMU_STUB
    return xTaskGetTickCount() * (SYSTEM_CORE_CLOCK_HZ / RTOS_TICK_RATE_HZ);
#else
    return DWT->CYCCNT;
#endif
}
