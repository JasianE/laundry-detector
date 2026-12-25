# Tests for the serial link's messages, run on a PC. The firmware itself is
# built with idf.py, not with this file.

HOST_CC ?= gcc
CFLAGS := -std=gnu11 -O1 -g -Wall -Wextra -Wpedantic
TEST := test/test_link_protocol.exe

.PHONY: test

test: $(TEST)
	./$(TEST)

$(TEST): test/test_link_protocol.c main/link_protocol.c main/link_protocol.h
	$(HOST_CC) $(CFLAGS) test/test_link_protocol.c main/link_protocol.c -o $@
