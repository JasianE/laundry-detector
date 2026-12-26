# Recording a wash

How to save the readings of a whole load to a file on a laptop. The detector's
thresholds will be set from these recordings.

## Before you start

- Flash `firmware/stm32f446re` and wire the sensor as in
  [`hardware/README.md`](../hardware/README.md).
- Tape the sensor firmly to the top or side of the washer. A loose sensor records
  its own rattling.
- Tape the board down close by, with sensor wires under about 30 cm. Use a longer
  USB cable to reach the laptop.
- Keep the board, wires and laptop away from water.
- Plug in the laptop and turn off sleep, or the recording will stop.

## Record

1. In PuTTY, under **Session**, choose Serial, the board's COM port and speed
   115200.
2. Under **Session > Logging**, choose **Printable output**. Click **Browse** and
   save the file in your Documents folder, for example as `wash1.csv`. A name with
   no folder can fail to save. Then click **Open**.
3. Press the board's black reset button. The file should start with
   `# laundry detector` and `# sensor started`, and the green LED should be solid.
4. Check that the file exists in Documents and is growing. If it isn't, look for a
   write error in PuTTY's **Event Log** (right-click the title bar).
5. Wait 5 minutes with the washer off, then start the load. This records what "off"
   looks like.
6. Write down the time when the washer starts, fills, washes, drains, spins, pauses
   and finishes. Also note the time you pressed reset, because `ms` counts from it.
7. Keep recording for 10 minutes after it finishes, then close PuTTY.

Record 3 to 5 loads of different sizes. Each hour is about 350,000 lines, or 8 MB.

## What the file contains

```
# laundry detector: ms,x,y,z in raw counts, 256 per g
# sensor started
22,3,-5,251
```

- `ms` is milliseconds since the reset. `x`, `y` and `z` are raw counts, where 256
  is 1 g.
- Lines starting with `#` are messages, so skip them when loading the file. If one
  appears in the middle, the line just before it may be wrong.
- The sensor gives about 97 readings a second, not exactly 100. See the
  [measurements](decisions/adxl345.md#measured-on-the-board).
- A still sensor may not add up to exactly 256. The first one tested reads about
  219, or 0.85 g, and flickers by a few counts. The detector subtracts the average,
  so this doesn't matter.
