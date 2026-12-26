#pragma once

#include "adxl345.h"

/*
 * The washer's ADXL345 on this board: connects the portable driver to I2C1, and
 * reports problems on the serial port and the LED.
 *
 * LED: solid       the sensor started
 *      fast blink  nothing answers at the sensor's address
 *      slow blink  any other failure
 */

/* Try once a second until the sensor starts, blinking the LED meanwhile. */
void sensor_start(adxl345 *sensor);

/* Print why a call to the ADXL345 driver failed. */
void sensor_print_failure(const adxl345 *sensor, adxl345_status status);
