#pragma once
#include <stdint.h>

typedef enum {
    FREEZE_OFF    = 0,
    FREEZE_ARMED  = 1,
    FREEZE_THAWED = 2
} freeze_state_t;

typedef enum {
    FREEZE_OK = 0,
    FREEZE_DENY_CAP,
    FREEZE_DENY_MODE,
    FREEZE_DELTA_FULL,
    FREEZE_BUSY
} freeze_verdict_t;

typedef struct {
    uint8_t  state;
    uint8_t  wipe_on_reboot;
    uint8_t  allow_in_game;
    uint8_t  reserved;
    uint32_t delta_bytes_used;
    uint32_t delta_bytes_cap;
    uint32_t required_caps;
} deep_freeze_ctx_t;

freeze_verdict_t freeze_set_state(
    deep_freeze_ctx_t *ctx,
    freeze_state_t next,
    uint32_t caller_caps,
    uint8_t game_mode_active
);
void freeze_discard_delta(deep_freeze_ctx_t *ctx);
