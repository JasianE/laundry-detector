#include "uart.h"

#include "stm32f4_gpio.h"
#include "stm32f4_rcc.h"
#include "stm32f4_usart.h"

#define TX_PORT 0U /* GPIOA */
#define TX_PIN  2U
#define TX_AF   7U

#define PCLK1_HZ 16000000UL /* HSI, with no APB1 prescaler: the state after reset */
#define BAUD     115200UL

void uart2_init(void) {
    stm32f4_gpio_enable_clock(TX_PORT);
    STM32F4_RCC->APB1ENR |= STM32F4_RCC_APB1ENR_USART2EN;
    (void)STM32F4_RCC->APB1ENR;

    /* With 16x oversampling, BRR is clock / baud, here rounded to nearest. */
    STM32F4_USART2->BRR = (PCLK1_HZ + BAUD / 2U) / BAUD;
    STM32F4_USART2->CR1 = STM32F4_USART_CR1_UE | STM32F4_USART_CR1_TE;

    /* Connect the pin last, so the line goes straight to its idle level. */
    stm32f4_gpio_set_alternate(TX_PORT, TX_PIN, TX_AF);
    stm32f4_gpio_set_mode(TX_PORT, TX_PIN, STM32F4_GPIO_ALTERNATE);
}

static void write_char(char c) {
    while ((STM32F4_USART2->SR & STM32F4_USART_SR_TXE) == 0U) {
    }
    STM32F4_USART2->DR = (uint8_t)c;
}

void uart2_write(const char *text) {
    while (*text != '\0') {
        write_char(*text++);
    }
}

void uart2_write_int(int32_t value) {
    /* Unsigned, because -INT32_MIN does not fit in an int32_t. */
    uint32_t remaining = (uint32_t)value;
    if (value < 0) {
        write_char('-');
        remaining = 0U - remaining;
    }

    char digits[10]; /* Filled from the last digit to the first */
    uint32_t count = 0U;
    do {
        digits[count++] = (char)('0' + (remaining % 10U));
        remaining /= 10U;
    } while (remaining > 0U);

    while (count > 0U) {
        write_char(digits[--count]);
    }
}
