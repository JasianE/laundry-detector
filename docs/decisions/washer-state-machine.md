# Washer state machine

2026-12-24. The code is in [`firmware/detector`](../../firmware/detector).

## Decisions

**Keep the logic separate from the hardware.** It has no register access, so it
can be tested on a PC and used on either board. The rule against sharing code
between boards is about startup, clock and pin code, which this doesn't touch.

**Measure shaking as the RMS around each second's average.** Gravity is constant,
so subtracting the average removes it however the sensor is mounted. The
arithmetic uses integers because the build uses software floating point.

**Count seconds by counting levels, not by reading a clock.** One level is one
second, so a whole load can be tested in milliseconds.

**Count shaking up and down instead of requiring it nonstop.** Drums stop to
change direction, so 30 unbroken seconds might never happen.

**Any later quiet spell counts once a spin has been seen.** Some washers tumble
lightly after the last spin. Without this, that load would wait for another spin
that never comes.

**Alert after 30 quiet minutes even without a spin.** Otherwise a spin threshold
that is set too high would mean no alert at all. The cost is that a cancelled
load or a very long soak can cause a false alert.

**A missing sensor never counts as quiet.** While readings are missing the state
holds. After 10 seconds it reports a fault, and all the timers start again when
readings return. An alert can be late, but a loose wire can't cause one.

**A perfectly constant reading counts as missing.** If the ADXL345 loses power
briefly, it restarts in standby and repeats one value, which would look like a
quiet washer. A working one always shows some noise: on the board, a still
sensor's numbers flickered by a count or two.

**Stay in Done until the alert is sent.** A failed Wi-Fi alert can be retried.
If a new load starts first, it replaces the old alert.

## Still open

- Every threshold and time is a guess. Set them from recordings of real loads.
- If a pause after a middle spin lasts over 5 minutes, the alert comes early.
  The recordings will show how long this washer's pauses are.
- The state stays Spinning if the washer goes from a spin into washing without a
  30-second pause. This doesn't affect the alert.
- The [ESP32 firmware](esp32.md) can send the alert, but the STM32 doesn't ask it to
  yet, and the recorder doesn't call this logic yet.
