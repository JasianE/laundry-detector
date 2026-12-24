# Serial output decisions

Status: written and passing in simulation, not yet tested on a real board.

**USART2 on PA2.** The Nucleo connects it to the ST-LINK, so readings reach the
PC over the USB cable that also flashes the board. No extra hardware is needed.

**115200 baud.** A line of readings is about 20 characters, so 100 lines a second
would use roughly a fifth of the available speed.

**Transmit only, and blocking.** Nothing needs to be sent to the board yet, and
printing one line takes under 2 ms.

**Plain `x,y,z` lines, with `#` for messages.** A saved log is close to a CSV
file, and the messages are easy to filter out. Values are raw counts (256 per g)
so the firmware needs no floating point.

**About 10 lines a second for now.** This is enough to check the sensor by eye,
but too slow to record a washer: a 1,400 rpm spin is about 23 Hz. Recording needs
100 samples a second.
