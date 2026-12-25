# Laundry Detector

A bare-metal STM32 project that will use an accelerometer to tell when a laundry load is done. There is no HAL: the startup code, linker script, and register access are all in this repo.

**Status: in progress.** The firmware reads an ADXL345 100 times a second and prints every reading over USB serial, ready for recording a washer. This works on a NUCLEO-F446RE. Recording real loads is next.

## What's here

- **Startup code:** the vector table and a reset handler that copies `.data`, clears `.bss`, and calls `main()`
- **Linker script and Makefile:** builds with the Arm GNU toolchain (`arm-none-eabi-gcc`)
- **GPIO and clock helpers:** direct register access, kept separate for each STM32 family
- **I2C and serial (F446RE only):** a blocking I2C1 driver and a transmit-only USART2 driver
- **[ADXL345 driver](firmware/adxl345):** sets up the accelerometer and reads it. It works on any board
- **[ESP32 phone alerts](firmware/esp32):** sends a phone notification when the STM32 says a load is done. Not run on a real ESP32 yet
- **Wiring:** [`hardware/README.md`](hardware/README.md)
- **[Recording a wash](docs/recording.md):** how to save a full load's readings to a file
- **How it all fits together:** [`docs/architecture`](docs/architecture), with a diagram, the current API, and what's still needed
- **Why things are the way they are:** [`docs/decisions`](docs/decisions)
- **[Detector logic](firmware/detector):** the vibration measurement and washer state machine, not connected to the firmware yet

| Board | Folder |
| --- | --- |
| NUCLEO-F446RE | [`firmware/stm32f446re`](firmware/stm32f446re) |
| NUCLEO-L552ZE-Q | [`firmware/stm32l5`](firmware/stm32l5) |
| ESP32-DevKitC-32E | [`firmware/esp32`](firmware/esp32) |

## Build and flash (NUCLEO-F446RE)

You need `make`, the Arm GNU toolchain, and STM32CubeProgrammer on your PATH. The Makefile is written for Windows.

```
make -C firmware/stm32f446re
make -C firmware/stm32f446re flash
```

The green LED turns solid when readings are arriving. To see them, open the board's COM port in a serial terminal such as PuTTY at 115200 baud. To save a whole load to a file, follow [Recording a wash](docs/recording.md).

## Roadmap

- [x] Startup code, linker script, and LED blink
- [x] I2C communication
- [x] Serial output
- [x] ADXL345 accelerometer driver and 100 Hz recorder
- [ ] Record vibration data from a real washer
- [x] Washer state machine, tested with made-up data
- [ ] Set its thresholds from the recordings and run it on the board
- [x] ESP32 phone alert firmware, tested in an emulator
- [ ] Test it on a real ESP32
- [ ] Send an alert when a load is done

See the [full plan](docs/plans/stm32-adxl345-port.md) for details.
