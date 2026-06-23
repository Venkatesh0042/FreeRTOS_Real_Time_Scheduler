#!/usr/bin/env bash
# scripts/init_repo.sh
# Run this once after cloning to:
#   1. Initialize git (if not already done)
#   2. Add FreeRTOS as a git submodule
#   3. Set up pre-commit hook for clang-format
#
# Usage:
#   chmod +x scripts/init_repo.sh
#   ./scripts/init_repo.sh

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

echo "=== FreeRTOS Scheduler — Repo Init ==="

# -------------------------------------------------------
# 1. Git init (if not already a repo)
# -------------------------------------------------------
if [[ ! -d ".git" ]]; then
    git init
    echo "[OK] git init"
fi

# -------------------------------------------------------
# 2. FreeRTOS as submodule (official Amazon mirror)
# -------------------------------------------------------
if [[ ! -f "freertos/tasks.c" ]]; then
    echo "[INFO] Adding FreeRTOS-Kernel as submodule..."
    git submodule add \
        https://github.com/FreeRTOS/FreeRTOS-Kernel.git \
        freertos
    git submodule update --init --recursive
    echo "[OK] FreeRTOS submodule added"
else
    echo "[SKIP] FreeRTOS already present"
fi

# -------------------------------------------------------
# 3. Unity test framework as submodule
# -------------------------------------------------------
if [[ ! -f "tests/unity/unity.c" ]]; then
    echo "[INFO] Adding Unity test framework..."
    git submodule add \
        https://github.com/ThrowTheSwitch/Unity.git \
        tests/unity
    echo "[OK] Unity submodule added"
    # Symlink unity.c/h into tests/ for simple include
    ln -sf unity/src/unity.c tests/unity.c
    ln -sf unity/src/unity.h tests/unity.h
    ln -sf unity/src/unity_internals.h tests/unity_internals.h
else
    echo "[SKIP] Unity already present"
fi

# -------------------------------------------------------
# 4. Pre-commit hook: clang-format check
# -------------------------------------------------------
HOOK=".git/hooks/pre-commit"
cat > "$HOOK" << 'EOF'
#!/usr/bin/env bash
# Pre-commit: fail if any C file needs reformatting
CHANGED=$(git diff --cached --name-only --diff-filter=ACM | grep -E '\.(c|h)$' || true)
if [[ -z "$CHANGED" ]]; then exit 0; fi

FAILED=0
for f in $CHANGED; do
    if ! clang-format --dry-run --Werror --style=file "$f" 2>/dev/null; then
        echo "[LINT] Needs formatting: $f"
        FAILED=1
    fi
done

if [[ $FAILED -ne 0 ]]; then
    echo ""
    echo "Run: clang-format -i src/*.c include/*.h drivers/*.c"
    exit 1
fi
EOF
chmod +x "$HOOK"
echo "[OK] Pre-commit hook installed"

# -------------------------------------------------------
# 5. Initial commit
# -------------------------------------------------------
git add -A
git commit -m "feat: initial FreeRTOS real-time scheduler implementation

- 5-task preemptive system: Sensor, Process, Logger, Monitor, Watchdog
- Rate-Monotonic priority assignment (RMS provably schedulable at 16.3% util)
- vTaskDelayUntil for jitter-free periodic scheduling
- Priority inheritance mutex (prevents priority inversion)
- Queue-based IPC: SensorTask → ProcessTask pipeline
- Deadline miss detection with per-task statistics
- Software watchdog with kick/check pattern
- Tickless idle for low-power operation (WFI on Cortex-M4)
- DWT cycle counter for sub-millisecond runtime profiling
- Non-blocking UART logger (ring-buffer queue)
- Unit tests (Unity framework, host-compiled, no hardware needed)
- GitHub Actions CI: QEMU build + ARM cross-compile + cppcheck + clang-format
- STM32F407 linker script, QEMU run script, OpenOCD flash script
- Full RMS schedulability proof in docs/timing_analysis.md" \
    2>/dev/null || true

echo ""
echo "=== Done! ==="
echo ""
echo "Next steps:"
echo "  git remote add origin https://github.com/YOURUSERNAME/freertos-rtos-scheduler.git"
echo "  git push -u origin main"
echo ""
echo "Build for QEMU:"
echo "  cmake -B build -DENABLE_QEMU=ON && cmake --build build"
echo "  ./scripts/run_qemu.sh"
