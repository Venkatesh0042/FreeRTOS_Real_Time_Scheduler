/**
 * @file scheduler.c
 * @brief Task implementations for the FreeRTOS real-time scheduler demo.
 *
 * Implements a simulated IMU sensor fusion pipeline:
 *
 *   SensorTask  → acquires accelerometer + gyroscope data every 10 ms
 *   ProcessTask → fuses sensor data into orientation every 20 ms
 *   LoggerTask  → flushes UART ring buffer every 50 ms
 *   MonitorTask → reports per-task runtime stats every 1000 ms
 *   WatchdogTask→ verifies all tasks are alive every 500 ms
 *
 * Scheduling model: Rate-Monotonic (priority ∝ 1/period).
 * All periodic tasks use vTaskDelayUntil() for jitter-free wakeup.
 */

#include <stdint.h>
#include <string.h>
#include <math.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "config.h"
#include "scheduler.h"
#include "ipc.h"
#include "monitor.h"
#include "watchdog.h"
#include "logger.h"

/* =========================================================================
 * Task handle definitions
 * ========================================================================= */
TaskHandle_t xSensorTaskHandle   = NULL;
TaskHandle_t xProcessTaskHandle  = NULL;
TaskHandle_t xLoggerTaskHandle   = NULL;
TaskHandle_t xMonitorTaskHandle  = NULL;
TaskHandle_t xWatchdogTaskHandle = NULL;

/* =========================================================================
 * Internal types
 * ========================================================================= */

/** Raw IMU reading placed on the sensor queue */
typedef struct {
    float accel_x, accel_y, accel_z;   /* m/s²  */
    float gyro_x,  gyro_y,  gyro_z;    /* rad/s */
    TickType_t timestamp;               /* FreeRTOS ticks at capture time */
} SensorReading_t;

/** Fused orientation produced by ProcessTask */
typedef struct {
    float heading_deg;
    float pitch_deg;
    float roll_deg;
    uint32_t sequence;
} Orientation_t;

/* =========================================================================
 * Static / file-scope state
 * ========================================================================= */
static Orientation_t s_last_orientation;
static uint32_t      s_fusion_sequence = 0;

/* =========================================================================
 * Simulated IMU driver stub
 * (replace with real SPI/I2C reads in production)
 * ========================================================================= */
static void imu_read(SensorReading_t *out)
{
#if ENABLE_QEMU_STUB
    /* Simulate gentle constant gravity + small noise */
    static float t = 0.0f;
    t += 0.01f;

    out->accel_x =  0.05f * sinf(t);
    out->accel_y = -9.81f + 0.02f * cosf(t * 1.3f);
    out->accel_z =  0.03f * sinf(t * 0.7f);

    out->gyro_x  =  0.001f * cosf(t);
    out->gyro_y  = -0.002f + 0.001f * sinf(t * 2.0f);
    out->gyro_z  =  0.001f * cosf(t * 0.5f);
#else
    /* TODO: Replace with MPU-6050 / ICM-42688 SPI driver call */
    (void)out;
#endif
    out->timestamp = xTaskGetTickCount();
}

/* =========================================================================
 * Complementary filter — simple orientation fusion
 * In production: replace with Madgwick / Mahony filter
 * ========================================================================= */
#define ALPHA           0.98f   /* Gyro weight in complementary filter */
#define DT_S            (PERIOD_PROCESS_MS / 1000.0f)

