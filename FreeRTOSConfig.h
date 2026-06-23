#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/**
 * @file FreeRTOSConfig.h
 * @brief FreeRTOS kernel configuration for STM32F407 (ARM Cortex-M4).
 *
 * Tuned for a real-time sensor fusion workload:
 *   - Preemption enabled
 *   - Priority inheritance mutexes enabled
 *   - Tickless idle for low power
 *   - Runtime stats for profiling
 */

#include "config.h"

/* =========================================================================
 * Scheduler behaviour
 * ========================================================================= */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  0   /* Pure priority scheduling */
#define configUSE_TICKLESS_IDLE                 ENABLE_TICKLESS_IDLE
#define configCPU_CLOCK_HZ                      SYSTEM_CORE_CLOCK_HZ
#define configTICK_RATE_HZ                      RTOS_TICK_RATE_HZ
#define configMAX_PRIORITIES                    8
#define configMINIMAL_STACK_SIZE                128
#define configMAX_TASK_NAME_LEN                 16
#define configIDLE_SHOULD_YIELD                 1

/* =========================================================================
 * Memory
 * ========================================================================= */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configTOTAL_HEAP_SIZE                   ( 32 * 1024 )   /* 32 KB     */
#define configAPPLICATION_ALLOCATED_HEAP        0

/* =========================================================================
 * IPC primitives
 * ========================================================================= */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configQUEUE_REGISTRY_SIZE               10
#define configUSE_QUEUE_SETS                    0

/* =========================================================================
 * Task notification (lightweight IPC — preferred over binary semaphores)
 * ========================================================================= */
#define configUSE_TASK_NOTIFICATIONS            1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   3

/* =========================================================================
 * Runtime stats & tracing (for deadline monitor)
 * ========================================================================= */
#define configGENERATE_RUN_TIME_STATS           1
#define configUSE_TRACE_FACILITY                1
#define configUSE_STATS_FORMATTING_FUNCTIONS    1

/* Provide a high-resolution timer for run-time stats (DWT cycle counter) */
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()  vConfigureTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE()           ulGetRunTimeCounterValue()

/* =========================================================================
 * Stack overflow detection
 * ========================================================================= */
#define configCHECK_FOR_STACK_OVERFLOW          2   /* Pattern + pointer check */

/* =========================================================================
 * Hook functions
 * ========================================================================= */
#define configUSE_IDLE_HOOK                     1
#define configUSE_TICK_HOOK                     0
#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_DAEMON_TASK_STARTUP_HOOK      0

/* =========================================================================
 * Cortex-M interrupt priority configuration
 * Must match NVIC_PriorityGroupConfig in BSP init.
 * ========================================================================= */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY         \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - __NVIC_PRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - __NVIC_PRIO_BITS) )

/* Cortex-M4 has 4 priority bits */
#define __NVIC_PRIO_BITS                        4

/* =========================================================================
 * API inclusion — keep binary small by disabling unused APIs
 * ========================================================================= */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xResumeFromISR                  1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_xTaskGetIdleTaskHandle          1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xTimerPendFunctionCall          1
#define INCLUDE_xTaskAbortDelay                 1
#define INCLUDE_xTaskGetHandle                  1
#define INCLUDE_xSemaphoreGetMutexHolder        1

#endif /* FREERTOS_CONFIG_H */
