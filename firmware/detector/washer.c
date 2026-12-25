#include "washer.h"

const washer_config washer_default_config = {
    .shaking_mg = 30U,
    .spinning_mg = 150U,
    .start_s = 30U,
    .spin_s = 60U,
    .pause_s = 30U,
    .resume_s = 10U,
    .done_s = 300U,
    .done_without_spin_s = 1800U,
    .sensor_fault_s = 10U,
};

/*
 * Up when active, down when not, between 0 and max. Short bumps drain away,
 * but shaking with brief gaps, like a drum changing direction, still adds up.
 */
static void count(uint16_t *seconds, bool active, uint16_t max) {
    if (active && *seconds < max) {
        (*seconds)++;
    } else if (!active && *seconds > 0U) {
        (*seconds)--;
    }
}

static void clear_counts(washer *w) {
    w->shaking_s = 0U;
    w->strong_s = 0U;
    w->quiet_s = 0U;
}

static void start_load(washer *w) {
    w->state = WASHER_RUNNING;
    w->spin_seen = false;
    clear_counts(w);
}

void washer_init(washer *w, const washer_config *config) {
    w->config = config;
    w->state = WASHER_IDLE;
    w->spin_seen = false;
    w->sensor_fault = false;
    w->missing_s = 0U;
    clear_counts(w);
}

washer_state washer_update(washer *w, uint16_t level_mg) {
    const washer_config *c = w->config;
    const bool shaking = level_mg >= c->shaking_mg;

    w->missing_s = 0U;
    w->sensor_fault = false;

    count(&w->shaking_s, shaking, c->start_s);
    count(&w->strong_s, level_mg >= c->spinning_mg, c->spin_s);
    if (!shaking) {
        if (w->quiet_s < UINT16_MAX) {
            w->quiet_s++;
        }
    } else if (w->shaking_s >= c->resume_s) {
        w->quiet_s = 0U;
    }

    switch (w->state) {
    case WASHER_IDLE:
    case WASHER_DONE: /* A new load can start before the last alert is sent. */
        if (w->shaking_s >= c->start_s) {
            start_load(w);
        }
        break;

    case WASHER_RUNNING:
        if (w->strong_s >= c->spin_s) {
            w->state = WASHER_SPINNING;
            w->spin_seen = true;
        } else if (w->spin_seen && w->quiet_s >= c->pause_s) {
            w->state = WASHER_MAYBE_DONE;
            w->shaking_s = 0U;
        } else if (w->quiet_s >= c->done_without_spin_s) {
            w->state = WASHER_DONE;
            clear_counts(w);
        }
        break;

    case WASHER_SPINNING:
        if (w->quiet_s >= c->pause_s) {
            w->state = WASHER_MAYBE_DONE;
            w->shaking_s = 0U;
            w->strong_s = 0U;
        }
        break;

    case WASHER_MAYBE_DONE:
        if (w->shaking_s >= c->resume_s) {
            w->state = WASHER_RUNNING;
        } else if (w->quiet_s >= c->done_s) {
            w->state = WASHER_DONE;
            clear_counts(w);
        }
        break;
    }
    return w->state;
}

void washer_sensor_missing(washer *w) {
    if (w->missing_s < UINT16_MAX) {
        w->missing_s++;
    }
    if (w->missing_s >= w->config->sensor_fault_s) {
        /* Too long to guess what was missed, so start counting afresh. */
        w->sensor_fault = true;
        clear_counts(w);
    }
}

void washer_alert_sent(washer *w) {
    if (w->state == WASHER_DONE) {
        w->state = WASHER_IDLE;
    }
}

const char *washer_state_name(washer_state state) {
    switch (state) {
    case WASHER_IDLE:       return "idle";
    case WASHER_RUNNING:    return "running";
    case WASHER_SPINNING:   return "spinning";
    case WASHER_MAYBE_DONE: return "maybe done";
    case WASHER_DONE:       return "done";
    }
    return "unknown";
}
