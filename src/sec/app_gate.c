#include "sec/app_gate.h"

#define AERO_CAP_MASK (AERO_CAP_FB_DIRTY | AERO_CAP_FS_READ | \
                       AERO_CAP_FS_WRITE | AERO_CAP_NET_CLIENT | \
                       AERO_CAP_IPC_AGENT | AERO_CAP_SHELL | \
                       AERO_CAP_CLIP_READ | AERO_CAP_CLIP_WRITE)

gate_verdict_t app_gate_admit(aero_app_manifest_t *m, uint32_t active_mode)
{
    if (m == 0)
        return GATE_DENY_CAPS;

    /* Admission always starts from no authority. */
    m->granted_caps = AERO_CAP_NONE;

    if ((m->requested_caps & ~AERO_CAP_MASK) != 0)
        return GATE_DENY_CAPS;

    if (active_mode != 0 && m->allow_in_game == 0)
        return GATE_DENY_MODE;

    /* The manifest has no trust or policy source from which to grant caps. */
    if (m->requested_caps != AERO_CAP_NONE)
        return GATE_DENY_CAPS;

    return GATE_ALLOW;
}
