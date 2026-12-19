#include <stdio.h>
#include <string.h>

#include "core/aero_conf.h"
#include "core/display_policy.h"
#include "fs/vfs.h"
#include "ipc/agent_ipc.h"
#include "ipc/clip_ipc.h"
#include "sec/app_gate.h"
#include "sys/deep_freeze.h"
#include "ui/kid_lock.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_app_gate(void)
{
    aero_app_manifest_t manifest = {0};
    CHECK(app_gate_admit(0, 0) == GATE_DENY_CAPS);
    manifest.requested_caps = AERO_CAP_FS_READ;
    manifest.granted_caps = AERO_CAP_SHELL;
    CHECK(app_gate_admit(&manifest, 0) == GATE_DENY_CAPS);
    CHECK(manifest.granted_caps == AERO_CAP_NONE);
    manifest.requested_caps = 1u << 31;
    CHECK(app_gate_admit(&manifest, 0) == GATE_DENY_CAPS);
    manifest.requested_caps = AERO_CAP_NONE;
    CHECK(app_gate_admit(&manifest, 1) == GATE_DENY_MODE);
    manifest.allow_in_game = 1;
    CHECK(app_gate_admit(&manifest, 1) == GATE_ALLOW);
    return 0;
}

static int test_kid_lock(void)
{
    kid_lock_ctx_t ctx = {0};
    uint8_t candidate[32];
    memset(ctx.pin_hash, 0x5a, sizeof(ctx.pin_hash));
    memset(candidate, 0x5a, sizeof(candidate));
    ctx.required_caps = AERO_CAP_SHELL;
    CHECK(kid_unlock_verify(&ctx, 0, candidate, 0) == KID_UNLOCK_NO_CAP);
    CHECK(kid_unlock_verify(&ctx, AERO_CAP_SHELL, candidate, 0) == KID_UNLOCK_OK);
    CHECK(ctx.failed_attempts == 0);
    candidate[31] ^= 1;
    CHECK(kid_unlock_verify(&ctx, AERO_CAP_SHELL, candidate, 0) == KID_UNLOCK_BAD_PIN);
    CHECK(ctx.failed_attempts == 1);
    ctx.failed_attempts = UINT8_MAX;
    CHECK(kid_unlock_verify(&ctx, AERO_CAP_SHELL, candidate, 0) == KID_UNLOCK_BAD_PIN);
    CHECK(ctx.failed_attempts == UINT8_MAX);
    ctx.lockout_frames = 1;
    CHECK(kid_unlock_verify(&ctx, AERO_CAP_SHELL, candidate, 0) == KID_UNLOCK_LOCKOUT);
    CHECK(kid_unlock_verify(0, AERO_CAP_SHELL, candidate, 0) == KID_UNLOCK_BAD_PIN);
    return 0;
}

static int test_deep_freeze(void)
{
    deep_freeze_ctx_t ctx = {0};
    ctx.required_caps = AERO_CAP_FS_WRITE;
    ctx.delta_bytes_cap = 100;
    CHECK(freeze_set_state(&ctx, FREEZE_ARMED, 0, 0) == FREEZE_DENY_CAP);
    CHECK(freeze_set_state(&ctx, FREEZE_ARMED, AERO_CAP_FS_WRITE, 1) == FREEZE_DENY_MODE);
    CHECK(freeze_set_state(&ctx, FREEZE_ARMED, AERO_CAP_FS_WRITE, 0) == FREEZE_OK);
    CHECK(ctx.state == FREEZE_ARMED);
    ctx.delta_bytes_used = 101;
    CHECK(freeze_set_state(&ctx, FREEZE_ARMED, AERO_CAP_FS_WRITE, 0) == FREEZE_DELTA_FULL);
    CHECK(freeze_set_state(&ctx, FREEZE_THAWED, AERO_CAP_FS_WRITE, 0) == FREEZE_OK);
    CHECK(freeze_set_state(&ctx, (freeze_state_t)99, AERO_CAP_FS_WRITE, 0) == FREEZE_DENY_CAP);
    freeze_discard_delta(&ctx);
    CHECK(ctx.delta_bytes_used == 0);
    CHECK(freeze_set_state(0, FREEZE_OFF, 0, 0) == FREEZE_DENY_CAP);
    return 0;
}

