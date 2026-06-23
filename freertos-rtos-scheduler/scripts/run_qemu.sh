#!/usr/bin/env bash
# scripts/run_qemu.sh
# Run the FreeRTOS scheduler on QEMU (STM32F4 emulation via mps2-an386)
# No hardware required.
#
# Requirements:
#   sudo apt install qemu-system-arm
#
# Usage:
#   ./scripts/run_qemu.sh [ELF_PATH]
#
# Press Ctrl+A then X to exit QEMU.

set -euo pipefail

ELF="${1:-build-qemu/freertos-rtos-scheduler}"

if [[ ! -f "$ELF" ]]; then
    echo "[ERROR] ELF not found: $ELF"
    echo "        Run: cmake -B build-qemu -DENABLE_QEMU=ON && cmake --build build-qemu"
    exit 1
fi

echo "=========================================="
echo " FreeRTOS Real-Time Scheduler"
echo " Target : QEMU mps2-an386 (Cortex-M4)"
echo " ELF    : $ELF"
echo " Exit   : Ctrl+A then X"
echo "=========================================="
echo ""

# mps2-an386 = ARM MPS2 board with Cortex-M4 — closest QEMU match for STM32F4
# -nographic  = use stdio as UART (maps to semihosting output)
# -semihosting= enable ARM semihosting for printf to stdout
qemu-system-arm \
    -machine mps2-an386 \
    -cpu cortex-m4 \
    -kernel "$ELF" \
    -nographic \
    -semihosting \
    -semihosting-config enable=on,target=native

echo ""
echo "[INFO] QEMU session ended."
