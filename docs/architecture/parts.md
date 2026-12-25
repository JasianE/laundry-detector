# Parts

"Built" means written and passing in simulation or PC tests. The board firmware and
sensor driver also work on a real board. The detector logic and ESP32 firmware have not
run on one yet.

## Hardware

| Part | Job | Status |
| --- | --- | --- |
| NUCLEO-F446RE | Runs the firmware. Has a built-in ST-LINK for flashing and USB serial | Current target |
| ADXL345 on a GY-291 module | Measures acceleration on X, Y and Z | [Wiring](../../hardware/README.md) written |
| Green LED (LD2, PA5) | Shows whether the sensor is answering | Used by `main.c` |
| NUCLEO-L552ZE-Q | The earlier board. Its firmware only blinks an LED | Not being developed |
| ESP32-WROOM-32E | Sends the phone alert over Wi-Fi | [Firmware](../../firmware/esp32) written, not run on a real one |

### Pins and peripherals in use (F446RE)

| Pin | Peripheral | Connected to |
| --- | --- | --- |
| PB8 (D15) | I2C1 SCL | ADXL345 SCL |
| PB9 (D14) | I2C1 SDA | ADXL345 SDA |
| PA2 | USART2 TX | ST-LINK, then USB to the PC |
| PA5 (D13) | GPIO output | Green LED |

The chip runs from its internal 16 MHz clock, the default after reset. The I2C and
serial speeds are calculated from it, so changing the clock means changing both.

## Board firmware: `firmware/stm32f446re`

| File | Job | Status |
| --- | --- | --- |
| `Core/Inc/startup.c` | Vector table. Prepares memory, then calls `main()` | Built |
| `linker.ld` | Places code in 512 KB flash and data in 128 KB RAM | Built |
| `Core/Inc/stm32f4_*.h` | Register layouts for clock, GPIO, I2C and USART, plus GPIO helpers | Built |
| `src/i2c.c` | Reads and writes sensor registers. Has a limit on every wait and frees a stuck bus | Built |
| `src/uart.c` | Prints text and numbers to the PC | Built |
| `src/time.c` | Millisecond clock, using the SysTick timer | Built |
| `src/main.c` | Prints 100 readings a second for recording. Will become the application loop | Built |

## Sensor driver: `firmware/adxl345`

| File | Job | Status |
| --- | --- | --- |
| `adxl345.c` | Sets up the ADXL345 and reads it, through the board's I2C functions | Built |
| `test/test_adxl345.c` | Tests it against a pretend sensor on a PC | Passing |

## Detector logic: `firmware/detector`

| File | Job | Status |
| --- | --- | --- |
| `vibration.c` | Turns one second of readings into one shaking level in mg, without gravity | Built, not connected |
| `washer.c` | Turns one level a second into idle, running, spinning, maybe done or done | Built, not connected |
| `test/test_detector.c` | Tests both with made-up data on a PC | Passing |

## Phone alerts: `firmware/esp32`

| File | Job | Status |
| --- | --- | --- |
| `main/main.c` | Answers the STM32, and sends a test alert when BOOT is pressed | Built, `DONE` handling run in an emulator |
| `main/link_protocol.c` | Reads the STM32's messages and spots repeats | Built, tested on a PC |
| `main/ntfy.c` | Sends one phone notification | Built, run in an emulator without HTTPS |
| `main/wifi.c` | Joins Wi-Fi and reconnects | Built, never run |
| `test/test_link_protocol.c` | Tests the message handling on a PC | Passing |

## Not written yet

The application loop, and the STM32's serial receive and alert sender. They are described in [What's needed](whats-needed.md).
