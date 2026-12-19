#include "sys/deep_freeze.h"

#include "ipc/clip_ipc.h"

freeze_verdict_t freeze_set_state(
    deep_freeze_ctx_t *ctx,
    freeze_state_t next,
    uint32_t caller_caps,
    uint8_t game_mode_active)
{
    if (ctx == 0 || next < FREEZE_OFF || next > FREEZE_THAWED)
        return FREEZE_DENY_CAP;

    if ((caller_caps & ctx->required_caps) != ctx->required_caps)
        return FREEZE_DENY_CAP;

    if (game_mode_active != 0 && ctx->allow_in_game == 0)
        return FREEZE_DENY_MODE;

    if (next == FREEZE_OFF || next == FREEZE_THAWED) {
        ctx->state = (uint8_t)next;
        return FREEZE_OK;
    }

    if (ctx->delta_bytes_used > ctx->delta_bytes_cap)
        return FREEZE_DELTA_FULL;

    if (next == FREEZE_ARMED && ctx->state != FREEZE_ARMED &&
        clip_ipc_wipe_for_freeze() != CLIP_OK)
        return FREEZE_BUSY;
    ctx->state = (uint8_t)next;
    return FREEZE_OK;
}

void freeze_discard_delta(deep_freeze_ctx_t *ctx)
{
    if (ctx == 0)
        return;

    ctx->delta_bytes_used = 0;
}
