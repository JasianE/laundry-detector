# ESP32 phone alert firmware

Waits for the STM32 to say a load is done, then sends a phone notification through
[ntfy](https://ntfy.sh). It is written for the ESP32-WROOM-32E module and the
ESP32-DevKitC-32E board, using ESP-IDF.

**Status (2026-12-25): not run on a real ESP32 yet.** It builds with ESP-IDF 6.1.1. In
Espressif's emulator, the serial link and the notification request worked against a
pretend server. The emulator has no Wi-Fi, so joining Wi-Fi and the secure
connection to ntfy.sh are untested. The STM32 doesn't send anything yet either.

## Set up

1. Install ESP-IDF 6.1 with
   [Espressif's installer](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html),
   and open the ESP-IDF terminal it adds.
2. Install the ntfy app on your phone and subscribe to a topic you make up. **The topic
   works like a password**, so make it long and random. Use letters, numbers, `_` and
   `-`, up to 64 characters.
3. In this folder, run `idf.py menuconfig`. Under **Laundry alert**, enter the Wi-Fi
   name, Wi-Fi password and topic. The ESP32 only works with 2.4 GHz Wi-Fi.
4. Plug in the board and run `idf.py -p COM5 flash monitor`, using your own port.
   Ctrl+] closes the monitor.
5. When it says `connected`, press the **BOOT** button. A test alert should reach your
   phone. This doesn't need the STM32.

**This repo is public.** Your settings are saved in `sdkconfig` and `build/`, which git
ignores. Don't add either one, and don't run `idf.py save-defconfig`: it would copy the
password into `sdkconfig.defaults`, which git does track.

## Wiring

| STM32 | ESP32 |
| --- | --- |
| PA9 (D8), USART1 TX | IO16, UART2 RX |
| PA10 (D2), USART1 RX | IO17, UART2 TX |
| GND | GND |

Both chips use 3.3 V signals. The ESP32's pins can be changed in `menuconfig`.

## Messages

115200 baud, 8 data bits, no parity, 1 stop bit. Each message is a line of text ending
in `\n`. `\r\n` works too.

| Direction | Line | Meaning |
| --- | --- | --- |
| STM32 to ESP32 | `DONE 7` | Load number 7 is done. Send an alert |
| ESP32 to STM32 | `OK 7` | ntfy accepted the alert. Call `washer_alert_sent()` |
| ESP32 to STM32 | `FAIL 7` | It wasn't sent, for example because Wi-Fi is down. Try again |

What the STM32 needs to do:

- **Use a new number for each load**, from 0 to 4294967295. Counting up from 1 is fine.
- **Keep the same number when trying again.** The ESP32 answers `OK` to a repeat it has
  already sent, without sending a second alert.
- **Wait 30 seconds before trying again**, after a `FAIL` or no answer. A slow network
  can delay the answer.
- **Ignore an answer with a different number.** It belongs to an older request.

The ESP32 ignores any line it doesn't understand and sends nothing back. It forgets a
number 10 minutes after last hearing it, so an STM32 that restarts can count from 1
again. If the STM32 restarts and reuses a number sooner than that, the new alert is
treated as a repeat and not sent.

## Files

| File | Job |
| --- | --- |
| `main/main.c` | Starts everything, answers the STM32, and watches the BOOT button |
| `main/link_protocol.c` | Reads `DONE` lines and spots repeats. Plain C, tested on a PC |
| `main/ntfy.c` | Sends one notification over HTTPS |
| `main/wifi.c` | Joins Wi-Fi, and tries again every 5 seconds if it drops |
| `main/Kconfig.projbuild` | The settings shown in `menuconfig` |
| `sdkconfig.defaults` | Settings everyone shares. No secrets |

## Tests

`make -C firmware/esp32 test` checks the message handling on a PC. It needs `make` and
`gcc`, but not ESP-IDF.

The reasons behind the design are in
[`docs/decisions/esp32.md`](../../docs/decisions/esp32.md).
