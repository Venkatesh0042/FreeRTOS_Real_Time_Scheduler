#ifndef SCHEDULER_H
#define SCHEDULER_H

/**
 * @file scheduler.h
 * @brief Task function prototypes and task handle declarations.
 */

#include "FreeRTOS.h"
#include "task.h"

/* =========================================================================
 * Task handles — accessible globally for watchdog / monitor queries
 * ========================================================================= */
extern TaskHandle_t xSensorTaskHandle;
extern TaskHandle_t xProcessTaskHandle;
extern TaskHandle_t xLoggerTaskHandle;
extern TaskHandle_t xMonitorTaskHandle;
extern TaskHandle_t xWatchdogTaskHandle;

/* =========================================================================
 * Task entry functions
 * ========================================================================= */
void vSensorTask(void *pvParameters);
void vProcessTask(void *pvParameters);
void vLoggerTask(void *pvParameters);
void vMonitorTask(void *pvParameters);
void vWatchdogTask(void *pvParameters);

#endif /* SCHEDULER_H */
