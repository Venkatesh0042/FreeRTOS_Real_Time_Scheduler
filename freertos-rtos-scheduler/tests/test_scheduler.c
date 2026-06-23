/**
 * @file test_scheduler.c
 * @brief Unit tests for monitor, watchdog, and IPC logic.
 *
 * Uses the Unity test framework (single-header, embedded-friendly).
 * Compiled and run on host (x86) — no FreeRTOS kernel needed for these
 * pure-logic tests. FreeRTOS types are stubbed via test_stubs.h.
 *
 * Run:
 *   gcc -I../include -I. test_scheduler.c unity.c -o test_scheduler -lm
 *   ./test_scheduler
 */

#include "unity.h"
#include <string.h>
#include <stdint.h>

/* =========================================================================
 * Minimal stubs so monitor.c / watchdog.c compile without FreeRTOS
 * ========================================================================= */
typedef uint32_t TickType_t;
#define pdMS_TO_TICKS(ms)   (ms)
#define pdTICKS_TO_MS(t)    (t)
#define portMAX_DELAY       0xFFFFFFFFUL
#define taskENTER_CRITICAL() ((void)0)
#define taskEXIT_CRITICAL()  ((void)0)

/* Stub logger — suppress output during tests */
#define LOG_INFO(tag, fmt, ...)   ((void)0)
#define LOG_WARN(tag, fmt, ...)   ((void)0)
#define LOG_ERROR(tag, fmt, ...)  ((void)0)
#define LOG_DEBUG(tag, fmt, ...)  ((void)0)

static TickType_t g_tick = 0;
TickType_t xTaskGetTickCount(void) { return g_tick; }

/* =========================================================================
 * Include modules under test (pull in .c directly for unity builds)
 * ========================================================================= */
#include "../src/monitor.c"
#include "../src/watchdog.c"

/* =========================================================================
 * setUp / tearDown (called before/after each test by Unity)
 * ========================================================================= */
void setUp(void)
{
    g_tick = 0;
    /* Reset static state by zeroing through known initial values */
    extern TaskStats_t s_stats[TASK_ID_COUNT];
    memset(s_stats, 0, sizeof(s_stats));
    s_stats[TASK_ID_SENSOR ].name = "SensorTask";
    s_stats[TASK_ID_SENSOR ].deadline_ticks = PERIOD_SENSOR_MS;
    s_stats[TASK_ID_PROCESS].name = "ProcessTask";
    s_stats[TASK_ID_PROCESS].deadline_ticks = PERIOD_PROCESS_MS;
    s_stats[TASK_ID_LOGGER ].name = "LoggerTask";
    s_stats[TASK_ID_LOGGER ].deadline_ticks = PERIOD_LOGGER_MS;
}

void tearDown(void) {}

/* =========================================================================
 * Monitor tests
 * ========================================================================= */

void test_monitor_increments_run_count(void)
{
    monitor_task_complete(TASK_ID_SENSOR, 0, 5);   /* 5 ms execution */
    monitor_task_complete(TASK_ID_SENSOR, 10, 15);
    monitor_task_complete(TASK_ID_SENSOR, 20, 25);

    const TaskStats_t *s = monitor_get_stats(TASK_ID_SENSOR);
    TEST_ASSERT_EQUAL_UINT32(3, s->run_count);
}

void test_monitor_no_deadline_miss_when_on_time(void)
{
    /* Deadline = PERIOD_SENSOR_MS = 10 ms. Execution = 8 ms → no miss */
    monitor_task_complete(TASK_ID_SENSOR, 0, 8);

    const TaskStats_t *s = monitor_get_stats(TASK_ID_SENSOR);
    TEST_ASSERT_EQUAL_UINT32(0, s->deadline_miss_count);
}

void test_monitor_detects_deadline_miss(void)
{
    /* Execution = 15 ms, deadline = 10 ms → miss */
    monitor_task_complete(TASK_ID_SENSOR, 0, 15);

    const TaskStats_t *s = monitor_get_stats(TASK_ID_SENSOR);
    TEST_ASSERT_EQUAL_UINT32(1, s->deadline_miss_count);
}

