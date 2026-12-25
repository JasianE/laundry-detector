#pragma once

#include <stddef.h>
#include <stdint.h>

/* STM32F4 USART registers. */
struct stm32f4_usart {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
};

_Static_assert(offsetof(struct stm32f4_usart, CR1) == 0x0CU, "USART layout");

#define STM32F4_USART2 ((struct stm32f4_usart *)(uintptr_t)0x40004400UL)

#define STM32F4_USART_SR_TXE (1UL << 7)  /* DR ready for the next byte */
#define STM32F4_USART_CR1_TE (1UL << 3)  /* Transmitter enable */
#define STM32F4_USART_CR1_UE (1UL << 13) /* USART enable */
