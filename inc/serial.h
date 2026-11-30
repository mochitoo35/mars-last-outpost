#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>
#include <stddef.h>

// Set up USART2 for 115200 baud, 8N1.
bool serial_init(void);

// Send a NUL-terminated string over USART2.
void serial_write(const char *text);

// Wait for one byte from the terminal.
bool serial_read_byte(char *character);

// Read through Enter. Returns false if the line is too long or the read fails.
// Capacity includes the final NUL byte.
bool serial_read_line(char *text, size_t capacity);

#endif
