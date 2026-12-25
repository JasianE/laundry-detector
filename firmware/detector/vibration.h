#pragma once

#include <stdint.h>

/*
 * Turns raw accelerometer readings into one number: how hard the washer shook,
 * in mg (thousandths of a g). Gravity is constant, so subtracting each axis's
 * average removes it, whichever way the sensor is mounted.
 *
 * Portable C with no register access, so it runs on any board and on a PC.
 */
typedef struct {
    uint16_t samples_per_window;
    uint16_t counts_per_g;
    uint16_t count;
    int64_t sum[3];
    uint64_t sum_of_squares[3];
} vibration;

typedef enum {
    VIBRATION_COLLECTING, /* The window is not full yet */
    VIBRATION_READY,      /* *level_mg was updated */
    VIBRATION_FROZEN      /* Every reading in the window was identical */
} vibration_result;

/*
 * Use the number of samples in one second for samples_per_window, so each
 * level covers one second. Neither argument may be 0. counts_per_g is 256 for
 * an ADXL345 at +/-2 g or in full-resolution mode.
 */
void vibration_init(vibration *v, uint16_t samples_per_window, uint16_t counts_per_g);

/* Drop a partly filled window. Call it when a reading is missed. */
void vibration_restart(vibration *v);

/*
 * Add one reading. A working ADXL345 always has some noise, so FROZEN means it
 * is not measuring, for example because it lost power and is back in standby.
 * Treat it as a missing sensor, not as a quiet washer.
 */
vibration_result vibration_add(vibration *v, int16_t x, int16_t y, int16_t z,
                               uint16_t *level_mg);
