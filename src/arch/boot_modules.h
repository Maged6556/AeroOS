#pragma once

#include <stdint.h>

int boot_module_find(const char *name, const void **address, uint64_t *size);
