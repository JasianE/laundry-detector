/*
 * Runs the detector on a PC with made-up data and two real recordings: a short
 * clip and one whole fast wash. Other cycles may still need other settings.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../vibration.h"
#include "../washer.h"

#define QUIET  6U   /* About what a still ADXL345 reads */
#define WASH   60U
#define SPIN   300U
#define MINUTE 60U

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

/* Counts alerts the way the firmware will: once per arrival at DONE. */
static int alerts;

static washer new_washer(void) {
    washer w;
    washer_init(&w, &washer_default_config);
    alerts = 0;
    return w;
}

static void run(washer *w, uint16_t level_mg, uint32_t seconds) {
    while (seconds-- > 0U) {
        if (washer_update(w, level_mg) == WASHER_DONE) {
            alerts++;
            washer_alert_sent(w);
        }
    }
}

/* Repeats on_s seconds at level_mg, then off_s quiet seconds. */
static void pulse(washer *w, uint16_t level_mg, uint32_t on_s, uint32_t off_s, uint32_t times) {
    while (times-- > 0U) {
        run(w, level_mg, on_s);
        run(w, QUIET, off_s);
    }
}

static void lose_sensor(washer *w, uint32_t seconds) {
    while (seconds-- > 0U) {
        washer_sensor_missing(w);
    }
}

static void test_full_load(void) {
    washer w = new_washer();
    run(&w, QUIET, 10U * MINUTE);
    CHECK(w.state == WASHER_IDLE);
    pulse(&w, WASH, 12U, 4U, 80U);
    CHECK(w.state == WASHER_RUNNING);
    run(&w, SPIN, 3U * MINUTE);
    CHECK(w.state == WASHER_SPINNING);
    run(&w, QUIET, 2U * MINUTE); /* Filling for the rinse */
    CHECK(w.state == WASHER_MAYBE_DONE);
    pulse(&w, WASH, 12U, 4U, 30U);
    CHECK(w.state == WASHER_RUNNING);
    run(&w, SPIN, 8U * MINUTE);
    CHECK(w.state == WASHER_SPINNING);
    run(&w, QUIET, 299U);
    CHECK(w.state == WASHER_MAYBE_DONE);
    CHECK(alerts == 0);
    run(&w, QUIET, 1U);
    CHECK(alerts == 1);
    run(&w, QUIET, 24U * 60U * MINUTE);
    CHECK(alerts == 1);
    CHECK(w.state == WASHER_IDLE);
}

static void test_bumps_do_not_start_a_load(void) {
    washer w = new_washer();
    run(&w, 2000U, 3U); /* Door slam */
    run(&w, QUIET, MINUTE);
    pulse(&w, 500U, 2U, 5U, 40U); /* Loading clothes */
    CHECK(w.state == WASHER_IDLE);
    run(&w, WASH, 59U);
    CHECK(w.state == WASHER_IDLE);
    run(&w, WASH, 1U);
    CHECK(w.state == WASHER_RUNNING);
}

static void test_short_strong_shaking_is_not_a_spin(void) {
    washer w = new_washer();
    run(&w, WASH, MINUTE);
    pulse(&w, SPIN, 10U, 20U, 20U);
    CHECK(w.state == WASHER_RUNNING);
    CHECK(!w.spin_seen);
}

static void test_light_tumble_after_last_spin(void) {
    washer w = new_washer();
    run(&w, WASH, 10U * MINUTE);
    run(&w, SPIN, 5U * MINUTE);
    run(&w, QUIET, MINUTE);
    run(&w, WASH, MINUTE);
    CHECK(w.state == WASHER_RUNNING);
    run(&w, QUIET, 6U * MINUTE);
    CHECK(alerts == 1);
}

static void test_bump_while_waiting(void) {
    washer w = new_washer();
    run(&w, WASH, 10U * MINUTE);
    run(&w, SPIN, 5U * MINUTE);
    run(&w, QUIET, 200U);
    run(&w, 500U, 3U);
    CHECK(w.state == WASHER_MAYBE_DONE);
    run(&w, QUIET, 100U);
    CHECK(alerts == 1);
}

/* Gentle tumbling, on for less time than it is off, is still a running load. */
static void test_gentle_tumbling_after_a_middle_spin(void) {
    washer w = new_washer();
    run(&w, WASH, 10U * MINUTE);
    run(&w, SPIN, 2U * MINUTE);
    pulse(&w, 11U, 8U, 16U, 50U); /* 20 minutes */
    CHECK(alerts == 0);
    run(&w, QUIET, 6U * MINUTE);
    CHECK(alerts == 1);
}

