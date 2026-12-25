#include "time.h"

#define CPU_HZ 16000000UL

struct systick {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
};

#define SYSTICK ((struct systick *)(uintptr_t)0xE000E010UL)

#define SYSTICK_ENABLE    (1UL << 0)
#define SYSTICK_INTERRUPT (1UL << 1)
#define SYSTICK_CPU_CLOCK (1UL << 2)

static volatile uint32_t milliseconds;

/* Replaces the default handler in startup.c. */
void SysTick_Handler(void);
void SysTick_Handler(void) {
    milliseconds++;
}

void time_init(void) {
    SYSTICK->LOAD = CPU_HZ / 1000U - 1U;
    SYSTICK->VAL = 0U;
    SYSTICK->CTRL = SYSTICK_CPU_CLOCK | SYSTICK_INTERRUPT | SYSTICK_ENABLE;
}

uint32_t time_ms(void) {
    return milliseconds;
}

void time_wait_ms(uint32_t ms) {
    const uint32_t start = milliseconds;

    /* The first tick can come at once, so wait for one more than asked. */
    while (milliseconds - start <= ms) {
        __asm volatile ("wfi");
    }
}
