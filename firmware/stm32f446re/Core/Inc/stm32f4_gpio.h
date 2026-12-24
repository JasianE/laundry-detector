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

enum stm32f4_gpio_pull {
    STM32F4_GPIO_NO_PULL = 0U,
    STM32F4_GPIO_PULL_UP = 1U,
    STM32F4_GPIO_PULL_DOWN = 2U,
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

/* Open-drain pins only pull low; a pull-up resistor provides the high level. */
static inline bool stm32f4_gpio_set_open_drain(uint8_t bank, uint8_t pin,
                                               bool open_drain) {
    if (bank >= STM32F4_GPIO_PORT_COUNT || pin > 15U) {
        return false;
    }

    struct stm32f4_gpio *const gpio = STM32F4_GPIO_PORT(bank);
    gpio->OTYPER = (gpio->OTYPER & ~(1UL << pin)) | ((uint32_t)open_drain << pin);
    return true;
}

static inline bool stm32f4_gpio_set_pull(uint8_t bank, uint8_t pin,
                                         enum stm32f4_gpio_pull pull) {
    if (bank >= STM32F4_GPIO_PORT_COUNT || pin > 15U) {
        return false;
    }

    struct stm32f4_gpio *const gpio = STM32F4_GPIO_PORT(bank);
    const uint32_t shift = (uint32_t)pin * 2U;
    gpio->PUPDR = (gpio->PUPDR & ~(3UL << shift)) | ((uint32_t)pull << shift);
    return true;
}

/* Choose the alternate function (0-15), used once the pin is in ALTERNATE mode. */
static inline bool stm32f4_gpio_set_alternate(uint8_t bank, uint8_t pin,
                                              uint8_t function) {
    if (bank >= STM32F4_GPIO_PORT_COUNT || pin > 15U || function > 15U) {
        return false;
    }

    struct stm32f4_gpio *const gpio = STM32F4_GPIO_PORT(bank);
    const uint32_t shift = ((uint32_t)pin % 8U) * 4U;
    volatile uint32_t *const afr = &gpio->AFR[pin / 8U];
    *afr = (*afr & ~(0xFUL << shift)) | ((uint32_t)function << shift);
    return true;
}
