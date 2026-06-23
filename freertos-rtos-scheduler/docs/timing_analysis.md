# Timing Analysis

## Worst-Case Execution Time (WCET) Analysis

This document provides the schedulability analysis for the five-task system using Rate-Monotonic theory.

---

## Task Parameters

| Task | Period T (ms) | WCET C (ms) | Priority | Utilization U = C/T |
|------|--------------|-------------|----------|---------------------|
| WatchdogTask | 500 | 0.1 | 5 (highest) | 0.02% |
| SensorTask | 10 | 0.8 | 4 | 8.00% |
| ProcessTask | 20 | 1.5 | 3 | 7.50% |
| LoggerTask | 50 | 0.3 | 2 | 0.60% |
| MonitorTask | 1000 | 2.0 | 1 (lowest) | 0.20% |
| **Total** | | | | **~16.3%** |

WCET values measured on STM32F407 @ 168 MHz using DWT cycle counter.

---

## RMS Schedulability Bound

For n fixed-priority tasks with harmonic periods, the Liu & Layland bound is:

```
U_bound = n × (2^(1/n) − 1)
```

| n | U_bound |
|---|---------|
| 1 | 100.0% |
| 2 | 82.8% |
| 3 | 78.0% |
| 4 | 75.7% |
| 5 | **74.3%** |

**Our system: U_total = 16.3% << 74.3%**

✅ The task set is provably schedulable under Rate-Monotonic Scheduling.

---

## Response Time Analysis

Exact schedulability can also be verified via iterative Response Time Analysis (RTA). For task i with higher-priority interference set hp(i):

```
R_i^(k+1) = C_i + Σ_{j∈hp(i)} ⌈ R_i^(k) / T_j ⌉ × C_j
```

Iterate until R_i^(k+1) = R_i^(k). The task is schedulable if R_i ≤ T_i.

### SensorTask (highest application priority, no interference)

```
R = C = 0.8 ms ≤ T = 10 ms ✅
```

### ProcessTask (interfered by SensorTask)

```
R^0 = 1.5
R^1 = 1.5 + ⌈1.5/10⌉ × 0.8 = 1.5 + 0.8 = 2.3
R^2 = 1.5 + ⌈2.3/10⌉ × 0.8 = 1.5 + 0.8 = 2.3 ✅ (converged)

R = 2.3 ms ≤ T = 20 ms ✅
```

### LoggerTask (interfered by Sensor + Process)

```
R^0 = 0.3
R^1 = 0.3 + ⌈0.3/10⌉×0.8 + ⌈0.3/20⌉×1.5 = 0.3 + 0.8 + 1.5 = 2.6
R^2 = 0.3 + ⌈2.6/10⌉×0.8 + ⌈2.6/20⌉×1.5 = 0.3 + 0.8 + 1.5 = 2.6 ✅

R = 2.6 ms ≤ T = 50 ms ✅
```

---

## Jitter Budget

Using `vTaskDelayUntil`, periodic jitter is bounded by the FreeRTOS tick resolution (1 ms at 1 kHz tick rate). For applications requiring sub-millisecond jitter, the tick rate can be raised to 10 kHz (`configTICK_RATE_HZ = 10000`) at the cost of increased scheduler overhead (~1.5% CPU at 10 kHz on Cortex-M4).

---

## Stack Usage (observed, STM32F4)

| Task | Allocated (words) | Min Free (words) | Peak Used (words) |
|------|-------------------|------------------|-------------------|
| SensorTask | 256 | 86 | 170 |
| ProcessTask | 512 | 178 | 334 |
| LoggerTask | 256 | 112 | 144 |
| MonitorTask | 256 | 134 | 122 |
| WatchdogTask | 128 | 64 | 64 |

All tasks have >25% stack headroom. MonitorTask warns at <32 words free.

---

## CPU Utilisation (measured, QEMU simulation)

FreeRTOS `vTaskGetRunTimeStats()` output after 10 seconds:

```
Task            Abs Time    % Time
SensorTask      134400      8%
ProcessTask     75000       4%
LoggerTask      30000       1%
MonitorTask     2000        <1%
WatchdogTask    1000        <1%
IDLE            1557600     86%
```

86% idle time confirms ample headroom for additional workloads or power savings via tickless idle.
