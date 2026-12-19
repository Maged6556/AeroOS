#pragma once

#include <stddef.h>
#include <stdint.h>

typedef enum {
    AERO_DIRTY_OFF = 0,
    AERO_DIRTY_ON = 1,
    AERO_DIRTY_AUTO = 2
} aero_dirty_mode_t;

typedef enum {
    AERO_CONFIG_FREEZE_OFF = 0,
    AERO_CONFIG_FREEZE_ARMED = 1,
    AERO_CONFIG_FREEZE_THAWED = 2
} aero_config_freeze_state_t;

typedef enum {
    AERO_HDR_OFF = 0,
    AERO_HDR_HDR10 = 1,
    AERO_HDR_AUTO = 2
} aero_hdr_mode_t;

typedef enum {
    AERO_3D_OFF = 0,
    AERO_3D_VIRTIO = 1,
    AERO_3D_EXTERNAL = 2
} aero_3d_mode_t;

typedef enum {
    AERO_TONEMAP_OFF = 0,
    AERO_TONEMAP_REINHARD = 1,
    AERO_TONEMAP_ACES = 2
} aero_tonemap_t;

typedef struct {
    char profile_name[32];
    char locale[16];
    uint32_t delta_bytes_cap_kb;
    uint32_t kid_session_limit_min;
    uint16_t bounce_ms;
    uint8_t game_mode_default;
    uint8_t agent_enabled;
    uint8_t aliases_win;
    uint8_t aliases_mac;
    uint8_t telemetry_bar;
    uint8_t dirty_rects_mode;
    uint8_t default_drop;
    uint8_t strict_caps;
    uint8_t sticky_keys;
    uint8_t slow_keys;
    uint8_t high_contrast;
    uint8_t visual_alerts;
    uint8_t kid_enabled;
    uint8_t kid_scale_x2;
    uint8_t kid_calm_palette;
    uint8_t kid_lock_exit_with_pin;
    uint8_t freeze_state;
    uint8_t freeze_wipe_on_reboot;
    uint8_t freeze_allow_in_game;
    uint8_t hdr_mode;
    uint8_t mode_3d;
    uint8_t tonemap;
    uint16_t hdr_nit_peak;
} aero_config_t;

#define AERO_CONF_MAX_BYTES 16384u
#define AERO_CONF_MAX_DELTA_KB (UINT32_MAX / 1024u)

/* Returns 0 on success; malformed, unknown, or out-of-range input is rejected. */
int aero_conf_parse(const char *data, size_t length, aero_config_t *out);
void aero_config_defaults(aero_config_t *out);
