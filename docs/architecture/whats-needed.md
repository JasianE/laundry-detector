# What's needed

What is missing between today's recorder and an alert on a phone. The
choices marked "suggested" are not decided yet.

## Software to write

In the order they should be built, once the board test passes:

| Part | Job | Suggested functions |
| --- | --- | --- |
| Application loop | Connects the readings, vibration level, state machine and alert | Replaces the recorder in `main.c` |
| Alert sender | Tells the ESP32 a load is done and waits for it to confirm | `alert_send()` |
| ESP32 firmware | Joins Wi-Fi and sends the phone notification | In `firmware/esp32` |

Things to know when writing them:

- **A failed read** means calling `vibration_restart()`, and
  `washer_sensor_missing()` for that second.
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

- Do the ADXL345 driver and 100 Hz recorder work on the real board?
- What do real loads look like? Every threshold is a guess until there are
  recordings at 100 readings a second.
- Should the ESP32 only send alerts, or replace the STM32? This page assumes it
  only sends alerts.
