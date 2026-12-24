# Laundry Detector

A bare-metal STM32 project that will use an accelerometer to tell when a laundry load is done. There is no HAL: the startup code, linker script, and register access are all in this repo.

**Status: in progress.** The board setup is written and blinks an LED. The accelerometer driver is next.

## What's here

- **Startup code:** the vector table and a reset handler that copies `.data`, clears `.bss`, and calls `main()`
- **Linker script and Makefile:** builds with the Arm GNU toolchain (`arm-none-eabi-gcc`)
- **GPIO and clock helpers:** direct register access, kept separate for each STM32 family

| Board | Folder |
| --- | --- |
| NUCLEO-F446RE | [`firmware/stm32f446re`](firmware/stm32f446re) |
| NUCLEO-L552ZE-Q | [`firmware/stm32l5`](firmware/stm32l5) |

## Build and flash (NUCLEO-F446RE)

You need `make`, the Arm GNU toolchain, and STM32CubeProgrammer on your PATH. The Makefile is written for Windows.

```
make -C firmware/stm32f446re
make -C firmware/stm32f446re flash
```

## Roadmap

- [x] Startup code, linker script, and LED blink
- [ ] SPI or I2C communication
- [ ] ADXL345 accelerometer driver
- [ ] Record vibration data from a real washer
- [ ] Detect when a load is done

See the [full plan](docs/plans/stm32-adxl345-port.md) for details.
