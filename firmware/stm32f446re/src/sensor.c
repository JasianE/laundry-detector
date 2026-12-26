#include "sensor.h"

#include <stdbool.h>
#include <stdint.h>

#include "i2c.h"
#include "led.h"
#include "time.h"
#include "uart.h"

#define RETRY_MS      1000U
#define FAST_BLINK_MS 100U
#define SLOW_BLINK_MS 500U

static int bus_read(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len) {
    return (int)i2c1_read_regs(addr7, reg, buf, len);
}

static int bus_write(uint8_t addr7, uint8_t reg, uint8_t value) {
    return (int)i2c1_write_reg(addr7, reg, value);
}

static const adxl345_bus sensor_bus = {bus_read, bus_write};

static bool nothing_answered(const adxl345 *sensor, adxl345_status status) {
    return status == ADXL345_BUS_ERROR && sensor->bus_error == (int)I2C_NACK;
}

void sensor_print_failure(const adxl345 *sensor, adxl345_status status) {
    if (nothing_answered(sensor, status)) {
        uart2_write("# no answer from the ADXL345\r\n");
    } else if (status == ADXL345_BUS_ERROR) {
        uart2_write(sensor->bus_error == (int)I2C_TIMEOUT ? "# I2C timeout\r\n"
                                                          : "# I2C bus error\r\n");
    } else if (status == ADXL345_WRONG_ID) {
        uart2_write("# the device that answered is not an ADXL345\r\n");
    } else {
        uart2_write("# the ADXL345 sent bad data\r\n");
    }
}

void sensor_start(adxl345 *sensor) {
    while (1) {
        (void)i2c1_init(); /* Frees a stuck bus. A failure shows up below. */
        const adxl345_status status =
            adxl345_init(sensor, &sensor_bus, ADXL345_ADDRESS_SDO_LOW);
        if (status == ADXL345_OK) {
            uart2_write("# sensor started\r\n");
            led_set(true);
            return;
        }

        sensor_print_failure(sensor, status);
        const uint32_t half_cycle =
            nothing_answered(sensor, status) ? FAST_BLINK_MS : SLOW_BLINK_MS;
        for (uint32_t waited = 0U; waited < RETRY_MS; waited += 2U * half_cycle) {
            led_set(true);
            time_wait_ms(half_cycle);
            led_set(false);
            time_wait_ms(half_cycle);
        }
    }
}
