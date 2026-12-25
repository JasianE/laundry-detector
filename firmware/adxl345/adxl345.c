#include "adxl345.h"

#define DEVID       0x00U
#define BW_RATE     0x2CU
#define POWER_CTL   0x2DU
#define DATA_FORMAT 0x31U
#define DATAX0      0x32U
#define FIFO_CTL    0x38U
#define FIFO_STATUS 0x39U

#define DEVID_VALUE           0xE5U
#define BW_RATE_100_HZ        0x0AU
#define POWER_CTL_STANDBY     0x00U
#define POWER_CTL_MEASURE     0x08U
#define DATA_FORMAT_FULL_16G  0x0BU /* Full resolution, +/-16 g */
#define FIFO_CTL_BYPASS       0x00U /* Off, which also empties it */
#define FIFO_CTL_STREAM       0x80U /* Keep the newest 32 readings */
#define FIFO_STATUS_ENTRIES   0x3FU

/* 32 in the FIFO, plus one waiting in the sensor's output filter. */
#define MAX_ENTRIES 33U

static adxl345_status read_regs(adxl345 *sensor, uint8_t reg, uint8_t *buf, uint8_t len) {
    sensor->bus_error = sensor->bus->read(sensor->addr7, reg, buf, len);
    return sensor->bus_error == 0 ? ADXL345_OK : ADXL345_BUS_ERROR;
}

adxl345_status adxl345_init(adxl345 *sensor, const adxl345_bus *bus, uint8_t addr7) {
    sensor->bus = bus;
    sensor->addr7 = addr7;
    sensor->bus_error = 0;

    uint8_t id = 0U;
    const adxl345_status status = read_regs(sensor, DEVID, &id, 1U);
    if (status != ADXL345_OK) {
        return status;
    }
    if (id != DEVID_VALUE) {
        return ADXL345_WRONG_ID;
    }

    /* The datasheet recommends changing settings in standby. */
    static const uint8_t settings[][2] = {
        {POWER_CTL, POWER_CTL_STANDBY},
        {BW_RATE, BW_RATE_100_HZ},
        {DATA_FORMAT, DATA_FORMAT_FULL_16G},
        {FIFO_CTL, FIFO_CTL_BYPASS},
        {FIFO_CTL, FIFO_CTL_STREAM},
        {POWER_CTL, POWER_CTL_MEASURE},
    };
    for (uint32_t i = 0U; i < sizeof settings / sizeof settings[0]; i++) {
        sensor->bus_error = bus->write(addr7, settings[i][0], settings[i][1]);
        if (sensor->bus_error != 0) {
            return ADXL345_BUS_ERROR;
        }
    }
    return ADXL345_OK;
}

adxl345_status adxl345_available(adxl345 *sensor, uint8_t *count) {
    uint8_t fifo_status = 0U;
    *count = 0U;

    const adxl345_status status = read_regs(sensor, FIFO_STATUS, &fifo_status, 1U);
    if (status != ADXL345_OK) {
        return status;
    }

    /* A disconnected SDA line reads as all ones, which is out of range. */
    const uint8_t entries = fifo_status & FIFO_STATUS_ENTRIES;
    if (entries > MAX_ENTRIES) {
        return ADXL345_BAD_DATA;
    }
    *count = entries;
    return ADXL345_OK;
}

/* The sensor sends each axis low byte first. */
static int16_t to_int16(const uint8_t *bytes) {
    return (int16_t)(uint16_t)(bytes[0] | ((uint32_t)bytes[1] << 8));
}

adxl345_status adxl345_read(adxl345 *sensor, adxl345_reading *reading) {
    /* All six in one read: a shorter one loses the rest of that reading. */
    uint8_t data[6];
    const adxl345_status status = read_regs(sensor, DATAX0, data, sizeof data);
    if (status == ADXL345_OK) {
        reading->x = to_int16(&data[0]);
        reading->y = to_int16(&data[2]);
        reading->z = to_int16(&data[4]);
    }
    return status;
}
