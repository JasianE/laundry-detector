# ADXL345 driver boundary

This directory will contain an ADXL345 driver that is independent of the STM32
peripheral implementation. Its only platform dependency should be a small SPI
or I2C transaction interface supplied by the board layer.

Do not place STM32 register addresses in this driver. That separation keeps
the sensor code usable for the ESP32 implementation as well.
