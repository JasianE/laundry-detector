# STM32F446RE firmware

Bare-metal code for the NUCLEO-F446RE. It reads an ADXL345 100 times a second and
prints every reading, so a washer can be recorded on a PC. The green LED (LD2,
PA5) shows how it is going:

| LED | Meaning |
| --- | --- |
| Solid | Readings are arriving |
| Fast blink | Nothing answers at address 0x53. Check the wiring |
| Slow blink | Timeout, bus error, or a device that isn't an ADXL345 |

To see the readings, open the ST-LINK's COM port in a serial terminal at 115200
baud, 8 data bits, no parity, 1 stop bit. Each line is `ms,x,y,z`: milliseconds
since the start, then raw counts (256 per g). Lines starting with `#` are messages.
If the sensor is unplugged, the firmware tries again every second.

`src/main.c` only sets things up and runs the main loop. Each other module in `src`
has a header beside it that describes it. `Core/Inc` holds only the chip's register
headers. The sensor driver is in
[`firmware/adxl345`](../adxl345), and the wiring is in
[`hardware/README.md`](../../hardware/README.md).

Build with `make -C firmware/stm32f446re`; use `make -C firmware/stm32f446re flash` to program through the Nucleo board's onboard ST-LINK.

This target deliberately has its own RCC/GPIO definitions, startup code,
linker script, and Makefile. They must not be shared with the STM32L5 target:
the families differ in clock-control registers, exception layout, and memory
configuration.
