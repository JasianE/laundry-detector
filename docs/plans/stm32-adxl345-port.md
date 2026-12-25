# STM32 + ADXL345 port plan

**Progress (2026-12-25):** steps 1 to 4 below are done on the NUCLEO-F446RE. In
step 5, the device ID, a still sensor and the data rate are checked; axis directions
are not. In step 6, the state machine is written but needs
[recordings](../recording.md). What's left is in
[What's needed](../architecture/whats-needed.md).

## Current baseline

The prior `ADXL345-Bare-Metal-Driver` repository did not contain an ADXL345
driver or an SPI/I2C implementation. Its reusable portion was a simple GPIO
register layout and mode helper for STM32L5. Those helpers now live in
`firmware/stm32l5/Core/Inc/` with the required GPIO clock enable added.

The following were intentionally excluded from the port:

- `core/startup.c`: its reset handler never reaches `main()` and its data-copy
  loop increments the destination pointer twice.
- `link.ld` and `Makefile`: the old 2 MiB flash / 192 KiB SRAM configuration
  is not tied to a confirmed laundry-detector part.
- `mcu/systick.h`: it attempts an unrelated RCC write and is not yet usable.

## Decision gate: board contract

Before adding executable STM32 firmware, record these facts in
`hardware/README.md`:

1. Exact MCU and development board, including flash/RAM size.
2. ADXL345 breakout supply voltage and its SPI or I2C mode.
3. MCU pins for SCK/SDA, MISO, MOSI, CS, and optional INT1/INT2.
4. Whether STM32L5 or STM32F446RE is the selected controller. Each now has an
   independent firmware directory; do not share family-specific RCC, startup,
   linker, or GPIO definitions between them.

## Implementation order

1. **Build baseline** — add a part-specific linker script, startup file,
   vector table, and reproducible toolchain command. Verify a clean rebuild
   and SWD flash.
2. **Board bring-up** — configure clock and GPIO, then prove the chosen LED or
   test pin toggles. For STM32L5, use the ported GPIO helper only after its
   exact package/pin is confirmed.
3. **Bus layer** — blocking I2C1, chosen over SPI
   ([why](../decisions/i2c.md)). Written for the F446RE; confirm it on the board
   before writing the driver.
4. **ADXL345 driver** — keep it platform-neutral behind `read`, `write`, and
   delay/callback operations. Implement device-ID validation, reset/default
   configuration, range/rate setup, measurement mode, raw XYZ burst reads,
   and signed sample conversion.
5. **Sensor validation** — log samples while stationary and while moving the
   board. Confirm the device ID, axis orientation, scale, output data rate,
   and interrupt behavior (if used).
6. **Laundry classifier** — collect labeled idle/washing/spinning data; build
   a windowed feature extractor (magnitude, variance, peak energy); tune a
   simple state machine and persist/report transitions.

## Definition of ready

The ADXL345 portion is ready for detector work when a fresh build can flash to
the selected board, reads the expected device ID reliably, produces signed XYZ
samples at a documented sample rate, and has a repeatable on-device or host
test covering the bus transactions and sample conversion.