static void complementary_filter(const SensorReading_t *imu,
                                  Orientation_t *orient)
{
    /* Accel-derived pitch and roll (degrees) */
    float accel_pitch = atan2f(-imu->accel_x,
                                sqrtf(imu->accel_y * imu->accel_y +
                                      imu->accel_z * imu->accel_z))
                        * (180.0f / 3.14159265f);

    float accel_roll  = atan2f(imu->accel_y, imu->accel_z)
                        * (180.0f / 3.14159265f);

    /* Gyro integration */
    float gyro_pitch = orient->pitch_deg + imu->gyro_x * DT_S * (180.0f / 3.14159265f);
    float gyro_roll  = orient->roll_deg  + imu->gyro_y * DT_S * (180.0f / 3.14159265f);

    /* Complementary blend */
    orient->pitch_deg = ALPHA * gyro_pitch + (1.0f - ALPHA) * accel_pitch;
    orient->roll_deg  = ALPHA * gyro_roll  + (1.0f - ALPHA) * accel_roll;

    /* Heading from gyro Z integration (no magnetometer correction here) */
    orient->heading_deg += imu->gyro_z * DT_S * (180.0f / 3.14159265f);
    if (orient->heading_deg >  360.0f) orient->heading_deg -= 360.0f;
    if (orient->heading_deg <  0.0f)   orient->heading_deg += 360.0f;

    orient->sequence = ++s_fusion_sequence;
}

/* =========================================================================
 * TASK 1 — SensorTask (Priority 4, Period 10 ms)
 *
 * Acquires IMU data and posts it to xSensorQueue.
 * Uses vTaskDelayUntil for period-accurate (jitter-free) wakeup.
 * ========================================================================= */
void vSensorTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(PERIOD_SENSOR_MS);

    SensorReading_t reading;

    LOG_INFO("SENSOR", "SensorTask started. Period=%u ms, Priority=%u",
             PERIOD_SENSOR_MS, PRIORITY_SENSOR);

    for (;;)
    {
        /* ---- Record absolute start time for deadline checking ---- */
        TickType_t t_start = xTaskGetTickCount();

        /* ---- Acquire IMU data ---- */
        imu_read(&reading);

        /* ---- Post to processing queue (non-blocking: drop on full) ---- */
        if (xQueueSend(xSensorQueue, &reading, 0) != pdTRUE)
        {
            LOG_WARN("SENSOR", "Queue full — sample dropped at tick %lu",
                     (unsigned long)reading.timestamp);
            monitor_record_queue_drop(TASK_ID_SENSOR);
        }

        LOG_DEBUG("SENSOR",
                  "Accel=(%.2f, %.2f, %.2f) Gyro=(%.3f, %.3f, %.3f)",
                  reading.accel_x, reading.accel_y, reading.accel_z,
                  reading.gyro_x,  reading.gyro_y,  reading.gyro_z);

        /* ---- Update stats ---- */
        monitor_task_complete(TASK_ID_SENSOR, t_start, xTaskGetTickCount());

        /* ---- Kick watchdog ---- */
        watchdog_kick(TASK_ID_SENSOR);

        /* ---- Precise periodic delay (vTaskDelayUntil avoids drift) ---- */
        vTaskDelayUntil(&xLastWakeTime, xPeriod);
    }
}

/* =========================================================================
 * TASK 2 — ProcessTask (Priority 3, Period 20 ms)
 *
 * Consumes sensor readings from xSensorQueue and runs orientation fusion.
 * Writes result to shared orientation buffer protected by a mutex.
 * ========================================================================= */
void vProcessTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(PERIOD_PROCESS_MS);

    SensorReading_t reading;
    memset(&s_last_orientation, 0, sizeof(s_last_orientation));

    LOG_INFO("PROCESS", "ProcessTask started. Period=%u ms, Priority=%u",
             PERIOD_PROCESS_MS, PRIORITY_PROCESS);

    for (;;)
    {
        TickType_t t_start = xTaskGetTickCount();

        /* ---- Drain all available sensor readings this period ---- */
        uint32_t samples_fused = 0;
        while (xQueueReceive(xSensorQueue, &reading, 0) == pdTRUE)
        {
            /* Acquire mutex (priority inheritance enabled) */
            if (xSemaphoreTake(xOrientationMutex,
                               pdMS_TO_TICKS(WCET_PROCESS_MS)) == pdTRUE)
            {
                complementary_filter(&reading, &s_last_orientation);
                xSemaphoreGive(xOrientationMutex);
                samples_fused++;
            }
            else
            {
                LOG_WARN("PROCESS", "Mutex timeout — fusion skipped");
            }
        }

        if (samples_fused > 0)
        {
            LOG_DEBUG("PROCESS",
                      "Fusion #%lu: H=%.1f° P=%.1f° R=%.1f° (%lu samples)",
                      (unsigned long)s_last_orientation.sequence,
                      s_last_orientation.heading_deg,
                      s_last_orientation.pitch_deg,
                      s_last_orientation.roll_deg,
                      (unsigned long)samples_fused);
        }

        monitor_task_complete(TASK_ID_PROCESS, t_start, xTaskGetTickCount());
        watchdog_kick(TASK_ID_PROCESS);

        vTaskDelayUntil(&xLastWakeTime, xPeriod);
    }
}

