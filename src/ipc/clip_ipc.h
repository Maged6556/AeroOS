#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CLIP_MAX_BYTES 4096u

typedef enum {
    CLIP_OK = 0,
    CLIP_ERR_DENIED = -1,
    CLIP_ERR_NO_CAP = -2,
    CLIP_ERR_KID_BLOCKED = -3,
    CLIP_ERR_TOO_LARGE = -4,
    CLIP_ERR_STALE_GEN = -5,
    CLIP_ERR_EMPTY = -6,
    CLIP_ERR_BUSY = -7,
    CLIP_ERR_BAD_INPUT = -8
} clip_status_t;

typedef enum {
    CLIP_MIME_TEXT_UTF8 = 1,
    CLIP_MIME_URI_SAFE = 2
} clip_mime_t;

typedef struct {
    uint32_t owner_app_id;
    uint32_t generation;
    uint32_t byte_len;
    uint16_t mime;
    uint8_t kid_tainted;
    uint8_t reserved;
} clip_meta_t;

#ifdef __cplusplus
static_assert(sizeof(clip_meta_t) == 16, "clipboard metadata ABI changed");
#else
_Static_assert(sizeof(clip_meta_t) == 16, "clipboard metadata ABI changed");
#endif

/*
 * cap_mask and mode values must come from a trusted kernel dispatcher after
 * admission. src/dst/meta pointers must be validated kernel buffers; user
 * pointers require a copy-in/copy-out layer. These routines are bounded and
 * intended for thread context, never an IRQ.
 */
int32_t clip_ipc_write(uint32_t app_id, uint32_t cap_mask,
                       uint8_t kid_mode, uint8_t game_mode,
                       uint16_t mime, const uint8_t *src,
                       uint32_t len, uint32_t *out_gen);
int32_t clip_ipc_read(uint32_t app_id, uint32_t cap_mask,
                      uint8_t kid_mode, uint8_t game_mode,
                      uint32_t expected_gen, uint8_t *dst,
                      uint32_t dst_cap, clip_meta_t *out_meta);
int32_t clip_ipc_clear(uint32_t app_id, uint32_t cap_mask);

/* Kernel-internal wipe hook used when Deep Freezer enters ARMED. */
int32_t clip_ipc_wipe_for_freeze(void);

#ifdef __cplusplus
}
#endif
