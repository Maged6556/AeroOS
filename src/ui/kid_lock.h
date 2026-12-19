#pragma once
#include <stdint.h>

typedef enum {
    KID_UNLOCK_OK = 0,
    KID_UNLOCK_BAD_PIN,
    KID_UNLOCK_NO_CAP,
    KID_UNLOCK_LOCKOUT,
    KID_UNLOCK_DENIED_FW
} kid_unlock_status_t;

typedef struct {
    uint8_t  pin_hash[32];
    uint8_t  failed_attempts;
    uint16_t lockout_frames;
    uint32_t required_caps;
} kid_lock_ctx_t;

kid_unlock_status_t kid_unlock_verify(
    kid_lock_ctx_t *ctx,
    uint32_t caller_caps,
    const uint8_t candidate_hash[32],
    uint64_t tsc_now
);