static int test_display_policy(void)
{
    aero_config_t config;
    boot_caps_t caps = {0};
    aero_display_state_t state;
    aero_config_defaults(&config);
    config.hdr_mode = AERO_HDR_HDR10;
    config.mode_3d = AERO_3D_VIRTIO;
    config.tonemap = AERO_TONEMAP_ACES;
    caps.has_lfb = 1;
    caps.hdr_capable = 1;
    caps.gpu_3d_capable = 1;
    aero_display_resolve(&config, &caps, 0, &state);
    CHECK(state.hdr_mode == AERO_HDR_HDR10);
    CHECK(state.tonemap == AERO_TONEMAP_ACES);
    CHECK(state.mode_3d == AERO_3D_VIRTIO);
    config.kid_enabled = 1;
    aero_display_resolve(&config, &caps, 0, &state);
    CHECK(state.hdr_mode == AERO_HDR_OFF);
    CHECK(state.mode_3d == AERO_3D_VIRTIO);
    caps.has_lfb = 0;
    aero_display_resolve(&config, &caps, 0, &state);
    CHECK(state.hdr_mode == AERO_HDR_OFF && state.mode_3d == AERO_3D_OFF);
    aero_display_resolve(0, &caps, 0, &state);
    CHECK(state.hdr_mode == AERO_HDR_OFF && state.hdr_nit_peak == 0);
    return 0;
}

static int test_config_rejects_to_defaults(void)
{
    static const char bad_hdr[] = "[display]\nhdr = hdr-unknown\n";
    static const char zero_delta[] = "[freeze]\ndelta_bytes_cap_kb = 0\n";
    static const char huge_delta[] = "[freeze]\ndelta_bytes_cap_kb = 4194304\n";
    char oversized[AERO_CONF_MAX_BYTES + 1u];
    aero_config_t config;

    memset(&config, 0xa5, sizeof(config));
    CHECK(aero_conf_parse(bad_hdr, sizeof(bad_hdr) - 1u, &config) != 0);
    CHECK(config.default_drop == 1 && config.delta_bytes_cap_kb == 4096);
    CHECK(config.hdr_mode == AERO_HDR_OFF);
    CHECK(aero_conf_parse(zero_delta, sizeof(zero_delta) - 1u, &config) != 0);
    CHECK(config.default_drop == 1 && config.delta_bytes_cap_kb == 4096);
    CHECK(aero_conf_parse(huge_delta, sizeof(huge_delta) - 1u, &config) != 0);
    CHECK(config.default_drop == 1 && config.delta_bytes_cap_kb == 4096);
    memset(oversized, 'x', sizeof(oversized));
    CHECK(aero_conf_parse(oversized, sizeof(oversized), &config) != 0);
    CHECK(config.default_drop == 1 && config.delta_bytes_cap_kb == 4096);
    return 0;
}

static int test_vfs_ustar(void)
{
    uint8_t archive[3u * 512u] = {0};
    uint8_t *header = archive;
    const char payload[] = "abc";
    char checksum[7];
    unsigned sum = 0;
    vfs_file_t file = {0};

    memcpy(header, "etc/test.txt", 12u);
    memcpy(header + 124u, "00000000003", 11u);
    memcpy(header + 257u, "ustar", 5u);
    memset(header + 148u, ' ', 8u);
    for (size_t i = 0; i < 512u; ++i)
        sum += header[i];
    (void)snprintf(checksum, sizeof(checksum), "%06o", sum);
    memcpy(header + 148u, checksum, 6u);
    header[154u] = 0;
    header[155u] = ' ';
    memcpy(archive + 512u, payload, sizeof(payload) - 1u);

    CHECK(vfs_mount_ustar(archive, sizeof(archive)) == 1);
    CHECK(vfs_file_count() == 1u);
    CHECK(vfs_read_file("/etc/test.txt", &file) == 1);
    CHECK(file.size == 3u && memcmp(file.data, payload, 3u) == 0);
    CHECK(vfs_read_file("/etc/missing", &file) == 0);

    header[0] ^= 1u;
    CHECK(vfs_mount_ustar(archive, sizeof(archive)) == 0);
    CHECK(vfs_file_count() == 0u);
    return 0;
}

