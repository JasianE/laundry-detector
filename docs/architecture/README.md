# Architecture

How the laundry detector works, what each part does, and what is still missing.

- [Parts](parts.md): every hardware and software part, and where its code is
- [API](api.md): the C functions each module offers today
- [What's needed](whats-needed.md): the components and libraries still to add

The reasons behind the choices are in [`docs/decisions`](../decisions).

**Status (2026-12-24):** the parts marked "built" have passed only in simulation
or in tests on a PC. None has been confirmed on a real board yet.

## The whole system

An accelerometer on the washer feels it shake. The STM32 turns the shaking into
one number a second, decides from that number what the washer is doing, and sends
one alert when the load is done.

```mermaid
flowchart TD
    washer["Washing machine"] -->|shaking| sensor["ADXL345 accelerometer<br/>GY-291 module"]

    subgraph board[" "]
        i2c["I2C driver<br/>i2c.c"]
        main["Bring-up test<br/>main.c"]
        uart["Serial output<br/>uart.c"]
        led["Green LED"]
        driver["ADXL345 driver"]
        sampler["100 Hz sampler"]
        level["Vibration level<br/>vibration.c"]
        state["Washer state machine<br/>washer.c"]
        alert["Alert sender"]
    end

    sensor <-->|"I2C: PB8, PB9"| i2c
    i2c -->|raw bytes| main
    main -->|"x,y,z"| uart
    main -->|"OK or error"| led
    uart -->|USB cable| pc["PC serial terminal"]

    i2c -.->|raw bytes| driver
    driver -.->|"x,y,z"| sampler
    sampler -.->|100 readings a second| level
    level -.->|one level a second| state
    state -.->|load is done| alert
    alert -.->|serial link| esp["ESP32 with Wi-Fi"]
    esp -.->|internet| phone["Phone notification"]

    classDef built fill:#d3f0dc,stroke:#1a7f37,color:#0b3d1c
    classDef planned fill:#fff3cd,stroke:#9a6700,color:#4d3300,stroke-dasharray:5 4
    class sensor,i2c,main,uart,led,level,state built
    class driver,sampler,alert,esp,phone planned
```

- The large box is the NUCLEO-F446RE board.
- **Green** is built. **Yellow with a dashed border** is not written yet.
- **Solid arrows** work in today's firmware. **Dashed arrows** are not connected
  yet. The vibration level and state machine are built, but nothing calls them.

## What the firmware does today

`main.c` is a bring-up test, not the finished application. About 10 times a second
it checks the sensor's ID, reads X, Y and Z, prints them over USB, and sets the LED.

## What it will do

```mermaid
sequenceDiagram
    participant T as 100 Hz sampler
    participant S as ADXL345 driver
    participant V as Vibration level
    participant W as State machine
    participant A as Alert sender

    loop Every 10 ms
        T->>S: read X, Y, Z
        S-->>T: reading, or an error
        T->>V: vibration_add()
    end
    Note over T,V: After 100 readings, one second is complete
    alt Level is ready
        T->>W: washer_update(level)
    else A reading failed, or every reading was identical
        T->>W: washer_sensor_missing()
    end
    opt State is WASHER_DONE
        T->>A: send the alert
        A-->>T: sent
        T->>W: washer_alert_sent()
    end
```

The states and the times between them are in the
[detector README](../../firmware/detector/README.md#states).

## Rules that keep the parts separate

- **Only the board folders touch registers.** Each STM32 family has its own
  startup, clock and pin code, which is not shared.
- **The detector logic knows nothing about hardware.** It takes numbers and returns
  a state, so it can be tested on a PC.
- **The ADXL345 driver will not contain STM32 addresses.** It will use the I2C
  functions the board gives it.
- **An error is never treated as a quiet washer.** A loose wire can delay an alert,
  but must not cause one.
