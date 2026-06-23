/*
 * STM32F407VG.ld — Linker script for STM32F407VGTx
 *
 * Memory map:
 *   FLASH : 0x08000000 — 1 MB  (code + rodata)
 *   RAM   : 0x20000000 — 128 KB (stack, heap, .data, .bss)
 *   CCM   : 0x10000000 — 64 KB  (Core-Coupled Memory — zero-wait-state)
 *
 * FreeRTOS heap (heap_4): placed in RAM via configTOTAL_HEAP_SIZE.
 * CCM can be used for time-critical task stacks — assign manually.
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
    CCM   (rwx) : ORIGIN = 0x10000000, LENGTH = 64K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);   /* Top of stack */
_Min_Heap_Size  = 0x8000;              /* 32 KB — matches configTOTAL_HEAP_SIZE */
_Min_Stack_Size = 0x1000;              /* 4 KB minimum main stack */

SECTIONS
{
    /* ------------------------------------------------------------------ */
    /* Vector table + code                                                 */
    /* ------------------------------------------------------------------ */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } >FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.glue_7)
        *(.glue_7t)
        *(.eh_frame)

        KEEP(*(.init))
        KEEP(*(.fini))

        . = ALIGN(4);
        _etext = .;
    } >FLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } >FLASH

    /* ARM exception unwinding */
    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
    .ARM        : { __exidx_start = .; *(.ARM.exidx*); __exidx_end = .; } >FLASH

    .preinit_array :
    {
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);
    } >FLASH

    .init_array :
    {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);
    } >FLASH

    .fini_array :
    {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array*))
        PROVIDE_HIDDEN(__fini_array_end = .);
    } >FLASH

    /* ------------------------------------------------------------------ */
    /* Initialised data (copied from FLASH to RAM at startup)             */
    /* ------------------------------------------------------------------ */
    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } >RAM AT>FLASH

    /* ------------------------------------------------------------------ */
    /* Uninitialised data (zeroed at startup)                             */
    /* ------------------------------------------------------------------ */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        __bss_end__ = _ebss;
    } >RAM

    /* ------------------------------------------------------------------ */
    /* Heap + stack sanity check                                          */
    /* ------------------------------------------------------------------ */
    ._user_heap_stack :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Heap_Size;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } >RAM

    /* ------------------------------------------------------------------ */
    /* CCM — place time-critical data here manually with __attribute__    */
    /* e.g. __attribute__((section(".ccmram")))                           */
    /* ------------------------------------------------------------------ */
    .ccmram (NOLOAD) :
    {
        . = ALIGN(4);
        _sccmram = .;
        *(.ccmram)
        *(.ccmram*)
        . = ALIGN(4);
        _eccmram = .;
    } >CCM

    /* Discard unused sections */
    /DISCARD/ :
    {
        libc.a(*)
        libm.a(*)
        libgcc.a(*)
    }

    .ARM.attributes 0 : { *(.ARM.attributes) }
}