static void test_load_without_a_spin(void) {
    washer w = new_washer();
    run(&w, WASH, 10U * MINUTE);
    run(&w, QUIET, 29U * MINUTE);
    CHECK(w.state == WASHER_RUNNING); /* Could be a long soak */
    CHECK(alerts == 0);
    run(&w, QUIET, 2U * MINUTE);
    CHECK(alerts == 1);
}

static void test_sensor_faults(void) {
    washer w = new_washer();
    run(&w, WASH, 10U * MINUTE);
    run(&w, SPIN, 5U * MINUTE);
    lose_sensor(&w, 9U);
    CHECK(!w.sensor_fault);
    lose_sensor(&w, 1U);
    CHECK(w.sensor_fault);
    lose_sensor(&w, 100000U); /* More than the counter can hold */
    CHECK(w.sensor_fault);
    CHECK(w.state == WASHER_SPINNING); /* Never looks finished */

    run(&w, QUIET, 200U);
    CHECK(!w.sensor_fault);
    CHECK(w.state == WASHER_MAYBE_DONE);
    lose_sensor(&w, MINUTE);
    run(&w, QUIET, 299U); /* The full wait starts again */
    CHECK(alerts == 0);
    run(&w, QUIET, 1U);
    CHECK(alerts == 1);
}

static void test_unsent_alert(void) {
    washer w = new_washer();
    run(&w, WASH, 10U * MINUTE);
    run(&w, SPIN, 5U * MINUTE);
    for (uint32_t i = 0U; i < 3600U; i++) {
        (void)washer_update(&w, QUIET);
    }
    CHECK(w.state == WASHER_DONE); /* Waits so the alert can be retried */
    run(&w, WASH, 1U);             /* The retry works */
    CHECK(alerts == 1);
    CHECK(w.state == WASHER_IDLE);

    w.state = WASHER_DONE;
    for (uint32_t i = 0U; i < MINUTE; i++) {
        (void)washer_update(&w, WASH);
    }
    CHECK(w.state == WASHER_RUNNING); /* A new load replaces it */
    CHECK(!w.spin_seen);
    washer_alert_sent(&w);
    CHECK(w.state == WASHER_RUNNING);
}

/* One second at 100 Hz: gravity on all three axes, a sine on x, and +/-1 noise. */
static vibration_result shake(vibration *v, double amplitude, double hz, uint16_t *level) {
    vibration_result result = VIBRATION_COLLECTING;
    for (int i = 0; i < 100; i++) {
        const double x = amplitude * sin(2.0 * 3.14159265358979 * hz * i / 100.0);
        result = vibration_add(v, (int16_t)lround(-100.0 + x), (int16_t)(150 + i % 2),
                               180, level);
        CHECK((result == VIBRATION_COLLECTING) == (i < 99));
    }
    return result;
}

static void test_vibration_level(void) {
    vibration v;
    uint16_t level = 0U;
    vibration_init(&v, 100U, 256U);

    CHECK(shake(&v, 0.0, 10.0, &level) == VIBRATION_READY);
    CHECK(level <= 2U); /* Gravity is gone */

    /* A 1 g sine has an RMS of 707 mg, at any frequency. */
    CHECK(shake(&v, 256.0, 10.0, &level) == VIBRATION_READY);
    CHECK(level >= 704U && level <= 710U);
    CHECK(shake(&v, 256.0, 23.0, &level) == VIBRATION_READY);
    CHECK(level >= 704U && level <= 710U);

    /* A partial window leaves nothing behind. */
    (void)vibration_add(&v, 30000, 30000, 30000, &level);
    vibration_restart(&v);
    CHECK(shake(&v, 0.0, 10.0, &level) == VIBRATION_READY);
    CHECK(level <= 2U);

    /* A sensor in standby repeats one reading. */
    for (int i = 0; i < 99; i++) {
        (void)vibration_add(&v, 4, -10, 251, &level);
    }
    CHECK(vibration_add(&v, 4, -10, 251, &level) == VIBRATION_FROZEN);

    /* The largest possible input clamps instead of overflowing. */
    vibration_init(&v, 65535U, 256U);
    vibration_result result = VIBRATION_COLLECTING;
    for (uint32_t i = 0U; i < 65535U; i++) {
        const int16_t reading = i % 2U ? INT16_MIN : INT16_MAX;
        result = vibration_add(&v, reading, reading, reading, &level);
    }
    CHECK(result == VIBRATION_READY);
    CHECK(level == UINT16_MAX);
}

