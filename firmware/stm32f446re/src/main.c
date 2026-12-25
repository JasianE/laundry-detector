#include <stdbool.h>
#include <stdint.h>

#include "adxl345.h"
#include "i2c.h"
#include "stm32f4_gpio.h"
#include "time.h"
#include "uart.h"

/*
 * Washer recorder. Prints every reading as ms,x,y,z at 100 a second, for saving
 * to a file on a PC. Lines starting with # are messages.
 *
 * LED: solid       readings are arriving
 *      fast blink  nothing answers at the sensor's address
 *      slow blink  any other failure
 */

#define LED_PORT 0U  /* GPIOA */
#define LED_PIN  5U  /* NUCLEO-F446RE green LD2 */

#define RETRY_MS       1000U
#define FAST_BLINK_MS  100U
#define SLOW_BLINK_MS  500U
#define NO_READINGS_MS 200U /* Readings should arrive every 10 ms */

static int bus_read(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len) {
    return (int)i2c1_read_regs(addr7, reg, buf, len);
}

static int bus_write(uint8_t addr7, uint8_t reg, uint8_t value) {
    return (int)i2c1_write_reg(addr7, reg, value);
}

static const adxl345_bus sensor_bus = {bus_read, bus_write};

static void set_led(bool on) {
    STM32F4_GPIO_PORT(LED_PORT)->BSRR = 1UL << (on ? LED_PIN : LED_PIN + 16U);
}

static bool nothing_answered(const adxl345 *sensor, adxl345_status status) {
    return status == ADXL345_BUS_ERROR && sensor->bus_error == (int)I2C_NACK;
}

static void print_failure(const adxl345 *sensor, adxl345_status status) {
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

/* Try once a second until the sensor starts, blinking the LED meanwhile. */
static void start_sensor(adxl345 *sensor) {
    while (1) {
        (void)i2c1_init(); /* Frees a stuck bus. A failure shows up below. */
        const adxl345_status status =
            adxl345_init(sensor, &sensor_bus, ADXL345_ADDRESS_SDO_LOW);
        if (status == ADXL345_OK) {
            uart2_write("# sensor started\r\n");
            set_led(true);
            return;
        }

        print_failure(sensor, status);
        const uint32_t half_cycle =
            nothing_answered(sensor, status) ? FAST_BLINK_MS : SLOW_BLINK_MS;
        for (uint32_t waited = 0U; waited < RETRY_MS; waited += 2U * half_cycle) {
            set_led(true);
            time_wait_ms(half_cycle);
            set_led(false);
            time_wait_ms(half_cycle);
        }
    }
}

static void print_reading(uint32_t now, const adxl345_reading *r) {
    uart2_write_int((int32_t)now);
    uart2_write(",");
    uart2_write_int(r->x);
    uart2_write(",");
    uart2_write_int(r->y);
    uart2_write(",");
    uart2_write_int(r->z);
    uart2_write("\r\n");
}

/* Print readings until something goes wrong. */
static void record(adxl345 *sensor) {
    uint32_t last_reading = time_ms();

    while (1) {
        uint8_t count;
        adxl345_status status = adxl345_available(sensor, &count);
        if (status == ADXL345_OK && count >= ADXL345_FIFO_FULL) {
            uart2_write("# too slow, some readings were lost\r\n");
        }

        for (; status == ADXL345_OK && count > 0U; count--) {
            adxl345_reading reading;
            status = adxl345_read(sensor, &reading);
            if (status == ADXL345_OK) {
                last_reading = time_ms();
                print_reading(last_reading, &reading);
            }
        }

        if (status != ADXL345_OK) {
            print_failure(sensor, status);
            return;
        }
        if (time_ms() - last_reading > NO_READINGS_MS) {
            /* It answers but isn't measuring, so it probably lost power. */
            uart2_write("# readings stopped, restarting the sensor\r\n");
            return;
        }
        time_wait_ms(1U);
    }
}

int main(void) {
    stm32f4_gpio_enable_clock(LED_PORT);
    stm32f4_gpio_set_mode(LED_PORT, LED_PIN, STM32F4_GPIO_OUTPUT);

    time_init();
    uart2_init();
    uart2_write("# laundry detector: ms,x,y,z in raw counts, 256 per g\r\n");

    adxl345 sensor;
    while (1) {
        start_sensor(&sensor);
        record(&sensor);
    }
}
