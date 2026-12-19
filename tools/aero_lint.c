#include <stdio.h>
#include <string.h>

#include "core/aero_conf.h"

int main(int argc, char **argv)
{
    char input[AERO_CONF_MAX_BYTES + 1u];
    aero_config_t config;
    FILE *file;
    size_t count;

    if (argc != 2) {
        fprintf(stderr, "usage: aero-lint <aero.conf>\n");
        return 2;
    }
    file = fopen(argv[1], "rb");
    if (file == NULL) {
        perror("aero-lint: open");
        return 2;
    }
    count = fread(input, 1, sizeof(input), file);
    if (ferror(file)) {
        perror("aero-lint: read");
        fclose(file);
        return 2;
    }
    if (fclose(file) != 0) {
        perror("aero-lint: close");
        return 2;
    }
    if (count > AERO_CONF_MAX_BYTES) {
        fprintf(stderr, "aero-lint: input exceeds %u-byte limit\n",
                AERO_CONF_MAX_BYTES);
        return 1;
    }
    if (aero_conf_parse(input, count, &config) != 0) {
        fprintf(stderr, "aero-lint: invalid configuration; safe defaults would apply\n");
        return 1;
    }

    printf("aero-lint: valid (%zu bytes)\n", count);
    printf("policy: default_drop=%u strict_caps=%u kid=%u game=%u hdr=%u 3d=%u\n",
           config.default_drop, config.strict_caps, config.kid_enabled,
           config.game_mode_default, config.hdr_mode, config.mode_3d);
    return 0;
}
