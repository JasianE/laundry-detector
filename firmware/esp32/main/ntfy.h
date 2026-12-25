#pragma once

#include <stdbool.h>

/*
 * Sends one phone notification and waits for the server's answer. Returns true
 * only if the server accepted it. Doesn't try again by itself.
 */
bool ntfy_send(const char *title, const char *message);
