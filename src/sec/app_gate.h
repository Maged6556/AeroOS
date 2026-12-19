#pragma once
#include <stdint.h>

typedef enum {
    AERO_CAP_NONE       = 0,
    AERO_CAP_FB_DIRTY   = 1u << 0,
    AERO_CAP_FS_READ    = 1u << 1,
    AERO_CAP_FS_WRITE   = 1u << 2,
    AERO_CAP_NET_CLIENT = 1u << 3,
    AERO_CAP_IPC_AGENT  = 1u << 4,
    AERO_CAP_SHELL      = 1u << 5,
    AERO_CAP_CLIP_READ  = 1u << 6,
    AERO_CAP_CLIP_WRITE = 1u << 7
} aero_cap_t;

typedef enum {
    GATE_ALLOW = 0,
    GATE_DENY_CAPS,
    GATE_DENY_FW,
    GATE_DENY_MODE
} gate_verdict_t;

typedef struct {
    const char *app_id;
    uint32_t requested_caps;
    uint32_t granted_caps;
    uint32_t net_dst_ipv4;
    uint16_t net_dst_port;
    uint8_t  net_proto;
    uint8_t  allow_in_game;
} aero_app_manifest_t;

gate_verdict_t app_gate_admit(aero_app_manifest_t *m, uint32_t active_mode);
