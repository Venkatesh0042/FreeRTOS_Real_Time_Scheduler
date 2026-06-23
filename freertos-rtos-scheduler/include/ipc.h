#ifndef IPC_H
#define IPC_H

/**
 * @file ipc.h
 * @brief Shared IPC object handles — queues, semaphores, mutexes.
 *
 * All objects created once in ipc_init() at startup.
 * Tasks #include this header to access handles directly.
 */

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

/* =========================================================================
 * Queue handles
 * ========================================================================= */

/** Sensor → Process pipeline queue. Holds SensorReading_t items. */
extern QueueHandle_t xSensorQueue;

/** Task → Logger queue. Holds log message strings. */
extern QueueHandle_t xLogQueue;

/* =========================================================================
 * Mutex handles
 * ========================================================================= */

/**
 * Protects the shared orientation buffer in scheduler.c.
 * Created with xSemaphoreCreateMutex() → priority inheritance enabled.
 */
extern SemaphoreHandle_t xOrientationMutex;

/* =========================================================================
 * Initialisation
 * ========================================================================= */
void ipc_init(void);

#endif /* IPC_H */
