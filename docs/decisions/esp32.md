# ESP32 phone alerts

2026-12-25. The code is in [`firmware/esp32`](../../firmware/esp32).

## Decisions

**Keep the STM32 and add an ESP32 for Wi-Fi.** The STM32 decides when a load is done.
The ESP32 only passes that on. They talk over a serial link, not an SD card: two chips
can't safely share a card, and a card can't tell the other chip that something changed.

**Use ESP-IDF, not bare metal.** Espressif provides Wi-Fi only as a library, and HTTPS
is too large to write by hand.

**Send alerts through ntfy.** It takes one HTTPS request and has a free phone app with
no account. The catch is that anyone who knows the topic can read or send alerts.

**Use lines of text.** They can be read and typed in a serial terminal, which makes each
end testable without the other.

**Answer only after ntfy accepts the alert.** An `OK` for merely receiving the message
would lose the alert if Wi-Fi was down.

**The STM32 does the retrying.** Its state machine already stays in Done until the alert
is sent. A second retry system on the ESP32 could disagree with it.

**Number each load.** If an `OK` gets lost, the STM32 asks again. The number lets the
ESP32 see that it's a repeat, so the phone doesn't get two alerts. If ntfy accepts an
alert but its answer gets lost, a second alert can still happen. That is better than none.

**No checksum.** A damaged line is almost always ignored, and the STM32 asks again.

**Use IO16 and IO17.** They have no role in starting the chip. Versions of the module
with extra memory use IO16 for it, so buy one without "R2" in the name.

**Make BOOT send a test alert.** It checks Wi-Fi and ntfy without the STM32 or a washer.

**Use the larger app layout.** The program is about 1 MB, which left 4% free in the
default layout. The larger one has about a third free. Neither supports updates over Wi-Fi.

**Set the content type before the message body.** In ESP-IDF 6.1.1,
`esp_http_client_set_post_field()` fails without it. The emulator test found this.

## Still open

- Nothing has run on a real ESP32. Wi-Fi and HTTPS are untested.
- The STM32's side of the link isn't written yet.
- The Wi-Fi password is stored unencrypted in the ESP32's flash. Anyone holding the
  board could read it.
