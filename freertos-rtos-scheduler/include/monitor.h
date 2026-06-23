#ifndef MONITOR_H
#define MONITOR_H

/**
 * @file monitor.h
 * @brief Per-task runtime statistics and deadline miss detection.
 */

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

/* =========================================================================
 * Task IDs — index into stats array
 * ========================================================================= */
typedef enum {
    TASK_ID_SENSOR  = 0,
    TASK_ID_PROCESS = 1,
    TASK_ID_LOGGER  = 2,
    TASK_ID_COUNT   = 3
} TaskId_t;

/* =========================================================================
 * Per-task statistics record
 * ========================================================================= */
typedef struct {
    const char  *name;
    uint32_t     run_count;
    uint32_t     deadline_miss_count;
    uint32_t     queue_drop_count;
    TickType_t   wcet_ticks;          /* Observed worst-case execution time */
    TickType_t   deadline_ticks;      /* Configured deadline (= period)     */
} TaskStats_t;

/* =========================================================================
 * API
 * ========================================================================= */
void monitor_task_complete(TaskId_t id, TickType_t t_start, TickType_t t_end);
void monitor_record_queue_drop(TaskId_t id);
void monitor_print_stats(void);

const TaskStats_t *monitor_get_stats(TaskId_t id);

#endif /* MONITOR_H */
