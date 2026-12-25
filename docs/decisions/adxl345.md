# ADXL345 driver and recorder decisions

2026-12-25. Status: working on a real NUCLEO-F446RE. Recovery from a loose wire or
power loss has been tested only in simulation. The driver is in [`firmware/adxl345`](../../firmware/adxl345).

**Let the sensor time the readings.** It measures 100 times a second on its own
clock and queues up to 32 readings. The firmware empties the queue every
millisecond or two. A timer on the STM32 would drift against the sensor's clock,
and so would sometimes read a value twice or miss one.

**Full resolution at +/-16 g.** Gravity uses up to 1 g of the range, so +/-2 g
could go off the scale in a hard spin. Full resolution keeps 256 counts per g.

**No interrupt pins.** Checking the queue over I2C needs no extra wires, and the
queue allows about 0.3 s of delay before anything is lost.

**The board passes in its I2C functions.** The driver has no STM32 addresses, so
it can be tested on a PC and used on either board.

**No readings for 0.2 s means the sensor needs restarting.** After a brief power
loss, the ADXL345 still answers but is back in standby with an empty queue.

**The time on each line is when the STM32 read it.** It can be a few milliseconds
late. Readings are evenly spaced, so use their order for precise timing.

## Measured on the board

30 readings in a row took 308 ms, so this sensor gives about 97 readings a second,
not exactly 100. The steps were 10 ms, with a 12 ms step now and then as the two
clocks drift apart. None were missing.

One "second" of 100 readings is therefore about 1.03 s. That makes a 5-minute wait
about 8 s longer, which doesn't matter for detecting the end of a load. Use the
measured rate, not 100, to work out vibration frequencies from a recording.

## Known limit

If a wire comes loose in the middle of a reading, that one line can hold wrong
numbers. An error message follows it. The detector should drop the current second
whenever a read fails, which `vibration_restart()` is for.
