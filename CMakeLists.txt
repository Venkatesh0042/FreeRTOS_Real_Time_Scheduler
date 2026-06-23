cmake_minimum_required(VERSION 3.20)

# ============================================================================
# Project
# ============================================================================
project(freertos-rtos-scheduler
    VERSION     1.0.0
    DESCRIPTION "FreeRTOS Real-Time Scheduler — STM32F4 / QEMU"
    LANGUAGES   C ASM
)

# ============================================================================
# Options
# ============================================================================
option(ENABLE_QEMU   "Build for QEMU (host simulation, no HW required)" ON)
option(ENABLE_TESTS  "Build unit tests (Unity framework, host GCC)"     OFF)
option(ENABLE_LTO    "Enable link-time optimisation"                    OFF)

# ============================================================================
# Toolchain guard
# ============================================================================
if(NOT ENABLE_QEMU AND NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "For real hardware, use: cmake -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake")
endif()

# ============================================================================
# Compile flags
# ============================================================================
set(COMMON_FLAGS
    -Wall
    -Wextra
    -Wshadow
    -Wdouble-promotion
    -Wformat=2
    -ffunction-sections
    -fdata-sections
    -fno-common
)

if(ENABLE_QEMU)
    # Host x86 build for QEMU / simulation
    add_compile_options(${COMMON_FLAGS} -DENABLE_QEMU_STUB=1 -g3)
    add_link_options(-Wl,--gc-sections)
else()
    # ARM Cortex-M4F cross-compilation
    set(MCU_FLAGS
        -mcpu=cortex-m4
        -mthumb
        -mfpu=fpv4-sp-d16
        -mfloat-abi=hard
    )
    add_compile_options(${COMMON_FLAGS} ${MCU_FLAGS}
        -DENABLE_QEMU_STUB=0
        -Os
        -g
        --specs=nano.specs
    )
    add_link_options(
        ${MCU_FLAGS}
        -T${CMAKE_SOURCE_DIR}/STM32F407VG.ld
        -Wl,--gc-sections
        -Wl,-Map=${PROJECT_NAME}.map
        --specs=nano.specs
        --specs=nosys.specs
        -lm
    )
endif()

if(ENABLE_LTO)
    add_compile_options(-flto)
    add_link_options(-flto)
endif()

# ============================================================================
# FreeRTOS kernel sources
# ============================================================================
set(FREERTOS_SOURCES
    freertos/tasks.c
    freertos/queue.c
    freertos/list.c
    freertos/timers.c
    freertos/event_groups.c
    freertos/stream_buffer.c
    freertos/portable/MemMang/heap_4.c
)

if(ENABLE_QEMU)
    # Use POSIX port for host simulation
    list(APPEND FREERTOS_SOURCES freertos/portable/ThirdParty/GCC/Posix/port.c)
    list(APPEND FREERTOS_SOURCES freertos/portable/ThirdParty/GCC/Posix/utils/wait_for_event.c)
else()
    # ARM Cortex-M4 GCC port
    list(APPEND FREERTOS_SOURCES freertos/portable/GCC/ARM_CM4F/port.c)
endif()

# ============================================================================
# Application sources
# ============================================================================
set(APP_SOURCES
    src/main.c
    src/scheduler.c
    src/ipc.c
    src/monitor.c
    src/watchdog.c
    src/logger.c
    src/power.c
    drivers/uart.c
    drivers/systick.c
)

# ============================================================================
# Include directories
# ============================================================================
set(INCLUDE_DIRS
    include
    freertos/include
    drivers
)

if(ENABLE_QEMU)
    list(APPEND INCLUDE_DIRS freertos/portable/ThirdParty/GCC/Posix)
else()
    list(APPEND INCLUDE_DIRS freertos/portable/GCC/ARM_CM4F)
endif()

# ============================================================================
# Main executable
# ============================================================================
add_executable(${PROJECT_NAME}
    ${APP_SOURCES}
    ${FREERTOS_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE ${INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} m)  # libm for sinf/atan2f

# ============================================================================
# Unit tests (compiled with host GCC, no FreeRTOS needed)
# ============================================================================
if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ============================================================================
# Post-build: size report and binary generation
# ============================================================================
if(NOT ENABLE_QEMU)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${PROJECT_NAME}>
        COMMAND ${CMAKE_OBJCOPY} -O binary
                $<TARGET_FILE:${PROJECT_NAME}>
                ${PROJECT_NAME}.bin
        COMMAND ${CMAKE_OBJCOPY} -O ihex
                $<TARGET_FILE:${PROJECT_NAME}>
                ${PROJECT_NAME}.hex
        COMMENT "Generating .bin and .hex"
    )
endif()

# ============================================================================
# Print configuration summary
# ============================================================================
message(STATUS "")
message(STATUS "=== FreeRTOS Scheduler Build Configuration ===")
message(STATUS "  Target    : ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "  QEMU mode : ${ENABLE_QEMU}")
message(STATUS "  Tests     : ${ENABLE_TESTS}")
message(STATUS "  LTO       : ${ENABLE_LTO}")
message(STATUS "==============================================")
message(STATUS "")
