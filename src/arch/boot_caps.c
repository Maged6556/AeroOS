#include "arch/boot_caps.h"

struct limine_firmware_type_response {
    uint64_t revision;
    uint64_t firmware_type;
};

struct limine_firmware_type_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_firmware_type_response *response;
};

struct limine_framebuffer_response {
    uint64_t revision;
    uint64_t framebuffer_count;
    void *framebuffers;
};

struct limine_framebuffer_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_framebuffer_response *response;
};

static volatile struct limine_firmware_type_request firmware_request
    __attribute__((used, section(".limine_requests"), aligned(8))) = {
        {0xc7b1dd30df4c8b88ull, 0x0a82e883a194f07bull,
         0x8c2f75d90bef28a8ull, 0x7045a4688eac00c3ull},
        0,
        0
    };

static volatile struct limine_framebuffer_request framebuffer_request
    __attribute__((used, section(".limine_requests"), aligned(8))) = {
        {0xc7b1dd30df4c8b88ull, 0x0a82e883a194f07bull,
         0x9d5827dcd881dd75ull, 0xa3148604f6fab11bull},
        0,
        0
    };

static void cpuid(uint32_t leaf, uint32_t subleaf,
                  uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d)
{
    __asm__ volatile("cpuid"
                     : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d)
                     : "a"(leaf), "c"(subleaf));
}

void boot_caps_detect(boot_caps_t *caps)
{
    uint32_t a, b, c, d;
    uint32_t max_basic, max_extended;

    if (caps == 0)
        return;

    caps->known = 0;
    caps->available = 0;
    caps->firmware = AERO_FW_UNKNOWN;
    caps->firmware_known = 0;
    caps->has_lfb = 0;
    caps->hdr_capable = 0;
    caps->gpu_3d_capable = 0;
    for (uint32_t i = 0; i < sizeof(caps->reserved); ++i)
        caps->reserved[i] = 0;

    cpuid(0, 0, &max_basic, &b, &c, &d);
    cpuid(0x80000000u, 0, &max_extended, &b, &c, &d);

    if (max_extended >= 0x80000001u) {
        cpuid(0x80000001u, 0, &a, &b, &c, &d);
        caps->known |= BOOT_CAP_NX;
        if ((d & (1u << 20)) != 0)
            caps->available |= BOOT_CAP_NX;
    }

    if (max_basic >= 7u) {
        cpuid(7u, 0, &a, &b, &c, &d);
        caps->known |= BOOT_CAP_SMEP | BOOT_CAP_SMAP;
        if ((b & (1u << 7)) != 0)
            caps->available |= BOOT_CAP_SMEP;
        if ((b & (1u << 20)) != 0)
            caps->available |= BOOT_CAP_SMAP;
    }

    if (firmware_request.response != 0) {
        uint64_t firmware = firmware_request.response->firmware_type;
        if (firmware == 0u || firmware == 2u) {
            caps->firmware = firmware == 0u ? AERO_FW_BIOS : AERO_FW_UEFI;
            caps->firmware_known = 1;
        }
    }

    caps->known |= BOOT_CAP_FRAMEBUFFER;
    if (framebuffer_request.response != 0) {
        struct limine_framebuffer_response *response =
            framebuffer_request.response;
        if (response->framebuffer_count != 0 && response->framebuffers != 0)
            caps->available |= BOOT_CAP_FRAMEBUFFER;
    }
    caps->has_lfb = (caps->available & BOOT_CAP_FRAMEBUFFER) != 0;
}
