#pragma once

#include <stdint.h>

/* Millisecond clock on SysTick. Assumes the 16 MHz reset clock. */
void time_init(void);

/*
 * Milliseconds since time_init(). Wraps to 0 after 49 days, so compare times
 * by subtracting: time_ms() - start >= 100U.
 */
uint32_t time_ms(void);

/* Sleep until at least ms milliseconds have passed. */
void time_wait_ms(uint32_t ms);
