#include "recorder.h"

#include <stdint.h>

#include "sensor.h"
#include "time.h"
#include "uart.h"

#define NO_READINGS_MS 200U /* Readings should arrive every 10 ms */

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

void recorder_run(adxl345 *sensor) {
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
            sensor_print_failure(sensor, status);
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
