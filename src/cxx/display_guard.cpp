#include "abi/polyglot_abi.h"

extern "C" uint32_t aero_cpp_policy_flags(uint8_t kid_mode,
                                           uint8_t high_contrast,
                                           uint8_t game_mode) {
    uint32_t flags = 0;
    if (kid_mode != 0 || high_contrast != 0)
        flags |= AERO_CPP_POLICY_CALM_PALETTE;
    if (game_mode != 0)
        flags |= AERO_CPP_POLICY_GAME_MODE;
    return flags;
}
