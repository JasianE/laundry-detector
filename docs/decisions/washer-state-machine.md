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

## What the recordings show

2026-12-26, from two recordings of the same washer. Times are since the board
was reset.

| Fast wash, whole load | Level |
| --- | --- |
| Off, 15 minutes after the load | 4 to 6 mg, 8 at most |
| Tumbling and humming | 9 to 18 mg |
| Medium spin, 40 seconds | 40 mg |
| Short bursts, up to 7 seconds | 70 to 215 mg |
| Final spin, 25:11 to 27:03 | about 220 mg |

The other is a [20-second clip](../../firmware/detector/test/first-recording.csv)
of a longer cycle, from the only part of that log that survived. It reads 5 mg
still, 11 to 13 mg humming, up to 240 mg for a few seconds, then a steady 50 mg.

**Shaking starts at 9 mg, not 30.** At 30, most of the wash counted as quiet. The
detector still got the fast wash right, but a long enough spin in the middle would
have set off the alert about 5 minutes before the washer stopped. At 9, the longest quiet
stretch inside the load is 104 seconds, well under the 5 minutes needed.

**A load starts after 60 seconds of shaking, not 30.** The lower shaking level is
easier to reach by accident, and starting late doesn't change the alert.

**A spin takes 30 seconds, not 60.** The strong bursts last 7 seconds at most and
the final spin lasts almost 2 minutes, so 30 separates them. A shorter time also
leaves more room for a sensor dropout during the spin.

**5 seconds of shaking ends a quiet spell, not 10.** Early in the wash the drum
turns for 7 to 10 seconds at a time. At 10, that could add up to a false quiet
spell. A one-second bump still doesn't count.

**Strong shaking stays at 150 mg and the quiet wait stays at 5 minutes.** The final
spin is well over 150. The wait could be shorter for this load, but the pauses in
the 45-minute cycle aren't known yet.

**Sensor dropouts.** The sensor stopped answering for about 2.5 minutes in all,
once for 43 seconds. It dropped out while the washer was off too, so shaking isn't
the only cause. No dropout caused a false alert, and the alert came at 32:11, about
5 minutes after the washer stopped. In simulation, putting the worst two minutes of
dropouts elsewhere in the load never caused an early alert, but could:

- delay the alert by about 7 minutes at most, if they came during the quiet wait
- hide the final spin, so the alert would wait for 30 quiet minutes

The dropouts need fixing in the wiring. The longest one also hid a fast spin that
was seen by eye at about 12 minutes.

## Still open

- The settings come from one fast wash. Check them against a whole 45-minute cycle,
  whose spin may be weaker: the clip's steady 50 mg would not count as a spin.
- Moving the washer or sensor about for a minute can look like a load, and would
  cause an alert 30 quiet minutes later.
- If a pause after a middle spin lasts over 5 minutes, the alert comes early.
  The recordings will show how long this washer's pauses are.
- The state stays Spinning if the washer goes from a spin into washing without a
  30-second pause. This doesn't affect the alert.
- The alert itself isn't written yet, and the recorder doesn't call this logic yet.
