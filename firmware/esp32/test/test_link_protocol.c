/* Tests the serial link's messages on a PC. */
#include <stdio.h>

#include "../main/link_protocol.h"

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

/* Returns how many alerts the text asked for, and the last one's id. */
static int receive(link_protocol *p, const char *text, uint32_t *id) {
    int count = 0;
    for (; *text != '\0'; text++) {
        count += link_protocol_receive(p, *text, id);
    }
    return count;
}

static void test_valid(void) {
    link_protocol p;
    uint32_t id = 0U;
    link_protocol_init(&p);
    CHECK(receive(&p, "DONE 7\n", &id) == 1 && id == 7U);
    CHECK(receive(&p, "DONE 8\r\n", &id) == 1 && id == 8U);
    CHECK(receive(&p, "DO", &id) == 0);
    CHECK(receive(&p, "NE 9\nDONE 10\n", &id) == 2 && id == 10U);
    CHECK(receive(&p, "DONE 0\n", &id) == 1 && id == 0U);
    CHECK(receive(&p, "DONE 4294967295\n", &id) == 1 && id == UINT32_MAX);
}

static void test_invalid(void) {
    static const char *const lines[] = {
        "\n",       "\r\n",       "DONE\n",    "DONE \n",           "DONE x\n",
        "DONE 1x\n", "DONE -1\n", "DONE  1\n", "DONE 4294967296\n", "done 1\n",
        "xDONE 1\n", "OK 1\n",    "DONE 1 \n", "\xff\x80\n",
    };
    link_protocol p;
    uint32_t id;
    link_protocol_init(&p);
    for (size_t i = 0U; i < sizeof lines / sizeof lines[0]; i++) {
        CHECK(receive(&p, lines[i], &id) == 0);
        CHECK(receive(&p, "DONE 5\n", &id) == 1 && id == 5U); /* It recovers */
    }

    /* A zero byte must not hide what follows it. */
    CHECK(receive(&p, "DONE 1", &id) == 0);
    CHECK(!link_protocol_receive(&p, '\0', &id));
    CHECK(receive(&p, "2\n", &id) == 0);

    /* Longer than the buffer, with something that looks valid at the end. */
    for (int i = 0; i < 1000; i++) {
        CHECK(!link_protocol_receive(&p, 'a', &id));
    }
    CHECK(receive(&p, "DONE 1\n", &id) == 0);
    CHECK(receive(&p, "DONE 6\n", &id) == 1 && id == 6U);
}

static void test_repeats(void) {
    link_protocol p;
    link_protocol_init(&p);
    uint32_t now = UINT32_MAX - 1000U; /* The clock wraps during this test */

    CHECK(!link_protocol_is_repeat(&p, 0U, now)); /* Nothing sent yet */
    CHECK(!link_protocol_is_repeat(&p, 1U, now));
    CHECK(!link_protocol_is_repeat(&p, 1U, now)); /* It failed, so try again */
    link_protocol_sent(&p, 1U, now);
    CHECK(!link_protocol_is_repeat(&p, 2U, now));

    /* Repeats never send again, however long the STM32 keeps asking. */
    for (int i = 0; i < 100; i++) {
        now += 30000U;
        CHECK(link_protocol_is_repeat(&p, 1U, now));
    }

    /* The STM32 restarted, and this is a later load with the same number. */
    now += LINK_REPEAT_MS;
    CHECK(!link_protocol_is_repeat(&p, 1U, now));
}

int main(void) {
    test_valid();
    test_invalid();
    test_repeats();

    printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
