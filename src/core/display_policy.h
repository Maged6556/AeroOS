#pragma once

#include <stdint.h>

#include "arch/boot_caps.h"
#include "core/aero_conf.h"

typedef struct {
    uint8_t hdr_mode;
    uint8_t mode_3d;
    uint8_t tonemap;
    uint16_t hdr_nit_peak;
} aero_display_state_t;

/* Resolves optional requests to a capability-safe display mode. */
void aero_display_resolve(const aero_config_t *config,
                          const boot_caps_t *caps,
                          uint8_t game_mode_active,
                          aero_display_state_t *state);
