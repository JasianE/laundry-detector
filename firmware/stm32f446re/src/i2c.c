#include "i2c.h"

#include <stdbool.h>

#include "stm32f4_gpio.h"
#include "stm32f4_i2c.h"
#include "stm32f4_rcc.h"

#define I2C STM32F4_I2C1

#define I2C_PORT 1U /* GPIOB */
#define SCL_PIN  8U
#define SDA_PIN  9U
#define I2C_AF   4U

#define PCLK1_MHZ 16U /* HSI, with no APB1 prescaler: the state after reset */

/*
 * Bus speed = 16 MHz / (2 * 91) = 88 kHz. Between 88 and 100 kHz the chip can
 * break the repeated-START setup time (STM32F446 errata 2.4.3).
 */
#define I2C_CCR 91U

/* Polls per wait. One byte takes about 0.1 ms; this allows at least 5 ms. */
#define WAIT_LIMIT 20000U

/* At least 5 us at 16 MHz, half a clock period for the manual SCL pulses. */
static void half_period(void) {
    for (volatile uint32_t i = 0U; i < 20U; i++) {
        __asm volatile ("nop");
    }
}

static bool pin_is_high(uint8_t pin) {
    return (STM32F4_GPIO_PORT(I2C_PORT)->IDR & (1UL << pin)) != 0U;
}

static void release_pin(uint8_t pin) {
    STM32F4_GPIO_PORT(I2C_PORT)->BSRR = 1UL << pin;
}

static void pull_pin_low(uint8_t pin) {
    STM32F4_GPIO_PORT(I2C_PORT)->BSRR = 1UL << (pin + 16U);
}

/*
 * If the MCU resets in the middle of a read, the sensor can be left holding
 * SDA low, waiting for clocks. Clock it by hand until it lets go, then STOP.
 */
static bool free_bus(void) {
    release_pin(SCL_PIN);
    release_pin(SDA_PIN);
    stm32f4_gpio_set_mode(I2C_PORT, SCL_PIN, STM32F4_GPIO_OUTPUT);
    stm32f4_gpio_set_mode(I2C_PORT, SDA_PIN, STM32F4_GPIO_OUTPUT);
    half_period();

    if (!pin_is_high(SDA_PIN)) {
        for (uint32_t i = 0U; i < 9U && !pin_is_high(SDA_PIN); i++) {
            pull_pin_low(SCL_PIN);
            half_period();
            release_pin(SCL_PIN);
            half_period();
        }

        /* STOP: SDA rises while SCL is high. */
        pull_pin_low(SCL_PIN);
        half_period();
        pull_pin_low(SDA_PIN);
        half_period();
        release_pin(SCL_PIN);
        half_period();
        release_pin(SDA_PIN);
        half_period();
    }

    return pin_is_high(SCL_PIN) && pin_is_high(SDA_PIN);
}

i2c_status i2c1_init(void) {
    stm32f4_gpio_enable_clock(I2C_PORT);
    STM32F4_RCC->APB1ENR |= STM32F4_RCC_APB1ENR_I2C1EN;
    (void)STM32F4_RCC->APB1ENR;

    const uint8_t pins[] = {SCL_PIN, SDA_PIN};
    for (uint32_t i = 0U; i < 2U; i++) {
        stm32f4_gpio_set_open_drain(I2C_PORT, pins[i], true);
        stm32f4_gpio_set_pull(I2C_PORT, pins[i], STM32F4_GPIO_PULL_UP);
        stm32f4_gpio_set_alternate(I2C_PORT, pins[i], I2C_AF);
    }

    const bool bus_is_free = free_bus();

    stm32f4_gpio_set_mode(I2C_PORT, SCL_PIN, STM32F4_GPIO_ALTERNATE);
    stm32f4_gpio_set_mode(I2C_PORT, SDA_PIN, STM32F4_GPIO_ALTERNATE);

    /* Reset the peripheral, including a stuck BUSY flag. */
    I2C->CR1 = STM32F4_I2C_CR1_SWRST;
    I2C->CR1 = 0U;

    I2C->CR2 = PCLK1_MHZ;
    I2C->CCR = I2C_CCR;
    I2C->TRISE = PCLK1_MHZ + 1U; /* 1000 ns maximum rise time */
    I2C->CR1 = STM32F4_I2C_CR1_PE;

    return bus_is_free ? I2C_OK : I2C_BUS_ERROR;
}

static void send_stop(void) {
    I2C->CR1 |= STM32F4_I2C_CR1_STOP;
}

/* SR1 error flags are cleared by writing 0; writing 1 leaves a flag alone. */
static void clear_error(uint32_t flag) {
    I2C->SR1 = 0xFFFFU & ~flag;
}

