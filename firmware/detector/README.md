# Laundry detector logic

Decides when a load is done from accelerometer readings. It is plain C with no
register access, so the same files run on either board and on a PC.

**Status:** tested with made-up data and one whole fast wash, where the alert comes
about 5 minutes after the washer stops. The normal 45-minute cycle still needs
testing. It is not connected to the firmware yet.

- `vibration.c` turns each second of readings into one level, in mg
  (thousandths of a g), with gravity removed.
- `washer.c` turns one level per second into a washer state.

## States

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Running: 60 s of shaking
    Running --> Spinning: 30 s of strong shaking
    Spinning --> MaybeDone: 30 s quiet
    Running --> MaybeDone: 30 s quiet, spin already seen
    MaybeDone --> Running: 5 s of shaking
    MaybeDone --> Done: 5 min quiet in total
    Running --> Done: 30 min quiet, no spin seen
    Done --> Idle: alert sent
    Done --> Running: 60 s of shaking (new load)
```

Shaking times count up while the washer shakes and back down while it doesn't.
A door slam drains away, but a drum that pauses to change direction still adds up.

## Settings

They are all in `washer_default_config` in `washer.c`. Shaking means 9 mg or
more, and strong shaking means 150 mg or more.

## Using it

Take 100 readings a second. Then, once a second, call exactly one of:

- `washer_update()` with the new level, on `VIBRATION_READY`
- `washer_sensor_missing()`, if any reading failed or on `VIBRATION_FROZEN`.
  After a failed reading, also call `vibration_restart()`

When the state is `WASHER_DONE`, send the alert, then call
`washer_alert_sent()`. If sending fails, don't call it, and try again.

`sensor_fault` in the `washer` struct is true after 10 seconds without readings.

## Tests

`make -C firmware/detector test` needs `make` and a PC compiler such as `gcc`.
The Arm compiler can't build it.

Two of the tests use real recordings, both in `test/`:

- `first-recording.csv`: 20 seconds of raw readings, as `ms,x,y,z`.
- `fast-wash.csv`: a whole load, as `seconds,level in mg`. A level of -1 means no
  reading. The raw log is 5 MB, so it isn't in the repo.

The reasons behind the design are in
[`docs/decisions/washer-state-machine.md`](../../docs/decisions/washer-state-machine.md).
