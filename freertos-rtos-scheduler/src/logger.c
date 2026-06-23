/**
 * @file logger.c
 * @brief Non-blocking logger implementation.
 *
 * logger_enqueue(): formats message into a fixed-size buffer,
 *   then posts to xLogQueue. Non-blocking — drops if queue full.
 *
 * logger_flush(): called by LoggerTask; drains xLogQueue to UART.
 *
 * Thread safety: xLogQueue is thread-safe by FreeRTOS design.
 */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "config.h"
#include "logger.h"
#include "ipc.h"
#include "uart.h"

/* =========================================================================
 * logger_enqueue
 * ========================================================================= */
void logger_enqueue(const char *fmt, ...)
{
    char buf[LOG_MAX_MSG_LEN];

    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    /* Post to queue — non-blocking; drop if full */
    if (xLogQueue != NULL)
    {
        xQueueSend(xLogQueue, buf, 0);
    }
    else
    {
        /* Fallback before queue is initialised: direct UART write */
        uart_puts(buf);
    }
}

/* =========================================================================
 * logger_flush — called by LoggerTask every PERIOD_LOGGER_MS
 * ========================================================================= */
void logger_flush(void)
{
    char buf[LOG_MAX_MSG_LEN];

    /* Drain all available log messages */
    while (xQueueReceive(xLogQueue, buf, 0) == pdTRUE)
    {
        uart_puts(buf);
    }
}
