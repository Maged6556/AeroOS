#pragma once

#include <stdint.h>

#define AERO_RUST_ABI_VERSION 1u

enum {
    AERO_CPP_POLICY_CALM_PALETTE = 1u << 0,
    AERO_CPP_POLICY_GAME_MODE   = 1u << 1
};

#ifdef __cplusplus
extern "C" {
#endif

uint32_t aero_rust_abi_version(void);
int32_t aero_rust_validate_utf8_len(const uint8_t *buf, uint32_t len);

uint32_t aero_cpp_policy_flags(uint8_t kid_mode,
                               uint8_t high_contrast,
                               uint8_t game_mode);

uint64_t aero_asm_rdtsc_raw(void);

#ifdef __cplusplus
}
#endif
