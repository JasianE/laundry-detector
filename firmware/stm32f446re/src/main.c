#include "adxl345.h"
#include "led.h"
#include "recorder.h"
#include "sensor.h"
#include "time.h"
#include "uart.h"

/*
 * Washer recorder. Prints every reading as ms,x,y,z at 100 a second, for saving
 * to a file on a PC. Lines starting with # are messages.
 */
int main(void) {
    led_init();
    time_init();
    uart2_init();
    uart2_write("# laundry detector: ms,x,y,z in raw counts, 256 per g\r\n");

    adxl345 sensor;
    while (1) {
        sensor_start(&sensor);
        recorder_run(&sensor);
    }
}
