#pragma once
#include <stdint.h>

typedef enum {
    KID_ALERT_NONE         = 0,
    KID_ALERT_DENIED       = 1,
    KID_ALERT_BREAK_SOON   = 2,
    KID_ALERT_SESSION_LOCK = 3
} kid_alert_kind_t;

typedef struct {
    uint8_t  enabled;
    uint8_t  rtl;
    uint8_t  scale_x2;
    uint8_t  calm_palette;
    uint8_t  alert_kind;
    uint8_t  alert_frames_rem;
    uint16_t focused_btn;
    uint32_t session_rem_sec;
} aero_kid_ui_state_t;
