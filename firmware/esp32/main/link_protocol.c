#include "link_protocol.h"

#include <string.h>

static const char DONE[] = "DONE ";

void link_protocol_init(link_protocol *p) {
    memset(p, 0, sizeof *p);
}

/* Digits only, and it must fit in 32 bits. */
static bool parse_id(const char *text, uint32_t *id) {
    uint32_t value = 0U;
    if (*text == '\0') {
        return false;
    }
    for (; *text != '\0'; text++) {
        if (*text < '0' || *text > '9') {
            return false;
        }
        const uint32_t digit = (uint32_t)(*text - '0');
        if (value > (UINT32_MAX - digit) / 10U) {
            return false;
        }
        value = value * 10U + digit;
    }
    *id = value;
    return true;
}

bool link_protocol_receive(link_protocol *p, char byte, uint32_t *id) {
    if (byte != '\n' && byte != '\r') {
        if (p->length < LINK_LINE_MAX) {
            p->line[p->length++] = byte;
        } else {
            p->too_long = true;
        }
        return false;
    }

    /* "\r\n" ends the line at \r, then leaves an empty line, which is ignored. */
    p->line[p->length] = '\0';
    const bool complete = !p->too_long && strlen(p->line) == p->length;
    p->length = 0U;
    p->too_long = false;

    return complete && strncmp(p->line, DONE, sizeof DONE - 1U) == 0 &&
           parse_id(&p->line[sizeof DONE - 1U], id);
}

bool link_protocol_is_repeat(link_protocol *p, uint32_t id, uint32_t now_ms) {
    if (!p->any_sent || id != p->sent_id || now_ms - p->sent_heard_ms >= LINK_REPEAT_MS) {
        return false;
    }
    p->sent_heard_ms = now_ms;
    return true;
}

void link_protocol_sent(link_protocol *p, uint32_t id, uint32_t now_ms) {
    p->any_sent = true;
    p->sent_id = id;
    p->sent_heard_ms = now_ms;
}
