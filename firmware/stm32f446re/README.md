# STM32F446RE firmware

Bare-metal code for the NUCLEO-F446RE. It reads an ADXL345 over I2C1 and shows
the result on PA5, the board's green LD2 LED:

| LED | Meaning |
| --- | --- |
| Solid | The sensor is answering and its ID is correct |
| Fast blink | Nothing answers at address 0x53. Check the wiring |
| Slow blink | Timeout, bus error, or an unexpected ID |

For details, watch `i2c_test` in a debugger. The I2C functions are declared in
`src/i2c.h`. Wiring is in [`hardware/README.md`](../../hardware/README.md).

Build with `make -C firmware/stm32f446re`; use `make -C firmware/stm32f446re flash` to program through the Nucleo board's onboard ST-LINK.

This target deliberately has its own RCC/GPIO definitions, startup code,
linker script, and Makefile. They must not be shared with the STM32L5 target:
the families differ in clock-control registers, exception layout, and memory
configuration.
