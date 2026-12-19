#pragma once

#include <stdint.h>

/* Fatal software and CPU exception path. */
_Noreturn void aero_panic(const char *reason, uint64_t rip,
                          uint64_t cr2, uint64_t error_code);
