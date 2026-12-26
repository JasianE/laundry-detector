#include "led.h"

#include "stm32f4_gpio.h"

#define LED_PORT 0U  /* GPIOA */
#define LED_PIN  5U

void led_init(void) {
    stm32f4_gpio_enable_clock(LED_PORT);
    stm32f4_gpio_set_mode(LED_PORT, LED_PIN, STM32F4_GPIO_OUTPUT);
}

void led_set(bool on) {
    STM32F4_GPIO_PORT(LED_PORT)->BSRR = 1UL << (on ? LED_PIN : LED_PIN + 16U);
}
