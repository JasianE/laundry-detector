#include "vibration.h"

/* Rounds down. */
static uint64_t square_root(uint64_t value) {
    uint64_t root = 0U;
    for (uint64_t bit = 1ULL << 31; bit > 0U; bit >>= 1) {
        const uint64_t candidate = root | bit;
        if (candidate * candidate <= value) {
            root = candidate;
        }
    }
    return root;
}

void vibration_init(vibration *v, uint16_t samples_per_window, uint16_t counts_per_g) {
    v->samples_per_window = samples_per_window;
    v->counts_per_g = counts_per_g;
    vibration_restart(v);
}

void vibration_restart(vibration *v) {
    v->count = 0U;
    for (uint32_t axis = 0U; axis < 3U; axis++) {
        v->sum[axis] = 0;
        v->sum_of_squares[axis] = 0U;
    }
}

vibration_result vibration_add(vibration *v, int16_t x, int16_t y, int16_t z,
                               uint16_t *level_mg) {
    const int32_t reading[3] = {x, y, z};
    for (uint32_t axis = 0U; axis < 3U; axis++) {
        v->sum[axis] += reading[axis];
        v->sum_of_squares[axis] += (uint32_t)(reading[axis] * reading[axis]);
    }
    v->count++;
    if (v->count < v->samples_per_window) {
        return VIBRATION_COLLECTING;
    }

    /*
     * n * (sum of squares) - (sum)^2 is n^2 times the variance, so its square
     * root is n times the RMS shaking. This keeps the arithmetic exact until
     * the end. It fits in 64 bits for any int16_t readings.
     */
    const uint64_t n = v->count;
    uint64_t total = 0U;
    for (uint32_t axis = 0U; axis < 3U; axis++) {
        total += n * v->sum_of_squares[axis] - (uint64_t)(v->sum[axis] * v->sum[axis]);
    }
    vibration_restart(v);

    if (total == 0U) {
        return VIBRATION_FROZEN;
    }

    const uint64_t level = square_root(total) * 1000U / (n * v->counts_per_g);
    *level_mg = level > UINT16_MAX ? UINT16_MAX : (uint16_t)level;
    return VIBRATION_READY;
}
