#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * Decides what the washer is doing from one vibration level per second.
 * README.md in this folder has the state diagram and the reasons behind it.
 *
 * Portable C with no register access, so it runs on any board and on a PC.
 */
typedef enum {
    WASHER_IDLE,
    WASHER_RUNNING,
    WASHER_SPINNING,
    WASHER_MAYBE_DONE, /* Quiet after a spin: finished, or only a pause */
    WASHER_DONE        /* Send the alert, then call washer_alert_sent() */
} washer_state;

/* Levels are in mg and times are in seconds. */
typedef struct {
    uint16_t shaking_mg;        /* At or above this, the washer is moving */
    uint16_t spinning_mg;       /* At or above this, it could be spinning */
    uint16_t start_s;           /* Shaking needed to start a load */
    uint16_t spin_s;            /* Strong shaking needed to call it a spin */
    uint16_t pause_s;           /* Quiet needed to leave a spin */
    uint16_t resume_s;          /* Shaking needed to end a quiet spell */
    uint16_t done_s;            /* Quiet needed after a spin to be done */
    uint16_t done_without_spin_s; /* The same, if no spin was seen */
    uint16_t sensor_fault_s;    /* Missing readings before reporting a fault */
} washer_config;

/* Tuned on one recorded fast wash. See docs/decisions/washer-state-machine.md. */
extern const washer_config washer_default_config;

typedef struct {
    const washer_config *config;
    washer_state state;
    bool spin_seen;     /* During this load */
    bool sensor_fault;
    uint16_t shaking_s; /* Up 1 per shaking second, down 1 per quiet second */
    uint16_t strong_s;  /* The same, for strong shaking */
    uint16_t quiet_s;   /* Quiet seconds since the washer last really moved */
    uint16_t missing_s; /* Seconds in a row without a reading */
} washer;

/* config must stay valid for as long as the washer is in use. */
void washer_init(washer *w, const washer_config *config);

/*
 * Call exactly one of these every second: washer_update() with the vibration
 * level, or washer_sensor_missing() if there was no usable reading.
 */
washer_state washer_update(washer *w, uint16_t level_mg);
void washer_sensor_missing(washer *w);

/*
 * Go from DONE back to IDLE. Call it only once the alert has gone out, so a
 * failed alert can be retried.
 */
void washer_alert_sent(washer *w);

/* For logs, such as "maybe done". */
const char *washer_state_name(washer_state state);
