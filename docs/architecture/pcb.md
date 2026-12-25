# PCB

What goes on the custom board and how it connects, so the schematic can be drawn
from this page.

**Status (2026-12-25): proposal, nothing built.** Only the sensor wiring and the
STM32 pins it uses have been tested, on a NUCLEO-F446RE. The rest comes from
datasheets, listed under [Sources](#sources).

**Start the schematic now, but wait to route.** First [record a wash](../recording.md)
and test the STM32 to ESP32 link on a breadboard. Either could change a pin or a part.

## The board

```mermaid
flowchart LR
    usb["USB-C<br/>5 V, power only"] --> reg["3.3 V regulator"]
    reg -->|3V3| stm["STM32F446RET6"]
    reg -->|3V3| esp["ESP32-WROOM-32E"]
    reg -->|3V3| acc["ADXL345"]
    acc <-->|I2C| stm
    stm <-->|serial link| esp
    stm --- swd["SWD header"]
    stm --- log["Serial log header"]
    stm --- led["Status LED"]
    esp --- prog["Programming header<br/>and buttons"]
```

Every signal is 3.3 V, so no level shifters are needed.

## Choices to make first

| Choice | Suggested | Why | Otherwise |
| --- | --- | --- | --- |
| Chips or plug-in boards | Chips on the PCB | Small, with nothing to shake loose | Sockets for the Nucleo and an ESP32 board: easier, but bulky and can rattle |
| Sensor | ADXL345 chip, plus holes for the GY-291 as a backup | A soldered chip moves with the board | GY-291 only: easy to solder, but it must be held down firmly |
| Power | USB-C, 5 V only | Any phone charger works | Another 5 V input |
| ESP32 programming | Header for a USB-serial adapter | Fewer parts | A USB-serial chip on the board, using the USB-C data pins |
| SD card slot | Leave it off, but keep [its pins](#optional-sd-card) free | Only useful for logging washes without a laptop | Add it now, connected to the STM32 only |

The ADXL345 chip has no legs: its pads are underneath. It needs hot air, a hot
plate or an assembly service.

## Schematic, block by block

Nets with the same name connect. "100 nF" and other small capacitors go right next
to the pin they are listed with.

### 1. Power

| Part | Connection |
| --- | --- |
| USB-C socket | VBUS to `5V`, GND to `GND` |
| Two 5.1 kOhm resistors | One from CC1 to GND, one from CC2 to GND. Don't share one: some chargers then give no power |
| ESD diode | `5V` to GND, next to the socket |
| Regulator, such as AP2112K-3.3 | Pin 1 VIN and pin 3 EN to `5V`, pin 2 to GND, pin 5 VOUT to `3V3`, pin 4 open |
| Regulator capacitors | At least 1 uF ceramic (X5R or X7R) on both `5V` and `3V3`. 10 uF is a good choice |
| Power LED with 1 kOhm | `3V3` to GND |

**The ESP32 sets the size of the regulator.** Espressif asks for a supply that can
give at least 500 mA, for short Wi-Fi bursts. The AP2112K can give 600 mA.

**Heat is its limit.** It turns 1.7 V times the current into heat, and warms by
about 184 C per watt. A 100 mA average is about 31 C of warming. A constant 500 mA
would be about 156 C, which is too much. Bursts are fine, but measure the average on
the breadboard. If it is above roughly 200 mA, use a switching regulator.

### 2. STM32F446RET6 (LQFP-64)

This is the same chip as on the Nucleo, so the firmware's pins stay the same.

| Pin | Name | Connect to |
| --- | --- | --- |
| 19, 32, 48, 64 | VDD | `3V3`, with 100 nF at each pin and one 10 uF for the group |
| 18, 31, 47, 63 | VSS | `GND` |
| 13 | VDDA | `3V3`, with 100 nF and 1 uF |
| 12 | VSSA | `GND` |
| 1 | VBAT | `3V3`, with 100 nF |
| 30 | VCAP_1 | **4.7 uF ceramic to GND and nothing else.** Under 1 ohm ESR. Never connect it to `3V3` |
| 7 | NRST | `NRST`, with 100 nF to GND and an optional reset button |
| 60 | BOOT0 | 10 kOhm to GND, so it always starts the firmware |
| 61 | PB8 | `I2C_SCL` |
| 62 | PB9 | `I2C_SDA` |
| 42 | PA9, USART1 TX | `STM_TX` |
| 43 | PA10, USART1 RX | `ESP_TX` |
| 16 | PA2, USART2 TX | `LOG_TX` |
| 17 | PA3, USART2 RX | `LOG_RX`, not used by the firmware yet |
| 21 | PA5 | Status LED through 1 kOhm to GND. High turns it on |
| 46 | PA13 | `SWDIO` |
| 49 | PA14 | `SWCLK` |
| 55 | PB3 | `SWO` |
| 5, 6 | PH0, PH1 | Optional crystal, see below |

Leave the other pins open.

**No crystal is needed.** The firmware uses the internal 16 MHz clock. That clock
drifts with temperature, which could upset the serial link, so leaving unfitted
space for an 8 MHz crystal and its two capacitors is cheap insurance. Using it would
need a firmware change.

### 3. ADXL345 sensor

| Pin | Name | Connect to |
| --- | --- | --- |
| 1 | VDD I/O | `3V3`, with 100 nF |
| 6 | VS | `3V3`, with 1 uF |
| 2, 4, 5 | GND | `GND` |
| 7 | CS | `3V3`. High selects I2C |
| 12 | SDO/ALT ADDRESS | `GND`. Selects address `0x53`, which the firmware expects |
| 13 | SDA | `I2C_SDA` |
| 14 | SCL | `I2C_SCL` |
| 8, 9 | INT1, INT2 | Test points. The firmware doesn't use them |
| 3, 10, 11 | Reserved, NC | Leave open |

Add **one 4.7 kOhm resistor from `I2C_SDA` to `3V3`, and one from `I2C_SCL`**. The
GY-291 has its own, but the bare chip doesn't.

**Backup GY-291 holes:** connect them to the same nets, following
[the tested wiring](../../hardware/README.md). Copy the pin order from the real
module, because it varies. Fit the chip or the module, never both, since they would
share address `0x53`.

### 4. ESP32-WROOM-32E

| Pin | Name | Connect to |
| --- | --- | --- |
| 2 | 3V3 | `3V3`, with 22 uF and 100 nF |
| 1, 15, 38, 39 | GND | `GND`. 39 is the large pad underneath |
| 3 | EN | `ESP_EN`: 10 kOhm to `3V3`, 1 uF to GND, and a reset button to GND |
| 25 | IO0 | `ESP_BOOT`: 10 kOhm to `3V3`, and a button to GND. No large capacitor |
| 35 | TXD0 | `ESP_PROG_TX`, through 499 ohms placed near the module |
| 34 | RXD0 | `ESP_PROG_RX` |
| 27 | IO16, UART2 RX | `STM_TX` |
| 28 | IO17, UART2 TX | `ESP_TX` |
| 14, 23, 24, 29 | IO12, IO15, IO2, IO5 | **Leave open.** They choose how the chip starts. IO12 high at power-on can stop it from starting |

Leave the other pins open. The part to buy is **ESP32-WROOM-32E-N4**. Avoid versions
with "R2" in the name: their extra memory uses IO16. For the breadboard, the
ESP32-DevKitC-32E is a development board with the same module family.

To load firmware, hold the boot button, press and release reset, then let go of boot.
After startup, the firmware uses the boot button to send a test alert, so keep it easy
to reach.

### 5. STM32 to ESP32 link

**These pins match the ESP32 firmware, but the link hasn't been tested on hardware.
Try it on a breadboard before routing.** It runs at 115200 baud, 8N1.

| Net | From | To |
| --- | --- | --- |
| `STM_TX` | STM32 PA9 (pin 42) | ESP32 IO16 (pin 27) |
| `ESP_TX` | ESP32 IO17 (pin 28) | STM32 PA10 (pin 43) |
| `GND` | Shared | Shared |

- **TX goes to RX.** The nets are named after the chip that sends, to make a swap
  easy to spot.
- **Add 10 kOhm from each net to `3V3`.** A serial line rests high. This keeps noise
  from looking like data while the other chip is restarting.
- **Add a test point on each net.**
- **Both wires are needed.** The STM32 keeps an alert until the ESP32 confirms it.
- **Leave PA2 out of it.** The firmware prints sensor readings there.

### 6. Headers

| Header | Pins, in order | Use |
| --- | --- | --- |
| SWD | `3V3`, `SWCLK`, `GND`, `SWDIO`, `NRST`, `SWO` | Flash the STM32. Same order as CN4 on the Nucleo |
| Serial log | `GND`, `LOG_TX`, `LOG_RX` | See or record the readings |
| ESP32 programming | `GND`, `ESP_PROG_TX`, `ESP_PROG_RX`, `ESP_EN`, `ESP_BOOT` | Flash the ESP32 |

- **The Nucleo can flash this board.** Take off both of its CN2 jumpers and wire CN4
  to the SWD header. Leave the `NRST` wire off, unless solder bridge SB12 on the
  Nucleo is open.
- **The two serial headers need a 3.3 V USB-serial adapter.** The Nucleo gave the
  STM32 its USB serial port, and this board doesn't have one. A 5 V adapter can
  damage the chips.
- **Power the board from its own USB-C socket.** The SWD `3V3` pin only lets the
  ST-LINK sense the voltage.

### Optional: SD card

Not decided. To keep it possible, leave PB12 to PB15 (pins 33 to 36) free. They are
the STM32's SPI2 pins. Only the STM32 should use the card, and it would need new
firmware.

## Layout, when it's time to route

The sensor and the antenna want opposite things. The sensor needs to be tight against
the washer, and the antenna needs to be away from metal.

1. **Put the ESP32 at one end, with its antenna past the board's edge.** If it can't
   stick out, cut away the board below and beside the antenna. Espressif recommends
   15 mm of clearance in every direction, which includes the washer's metal panel.
2. **Put the sensor at the other end, right beside a mounting screw.** A sensor in an
   unsupported area measures the board bending as well as the washer.
3. **Mount the board on short, stiff supports.** Foam or soft tape absorbs the shaking.
4. **Use an unbroken ground layer** on the bottom, except under the antenna.
5. **Place the small capacitors first**, each beside its pin, VCAP_1 above all.
6. **Make `5V` and `3V3` wide**, at least 0.6 mm to the ESP32. Give the regulator a
   large copper area to spread heat.
7. **Label** pin 1, every header pin, and the sensor's X and Y directions.

The board can face any way. The vibration level uses all three axes and removes
gravity.

## Before ordering

- [ ] A real wash has been recorded, and the sensor settings still make sense
- [ ] The link works on a breadboard, on the same pins as the schematic
- [ ] The average and peak current have been measured
- [ ] VCAP_1 goes only to its capacitor
- [ ] `STM_TX` and `ESP_TX` each join one TX to one RX
- [ ] CC1 and CC2 have separate resistors
- [ ] Every footprint matches the exact part being bought. Print it at 1:1 and check
- [ ] The electrical and design rule checks (ERC and DRC) pass

## First power-up

1. Before plugging in, check that `5V` and `3V3` aren't shorted to `GND`.
2. Power it and measure `3V3`. VCAP_1 should be near 1.2 V.
3. Flash the STM32 over SWD. A solid status LED means the sensor is being read too.
4. Flash the ESP32 over its header.
5. Test the link, then a full alert.

## Sources

- STM32F446RE: [datasheet](https://www.st.com/resource/en/datasheet/stm32f446re.pdf)
  and [hardware guide AN4488](https://www.st.com/resource/ja/application_note/dm00115714-getting-started-with-stm32f4xxxx-mcu-hardware-development-stmicroelectronics.pdf)
- Nucleo: [user manual UM1724](https://www.st.com/resource/en/user_manual/DM00105823-.pdf)
- ESP32: [module datasheet](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.pdf),
  [schematic checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/schematic-checklist.html)
  and [layout guide](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/pcb-layout-design.html)
- ADXL345: [product page and datasheet](https://www.analog.com/en/products/ADXL345.html)
- AP2112K: [datasheet](https://cdn.sparkfun.com/assets/2/e/d/f/2/AP2112_datasheet.pdf)
- Pin numbers were also compared with [KiCad's symbols](https://gitlab.com/kicad/libraries/kicad-symbols).
  KiCad has no ADXL345 symbol, so its pins come from the datasheet.