/* =========================================================================
 * TASK 3 — LoggerTask (Priority 2, Period 50 ms)
 *
 * Flushes the UART ring buffer. Decouples logging from task execution —
 * tasks enqueue log strings without blocking on UART.
 * ========================================================================= */
void vLoggerTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(PERIOD_LOGGER_MS);

    LOG_INFO("LOGGER", "LoggerTask started. Period=%u ms, Priority=%u",
             PERIOD_LOGGER_MS, PRIORITY_LOGGER);

    for (;;)
    {
        TickType_t t_start = xTaskGetTickCount();

        logger_flush();   /* Drain ring buffer → UART TX */

        monitor_task_complete(TASK_ID_LOGGER, t_start, xTaskGetTickCount());
        watchdog_kick(TASK_ID_LOGGER);

        vTaskDelayUntil(&xLastWakeTime, xPeriod);
    }
}

/* =========================================================================
 * TASK 4 — MonitorTask (Priority 1, Period 1000 ms)
 *
 * Prints per-task statistics:
 *   - Run count, deadline misses, queue drops
 *   - Stack high-water mark (min free stack bytes)
 *   - FreeRTOS runtime CPU utilisation
 * ========================================================================= */
void vMonitorTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(PERIOD_MONITOR_MS);

    LOG_INFO("MONITOR", "MonitorTask started. Period=%u ms, Priority=%u",
             PERIOD_MONITOR_MS, PRIORITY_MONITOR);

    for (;;)
    {
        vTaskDelayUntil(&xLastWakeTime, xPeriod);

        monitor_print_stats();

#if ENABLE_STACK_WATERMARK
        /* Stack watermark check for all tasks */
        struct {
            TaskHandle_t  handle;
            const char   *name;
        } tasks[] = {
            { xSensorTaskHandle,   "SensorTask"   },
            { xProcessTaskHandle,  "ProcessTask"  },
            { xLoggerTaskHandle,   "LoggerTask"   },
            { xMonitorTaskHandle,  "MonitorTask"  },
            { xWatchdogTaskHandle, "WatchdogTask" },
        };

        for (int i = 0; i < 5; i++)
        {
            UBaseType_t watermark = uxTaskGetStackHighWaterMark(tasks[i].handle);
            LOG_INFO("STACK", "%-14s free_words=%u (%u bytes)",
                     tasks[i].name, (unsigned)watermark,
                     (unsigned)(watermark * sizeof(StackType_t)));

            if (watermark < 32)
            {
                LOG_WARN("STACK", "LOW STACK WARNING: %s", tasks[i].name);
            }
        }
#endif
    }
}

/* =========================================================================
 * TASK 5 — WatchdogTask (Priority 5 — highest, Period 500 ms)
 *
 * Each monitored task must call watchdog_kick() within WATCHDOG_TIMEOUT_MS.
 * If any task misses its kick, WatchdogTask logs the failure and could
 * trigger a system reset (NVIC_SystemReset) in production.
 * ========================================================================= */
void vWatchdogTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(PERIOD_WATCHDOG_MS);

    LOG_INFO("WDT", "WatchdogTask started. Timeout=%u ms, Priority=%u",
             WATCHDOG_TIMEOUT_MS, PRIORITY_WATCHDOG);

    for (;;)
    {
        vTaskDelayUntil(&xLastWakeTime, xPeriod);

        watchdog_check_all();   /* Logs any tasks that missed their kick */
    }
}
