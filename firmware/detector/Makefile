# Tests for the detector logic, run on a PC. The firmware does not use this file.
# Needs a PC compiler such as gcc, not only arm-none-eabi-gcc.

HOST_CC ?= gcc
CFLAGS := -std=gnu11 -O1 -g -Wall -Wextra -Wpedantic
TEST := test/test_detector.exe

.PHONY: test

test: $(TEST)
	./$(TEST)

$(TEST): test/test_detector.c vibration.c washer.c vibration.h washer.h
	$(HOST_CC) $(CFLAGS) test/test_detector.c vibration.c washer.c -lm -o $@
