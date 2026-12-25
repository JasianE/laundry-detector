/*
 * Runs the driver on a PC against a pretend sensor. These tests check the
 * driver's logic. They cannot tell whether a real sensor behaves the same way.
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../adxl345.h"

static int checks;
static int failures;

#define CHECK(condition) check((condition), #condition, __LINE__)

static void check(bool passed, const char *text, int line) {
    checks++;
    if (!passed) {
        failures++;
        printf("FAILED line %d: %s\n", line, text);
    }
}

static uint8_t registers[0x40];
static uint8_t written[16][2];
static int writes;
static int accesses;
static int fail_at; /* Which access fails, counting from 1. 0 for none */

static int fake_read(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len) {
    CHECK(addr7 == ADXL345_ADDRESS_SDO_LOW);
    CHECK(len == 1U || len == 6U);
    if (++accesses == fail_at) {
        return 7;
    }
    memcpy(buf, &registers[reg], len);
    return 0;
}

static int fake_write(uint8_t addr7, uint8_t reg, uint8_t value) {
    CHECK(addr7 == ADXL345_ADDRESS_SDO_LOW);
    if (++accesses == fail_at) {
        return 7;
    }
    written[writes][0] = reg;
    written[writes][1] = value;
    writes++;
    registers[reg] = value;
    return 0;
}

static const adxl345_bus bus = {fake_read, fake_write};

static adxl345_status start(adxl345 *sensor) {
    memset(registers, 0, sizeof registers);
    registers[0x00] = 0xE5U;
    writes = 0;
    accesses = 0;
    return adxl345_init(sensor, &bus, ADXL345_ADDRESS_SDO_LOW);
}

static void test_init(void) {
    adxl345 sensor;
    fail_at = 0;
    CHECK(start(&sensor) == ADXL345_OK);
    CHECK(registers[0x2C] == 0x0AU); /* 100 Hz */
    CHECK(registers[0x31] == 0x0BU); /* Full resolution, +/-16 g */
    CHECK(registers[0x38] == 0x80U); /* FIFO in stream mode */

    /* Standby first, measuring last. */
    CHECK(written[0][0] == 0x2DU && written[0][1] == 0x00U);
    CHECK(written[writes - 1][0] == 0x2DU && written[writes - 1][1] == 0x08U);
}

static void test_init_errors(void) {
    adxl345 sensor;
    fail_at = 0;
    CHECK(start(&sensor) == ADXL345_OK);
    const int total = accesses;

    for (int i = 1; i <= total; i++) {
        fail_at = i;
        CHECK(start(&sensor) == ADXL345_BUS_ERROR);
        CHECK(sensor.bus_error == 7);
        CHECK(accesses == i); /* It stops at the first error */
    }
    fail_at = 0;

    CHECK(start(&sensor) == ADXL345_OK);
    registers[0x00] = 0x00U;
    writes = 0;
    CHECK(adxl345_init(&sensor, &bus, ADXL345_ADDRESS_SDO_LOW) == ADXL345_WRONG_ID);
    CHECK(writes == 0);
}

static void test_available(void) {
    adxl345 sensor;
    uint8_t count;
    fail_at = 0;
    CHECK(start(&sensor) == ADXL345_OK);

    registers[0x39] = 0U;
    CHECK(adxl345_available(&sensor, &count) == ADXL345_OK && count == 0U);
    registers[0x39] = 0x80U | 5U; /* The top bit is a trigger flag */
    CHECK(adxl345_available(&sensor, &count) == ADXL345_OK && count == 5U);
    registers[0x39] = 33U;
    CHECK(adxl345_available(&sensor, &count) == ADXL345_OK && count == 33U);
    registers[0x39] = 0xFFU;
    CHECK(adxl345_available(&sensor, &count) == ADXL345_BAD_DATA && count == 0U);

    fail_at = accesses + 1;
    CHECK(adxl345_available(&sensor, &count) == ADXL345_BUS_ERROR && count == 0U);
}

static void test_read(void) {
    static const uint8_t data[6] = {0x34, 0x12, 0xFE, 0xFF, 0x00, 0xF0};
    adxl345 sensor;
    adxl345_reading r = {1, 2, 3};
    fail_at = 0;
    CHECK(start(&sensor) == ADXL345_OK);

    memcpy(&registers[0x32], data, sizeof data);
    CHECK(adxl345_read(&sensor, &r) == ADXL345_OK);
    CHECK(r.x == 0x1234 && r.y == -2 && r.z == -4096);

    fail_at = accesses + 1;
    r = (adxl345_reading){1, 2, 3};
    CHECK(adxl345_read(&sensor, &r) == ADXL345_BUS_ERROR);
    CHECK(r.x == 1 && r.y == 2 && r.z == 3);
}

int main(void) {
    test_init();
    test_init_errors();
    test_available();
    test_read();

    printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
