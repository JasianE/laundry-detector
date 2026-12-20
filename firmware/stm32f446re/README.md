# STM32F446RE firmware

Bare-metal board-bring-up code for the NUCLEO-F446RE. The baseline configures
PA5, the board's green LD2 LED, as an output and blinks it.

Build with `make -C firmware/stm32f446re`; use `make -C firmware/stm32f446re flash` to program through the Nucleo board's onboard ST-LINK.

This target deliberately has its own RCC/GPIO definitions, startup code,
linker script, and Makefile. They must not be shared with the STM32L5 target:
the families differ in clock-control registers, exception layout, and memory
configuration.
