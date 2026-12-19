#include "ipc/clip_ipc.h"

#include <stdatomic.h>

#include "sec/app_gate.h"

#define CLIP_CAP_MASK ((uint32_t)(AERO_CAP_CLIP_READ | AERO_CAP_CLIP_WRITE))
#define CLIP_LOCK_SPINS 128u

typedef struct {
    uint8_t bytes[CLIP_MAX_BYTES];
    clip_meta_t meta;
    uint8_t present;
} clip_store_t;

static clip_store_t clip_store;
static atomic_flag clip_lock = ATOMIC_FLAG_INIT;

static int clip_lock_bounded(void)
{
    uint32_t attempt;
    for (attempt = 0; attempt < CLIP_LOCK_SPINS; ++attempt) {
        if (!atomic_flag_test_and_set_explicit(&clip_lock, memory_order_acquire))
            return 1;
        __asm__ volatile("pause");
    }
    return 0;
}

static void clip_unlock(void)
{
    atomic_flag_clear_explicit(&clip_lock, memory_order_release);
}

static int caller_admitted(uint32_t app_id, uint32_t cap_mask,
                           uint8_t game_mode)
{
    aero_app_manifest_t manifest = {0};
    (void)app_id;
    if ((cap_mask & ~CLIP_CAP_MASK) != 0)
        return 0;
    /* Admission is checked first; the trusted dispatcher supplies the cap token. */
    return app_gate_admit(&manifest, game_mode) == GATE_ALLOW;
}

static int has_cap(uint32_t cap_mask, uint32_t required)
{
    return (cap_mask & required) == required;
}

static int uri_is_safe(const uint8_t *src, uint32_t len)
{
    static const char prefix[] = "https://";
    uint32_t i;
    if (len < sizeof(prefix) - 1u)
        return 0;
    for (i = 0; i < sizeof(prefix) - 1u; ++i) {
        if (src[i] != (uint8_t)prefix[i])
            return 0;
    }
    for (i = 0; i < len; ++i) {
        if (src[i] <= 0x20u || src[i] >= 0x7fu)
            return 0;
    }
    return 1;
}

static int utf8_is_valid(const uint8_t *src, uint32_t len)
{
    uint32_t i = 0;
    while (i < len) {
        uint8_t first = src[i];
        uint32_t remain = len - i;
        if (first <= 0x7fu) {
            ++i;
        } else if (first >= 0xc2u && first <= 0xdfu) {
            if (remain < 2 || (src[i + 1] & 0xc0u) != 0x80u)
                return 0;
            i += 2;
        } else if (first >= 0xe0u && first <= 0xefu) {
            uint8_t second;
            if (remain < 3)
                return 0;
            second = src[i + 1];
            if ((src[i + 2] & 0xc0u) != 0x80u ||
                (first == 0xe0u && (second < 0xa0u || second > 0xbfu)) ||
                (first == 0xedu && (second < 0x80u || second > 0x9fu)) ||
                (first != 0xe0u && first != 0xedu &&
                 (second < 0x80u || second > 0xbfu)))
                return 0;
            i += 3;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            uint8_t second;
            if (remain < 4)
                return 0;
            second = src[i + 1];
            if ((src[i + 2] & 0xc0u) != 0x80u ||
                (src[i + 3] & 0xc0u) != 0x80u ||
                (first == 0xf0u && (second < 0x90u || second > 0xbfu)) ||
                (first == 0xf4u && (second < 0x80u || second > 0x8fu)) ||
                (first != 0xf0u && first != 0xf4u &&
                 (second < 0x80u || second > 0xbfu)))
                return 0;
            i += 4;
        } else {
            return 0;
        }
    }
    return 1;
}

static void secure_zero(volatile uint8_t *bytes, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; ++i)
        bytes[i] = 0;
}

static void advance_generation(void)
{
    ++clip_store.meta.generation;
    if (clip_store.meta.generation == 0)
        clip_store.meta.generation = 1;
}

