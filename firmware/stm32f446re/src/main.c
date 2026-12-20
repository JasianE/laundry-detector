#include <stdint.h>

#include "stm32f4_gpio.h"

#define LED_PORT 0U  /* GPIOA */
#define LED_PIN  5U  /* NUCLEO-F446RE green LD2 */

/* Temporary, clock-dependent delay for board bring-up only. */
static void delay(volatile uint32_t cycles) {
    while (cycles-- > 0U) {
        __asm volatile ("nop");
    }
}

int main(void) {
    stm32f4_gpio_enable_clock(LED_PORT);
    stm32f4_gpio_set_mode(LED_PORT, LED_PIN, STM32F4_GPIO_OUTPUT);

    while (1) {
        STM32F4_GPIO_PORT(LED_PORT)->BSRR = (1UL << LED_PIN);
        delay(500000U);

        STM32F4_GPIO_PORT(LED_PORT)->BSRR = (1UL << (LED_PIN + 16U));
        delay(500000U);
    }
}
