#pragma once

#include <stdbool.h>

/* The green LD2 on the NUCLEO-F446RE (PA5). */
void led_init(void);
void led_set(bool on);
