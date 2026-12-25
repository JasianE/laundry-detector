#include <stdbool.h>
#include <stdint.h>

#include "i2c.h"
#include "stm32f4_gpio.h"
#include "uart.h"

#define LED_PORT 0U  /* GPIOA */
#define LED_PIN  5U  /* NUCLEO-F446RE green LD2 */

#define ADXL345_ADDRESS       0x53U /* SDO connected to GND */
#define ADXL345_DEVID         0x00U
#define ADXL345_DEVID_VALUE   0xE5U
#define ADXL345_POWER_CTL     0x2DU
#define ADXL345_MEASURE       0x08U
#define ADXL345_DATAX0        0x32U

/*
 * I2C bring-up test. Results go to the serial port (115200 baud) as x,y,z in raw
 * counts, about 10 lines a second. Lines starting with # are messages.
 * You can also watch this struct in a debugger, or use the LED:
 *   solid       the ADXL345 is answering
 *   fast blink  nobody answers at 0x53 (I2C_NACK)
 *   slow blink  any other failure
 */
volatile struct {
    i2c_status status;
    uint8_t device_id;
    int16_t x, y, z;    /* Raw counts, 256 per g */
    uint32_t good_reads;
    uint32_t bad_reads;
} i2c_test;

/* Temporary, clock-dependent delay for board bring-up only. */
static void delay(volatile uint32_t cycles) {
    while (cycles-- > 0U) {
        __asm volatile ("nop");
    }
}

static void set_led(bool on) {
    STM32F4_GPIO_PORT(LED_PORT)->BSRR = 1UL << (on ? LED_PIN : LED_PIN + 16U);
}

static void blink(uint32_t half_cycle) {
    set_led(true);
    delay(half_cycle);
    set_led(false);
    delay(half_cycle);
}

/* The sensor sends each axis low byte first. */
static int16_t to_int16(const uint8_t *bytes) {
    return (int16_t)(uint16_t)(bytes[0] | ((uint32_t)bytes[1] << 8));
}

static i2c_status read_sensor(void) {
    uint8_t id = 0U;
    i2c_status status = i2c1_read_regs(ADXL345_ADDRESS, ADXL345_DEVID, &id, 1U);
    i2c_test.device_id = id;
    if (status != I2C_OK || id != ADXL345_DEVID_VALUE) {
        return status;
    }

    /* Repeated every time so readings resume if the sensor loses power. */
    status = i2c1_write_reg(ADXL345_ADDRESS, ADXL345_POWER_CTL, ADXL345_MEASURE);
    if (status != I2C_OK) {
        return status;
    }

    uint8_t data[6];
    status = i2c1_read_regs(ADXL345_ADDRESS, ADXL345_DATAX0, data, sizeof data);
    if (status == I2C_OK) {
        i2c_test.x = to_int16(&data[0]);
        i2c_test.y = to_int16(&data[2]);
        i2c_test.z = to_int16(&data[4]);
    }
    return status;
}

static void print_reading(void) {
    uart2_write_int(i2c_test.x);
    uart2_write(",");
    uart2_write_int(i2c_test.y);
    uart2_write(",");
    uart2_write_int(i2c_test.z);
    uart2_write("\r\n");
}

static void print_failure(i2c_status status) {
    switch (status) {
    case I2C_OK:
        uart2_write("# wrong device ID: ");
        uart2_write_int(i2c_test.device_id);
        uart2_write(", expected 229\r\n");
        break;
    case I2C_NACK:
        uart2_write("# no answer from the ADXL345 at 0x53\r\n");
        break;
    case I2C_TIMEOUT:
        uart2_write("# I2C timeout\r\n");
        break;
    default:
        uart2_write("# I2C bus error\r\n");
        break;
    }
}

int main(void) {
    stm32f4_gpio_enable_clock(LED_PORT);
    stm32f4_gpio_set_mode(LED_PORT, LED_PIN, STM32F4_GPIO_OUTPUT);

    uart2_init();
    uart2_write("# laundry detector: x,y,z in raw counts, 256 per g\r\n");

    (void)i2c1_init(); /* A failure here shows up in the first read. */

    while (1) {
        const i2c_status status = read_sensor();
        i2c_test.status = status;

        if (status == I2C_OK && i2c_test.device_id == ADXL345_DEVID_VALUE) {
            i2c_test.good_reads++;
            set_led(true);
            print_reading();
            delay(160000U); /* About 0.1 s */
            continue;
        }

        i2c_test.bad_reads++;
        print_failure(status);
        blink(status == I2C_NACK ? 80000U : 500000U);
        if (status != I2C_OK && status != I2C_NACK) {
            (void)i2c1_init();
        }
    }
}
