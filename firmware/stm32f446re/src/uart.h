#pragma once

#include <stdint.h>

/*
 * Blocking, transmit-only USART2 on PA2: 115200 baud, 8 data bits, no parity,
 * 1 stop bit. On the Nucleo it appears on the PC as the ST-LINK's COM port.
 */

/* Assumes the 16 MHz reset clock. */
void uart2_init(void);

/* Text is sent as is. End lines with "\r\n". */
void uart2_write(const char *text);

/* Write a number in decimal. */
void uart2_write_int(int32_t value);
