# API

The functions the firmware's modules offer today. This is a C API inside the
firmware. There is no web or phone API.

The header files are the reference. Update this page when one changes.

| Module | Header | Used by the firmware today |
| --- | --- | --- |
| [I2C](#i2c) | `firmware/stm32f446re/src/i2c.h` | Yes |
| [Serial output](#serial-output) | `firmware/stm32f446re/src/uart.h` | Yes |
| [ADXL345](#adxl345) | `firmware/adxl345/adxl345.h` | Yes |
| [Time](#time) | `firmware/stm32f446re/src/time.h` | Yes |
| [LED](#led) | `firmware/stm32f446re/src/led.h` | Yes |
| [Sensor](#sensor) | `firmware/stm32f446re/src/sensor.h` | Yes |
| [Recorder](#recorder) | `firmware/stm32f446re/src/recorder.h` | Yes |
| [GPIO](#gpio) | `firmware/stm32f446re/Core/Inc/stm32f4_gpio.h` | Yes |
| [Vibration level](#vibration-level) | `firmware/detector/vibration.h` | No |
| [Washer state machine](#washer-state-machine) | `firmware/detector/washer.h` | No |

## I2C

```c
i2c_status i2c1_init(void);
i2c_status i2c1_probe(uint8_t addr7);
i2c_status i2c1_write_reg(uint8_t addr7, uint8_t reg, uint8_t value);
i2c_status i2c1_read_regs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint8_t len);
```

| Function | What it does |
| --- | --- |
| `i2c1_init` | Sets up the pins and I2C1 at about 88 kHz, and frees a stuck bus. Call it again to recover from a timeout or bus error |
| `i2c1_probe` | Checks whether a device answers at an address |
| `i2c1_write_reg` | Writes one register |
| `i2c1_read_regs` | Reads `len` registers in a row. `len` can be 1, or 3 and up, but not 2 |

Each call waits until it finishes or gives up. Addresses are 7-bit, such as `0x53`.

| `i2c_status` | Meaning |
| --- | --- |
| `I2C_OK` | It worked |
| `I2C_NACK` | Nothing answered. Usually wiring or a wrong address |
| `I2C_TIMEOUT` | The bus stopped responding |
| `I2C_BUS_ERROR` | A line is stuck low, or another device interfered |
| `I2C_BAD_LENGTH` | `len` was 0 or 2 |

## Serial output

```c
void uart2_init(void);
void uart2_write(const char *text);
void uart2_write_int(int32_t value);
```

Sends only; it can't receive. The speed is 115200 baud. End lines with `"\r\n"`.

**What the PC receives:** 100 `ms,x,y,z` lines a second. `ms` is the time since the
start, and the rest are raw counts, where 256 is 1 g. Lines
starting with `#` are messages. For example, with made-up values:

```
# laundry detector: ms,x,y,z in raw counts, 256 per g
# sensor started
22,3,-5,251
32,4,-5,250
```

## ADXL345

```c
adxl345_status adxl345_init(adxl345 *sensor, const adxl345_bus *bus, uint8_t addr7);
adxl345_status adxl345_available(adxl345 *sensor, uint8_t *count);
adxl345_status adxl345_read(adxl345 *sensor, adxl345_reading *reading);
```

| Function | What it does |
| --- | --- |
| `adxl345_init` | Checks the ID, sets 100 readings a second at ±16 g, and starts measuring. Call it again after an error or if readings stop |
| `adxl345_available` | Says how many readings are waiting. 32 or more means some may be lost |
| `adxl345_read` | Takes the oldest waiting reading, in raw counts (256 per g) |

`adxl345_bus` holds the board's I2C read and write functions, which return 0 on
success.

| `adxl345_status` | Meaning |
| --- | --- |
| `ADXL345_OK` | It worked |
| `ADXL345_BUS_ERROR` | The I2C function failed. Its code is in `sensor->bus_error` |
| `ADXL345_WRONG_ID` | Something answered, but it isn't an ADXL345 |
| `ADXL345_BAD_DATA` | A register held an impossible value |

## Time

```c
void time_init(void);
uint32_t time_ms(void);
void time_wait_ms(uint32_t ms);
```

A millisecond clock. It wraps after 49 days, so compare times by subtracting them.

## LED

```c
void led_init(void);
void led_set(bool on);
```

The green LD2 on PA5. Call `led_init()` once before `led_set()`.

## Sensor

```c
void sensor_start(adxl345 *sensor);
void sensor_print_failure(const adxl345 *sensor, adxl345_status status);
```

Connects the portable ADXL345 driver to this board's I2C, serial port and LED.

| Function | What it does |
| --- | --- |
| `sensor_start` | Tries once a second until the sensor starts, blinking the LED meanwhile. Call `led_init()`, `time_init()` and `uart2_init()` first |
| `sensor_print_failure` | Prints why an ADXL345 driver call failed |

## Recorder

```c
void recorder_run(adxl345 *sensor);
```

Prints every reading until something goes wrong, then returns. Call `sensor_start()`
before calling it again.

## GPIO

```c
bool stm32f4_gpio_enable_clock(uint8_t bank);
bool stm32f4_gpio_set_mode(uint8_t bank, uint8_t pin, enum stm32f4_gpio_mode mode);
bool stm32f4_gpio_set_open_drain(uint8_t bank, uint8_t pin, bool open_drain);
bool stm32f4_gpio_set_pull(uint8_t bank, uint8_t pin, enum stm32f4_gpio_pull pull);
bool stm32f4_gpio_set_alternate(uint8_t bank, uint8_t pin, uint8_t function);
```

`bank` is 0 for GPIOA, 1 for GPIOB, and so on. Each returns `false` if an argument
is out of range. Enable a bank's clock before using its pins.

## Vibration level

```c
void vibration_init(vibration *v, uint16_t samples_per_window, uint16_t counts_per_g);
void vibration_restart(vibration *v);
vibration_result vibration_add(vibration *v, int16_t x, int16_t y, int16_t z,
                               uint16_t *level_mg);
```

Call `vibration_init(&v, 100, 256)` once, then `vibration_add()` for each reading.

| `vibration_result` | What to do |
| --- | --- |
| `VIBRATION_COLLECTING` | Nothing. The second isn't complete |
| `VIBRATION_READY` | Pass `level_mg` to `washer_update()` |
| `VIBRATION_FROZEN` | Every reading was identical, so call `washer_sensor_missing()` |

After a failed reading, call `vibration_restart()` to drop the partial second.

## Washer state machine

```c
void washer_init(washer *w, const washer_config *config);
washer_state washer_update(washer *w, uint16_t level_mg);
void washer_sensor_missing(washer *w);
void washer_alert_sent(washer *w);
const char *washer_state_name(washer_state state);
```

| Function | When to call it |
| --- | --- |
| `washer_init` | Once, normally with `&washer_default_config` |
| `washer_update` | Once a second, when there is a level. Returns the new state |
| `washer_sensor_missing` | Once a second instead of `washer_update`, when there isn't |
| `washer_alert_sent` | After the alert has really gone out, to go back to idle |
| `washer_state_name` | To print a state |

The states are `WASHER_IDLE`, `WASHER_RUNNING`, `WASHER_SPINNING`,
`WASHER_MAYBE_DONE` and `WASHER_DONE`. `w.sensor_fault` is true after 10 seconds
without readings.

`washer_config` holds every threshold and time. The defaults come from one
recorded fast wash.

## Gaps

There is no API yet for alerts. Suggested functions are in [What's needed](whats-needed.md#software-to-write).
