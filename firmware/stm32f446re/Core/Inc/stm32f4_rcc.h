#pragma once

#include <stddef.h>
#include <stdint.h>

/* STM32F4 RCC registers through the APB peripheral clock-enable registers. */
struct stm32f4_rcc {
    volatile uint32_t CR;
    volatile uint32_t PLLCFGR;
    volatile uint32_t CFGR;
    volatile uint32_t CIR;
    volatile uint32_t AHB1RSTR;
    volatile uint32_t AHB2RSTR;
    volatile uint32_t AHB3RSTR;
    volatile uint32_t RESERVED0;
    volatile uint32_t APB1RSTR;
    volatile uint32_t APB2RSTR;
    volatile uint32_t RESERVED1[2];
    volatile uint32_t AHB1ENR;
    volatile uint32_t AHB2ENR;
    volatile uint32_t AHB3ENR;
    volatile uint32_t RESERVED2;
    volatile uint32_t APB1ENR;
    volatile uint32_t APB2ENR;
};

_Static_assert(offsetof(struct stm32f4_rcc, AHB1ENR) == 0x30U, "RCC layout");
_Static_assert(offsetof(struct stm32f4_rcc, APB1ENR) == 0x40U, "RCC layout");

#define STM32F4_RCC_APB1ENR_USART2EN (1UL << 17)
#define STM32F4_RCC_APB1ENR_I2C1EN   (1UL << 21)

#define STM32F4_RCC ((struct stm32f4_rcc *)(uintptr_t)0x40023800UL)
