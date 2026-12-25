# What's needed

What is missing between today's bring-up test and an alert on a phone. The
choices marked "suggested" are not decided yet.

## Software to write

In the order they should be built, once the board test passes:

| Part | Job | Suggested functions |
| --- | --- | --- |
| ADXL345 driver | Checks the ID, sets the rate and range, reads X, Y and Z | `adxl345_init()`, `adxl345_read()` |
| Millisecond timer | Replaces the `delay()` loop, using the chip's built-in SysTick timer | `time_init()`, `time_ms()` |
| 100 Hz sampler | Reads the sensor every 10 ms. Also used to record the washer | Part of `main.c` |
| Application loop | Connects sampler, vibration level, state machine and alert | Replaces the test in `main.c` |
| Alert sender | Tells the ESP32 a load is done and waits for it to confirm | `alert_send()` |
| ESP32 firmware | Joins Wi-Fi and sends the phone notification | In `firmware/esp32` |

Things to know when writing them:

- **Sensor range.** The ADXL345 starts at ±2 g, and gravity can use up 1 g of that,
  so a hard spin could go off the scale. Full-resolution ±16 g (`0x0B` in register
  `0x31`) avoids this and still gives 256 counts per g, so nothing else changes.
- **Sensor rate.** It already defaults to 100 readings a second.
- **SysTick** needs its own handler in `startup.c`. Its slot currently points to
  `Default_Handler`, which stops the program.
- **The alert needs a reply.** `washer_alert_sent()` should be called only after
  the ESP32 confirms, so this serial link must receive as well as send. USART1 on
  PA9 (D8) and PA10 (D2) is free. `uart.c` only sends today.

## Hardware to add

| Part | Needed for | When |
| --- | --- | --- |
| ESP32 development board | Wi-Fi, which the STM32 doesn't have | For phone alerts |
| USB power supply | Running without a PC | When it's installed at the washer |
| Case and a firm mount | Protecting the board and holding the sensor tight. A loose sensor adds its own rattle | When it's installed |
| Two 4.7 kOhm resistors | I2C pull-ups | Only if reads are unreliable |

Until the ESP32 is added, the LED and serial output can stand in for the alert.

## Libraries

**STM32: none to add.** The firmware uses no HAL and no C library. The detector
logic needs one 64-bit division routine from `libgcc`, which comes with the
compiler and is already linked by the Makefile. The Makefile does need new entries
for `vibration.c` and `washer.c`.

**ESP32: suggested, all included in Espressif's ESP-IDF:**

| ESP-IDF part | Job |
| --- | --- |
| `esp_wifi`, `esp_event`, `esp_netif` | Join the Wi-Fi network |
| `nvs_flash` | Storage that Wi-Fi needs, and a place for the network name and password |
| `esp_http_client` | Send the notification request |
| `esp_crt_bundle` | Check the server's HTTPS certificate |
| UART driver | Talk to the STM32 |

**Notification service: suggested, [ntfy](https://docs.ntfy.sh/publish/).** The
ESP32 sends one HTTPS POST and the ntfy phone app shows it, with no account needed.
The topic name works like a password, so make it hard to guess, and keep it and the
Wi-Fi password out of this repo.

**Tools:** `make`, the Arm GNU toolchain and STM32CubeProgrammer for the STM32, a PC
compiler such as `gcc` for the detector tests, and ESP-IDF once the ESP32 starts.

## Still to find out

- Does the I2C and serial code work on the real board?
- What do real loads look like? Every threshold is a guess until there are
  recordings at 100 readings a second.
- Should the ESP32 only send alerts, or replace the STM32? This page assumes it
  only sends alerts.
