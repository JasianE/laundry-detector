# Parts

"Built" means written and passing in simulation or PC tests. The board firmware and
sensor driver also work on a real board. The detector logic has not run on one yet.

## Hardware

| Part | Job | Status |
| --- | --- | --- |
| NUCLEO-F446RE | Runs the firmware. Has a built-in ST-LINK for flashing and USB serial | Current target |
| ADXL345 on a GY-291 module | Measures acceleration on X, Y and Z | [Wiring](../../hardware/README.md) written |
| Green LED (LD2, PA5) | Shows whether the sensor is answering | Set by `led.c` |
| NUCLEO-L552ZE-Q | The earlier board. Its firmware only blinks an LED | Not being developed |
| ESP32 | Would send the phone alert over Wi-Fi | Not started; [`firmware/esp32`](../../firmware/esp32) is empty |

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
| `src/startup.c` | Vector table. Prepares memory, then calls `main()` | Built |
| `linker.ld` | Places code in 512 KB flash and data in 128 KB RAM | Built |
| `Core/Inc/stm32f4_*.h` | Register layouts for clock, GPIO, I2C and USART, plus GPIO helpers | Built |
| `src/i2c.c` | Reads and writes sensor registers. Has a limit on every wait and frees a stuck bus | Built |
| `src/uart.c` | Prints text and numbers to the PC | Built |
| `src/time.c` | Millisecond clock, using the SysTick timer | Built |
| `src/led.c` | Turns the green LED on and off | Built |
| `src/sensor.c` | Starts the ADXL345 over I2C1, retrying until it works, and reports failures | Built |
| `src/recorder.c` | Prints 100 readings a second for recording | Built |
| `src/main.c` | Sets everything up, then runs the sensor and recorder. Will become the application loop | Built |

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
| `test/test_detector.c` | Tests both on a PC, with made-up data and real recordings | Passing |

## Not written yet

The application loop, alert sender and ESP32 firmware. They are described in [What's needed](whats-needed.md).
