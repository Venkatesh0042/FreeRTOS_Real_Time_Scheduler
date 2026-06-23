#!/usr/bin/env bash
# scripts/flash_stm32.sh
# Flash firmware to STM32F4 Discovery board via OpenOCD + ST-Link
#
# Requirements:
#   sudo apt install openocd
#   STM32F4 Discovery board connected via USB
#
# Usage:
#   ./scripts/flash_stm32.sh [ELF_PATH]

set -euo pipefail

ELF="${1:-build-arm/freertos-rtos-scheduler}"

if [[ ! -f "$ELF" ]]; then
    echo "[ERROR] ELF not found: $ELF"
    echo "        Run: cmake -B build-arm -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake -DENABLE_QEMU=OFF"
    echo "             cmake --build build-arm"
    exit 1
fi

echo "=========================================="
echo " Flashing STM32F4 Discovery"
echo " ELF : $ELF"
echo "=========================================="

openocd \
    -f interface/stlink.cfg \
    -f target/stm32f4x.cfg \
    -c "program $ELF verify reset exit"

echo "[OK] Flash complete. Board is running."
echo ""
echo "To view UART output (115200 8N1):"
echo "  minicom -D /dev/ttyACM0 -b 115200"
echo "  or: screen /dev/ttyACM0 115200"
