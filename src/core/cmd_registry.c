#include "core/cmd_registry.h"

#include <errno.h>

int cmd_dispatch(const aero_cmd_entry_t *entries, size_t entry_count,
                 const char *name, size_t name_len,
                 const char *args, size_t args_len,
                 uint32_t granted_caps, uint8_t kid_mode_active)
{
    const aero_cmd_entry_t *match = 0;
    size_t i;

    if ((entries == 0 && entry_count != 0) || name == 0 || name_len == 0 ||
        (args == 0 && args_len != 0))
        return -EINVAL;

    for (i = 0; i < entry_count; ++i) {
        size_t j;
        if (entries[i].name == 0)
            continue;
        for (j = 0; j < name_len; ++j) {
            if (entries[i].name[j] == '\0' || entries[i].name[j] != name[j])
                break;
        }
        if (j != name_len || entries[i].name[name_len] != '\0')
            continue;
        if (match != 0)
            return -EEXIST;
        match = &entries[i];
    }

    if (match == 0)
        return -ENOENT;
    if (match->handler == 0)
        return -EINVAL;
    if ((granted_caps & match->required_caps) != match->required_caps)
        return -EPERM;
    if (kid_mode_active != 0 && match->allow_in_kid_mode == 0)
        return -EPERM;

    return match->handler(args, args_len, granted_caps);
}
