#include <stdint.h>

#include "stm32l5_gpio.h"

#define LED_PORT 1U  /* GPIOB */
#define LED_PIN  7U  /* NUCLEO-L552ZE-Q blue LED, LD2 */

/*
 * This is only a temporary delay.
 * Its timing changes with compiler optimization and clock speed.
 */
static void delay(volatile uint32_t cycles) {
    while (cycles-- > 0U) {
        __asm volatile ("nop");
    }
}

int main(void) {
    /* Turn on the GPIOB peripheral clock. */
    stm32l5_gpio_enable_clock(LED_PORT);

    /* Configure PB7 as a normal output pin. */
    stm32l5_gpio_set_mode(LED_PORT, LED_PIN, STM32L5_GPIO_OUTPUT);

    while (1) {
        /*
         * BSRR bits 0–15 set output pins high.
         * Set PB7 high: blue LED on.
         */
        STM32L5_GPIO_PORT(LED_PORT)->BSRR = (1UL << LED_PIN);
        delay(500000U);

        /*
         * BSRR bits 16–31 reset output pins low.
         * Reset PB7 low: blue LED off.
         */
        STM32L5_GPIO_PORT(LED_PORT)->BSRR = (1UL << (LED_PIN + 16U));
        delay(500000U);
    }
}