#pragma once
#include <stddef.h>
#include <stdint.h>

#define AERO_AGENT_MAGIC   0x41474E54u
#define AERO_AGENT_VERSION 1u
#define AERO_CMD_MAX_LEN   64u

typedef struct __attribute__((aligned(64))) {
    uint32_t magic;
    uint32_t version;
    uint64_t seq;
    uint64_t tsc_now;
    uint32_t frame_ms_x100;
    uint32_t dirty_rect_count;
    uint32_t dirty_full_pct;
    uint32_t fw_dropped;
    uint32_t session_rem_sec;
    uint8_t  game_mode_active;
    uint8_t  kid_mode_active;
    uint8_t  freeze_state;
    uint8_t  alert_kind;
    uint8_t  lockout_active;
    uint8_t  reserved[11];
} agent_snap_t;

#ifdef __cplusplus
static_assert(sizeof(agent_snap_t) == 64, "agent_snap_t ABI must remain 64 bytes");
static_assert(alignof(agent_snap_t) == 64, "agent_snap_t alignment ABI must remain 64 bytes");
static_assert(offsetof(agent_snap_t, seq) == 8, "agent_snap_t seq offset ABI changed");
#else
_Static_assert(sizeof(agent_snap_t) == 64, "agent_snap_t ABI must remain 64 bytes");
_Static_assert(_Alignof(agent_snap_t) == 64, "agent_snap_t alignment ABI must remain 64 bytes");
_Static_assert(offsetof(agent_snap_t, seq) == 8, "agent_snap_t seq offset ABI changed");
#endif
