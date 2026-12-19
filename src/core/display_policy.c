#include "core/display_policy.h"

void aero_display_resolve(const aero_config_t *config,
                          const boot_caps_t *caps,
                          uint8_t game_mode_active,
                          aero_display_state_t *state)
{
    if (state == 0)
        return;

    state->hdr_mode = AERO_HDR_OFF;
    state->mode_3d = AERO_3D_OFF;
    state->tonemap = AERO_TONEMAP_OFF;
    state->hdr_nit_peak = 0;

    if (config == 0 || caps == 0 || caps->has_lfb == 0)
        return;

    if (config->kid_enabled == 0 && config->high_contrast == 0 &&
        game_mode_active == 0 && caps->hdr_capable != 0 &&
        (config->hdr_mode == AERO_HDR_HDR10 ||
         config->hdr_mode == AERO_HDR_AUTO)) {
        state->hdr_mode = AERO_HDR_HDR10;
        state->tonemap = config->tonemap <= AERO_TONEMAP_ACES
                             ? config->tonemap : AERO_TONEMAP_OFF;
        state->hdr_nit_peak = config->hdr_nit_peak;
    }

    if (config->mode_3d == AERO_3D_EXTERNAL) {
        state->mode_3d = AERO_3D_EXTERNAL;
    } else if (config->mode_3d == AERO_3D_VIRTIO &&
               caps->gpu_3d_capable != 0) {
        state->mode_3d = AERO_3D_VIRTIO;
    }
}
