# Bare-metal build for the NUCLEO-F446RE (STM32F446RE).
# Run `make` from this directory, or use: make -C firmware/stm32f446re

PROJECT := firmware
BUILD_DIR := build

CC := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE := arm-none-eabi-size
PROGRAMMER ?= STM32_Programmer_CLI.exe

ELF := $(BUILD_DIR)/$(PROJECT).elf
BIN := $(BUILD_DIR)/$(PROJECT).bin
MAP := $(BUILD_DIR)/$(PROJECT).map

STARTUP_SOURCE := src/startup.c
MAIN_SOURCE := src/main.c
LED_SOURCE := src/led.c
SENSOR_SOURCE := src/sensor.c
RECORDER_SOURCE := src/recorder.c
I2C_SOURCE := src/i2c.c
UART_SOURCE := src/uart.c
TIME_SOURCE := src/time.c
ADXL345_SOURCE := ../adxl345/adxl345.c
STARTUP_OBJECT := $(BUILD_DIR)/startup.o
MAIN_OBJECT := $(BUILD_DIR)/main.o
LED_OBJECT := $(BUILD_DIR)/led.o
SENSOR_OBJECT := $(BUILD_DIR)/sensor.o
RECORDER_OBJECT := $(BUILD_DIR)/recorder.o
I2C_OBJECT := $(BUILD_DIR)/i2c.o
UART_OBJECT := $(BUILD_DIR)/uart.o
TIME_OBJECT := $(BUILD_DIR)/time.o
ADXL345_OBJECT := $(BUILD_DIR)/adxl345.o
OBJECTS := $(STARTUP_OBJECT) $(MAIN_OBJECT) $(LED_OBJECT) $(SENSOR_OBJECT) \
           $(RECORDER_OBJECT) $(I2C_OBJECT) $(UART_OBJECT) $(TIME_OBJECT) \
           $(ADXL345_OBJECT)

ARCH_FLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
CPPFLAGS := -ICore/Inc -I../adxl345
CFLAGS := -std=gnu11 $(ARCH_FLAGS) \
          -ffreestanding -fno-builtin -fno-common \
          -ffunction-sections -fdata-sections \
          -Og -g3 -Wall -Wextra -Wpedantic
LDFLAGS := -T linker.ld -nostdlib \
           -Wl,--gc-sections -Wl,-Map=$(MAP) -Wl,--cref
LDLIBS := -lgcc

.PHONY: all elf bin flash erase clean help

all: bin

elf: $(ELF)

bin: $(BIN)

$(BUILD_DIR):
	@cmd /c if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(STARTUP_OBJECT): $(STARTUP_SOURCE) linker.ld | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(MAIN_OBJECT): $(MAIN_SOURCE) src/led.h src/recorder.h src/sensor.h src/time.h src/uart.h ../adxl345/adxl345.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LED_OBJECT): $(LED_SOURCE) src/led.h Core/Inc/stm32f4_gpio.h Core/Inc/stm32f4_rcc.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(SENSOR_OBJECT): $(SENSOR_SOURCE) src/sensor.h src/i2c.h src/led.h src/time.h src/uart.h ../adxl345/adxl345.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(RECORDER_OBJECT): $(RECORDER_SOURCE) src/recorder.h src/sensor.h src/time.h src/uart.h ../adxl345/adxl345.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(I2C_OBJECT): $(I2C_SOURCE) src/i2c.h Core/Inc/stm32f4_i2c.h Core/Inc/stm32f4_gpio.h Core/Inc/stm32f4_rcc.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(UART_OBJECT): $(UART_SOURCE) src/uart.h Core/Inc/stm32f4_usart.h Core/Inc/stm32f4_gpio.h Core/Inc/stm32f4_rcc.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TIME_OBJECT): $(TIME_SOURCE) src/time.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(ADXL345_OBJECT): $(ADXL345_SOURCE) ../adxl345/adxl345.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJECTS) linker.ld | $(BUILD_DIR)
	$(CC) $(ARCH_FLAGS) $(OBJECTS) $(LDFLAGS) $(LDLIBS) -o $@
	$(SIZE) $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

# Flash and verify through the Nucleo board's onboard ST-LINK.
flash: $(BIN)
	$(PROGRAMMER) -c port=SWD -w "$(BIN)" 0x08000000 -v -rst

# Deliberately separate from `flash`: this erases the target MCU's full flash.
erase:
	$(PROGRAMMER) -c port=SWD -e all

clean:
	@cmd /c if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"

help:
	@echo make        Build build/firmware.elf and build/firmware.bin
	@echo make elf    Build only the ELF file
	@echo make flash  Build, flash, verify, and reset the Nucleo board
	@echo make erase  Erase the target MCU's full flash
	@echo make clean  Remove build output
