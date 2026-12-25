#pragma once

#include <stdbool.h>

/* Starts joining the configured network, and keeps trying if it drops. */
void wifi_start(void);

/* True once the network has given the ESP32 an address. */
bool wifi_connected(void);
