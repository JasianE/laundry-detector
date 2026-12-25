#pragma once

#include <stdint.h>

/*
 * ADXL345 accelerometer driver: 100 readings a second, +/-16 g, 256 counts per
 * g. The sensor's own clock times the readings and its FIFO holds up to 32, so
 * none are lost if the caller is busy for up to 0.3 s.
 *
 * Portable C with no register access. The board supplies the I2C functions.
 */
#define ADXL345_COUNTS_PER_G       256U
#define ADXL345_READINGS_PER_SECOND 100U

#define ADXL345_ADDRESS_SDO_LOW  0x53U /* SDO connected to GND */
#define ADXL345_ADDRESS_SDO_HIGH 0x1DU

/*
 * Both functions return 0 on success, or any other number as an error code.
 * read is only ever asked for 1 or 6 bytes.
 */
typedef struct {
    int (*read)(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len);
    int (*write)(uint8_t addr7, uint8_t reg, uint8_t value);
} adxl345_bus;

typedef enum {
    ADXL345_OK,
    ADXL345_BUS_ERROR, /* See bus_error in the adxl345 struct */
    ADXL345_WRONG_ID,  /* Something answered, but it is not an ADXL345 */
    ADXL345_BAD_DATA   /* A register held a value it can't have */
} adxl345_status;

typedef struct {
    const adxl345_bus *bus;
    uint8_t addr7;
    int bus_error; /* The last code from bus, 0 if the last access worked */
} adxl345;

typedef struct {
    int16_t x, y, z; /* Raw counts */
} adxl345_reading;

/*
 * Check the ID, set up the sensor and start measuring. Call it again after any
 * error, or if readings stop: a sensor that lost power restarts in standby.
 * bus must stay valid for as long as the sensor is in use.
 */
adxl345_status adxl345_init(adxl345 *sensor, const adxl345_bus *bus, uint8_t addr7);

/*
 * How many readings are waiting. At ADXL345_FIFO_FULL or more, older ones may
 * have been overwritten.
 */
#define ADXL345_FIFO_FULL 32U
adxl345_status adxl345_available(adxl345 *sensor, uint8_t *count);

/* Take the oldest waiting reading. Call it only when one is available. */
adxl345_status adxl345_read(adxl345 *sensor, adxl345_reading *reading);