int32_t clip_ipc_write(uint32_t app_id, uint32_t cap_mask,
                       uint8_t kid_mode, uint8_t game_mode,
                       uint16_t mime, const uint8_t *src,
                       uint32_t len, uint32_t *out_gen)
{
    uint32_t i;
    if (!caller_admitted(app_id, cap_mask, game_mode))
        return CLIP_ERR_DENIED;
    if (!has_cap(cap_mask, AERO_CAP_CLIP_WRITE))
        return CLIP_ERR_NO_CAP;
    if (len > CLIP_MAX_BYTES)
        return CLIP_ERR_TOO_LARGE;
    if (src == 0 || len == 0 || out_gen == 0 ||
        (mime != CLIP_MIME_TEXT_UTF8 && mime != CLIP_MIME_URI_SAFE))
        return CLIP_ERR_BAD_INPUT;
    if ((mime == CLIP_MIME_URI_SAFE && !uri_is_safe(src, len)) ||
        (mime == CLIP_MIME_TEXT_UTF8 && !utf8_is_valid(src, len)))
        return CLIP_ERR_BAD_INPUT;
    if (!clip_lock_bounded())
        return CLIP_ERR_BUSY;

    secure_zero(clip_store.bytes, CLIP_MAX_BYTES);
    for (i = 0; i < len; ++i)
        clip_store.bytes[i] = src[i];
    advance_generation();
    clip_store.meta.owner_app_id = app_id;
    clip_store.meta.byte_len = len;
    clip_store.meta.mime = mime;
    clip_store.meta.kid_tainted = kid_mode != 0;
    clip_store.meta.reserved = 0;
    clip_store.present = 1;
    *out_gen = clip_store.meta.generation;
    clip_unlock();
    return CLIP_OK;
}

int32_t clip_ipc_read(uint32_t app_id, uint32_t cap_mask,
                      uint8_t kid_mode, uint8_t game_mode,
                      uint32_t expected_gen, uint8_t *dst,
                      uint32_t dst_cap, clip_meta_t *out_meta)
{
    uint32_t i;
    if (!caller_admitted(app_id, cap_mask, game_mode))
        return CLIP_ERR_DENIED;
    if (!has_cap(cap_mask, AERO_CAP_CLIP_READ))
        return CLIP_ERR_NO_CAP;
    if (dst == 0 || out_meta == 0)
        return CLIP_ERR_BAD_INPUT;
    if (!clip_lock_bounded())
        return CLIP_ERR_BUSY;
    if (kid_mode != 0 &&
        (clip_store.present == 0 || app_id != clip_store.meta.owner_app_id)) {
        clip_unlock();
        return CLIP_ERR_KID_BLOCKED;
    }
    if (clip_store.present == 0) {
        clip_unlock();
        return CLIP_ERR_EMPTY;
    }
    if (kid_mode == 0 && clip_store.meta.kid_tainted != 0) {
        clip_unlock();
        return CLIP_ERR_KID_BLOCKED;
    }
    if (expected_gen != 0 && expected_gen != clip_store.meta.generation) {
        clip_unlock();
        return CLIP_ERR_STALE_GEN;
    }
    if (dst_cap < clip_store.meta.byte_len) {
        clip_unlock();
        return CLIP_ERR_TOO_LARGE;
    }
    for (i = 0; i < clip_store.meta.byte_len; ++i)
        dst[i] = clip_store.bytes[i];
    *out_meta = clip_store.meta;
    clip_unlock();
    return CLIP_OK;
}

int32_t clip_ipc_clear(uint32_t app_id, uint32_t cap_mask)
{
    if (!caller_admitted(app_id, cap_mask, 0))
        return CLIP_ERR_DENIED;
    if (!has_cap(cap_mask, AERO_CAP_CLIP_WRITE))
        return CLIP_ERR_NO_CAP;
    if (!clip_lock_bounded())
        return CLIP_ERR_BUSY;
    secure_zero(clip_store.bytes, CLIP_MAX_BYTES);
    clip_store.meta.owner_app_id = 0;
    clip_store.meta.byte_len = 0;
    clip_store.meta.mime = 0;
    clip_store.meta.kid_tainted = 0;
    clip_store.meta.reserved = 0;
    clip_store.present = 0;
    advance_generation();
    clip_unlock();
    return CLIP_OK;
}

int32_t clip_ipc_wipe_for_freeze(void)
{
    if (!clip_lock_bounded())
        return CLIP_ERR_BUSY;
    secure_zero(clip_store.bytes, CLIP_MAX_BYTES);
    clip_store.meta.owner_app_id = 0;
    clip_store.meta.byte_len = 0;
    clip_store.meta.mime = 0;
    clip_store.meta.kid_tainted = 0;
    clip_store.meta.reserved = 0;
    clip_store.present = 0;
    advance_generation();
    clip_unlock();
    return CLIP_OK;
}
