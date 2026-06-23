#ifndef LOGGER_H
#define LOGGER_H

/**
 * @file logger.h
 * @brief Lightweight, non-blocking task-safe UART logger.
 *
 * Log entries are enqueued into xLogQueue and flushed by LoggerTask.
 * This decouples logging from task execution — tasks never block on UART.
 *
 * Log levels: ERROR > WARN > INFO > DEBUG
 * Set LOG_LEVEL in config.h to filter output.
 */

#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

/* =========================================================================
 * Log levels
 * ========================================================================= */
#define LOG_LEVEL_DEBUG  0
#define LOG_LEVEL_INFO   1
#define LOG_LEVEL_WARN   2
#define LOG_LEVEL_ERROR  3

#ifndef LOG_LEVEL
#define LOG_LEVEL LOG_LEVEL_INFO
#endif

/* =========================================================================
 * Log macros — evaluate to nothing if level is below threshold
 * Format: [<tick_ms>] [<LEVEL>/<tag>] message
 * ========================================================================= */
#define _LOG(level_str, tag, fmt, ...)  \
    logger_enqueue("[%6lu] [" level_str "/" tag "] " fmt "\r\n", \
                   (unsigned long)pdTICKS_TO_MS(xTaskGetTickCount()), \
                   ##__VA_ARGS__)

#if LOG_LEVEL <= LOG_LEVEL_DEBUG
    #define LOG_DEBUG(tag, fmt, ...)  _LOG("DBG", tag, fmt, ##__VA_ARGS__)
#else
    #define LOG_DEBUG(tag, fmt, ...)  ((void)0)
#endif

#if LOG_LEVEL <= LOG_LEVEL_INFO
    #define LOG_INFO(tag, fmt, ...)   _LOG("INF", tag, fmt, ##__VA_ARGS__)
#else
    #define LOG_INFO(tag, fmt, ...)   ((void)0)
#endif

#if LOG_LEVEL <= LOG_LEVEL_WARN
    #define LOG_WARN(tag, fmt, ...)   _LOG("WRN", tag, fmt, ##__VA_ARGS__)
#else
    #define LOG_WARN(tag, fmt, ...)   ((void)0)
#endif

#define LOG_ERROR(tag, fmt, ...)  _LOG("ERR", tag, fmt, ##__VA_ARGS__)

/* =========================================================================
 * API
 * ========================================================================= */
void logger_enqueue(const char *fmt, ...);
void logger_flush(void);

#endif /* LOGGER_H */
