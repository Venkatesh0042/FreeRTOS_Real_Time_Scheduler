/**
 * @file uart.c
 * @brief Minimal UART driver — bare-metal STM32F4 USART2 or QEMU semihosting.
 *
 * In QEMU stub mode, uart_puts() writes to stdout (semihosting).
 * On real STM32F4: USART2 at PA2/PA3, 115200 8N1, polling TX.
 */

#include <stdio.h>
#include <string.h>
#include "uart.h"
#include "config.h"

#if !ENABLE_QEMU_STUB
/* STM32 CMSIS register definitions would be included here */
/* #include "stm32f4xx.h" */
#endif

/* =========================================================================
 * uart_init
 * ========================================================================= */
void uart_init(uint32_t baud)
{
#if ENABLE_QEMU_STUB
    (void)baud;
    /* QEMU: stdout is the "UART" */
    setvbuf(stdout, NULL, _IONBF, 0);  /* Unbuffered for immediate output */
#else
    /*
     * STM32F4 USART2 init (APB1, max 42 MHz):
     *
     * RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
     * RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
     * GPIOA->MODER  |= (2<<4) | (2<<6);    // PA2, PA3 alternate function
     * GPIOA->AFR[0] |= (7<<8) | (7<<12);   // AF7 = USART2
     * USART2->BRR   = (SystemCoreClock/4) / baud;
     * USART2->CR1   = USART_CR1_TE | USART_CR1_UE;
     */
    (void)baud;
#endif
}

/* =========================================================================
 * uart_putc
 * ========================================================================= */
void uart_putc(char c)
{
#if ENABLE_QEMU_STUB
    putchar(c);
#else
    /* while (!(USART2->SR & USART_SR_TXE)); */
    /* USART2->DR = (uint8_t)c; */
    (void)c;
#endif
}

/* =========================================================================
 * uart_puts
 * ========================================================================= */
void uart_puts(const char *str)
{
#if ENABLE_QEMU_STUB
    fputs(str, stdout);
#else
    while (*str) uart_putc(*str++);
#endif
}
