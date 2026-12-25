# Tests for the ADXL345 driver, run on a PC. The firmware does not use this file.
# Needs a PC compiler such as gcc, not only arm-none-eabi-gcc.

HOST_CC ?= gcc
CFLAGS := -std=gnu11 -O1 -g -Wall -Wextra -Wpedantic
TEST := test/test_adxl345.exe

.PHONY: test

test: $(TEST)
	./$(TEST)

$(TEST): test/test_adxl345.c adxl345.c adxl345.h
	$(HOST_CC) $(CFLAGS) test/test_adxl345.c adxl345.c -o $@