/* Wait for a flag in SR1, watching for errors. */
static i2c_status wait_for(uint32_t flag) {
    for (uint32_t i = 0U; i < WAIT_LIMIT; i++) {
        const uint32_t sr1 = I2C->SR1;

        if ((sr1 & STM32F4_I2C_SR1_AF) != 0U) {
            clear_error(STM32F4_I2C_SR1_AF);
            return I2C_NACK;
        }
        if ((sr1 & STM32F4_I2C_SR1_ARLO) != 0U) {
            clear_error(STM32F4_I2C_SR1_ARLO);
            return I2C_BUS_ERROR;
        }
        if ((sr1 & STM32F4_I2C_SR1_BERR) != 0U) {
            /* Can be set falsely (errata 2.4.6). A real one ends in a timeout. */
            clear_error(STM32F4_I2C_SR1_BERR);
        }
        if ((sr1 & flag) != 0U) {
            return I2C_OK;
        }
    }
    return I2C_TIMEOUT;
}

/* The previous STOP must finish before CR1 is written again. */
static i2c_status wait_until_idle(void) {
    for (uint32_t i = 0U; i < WAIT_LIMIT; i++) {
        if ((I2C->CR1 & STM32F4_I2C_CR1_STOP) == 0U &&
            (I2C->SR2 & STM32F4_I2C_SR2_BUSY) == 0U) {
            return I2C_OK;
        }
    }
    return I2C_TIMEOUT;
}

/*
 * Send START (or a repeated START) and the address byte. On success ADDR is
 * still set, and the bus is paused until clear_addr().
 */
static i2c_status start(uint8_t addr7, bool read) {
    I2C->CR1 |= STM32F4_I2C_CR1_START;

    i2c_status status = wait_for(STM32F4_I2C_SR1_SB);
    if (status != I2C_OK) {
        return status;
    }

    I2C->DR = ((uint32_t)addr7 << 1) | (read ? 1U : 0U);
    return wait_for(STM32F4_I2C_SR1_ADDR);
}

/* ADDR is cleared by reading SR1, then SR2. */
static void clear_addr(void) {
    (void)I2C->SR1;
    (void)I2C->SR2;
}

/* Address the device for writing and send a register number. */
static i2c_status select_register(uint8_t addr7, uint8_t reg) {
    i2c_status status = start(addr7, false);
    if (status != I2C_OK) {
        return status;
    }
    clear_addr();

    status = wait_for(STM32F4_I2C_SR1_TXE);
    if (status != I2C_OK) {
        return status;
    }
    I2C->DR = reg;
    return wait_for(STM32F4_I2C_SR1_BTF);
}

i2c_status i2c1_probe(uint8_t addr7) {
    i2c_status status = wait_until_idle();
    if (status != I2C_OK) {
        return status;
    }

    status = start(addr7, false);
    if (status == I2C_OK) {
        clear_addr();
    }
    send_stop();
    return status;
}

i2c_status i2c1_write_reg(uint8_t addr7, uint8_t reg, uint8_t value) {
    i2c_status status = wait_until_idle();
    if (status != I2C_OK) {
        return status;
    }

    status = select_register(addr7, reg);
    if (status == I2C_OK) {
        I2C->DR = value;
        status = wait_for(STM32F4_I2C_SR1_BTF);
    }
    send_stop();
    return status;
}

/* Called with ADDR set. The caller sends STOP if this fails. */
static i2c_status receive_one(uint8_t *buf) {
    /* ACK must be off before ADDR clears, or the device sends a second byte. */
    I2C->CR1 &= ~STM32F4_I2C_CR1_ACK;
    clear_addr();
    send_stop();

    const i2c_status status = wait_for(STM32F4_I2C_SR1_RXNE);
    if (status == I2C_OK) {
        *buf = (uint8_t)I2C->DR;
    }
    return status;
}

/* Called with ADDR set and len of at least 3. */
static i2c_status receive_many(uint8_t *buf, uint8_t len) {
    i2c_status status;
    clear_addr();

    while (len > 3U) {
        status = wait_for(STM32F4_I2C_SR1_RXNE);
        if (status != I2C_OK) {
            return status;
        }
        *buf++ = (uint8_t)I2C->DR;
        len--;
    }

    /*
     * BTF means one byte is in DR, the next is in the shift register, and the
     * clock is paused. That gives time to turn ACK off for the last byte.
     */
    status = wait_for(STM32F4_I2C_SR1_BTF);
    if (status != I2C_OK) {
        return status;
    }
    I2C->CR1 &= ~STM32F4_I2C_CR1_ACK;
    *buf++ = (uint8_t)I2C->DR;

    /* Paused again, now holding the last two bytes. */
    status = wait_for(STM32F4_I2C_SR1_BTF);
    if (status != I2C_OK) {
        return status;
    }
    send_stop();
    *buf++ = (uint8_t)I2C->DR;
    *buf = (uint8_t)I2C->DR;
    return I2C_OK;
}

i2c_status i2c1_read_regs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len) {
    if (len == 0U || len == 2U) {
        return I2C_BAD_LENGTH;
    }

    i2c_status status = wait_until_idle();
    if (status != I2C_OK) {
        return status;
    }

    status = select_register(addr7, reg);
    if (status == I2C_OK) {
        I2C->CR1 |= STM32F4_I2C_CR1_ACK;
        status = start(addr7, true);
    }
    if (status == I2C_OK) {
        status = (len == 1U) ? receive_one(buf) : receive_many(buf, len);
    }
    if (status != I2C_OK) {
        send_stop();
    }
    return status;
}
