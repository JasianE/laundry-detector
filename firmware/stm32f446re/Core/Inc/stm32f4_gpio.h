#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "stm32f4_rcc.h"

struct stm32f4_gpio {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR[2];
};

enum stm32f4_gpio_mode {
    STM32F4_GPIO_INPUT = 0U,
    STM32F4_GPIO_OUTPUT = 1U,
    STM32F4_GPIO_ALTERNATE = 2U,
    STM32F4_GPIO_ANALOG = 3U,
};

#define STM32F4_GPIO_PORT_COUNT 8U
#define STM32F4_GPIO_PORT(bank) \
    ((struct stm32f4_gpio *)(uintptr_t)(0x40020000UL + \
                                       (0x400UL * (uint32_t)(bank))))

/* GPIOA through GPIOH are enabled through RCC AHB1ENR on STM32F446. */
static inline bool stm32f4_gpio_enable_clock(uint8_t bank) {
    if (bank >= STM32F4_GPIO_PORT_COUNT) {
        return false;
    }

    STM32F4_RCC->AHB1ENR |= (1UL << bank);
    (void)STM32F4_RCC->AHB1ENR;
    return true;
}

static inline bool stm32f4_gpio_set_mode(uint8_t bank, uint8_t pin,
                                         enum stm32f4_gpio_mode mode) {
    if (bank >= STM32F4_GPIO_PORT_COUNT || pin > 15U) {
        return false;
    }

    struct stm32f4_gpio *const gpio = STM32F4_GPIO_PORT(bank);
    const uint32_t shift = (uint32_t)pin * 2U;
    gpio->MODER = (gpio->MODER & ~(3UL << shift)) | ((uint32_t)mode << shift);
    return true;
}
