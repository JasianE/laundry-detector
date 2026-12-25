#pragma once

#include <stddef.h>
#include <stdint.h>

/* STM32F4 I2C registers. The STM32L5 has a different I2C peripheral. */
struct stm32f4_i2c {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
    volatile uint32_t FLTR;
};

_Static_assert(offsetof(struct stm32f4_i2c, FLTR) == 0x24U, "I2C layout");

#define STM32F4_I2C1 ((struct stm32f4_i2c *)(uintptr_t)0x40005400UL)

#define STM32F4_I2C_CR1_PE    (1UL << 0)  /* Peripheral enable */
#define STM32F4_I2C_CR1_START (1UL << 8)
#define STM32F4_I2C_CR1_STOP  (1UL << 9)
#define STM32F4_I2C_CR1_ACK   (1UL << 10)
#define STM32F4_I2C_CR1_SWRST (1UL << 15) /* Software reset */

#define STM32F4_I2C_SR1_SB    (1UL << 0)  /* START sent */
#define STM32F4_I2C_SR1_ADDR  (1UL << 1)  /* Address acknowledged */
#define STM32F4_I2C_SR1_BTF   (1UL << 2)  /* Byte transfer finished */
#define STM32F4_I2C_SR1_RXNE  (1UL << 6)  /* Received byte waiting in DR */
#define STM32F4_I2C_SR1_TXE   (1UL << 7)  /* DR ready for the next byte */
#define STM32F4_I2C_SR1_BERR  (1UL << 8)  /* Bus error */
#define STM32F4_I2C_SR1_ARLO  (1UL << 9)  /* Arbitration lost */
#define STM32F4_I2C_SR1_AF    (1UL << 10) /* No acknowledge */

#define STM32F4_I2C_SR2_BUSY  (1UL << 1)