/* Raw readings through both modules. */
static void test_readings_to_alert(void) {
    static const struct { double amplitude; uint32_t seconds; } load[] = {
        {0.0, 60U}, {25.0, 600U}, {150.0, 300U}, {0.0, 299U},
    };
    vibration v;
    uint16_t level = 0U;
    washer w = new_washer();
    vibration_init(&v, 100U, 256U);
    for (size_t part = 0U; part < sizeof load / sizeof load[0]; part++) {
        for (uint32_t s = 0U; s < load[part].seconds; s++) {
            (void)shake(&v, load[part].amplitude, 15.0, &level);
            run(&w, level, 1U);
        }
    }
    CHECK(alerts == 0);
    (void)shake(&v, 0.0, 15.0, &level);
    run(&w, level, 1U);
    CHECK(alerts == 1);
}

/*
 * 20.7 s from a real washer: still for 1.8 s, a faint hum, then strong shaking
 * that settles to a steady level. See docs/decisions/washer-state-machine.md.
 */
static void test_real_recording(void) {
    FILE *file = fopen("test/first-recording.csv", "r");
    CHECK(file != NULL);
    if (file == NULL) {
        return;
    }

    vibration v;
    vibration_init(&v, 100U, 256U);
    uint16_t levels[32];
    uint32_t count = 0U;
    int ms, x, y, z;
    while (count < 32U && fscanf(file, "%d,%d,%d,%d", &ms, &x, &y, &z) == 4) {
        if (vibration_add(&v, (int16_t)x, (int16_t)y, (int16_t)z, &levels[count]) ==
            VIBRATION_READY) {
            count++;
        }
    }
    (void)fclose(file);

    CHECK(count == 20U);
    if (count != 20U) {
        return;
    }

    washer w = new_washer();
    for (uint32_t i = 0U; i < count; i++) {
        /* Still for the first level. The second one is part still, part hum. */
        if (i != 1U) {
            CHECK((levels[i] >= washer_default_config.shaking_mg) == (i > 1U));
        }
        run(&w, levels[i], 1U);
    }
    CHECK(w.state == WASHER_IDLE); /* Too short to count as a load */

    /* If the last level had carried on, the load would have started. */
    run(&w, levels[count - 1U], MINUTE);
    CHECK(w.state == WASHER_RUNNING);
}

/*
 * A whole fast wash, as one level a second. The washer stopped at 27:03. -1 means
 * no reading: a loose connection cut the sensor out for about 2.5 minutes in all.
 * Returns the time of the only alert, or 0.
 *
 * The longest cut-out hid a fast spin. add_spin puts one there.
 */
static int replay_fast_wash(bool add_spin) {
    FILE *file = fopen("test/fast-wash.csv", "r");
    CHECK(file != NULL);
    if (file == NULL) {
        return 0;
    }

    washer w = new_washer();
    int alert_time = 0;
    bool had_fault = false;
    int seconds, level;
    while (fscanf(file, "%d,%d", &seconds, &level) == 2) {
        if (add_spin && seconds >= 672 && seconds <= 811) {
            level = 220;
        }
        if (level < 0) {
            washer_sensor_missing(&w);
        } else {
            run(&w, (uint16_t)level, 1U);
        }
        had_fault = had_fault || w.sensor_fault;
        if (alerts == 1 && alert_time == 0) {
            alert_time = seconds;
        }
    }
    (void)fclose(file);
    CHECK(alerts == 1);
    CHECK(had_fault || add_spin);
    return alert_time;
}

static void test_fast_wash(void) {
    const int stopped = 27 * 60 + 3;
    for (int add_spin = 0; add_spin <= 1; add_spin++) {
        const int alert_time = replay_fast_wash(add_spin != 0);
        CHECK(alert_time >= stopped + 300 && alert_time <= stopped + 330);
    }
}

int main(void) {
    test_full_load();
    test_bumps_do_not_start_a_load();
    test_short_strong_shaking_is_not_a_spin();
    test_light_tumble_after_last_spin();
    test_bump_while_waiting();
    test_gentle_tumbling_after_a_middle_spin();
    test_load_without_a_spin();
    test_sensor_faults();
    test_unsent_alert();
    test_vibration_level();
    test_readings_to_alert();
    test_real_recording();
    test_fast_wash();
    CHECK(strcmp(washer_state_name(WASHER_MAYBE_DONE), "maybe done") == 0);
    printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
