/**
 * @file monitor.c
 * @brief Per-task deadline monitoring and runtime statistics.
 *
 * Each periodic task calls monitor_task_complete() after its work phase.
 * If execution time exceeds the deadline, a miss is recorded and logged.
 *
 * Statistics are printed by MonitorTask every 1000 ms.
 *
 * Thread safety: stats array accessed from multiple tasks.
 * Uses a single lightweight spinlock (taskENTER_CRITICAL) since all
 * accesses are brief (no blocking inside critical section).
 */

#include <string.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "config.h"
#include "monitor.h"
#include "logger.h"

/* =========================================================================
 * Static state
 * ========================================================================= */
static TaskStats_t s_stats[TASK_ID_COUNT] = {
    [TASK_ID_SENSOR]  = { .name = "SensorTask",  .deadline_ticks = pdMS_TO_TICKS(PERIOD_SENSOR_MS)  },
    [TASK_ID_PROCESS] = { .name = "ProcessTask", .deadline_ticks = pdMS_TO_TICKS(PERIOD_PROCESS_MS) },
    [TASK_ID_LOGGER]  = { .name = "LoggerTask",  .deadline_ticks = pdMS_TO_TICKS(PERIOD_LOGGER_MS)  },
};

/* =========================================================================
 * monitor_task_complete — called by each task after work phase
 * ========================================================================= */
void monitor_task_complete(TaskId_t id, TickType_t t_start, TickType_t t_end)
{
    if (id >= TASK_ID_COUNT) return;

    TickType_t execution_ticks = (t_end >= t_start)
                                 ? (t_end - t_start)
                                 : (portMAX_DELAY - t_start + t_end); /* wrap */

    taskENTER_CRITICAL();
    {
        TaskStats_t *s = &s_stats[id];
        s->run_count++;

        /* Update observed WCET */
        if (execution_ticks > s->wcet_ticks)
        {
            s->wcet_ticks = execution_ticks;
        }

        /* Deadline check */
        if (execution_ticks > s->deadline_ticks)
        {
            s->deadline_miss_count++;
        }
    }
    taskEXIT_CRITICAL();

    /* Log deadline miss outside critical section */
    if (execution_ticks > s_stats[id].deadline_ticks)
    {
        LOG_WARN("MONITOR",
                 "DEADLINE MISS: %s exec=%lu ms deadline=%lu ms",
                 s_stats[id].name,
                 (unsigned long)pdTICKS_TO_MS(execution_ticks),
                 (unsigned long)pdTICKS_TO_MS(s_stats[id].deadline_ticks));
    }
}

/* =========================================================================
 * monitor_record_queue_drop
 * ========================================================================= */
void monitor_record_queue_drop(TaskId_t id)
{
    if (id >= TASK_ID_COUNT) return;

    taskENTER_CRITICAL();
    s_stats[id].queue_drop_count++;
    taskEXIT_CRITICAL();
}

/* =========================================================================
 * monitor_print_stats — called by MonitorTask every 1000 ms
 * ========================================================================= */
void monitor_print_stats(void)
{
    LOG_INFO("MONITOR", "========== Task Statistics ==========");
    LOG_INFO("MONITOR", "%-14s %6s %8s %6s %8s",
             "Task", "Runs", "DL_Miss", "QDrop", "WCET_ms");
    LOG_INFO("MONITOR", "--------------------------------------------");

    for (int i = 0; i < TASK_ID_COUNT; i++)
    {
        TaskStats_t s;
        taskENTER_CRITICAL();
        memcpy(&s, &s_stats[i], sizeof(TaskStats_t));
        taskEXIT_CRITICAL();

        LOG_INFO("MONITOR", "%-14s %6lu %8lu %6lu %8lu",
                 s.name,
                 (unsigned long)s.run_count,
                 (unsigned long)s.deadline_miss_count,
                 (unsigned long)s.queue_drop_count,
                 (unsigned long)pdTICKS_TO_MS(s.wcet_ticks));
    }

    /* FreeRTOS heap stats */
    HeapStats_t heap;
    vPortGetHeapStats(&heap);
    LOG_INFO("MONITOR", "Heap: free=%u bytes, min_ever_free=%u bytes",
             (unsigned)heap.xAvailableHeapSpaceInBytes,
             (unsigned)heap.xMinimumEverFreeBytesRemaining);

    LOG_INFO("MONITOR", "=====================================");
}

/* =========================================================================
 * monitor_get_stats — for unit tests
 * ========================================================================= */
const TaskStats_t *monitor_get_stats(TaskId_t id)
{
    if (id >= TASK_ID_COUNT) return NULL;
    return &s_stats[id];
}
