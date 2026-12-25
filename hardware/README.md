# Target boards

- `firmware/stm32l5/` is the original STM32L552ZE-Q baseline.
- `firmware/stm32f446re/` is the independent NUCLEO-F446RE baseline. Its LD2
  LED uses PA5.
- `firmware/esp32/` sends the phone alerts, on an ESP32-DevKitC-32E.

## STM32 to ESP32 wiring

Not tried on hardware yet. Both sides use 3.3 V.

| NUCLEO-F446RE | ESP32 |
| --- | --- |
| PA9 (D8) | IO16 |
| PA10 (D2) | IO17 |
| GND | GND |

## ADXL345 wiring (GY-291 module, I2C)

| GY-291 pin | NUCLEO-F446RE | Notes |
| --- | --- | --- |
| VCC | 3V3 | |
| GND | GND | |
| SCL | PB8 (D15) | I2C1 SCL |
| SDA | PB9 (D14) | I2C1 SDA |
| CS | 3V3 | High selects I2C mode |
| SDO | GND | Selects address 0x53 |
| INT1, INT2 | Not connected | |

This wiring works on the real board without extra resistors, because GY-291
modules normally have pull-ups on SDA and SCL. If reads are unreliable, add
4.7 kOhm from each line to 3V3.
