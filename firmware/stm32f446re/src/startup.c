#include <stdint.h>

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern uint32_t _estack;

extern int main(void);

void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));

/* Used unless another file defines SysTick_Handler, as src/time.c does. */
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler"), noreturn));

enum {
    CORE_VECTOR_COUNT = 16,
    STM32F446_IRQ_COUNT = 97,
    VECTOR_COUNT = CORE_VECTOR_COUNT + STM32F446_IRQ_COUNT
};

/* 113 entries occupy 452 bytes; Cortex-M4 VTOR alignment requires 512 bytes. */
__attribute__((section(".vectors"), used, aligned(512)))
const uintptr_t vector_table[VECTOR_COUNT] = {
    [0]  = (uintptr_t)&_estack,
    [1]  = (uintptr_t)Reset_Handler,
    [2]  = (uintptr_t)Default_Handler, /* NMI */
    [3]  = (uintptr_t)Default_Handler, /* HardFault */
    [4]  = (uintptr_t)Default_Handler, /* MemManage */
    [5]  = (uintptr_t)Default_Handler, /* BusFault */
    [6]  = (uintptr_t)Default_Handler, /* UsageFault */
    [11] = (uintptr_t)Default_Handler, /* SVCall */
    [12] = (uintptr_t)Default_Handler, /* Debug monitor */
    [14] = (uintptr_t)Default_Handler, /* PendSV */
    [15] = (uintptr_t)SysTick_Handler,
    [16 ... VECTOR_COUNT - 1] = (uintptr_t)Default_Handler
};

void Reset_Handler(void) {
    uint32_t *source = &_sidata;

    for (uint32_t *destination = &_sdata; destination < &_edata;) {
        *destination++ = *source++;
    }

    for (uint32_t *destination = &_sbss; destination < &_ebss;) {
        *destination++ = 0U;
    }

    (void)main();
    Default_Handler();
}

void Default_Handler(void) {
    while (1) {
        __asm volatile ("wfi");
    }
}
