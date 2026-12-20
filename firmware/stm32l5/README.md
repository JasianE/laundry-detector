# STM32L5 firmware

# Scope

The first ported code is a small STM32L5 GPIO/RCC helper in `Core/Inc`. It was
adapted from the ADXL345 bare-metal experiment and fixes its missing GPIO clock
enable. It is useful only if the laundry detector uses an STM32L5-class MCU;
it must not be treated as a generic STM32 HAL.

The old project's startup routine, linker script, Makefile, and SysTick header
were deliberately not copied: they either contain correctness defects or bake
in an unverified part/memory configuration.

See [`../../docs/plans/stm32-adxl345-port.md`](../../docs/plans/stm32-adxl345-port.md)
for the integration sequence and decision gates.
