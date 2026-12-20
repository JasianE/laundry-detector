#include <stdint.h>

// 1. Must write down all the sections / variables that are defined by the linker script.
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern uint32_t _estack;

extern int main(void);

void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));

enum {
    CORE_VECTOR_COUNT = 16, // core essential interrupts required from an MCU
    STM32L552_IRQ_COUNT = 109,
    VECTOR_COUNT = CORE_VECTOR_COUNT + STM32L552_IRQ_COUNT
};

__attribute__((section(".vectors"), used, aligned(512)))
const uintptr_t vector_table[VECTOR_COUNT] = {
    [0]  = (uintptr_t)&_estack,
    [1]  = (uintptr_t)Reset_Handler,
    [2]  = (uintptr_t)Default_Handler,
    [3]  = (uintptr_t)Default_Handler, /* HardFault */
    [4]  = (uintptr_t)Default_Handler, /* MemManage */
    [5]  = (uintptr_t)Default_Handler, /* BusFault */
    [6]  = (uintptr_t)Default_Handler, /* UsageFault */
    [7]  = (uintptr_t)Default_Handler, /* SecureFault */
    [8]  = 0U,                         /* Reserved */
    [9]  = 0U,                         /* Reserved */
    [10] = 0U,                         /* Reserved */
    [11] = (uintptr_t)Default_Handler, /* SVCall */
    [12] = (uintptr_t)Default_Handler, /* Debug monitor */
    [13] = 0U,                         /* Reserved */
    [14] = (uintptr_t)Default_Handler, /* PendSV */
    [15] = (uintptr_t)Default_Handler, /* SysTick */

    [16 ... VECTOR_COUNT - 1] = (uintptr_t)Default_Handler
};

void Reset_Handler(void) {
    uint32_t *source = &_sidata;
    // this is the interrupt triggered when you click the reset button

    for (uint32_t *destination = &_sdata; destination < &_edata; destination++){ // Start of data to end of data
        *destination = *source;
        source++; 
        // copy every value at the destination to the value of the source
    }

    for (uint32_t *destination = &_sbss; destination < &_ebss; destination++){
        *destination = 0; // set everything to nothing
    }

    main();

    // if this returns

    Default_Handler();
}

void Default_Handler(){
    while(1){
        __asm volatile("wfi"); // tells cpu to sleep until an interrupt occurs
    }
}


// RECALL: BSS is where zero initialized global and static vars go
// .data is where nonzereo initial values go
// .rodata are where constants and string lit in flash
// stack is local vars and fcn calls
// heap, 