#ifndef WATCHDOG_H
#define WATCHDOG_H

/**
 * @file watchdog.h
 * @brief Software watchdog — tasks must kick periodically or be flagged.
 */

#include <stdint.h>
#include "monitor.h"   /* reuse TaskId_t */

void watchdog_kick(TaskId_t task_id);
void watchdog_check_all(void);

#endif /* WATCHDOG_H */
