# API

The functions the firmware's modules offer today. This is a C API inside the
firmware. There is no web or phone API.

The header files are the reference. Update this page when one changes.

| Module | Header | Used by `main.c` today |
| --- | --- | --- |
| [I2C](#i2c) | `firmware/stm32f446re/src/i2c.h` | Yes |
| [Serial output](#serial-output) | `firmware/stm32f446re/src/uart.h` | Yes |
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

**What the PC receives:** `x,y,z` lines in raw counts, where 256 is 1 g. Lines
starting with `#` are messages. For example, with made-up values:

```
# laundry detector: x,y,z in raw counts, 256 per g
3,-5,251
```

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

`washer_config` holds every threshold and time. The defaults are guesses until
there are recordings of the real washer.

## Gaps

There is no API yet for the sensor itself, for time, or for alerts. Suggested
functions are in [What's needed](whats-needed.md#software-to-write).
