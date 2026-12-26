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

## What the first recording shows

2026-12-26. The log file wasn't saved, so this is the 20.7 seconds that could be
copied from the PuTTY window, about 35 minutes after the board was reset. It is
in [`first-recording.csv`](../../firmware/detector/test/first-recording.csv).

| Part of the clip | Level |
| --- | --- |
| Still, first 1.8 s | 5 mg |
| Faint constant hum, to about 5 s | 11 to 13 mg |
| Shaking begins, to about 8 s | 20 to 25 mg |
| Strong shaking, about 4 s | 132 to 240 mg |
| Steady shaking, last 8 s | 49 to 60 mg |

**Keep the shaking threshold at 30 mg.** It is over twice the still and humming
levels, and well under the steady shaking.

**Leave the spin threshold at 150 mg for now, but expect it to change.** Only
three seconds in the clip reach it, and a spin needs 60. The steady shaking is
well below it. The shaking pattern repeats about 5 times a second and is slowly
speeding up when the clip ends, which looks like a drum ramping up to a spin. The
clip stops too soon to show how hard the full spin shakes. If that is also near
50 mg, the spin would be missed and the alert would wait for 30 quiet minutes.

## Still open

- The spin threshold and all the times are guesses. Set them from recordings of
  whole loads.
- If a pause after a middle spin lasts over 5 minutes, the alert comes early.
  The recordings will show how long this washer's pauses are.
- The state stays Spinning if the washer goes from a spin into washing without a
  30-second pause. This doesn't affect the alert.
- The alert itself isn't written yet, and the recorder doesn't call this logic yet.
