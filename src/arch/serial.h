#pragma once

#include <stdint.h>

int serial_com1_init(void);
void serial_com1_write(const char *text);
