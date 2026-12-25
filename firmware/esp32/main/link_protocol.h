#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * The messages between the STM32 and the ESP32. README.md in the esp32 folder
 * describes them.
 *
 * Portable C with no ESP-IDF calls, so it can be tested on a PC.
 */

#define LINK_LINE_MAX 32U /* Longest line, without its ending */

/*
 * A repeat of an alert that was already sent is confirmed but not sent again.
 * After this long without hearing that number, it counts as a new alert,
 * because the STM32 starts its numbers again whenever it restarts.
 */
#define LINK_REPEAT_MS (10U * 60U * 1000U)

typedef struct {
    char line[LINK_LINE_MAX + 1U];
    size_t length;
    bool too_long; /* Ignore the rest of this line */

    bool any_sent;
    uint32_t sent_id;
    uint32_t sent_heard_ms; /* When sent_id was last sent or repeated */
} link_protocol;

void link_protocol_init(link_protocol *p);

/*
 * Give it each byte received. Returns true when the byte completes a valid
 * "DONE <id>" line. Anything else, such as noise, is ignored.
 */
bool link_protocol_receive(link_protocol *p, char byte, uint32_t *id);

/* True if this alert has already been sent, so it only needs an OK. */
bool link_protocol_is_repeat(link_protocol *p, uint32_t id, uint32_t now_ms);

/* Call once the phone alert has really gone out. */
void link_protocol_sent(link_protocol *p, uint32_t id, uint32_t now_ms);
