# ADXL345 driver

Sets up an ADXL345 accelerometer and reads it: 100 readings a second, +/-16 g,
256 counts per g. It is plain C with no register access. The board supplies two
I2C functions, as `src/main.c` in `firmware/stm32f446re` does.

**Status:** passes PC tests and simulation, not yet tested with a real sensor.

1. Call `adxl345_init()`.
2. Call `adxl345_available()` at least every 0.3 s to see how many readings wait.
3. Call `adxl345_read()` once for each.
4. After any error, or if readings stop, start again from step 1.

`make -C firmware/adxl345 test` runs the tests. It needs a PC compiler such as
`gcc`; the Arm compiler can't build them.

The reasons behind the design are in
[`docs/decisions/adxl345.md`](../../docs/decisions/adxl345.md).
