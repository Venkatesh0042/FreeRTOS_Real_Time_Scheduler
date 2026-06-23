# Architecture & Design Decisions

## Overview

This document explains the key design decisions in the FreeRTOS Real-Time Scheduler project and the engineering reasoning behind them. These decisions reflect patterns used in production embedded systems at companies building real-time SoC firmware (modems, DSPs, connectivity chips).

---

## 1. Rate-Monotonic Scheduling (RMS)

### What
Tasks are assigned fixed priorities based on their periods. The shorter the period, the higher the priority.

### Why
RMS is **optimal** among fixed-priority scheduling algorithms — if any fixed-priority assignment can make a task set schedulable, RMS can too (Liu & Layland, 1973). It is the industry-standard approach for static real-time systems.

### Schedulability proof (this project)

Using the RMS utilisation bound: **U ≤ n(2^(1/n) − 1)**

For n=5 tasks, bound = **74.3%**. Our system total = ~16.3%. We have significant headroom.

This analysis is in `docs/timing_analysis.md`.

---

## 2. `vTaskDelayUntil` over `vTaskDelay`

```c
/* WRONG — drift accumulates every period */
vTaskDelay(pdMS_TO_TICKS(10));

/* CORRECT — wakeup is absolute, not relative to current time */
vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10));
```

`vTaskDelay` delays relative to when the call is made. If a task takes 2 ms to run, it wakes 12 ms after it last woke — the period drifts by 2 ms every cycle. Over 1000 cycles, the accumulated error is 2 seconds.

`vTaskDelayUntil` maintains an absolute wakeup time. The task always wakes at exactly T0 + N×period regardless of execution time (as long as the task completes before its next period).

---

## 3. Priority Inheritance Mutex for Shared Orientation Buffer

The orientation buffer is written by `ProcessTask` (priority 3) and could be read by lower-priority tasks. Using `xSemaphoreCreateMutex()` enables FreeRTOS priority inheritance:

> If a high-priority task blocks on a mutex held by a low-priority task, the low-priority task temporarily inherits the high-priority task's priority until it releases the mutex.

Without this: **priority inversion** — a medium-priority task could preempt the low-priority mutex holder, indefinitely blocking the high-priority waiter. This is what crashed the Mars Pathfinder rover in 1997.

---

## 4. Queue-Based IPC over Shared Memory

Data flows from SensorTask to ProcessTask via `xSensorQueue`, not a shared global struct.

**Benefits:**
- **Ownership transfer** — once enqueued, SensorTask can overwrite its local buffer safely
- **No explicit locking at the data level** — queue handles thread safety internally
- **Back-pressure signalling** — if queue is full, SensorTask gets an immediate `pdFALSE` return and can log/count the drop, rather than silently overwriting data
- **Decoupling** — the producer and consumer run at different rates (10 ms vs 20 ms). The queue absorbs the timing mismatch

This mirrors how Qualcomm's inter-processor communication (IPC) works on modem/application processor boundaries via shared ring buffers and doorbell interrupts.

---

## 5. Software Watchdog Pattern

Each task calls `watchdog_kick()` after completing its work. The WatchdogTask (highest priority) checks all kicks every 500 ms. If a task misses its kick deadline, the system logs an error and would reset via `NVIC_SystemReset()` in production.

This is a **two-layer liveness check**:
1. FreeRTOS stack overflow detection (configCHECK_FOR_STACK_OVERFLOW=2)
2. Application-level watchdog for task hangs (blocked on resource, infinite loop, deadlock)

In safety-critical systems (ISO 26262 ASIL-B/C, IEC 61508 SIL-2), a hardware watchdog timer (IWDG on STM32) would add a third layer that resets the chip if even the WatchdogTask hangs.

---

## 6. Non-Blocking Logger

Tasks never block on UART — they call `logger_enqueue()` which posts to `xLogQueue` with zero timeout. `LoggerTask` flushes the queue to UART every 50 ms.

**Why this matters for real-time systems:**  
UART at 115200 baud can transmit ~11,500 bytes/second. A 128-byte log message takes ~11 ms to transmit — longer than the SensorTask period. If logging were synchronous, it would destroy timing guarantees.

The queue depth of 16 × 128 bytes = 2 KB of log buffering. If LoggerTask misses a flush cycle, the next cycle drains the backlog.

---

## 7. Tickless Idle

With `configUSE_TICKLESS_IDLE=1`, the FreeRTOS port suppresses the SysTick interrupt when no tasks are ready, allowing the CPU to enter **WFI** (Wait For Interrupt) sleep. The port calculates how long the system will sleep and programs a wakeup timer.

**Impact:** On an STM32F4 running at 168 MHz, active current draw is ~100 mA. In WFI with peripheral clocks active, this drops to ~10-20 mA. With full Stop mode (peripheral clocks gated), it drops to ~300 µA.

For battery-powered IoT devices, this is the difference between a 2-day and a 2-month battery life.

---

## 8. DWT Cycle Counter for Run-Time Stats

FreeRTOS run-time stats require a timer faster than the tick rate. The ARM DWT (Data Watchpoint and Trace) unit provides a free-running 32-bit cycle counter at CPU clock speed (168 MHz = 5.95 ns resolution). No additional hardware timer is consumed.

Resolution: 5.95 ns. Wrap period: ~25.6 seconds. Sufficient for profiling periodic tasks with ms-range periods.
