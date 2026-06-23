/**
 * @file ipc.c
 * @brief Creates and validates all FreeRTOS IPC primitives.
 *
 * Design notes:
 *   - All objects are created here, before the scheduler starts.
 *   - configASSERT() aborts on any creation failure (heap exhaustion).
 *   - xSensorQueue uses FIFO ordering with a depth of SENSOR_QUEUE_DEPTH.
 *     If ProcessTask falls behind SensorTask, the oldest readings are
 *     dropped (overrun policy: drop new). This is logged via monitor.c.
 *   - xOrientationMutex uses FreeRTOS priority-inheritance mutex to
 *     prevent priority inversion between ProcessTask (prio 3) and any
 *     lower-priority task that might read orientation data.
 */

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

#include "config.h"
#include "ipc.h"
#include "logger.h"

/* SensorReading_t size needed for queue element sizing — forward-declared
   here to avoid circular include; actual struct is in scheduler.c */
#define SENSOR_READING_SIZE_BYTES  (7 * sizeof(float) + sizeof(uint32_t))

/* =========================================================================
 * Handle definitions (declared extern in ipc.h)
 * ========================================================================= */
QueueHandle_t    xSensorQueue      = NULL;
QueueHandle_t    xLogQueue         = NULL;
SemaphoreHandle_t xOrientationMutex = NULL;

/* =========================================================================
 * ipc_init — called from main() before vTaskStartScheduler()
 * ========================================================================= */
void ipc_init(void)
{
    /* ------------------------------------------------------------------
     * Sensor queue: SensorTask produces, ProcessTask consumes.
     * Element size matches SensorReading_t (passed by value, not pointer,
     * to avoid lifetime issues with stack-allocated structs).
     * ------------------------------------------------------------------ */
    xSensorQueue = xQueueCreate(SENSOR_QUEUE_DEPTH, SENSOR_READING_SIZE_BYTES);
    configASSERT(xSensorQueue != NULL);

    /* Register with FreeRTOS queue registry for debugger visibility */
    vQueueAddToRegistry(xSensorQueue, "SensorQ");

    /* ------------------------------------------------------------------
     * Log queue: any task → LoggerTask.
     * Elements are fixed-size char arrays (LOG_MAX_MSG_LEN bytes).
     * ------------------------------------------------------------------ */
    xLogQueue = xQueueCreate(LOG_QUEUE_DEPTH, LOG_MAX_MSG_LEN);
    configASSERT(xLogQueue != NULL);
    vQueueAddToRegistry(xLogQueue, "LogQ");

    /* ------------------------------------------------------------------
     * Orientation mutex: priority inheritance enabled (xSemaphoreCreateMutex).
     * This prevents priority inversion — if a low-priority task holds the
     * mutex, its priority is temporarily raised to that of the waiting
     * high-priority task until the mutex is released.
     * ------------------------------------------------------------------ */
    xOrientationMutex = xSemaphoreCreateMutex();
    configASSERT(xOrientationMutex != NULL);
    vQueueAddToRegistry(xOrientationMutex, "OrientMtx");

    LOG_INFO("IPC", "All IPC objects created: 2 queues, 1 mutex");
    LOG_INFO("IPC", "SensorQ depth=%u, LogQ depth=%u",
             SENSOR_QUEUE_DEPTH, LOG_QUEUE_DEPTH);
}
