# Target boards

- `firmware/stm32l5/` is the original STM32L552ZE-Q baseline.
- `firmware/stm32f446re/` is the independent NUCLEO-F446RE baseline. Its LD2
  LED uses PA5.

The ADXL345 wiring and bus choice have not yet been selected. In particular,
PA5 is also the Arduino-header SPI1 SCK pin on the NUCLEO-F446RE, so an SPI
pin assignment should explicitly decide whether sharing it with LD2 is
acceptable.
