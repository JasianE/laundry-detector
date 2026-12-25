# I2C decisions

Status: reads the ADXL345 on a real NUCLEO-F446RE (2026-12-24). Recovery from a
loose wire or stuck bus has been tested only in simulation.
Applies to the NUCLEO-F446RE. The STM32L5 has a different I2C peripheral.

**I2C instead of SPI.** It needs two signal wires, and SPI1's default clock pin
on the Nucleo header (PA5) is also the LED. The original plan suggested SPI.

**I2C1 on PB8 and PB9.** These are the header pins labelled D15 (SCL) and D14
(SDA).

**88 kHz instead of 100 kHz.** The STM32F446 errata (2.4.3) says the
repeated-START setup time can be violated between 88 and 100 kHz, and every
register read uses a repeated START.

**Blocking, with a limit on every wait.** Polling is simpler than interrupts and
fast enough here: at 100 samples a second, reading X, Y and Z takes about 1 ms
out of every 10. The limits mean a loose wire gives an error instead of a hang.

**Init frees a stuck bus.** If the MCU resets during a read, the sensor can be
left holding SDA low. `i2c1_init()` clocks SCL by hand until it lets go, so
calling it again is also how the firmware recovers from errors.

**False bus errors are ignored.** The errata (2.4.6) says `BERR` can be set by
mistake in master mode. A real bus error ends in a timeout instead.

**No 2-byte reads.** This peripheral needs a separate sequence for exactly two
bytes. The ADXL345 code only reads 1 or 6, so a length of 2 returns
`I2C_BAD_LENGTH`.
