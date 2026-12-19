#pragma once

#include <stddef.h>
#include <stdint.h>

typedef int (*aero_cmd_handler_t)(const char *args, size_t args_len,
                                  uint32_t granted_caps);

typedef struct {
    const char *name;
    uint32_t required_caps;
    uint8_t allow_in_kid_mode;
    uint8_t reserved[3];
    aero_cmd_handler_t handler;
} aero_cmd_entry_t;

/* Dispatch must check granted_caps before invoking an entry handler. */
int cmd_dispatch(const aero_cmd_entry_t *entries, size_t entry_count,
                 const char *name, size_t name_len,
                 const char *args, size_t args_len,
                 uint32_t granted_caps, uint8_t kid_mode_active);
