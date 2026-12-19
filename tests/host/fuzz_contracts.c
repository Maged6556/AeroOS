#include <stdint.h>
#include <stdio.h>

#include "core/aero_conf.h"
#include "ipc/clip_ipc.h"
#include "sec/app_gate.h"

#define FUZZ_ROUNDS 30000u

static uint32_t random_state = 0x7a31d29bu;

static uint32_t next_random(void)
{
    uint32_t x = random_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    random_state = x;
    return x;
}

int main(void)
{
    uint8_t config_bytes[AERO_CONF_MAX_BYTES + 1u];
    uint8_t payload[CLIP_MAX_BYTES + 1u];
    uint8_t output[CLIP_MAX_BYTES];
    aero_config_t config;
    clip_meta_t meta;
    uint32_t generation = 0;
    uint32_t round;

    for (round = 0; round < FUZZ_ROUNDS; ++round) {
        uint32_t i;
        uint32_t config_len = next_random() % (sizeof(config_bytes) + 1u);
        uint32_t payload_len = next_random() % (sizeof(payload) + 1u);
        uint32_t caps = (next_random() & 1u) != 0
                            ? AERO_CAP_CLIP_WRITE
                            : AERO_CAP_CLIP_READ;
        uint8_t kid = (uint8_t)(next_random() & 1u);
        uint8_t game = (uint8_t)(next_random() & 1u);
        uint16_t mime = (next_random() & 1u) != 0
                            ? CLIP_MIME_TEXT_UTF8
                            : CLIP_MIME_URI_SAFE;

        for (i = 0; i < config_len; ++i)
            config_bytes[i] = (uint8_t)next_random();
        (void)aero_conf_parse((const char *)config_bytes, config_len, &config);

        for (i = 0; i < payload_len; ++i)
            payload[i] = (uint8_t)next_random();
        (void)clip_ipc_write(round, caps, kid, game, mime, payload,
                             payload_len, &generation);
        (void)clip_ipc_read(round, AERO_CAP_CLIP_READ, kid, game,
                            next_random(), output,
                            next_random() % (CLIP_MAX_BYTES + 1u), &meta);
        if ((round & 255u) == 0)
            (void)clip_ipc_clear(round, AERO_CAP_CLIP_WRITE);
    }

    puts("deterministic host fuzz: all iterations completed");
    return 0;
}
