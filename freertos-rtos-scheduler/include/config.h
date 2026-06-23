#ifndef CONFIG_H
#define CONFIG_H

/**
 * @file config.h
 * @brief Central configuration for FreeRTOS Real-Time Scheduler project.
 *
 * All tunable parameters live here. Modify task periods, priorities,
 * stack sizes, and queue depths without touching task logic.
 */

/* =========================================================================
 * System Clock
 * ========================================================================= */
#define SYSTEM_CORE_CLOCK_HZ    168000000UL   /* STM32F407 @ 168 MHz        */
#define RTOS_TICK_RATE_HZ       1000U          /* 1 ms tick resolution        */

/* =========================================================================
 * Task Priorities  (higher number = higher priority in FreeRTOS)
 * Assigned following Rate-Monotonic Scheduling: shorter period → higher prio
 * ========================================================================= */
#define PRIORITY_WATCHDOG       5U   /* Highest — liveness guardian           */
#define PRIORITY_SENSOR         4U   /* 10 ms period — IMU data acquisition   */
#define PRIORITY_PROCESS        3U   /* 20 ms period — sensor fusion          */
#define PRIORITY_LOGGER         2U   /* 50 ms period — UART ring-buffer flush */
#define PRIORITY_MONITOR        1U   /* 1000 ms period — stats reporter       */

/* =========================================================================
 * Task Periods (milliseconds)
 * ========================================================================= */
#define PERIOD_SENSOR_MS        10U
#define PERIOD_PROCESS_MS       20U
#define PERIOD_LOGGER_MS        50U
#define PERIOD_MONITOR_MS       1000U
#define PERIOD_WATCHDOG_MS      500U

/* =========================================================================
 * Worst-Case Execution Time budgets (milliseconds) — enforced by monitor
 * ========================================================================= */
#define WCET_SENSOR_MS          2U
#define WCET_PROCESS_MS         5U
#define WCET_LOGGER_MS          3U

/* =========================================================================
 * Stack Sizes (words, 1 word = 4 bytes on Cortex-M4)
 * ========================================================================= */
#define STACK_SENSOR_WORDS      256U
#define STACK_PROCESS_WORDS     512U
#define STACK_LOGGER_WORDS      256U
#define STACK_MONITOR_WORDS     256U
#define STACK_WATCHDOG_WORDS    128U

/* =========================================================================
 * IPC — Queue depths
 * ========================================================================= */
#define SENSOR_QUEUE_DEPTH      4U    /* Sensor→Process pipeline              */
#define LOG_QUEUE_DEPTH         16U   /* Logger ring entries                  */

/* =========================================================================
 * Watchdog
 * ========================================================================= */
#define WATCHDOG_TIMEOUT_MS     1000U  /* Tasks must kick within this window  */
#define WATCHDOG_TASK_COUNT     3U     /* Number of tasks being watched       */

/* =========================================================================
 * Logger
 * ========================================================================= */
#define LOG_RING_BUFFER_SIZE    512U   /* Bytes in UART ring buffer           */
#define LOG_MAX_MSG_LEN         128U

/* =========================================================================
 * Feature Flags
 * ========================================================================= */
#define ENABLE_TICKLESS_IDLE    1      /* Low-power idle (requires HW timer)  */
#define ENABLE_STACK_WATERMARK  1      /* Runtime stack profiling             */
#define ENABLE_DEADLINE_MONITOR 1      /* Deadline miss detection             */
#define ENABLE_QEMU_STUB        1      /* Stub out HW for QEMU/host testing   */

#endif /* CONFIG_H */
