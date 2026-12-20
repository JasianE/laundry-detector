#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "stm32l5_rcc.h"

/* STM32L5 GPIO register layout and helpers. */
struct stm32l5_gpio {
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

enum stm32l5_gpio_mode {
    STM32L5_GPIO_INPUT = 0U,
    STM32L5_GPIO_OUTPUT = 1U,
    STM32L5_GPIO_ALTERNATE = 2U,
    STM32L5_GPIO_ANALOG = 3U,
};

#define STM32L5_GPIO_PORT_COUNT 8U
#define STM32L5_GPIO_PORT(bank) \
    ((struct stm32l5_gpio *)(uintptr_t)(0x42020000UL + \
                                       (0x400UL * (uint32_t)(bank))))

/* Enable GPIOA through GPIOH clocks. Returns false for an invalid port. */
static inline bool stm32l5_gpio_enable_clock(uint8_t bank) {
    if (bank >= STM32L5_GPIO_PORT_COUNT) {
        return false;
    }

    STM32L5_RCC->AHB2ENR |= (1UL << bank);
    (void)STM32L5_RCC->AHB2ENR; /* Ensure the write reaches the bus first. */
    return true;
}

static inline bool stm32l5_gpio_set_mode(uint8_t bank, uint8_t pin,
                                         enum stm32l5_gpio_mode mode) {
    if (bank >= STM32L5_GPIO_PORT_COUNT || pin > 15U) {
        return false;
    }

    struct stm32l5_gpio *const gpio = STM32L5_GPIO_PORT(bank);
    const uint32_t shift = (uint32_t)pin * 2U;
    gpio->MODER = (gpio->MODER & ~(3UL << shift)) | ((uint32_t)mode << shift);
    return true;
}
