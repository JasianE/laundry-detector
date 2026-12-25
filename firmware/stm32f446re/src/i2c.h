#pragma once

#include <stdint.h>

/*
 * Blocking I2C1 master on PB8 (SCL) and PB9 (SDA), about 88 kHz.
 * Addresses are 7-bit, for example 0x53, not shifted.
 */
typedef enum {
    I2C_OK,
    I2C_NACK,      /* Nobody acknowledged the address or a byte */
    I2C_TIMEOUT,   /* The peripheral or the bus stopped responding */
    I2C_BUS_ERROR, /* A line is stuck low, or arbitration was lost */
    I2C_BAD_LENGTH
} i2c_status;

/*
 * Also frees a sensor that is holding SDA low. Assumes the 16 MHz reset clock.
 * Call it again to recover after I2C_TIMEOUT or I2C_BUS_ERROR.
 */
i2c_status i2c1_init(void);

/* I2C_OK if a device answers at addr7, I2C_NACK if not. */
i2c_status i2c1_probe(uint8_t addr7);

i2c_status i2c1_write_reg(uint8_t addr7, uint8_t reg, uint8_t value);

/*
 * Read len consecutive registers starting at reg. len is 1, or 3 and up:
 * this peripheral needs a separate sequence for 2, which is not implemented.
 * On an error, the contents of buf are not valid.
 */
i2c_status i2c1_read_regs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len);