void test_monitor_tracks_wcet(void)
{
    monitor_task_complete(TASK_ID_PROCESS, 0, 3);
    monitor_task_complete(TASK_ID_PROCESS, 20, 27); /* 7 ms — new WCET */
    monitor_task_complete(TASK_ID_PROCESS, 40, 44); /* 4 ms */

    const TaskStats_t *s = monitor_get_stats(TASK_ID_PROCESS);
    TEST_ASSERT_EQUAL_UINT32(7, s->wcet_ticks);
}

void test_monitor_queue_drop_counter(void)
{
    monitor_record_queue_drop(TASK_ID_SENSOR);
    monitor_record_queue_drop(TASK_ID_SENSOR);

    const TaskStats_t *s = monitor_get_stats(TASK_ID_SENSOR);
    TEST_ASSERT_EQUAL_UINT32(2, s->queue_drop_count);
}

void test_monitor_invalid_id_is_safe(void)
{
    /* Should not crash or corrupt memory */
    monitor_task_complete((TaskId_t)99, 0, 5);
    monitor_record_queue_drop((TaskId_t)99);
    TEST_PASS();
}

/* =========================================================================
 * Watchdog tests
 * ========================================================================= */

void test_watchdog_no_miss_when_kicked_on_time(void)
{
    g_tick = 0;
    watchdog_kick(TASK_ID_SENSOR);

    g_tick = WATCHDOG_TIMEOUT_MS - 1;   /* Just before timeout */

    /* watchdog_check_all logs — but miss_count should stay 0.
       We verify indirectly: stats are internal; check via no crash + zero. */
    watchdog_check_all();

    /* Access internal state for test (extern declared here) */
    extern struct { const char *name; TickType_t last_kick; uint32_t miss_count; } s_wdt[];
    TEST_ASSERT_EQUAL_UINT32(0, s_wdt[TASK_ID_SENSOR].miss_count);
}

void test_watchdog_detects_hung_task(void)
{
    g_tick = 0;
    watchdog_kick(TASK_ID_SENSOR);

    g_tick = WATCHDOG_TIMEOUT_MS + 1;   /* Exceed timeout */
    watchdog_check_all();

    extern struct { const char *name; TickType_t last_kick; uint32_t miss_count; } s_wdt[];
    TEST_ASSERT_EQUAL_UINT32(1, s_wdt[TASK_ID_SENSOR].miss_count);
}

void test_watchdog_kick_resets_timer(void)
{
    g_tick = 0;
    watchdog_kick(TASK_ID_PROCESS);

    g_tick = WATCHDOG_TIMEOUT_MS - 1;
    watchdog_kick(TASK_ID_PROCESS);   /* Kick before timeout */

    g_tick = WATCHDOG_TIMEOUT_MS + (WATCHDOG_TIMEOUT_MS - 1);
    watchdog_check_all();             /* Only (WCET-1) ms since last kick */

    extern struct { const char *name; TickType_t last_kick; uint32_t miss_count; } s_wdt[];
    TEST_ASSERT_EQUAL_UINT32(0, s_wdt[TASK_ID_PROCESS].miss_count);
}

/* =========================================================================
 * Test runner
 * ========================================================================= */
int main(void)
{
    UNITY_BEGIN();

    /* Monitor */
    RUN_TEST(test_monitor_increments_run_count);
    RUN_TEST(test_monitor_no_deadline_miss_when_on_time);
    RUN_TEST(test_monitor_detects_deadline_miss);
    RUN_TEST(test_monitor_tracks_wcet);
    RUN_TEST(test_monitor_queue_drop_counter);
    RUN_TEST(test_monitor_invalid_id_is_safe);

    /* Watchdog */
    RUN_TEST(test_watchdog_no_miss_when_kicked_on_time);
    RUN_TEST(test_watchdog_detects_hung_task);
    RUN_TEST(test_watchdog_kick_resets_timer);

    return UNITY_END();
}