static int test_clipboard(void)
{
    static const uint8_t text[] = "safe clipboard";
    static const uint8_t invalid_utf8[] = {0xc0u, 0x80u};
    static const uint8_t unsafe_uri[] = "javascript:alert(1)";
    uint8_t oversized[CLIP_MAX_BYTES + 1u] = {0};
    uint8_t dst[CLIP_MAX_BYTES] = {0};
    uint32_t generation = 0;
    uint32_t next_generation = 0;
    clip_meta_t meta = {0};
    deep_freeze_ctx_t freeze = {0};
    uint32_t read_cap = AERO_CAP_CLIP_READ;
    uint32_t write_cap = AERO_CAP_CLIP_WRITE;
    uint32_t both_caps = AERO_CAP_CLIP_READ | AERO_CAP_CLIP_WRITE;

    CHECK(clip_ipc_read(7, 0, 0, 0, 0, dst, sizeof(dst), &meta) == CLIP_ERR_NO_CAP);
    CHECK(clip_ipc_write(7, read_cap, 0, 0, CLIP_MIME_TEXT_UTF8,
                         text, sizeof(text) - 1u, &generation) == CLIP_ERR_NO_CAP);
    CHECK(clip_ipc_read(7, write_cap, 0, 0, 0, dst, sizeof(dst), &meta) == CLIP_ERR_NO_CAP);
    CHECK(clip_ipc_write(7, write_cap, 0, 0, CLIP_MIME_TEXT_UTF8,
                         oversized, sizeof(oversized), &generation) == CLIP_ERR_TOO_LARGE);
    CHECK(clip_ipc_write(7, write_cap, 0, 0, CLIP_MIME_TEXT_UTF8,
                         invalid_utf8, sizeof(invalid_utf8), &generation) == CLIP_ERR_BAD_INPUT);
    CHECK(clip_ipc_write(7, write_cap, 0, 0, CLIP_MIME_URI_SAFE,
                         unsafe_uri, sizeof(unsafe_uri) - 1u, &generation) == CLIP_ERR_BAD_INPUT);
    CHECK(clip_ipc_write(7, write_cap, 0, 1, CLIP_MIME_TEXT_UTF8,
                         text, sizeof(text) - 1u, &generation) == CLIP_ERR_DENIED);

    CHECK(clip_ipc_write(7, write_cap, 0, 0, CLIP_MIME_TEXT_UTF8,
                         text, sizeof(text) - 1u, &generation) == CLIP_OK);
    CHECK(generation != 0);
    CHECK(clip_ipc_read(8, read_cap, 0, 0, generation + 1u,
                        dst, sizeof(dst), &meta) == CLIP_ERR_STALE_GEN);
    CHECK(clip_ipc_read(8, read_cap, 0, 0, generation,
                        dst, sizeof(dst), &meta) == CLIP_OK);
    CHECK(meta.owner_app_id == 7 && meta.byte_len == sizeof(text) - 1u);
    CHECK(memcmp(dst, text, sizeof(text) - 1u) == 0);
    CHECK(clip_ipc_read(8, read_cap, 0, 0, generation,
                        dst, 1, &meta) == CLIP_ERR_TOO_LARGE);

    CHECK(clip_ipc_write(9, write_cap, 1, 0, CLIP_MIME_TEXT_UTF8,
                         text, sizeof(text) - 1u, &next_generation) == CLIP_OK);
    CHECK(next_generation != generation);
    CHECK(clip_ipc_read(8, read_cap, 1, 0, 0, dst, sizeof(dst), &meta) ==
          CLIP_ERR_KID_BLOCKED);
    CHECK(clip_ipc_read(9, read_cap, 1, 0, next_generation,
                        dst, sizeof(dst), &meta) == CLIP_OK);
    CHECK(meta.kid_tainted == 1);
    CHECK(clip_ipc_read(9, read_cap, 0, 0, next_generation,
                        dst, sizeof(dst), &meta) == CLIP_ERR_KID_BLOCKED);

    CHECK(clip_ipc_clear(9, read_cap) == CLIP_ERR_NO_CAP);
    CHECK(clip_ipc_clear(9, write_cap) == CLIP_OK);
    CHECK(clip_ipc_read(9, read_cap, 0, 0, 0, dst, sizeof(dst), &meta) == CLIP_ERR_EMPTY);
    CHECK(clip_ipc_read(8, read_cap, 1, 0, 0, dst, sizeof(dst), &meta) ==
          CLIP_ERR_KID_BLOCKED);
    CHECK(clip_ipc_write(9, both_caps, 0, 0, CLIP_MIME_TEXT_UTF8,
                         text, sizeof(text) - 1u, &generation) == CLIP_OK);
    CHECK(generation != next_generation);
    CHECK(clip_ipc_read(9, read_cap, 0, 0, next_generation,
                        dst, sizeof(dst), &meta) == CLIP_ERR_STALE_GEN);
    freeze.delta_bytes_cap = 1024;
    CHECK(freeze_set_state(&freeze, FREEZE_ARMED, 0, 0) == FREEZE_OK);
    CHECK(clip_ipc_read(9, read_cap, 0, 0, 0, dst, sizeof(dst), &meta) == CLIP_ERR_EMPTY);
    return 0;
}

int main(void)
{
    CHECK(sizeof(agent_snap_t) == 64);
    CHECK(_Alignof(agent_snap_t) == 64);
    CHECK(test_app_gate() == 0);
    CHECK(test_kid_lock() == 0);
    CHECK(test_deep_freeze() == 0);
    CHECK(test_display_policy() == 0);
    CHECK(test_config_rejects_to_defaults() == 0);
    CHECK(test_vfs_ustar() == 0);
    CHECK(test_clipboard() == 0);
    puts("host contracts: all checks passed");
    return 0;
}
