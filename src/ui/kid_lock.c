#include "ui/kid_lock.h"

#include "sec/app_gate.h"

kid_unlock_status_t kid_unlock_verify(
    kid_lock_ctx_t *ctx,
    uint32_t caller_caps,
    const uint8_t candidate_hash[32],
    uint64_t tsc_now)
{
    uint8_t diff = 0;
    uint32_t i;
    (void)tsc_now;

    if (ctx == 0 || candidate_hash == 0)
        return KID_UNLOCK_BAD_PIN;

    if ((caller_caps & ctx->required_caps) != ctx->required_caps)
        return KID_UNLOCK_NO_CAP;

    if (ctx->lockout_frames != 0)
        return KID_UNLOCK_LOCKOUT;

    for (i = 0; i < sizeof(ctx->pin_hash); ++i)
        diff |= (uint8_t)(ctx->pin_hash[i] ^ candidate_hash[i]);

    if (diff == 0) {
        ctx->failed_attempts = 0;
        return KID_UNLOCK_OK;
    }

    if (ctx->failed_attempts != UINT8_MAX)
        ++ctx->failed_attempts;
    return KID_UNLOCK_BAD_PIN;
}
