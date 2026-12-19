#pragma once

#include <stdint.h>

typedef enum {
    AERO_FW_UNKNOWN = 0,
    AERO_FW_BIOS = 1,
    AERO_FW_UEFI = 2
} aero_firmware_t;

enum {
    BOOT_CAP_FRAMEBUFFER = 1u << 0,
    BOOT_CAP_NX          = 1u << 1,
    BOOT_CAP_SMEP        = 1u << 2,
    BOOT_CAP_SMAP        = 1u << 3,
    BOOT_CAP_IOMMU       = 1u << 4,
    BOOT_CAP_FIRMWARE    = 1u << 5,
    BOOT_CAP_HDR         = 1u << 6,
    BOOT_CAP_GPU_3D      = 1u << 7
};

/* `known` distinguishes a detected absence from a capability not yet probed. */
typedef struct {
    uint32_t known;
    uint32_t available;
    uint8_t firmware;
    uint8_t firmware_known;
    uint8_t has_lfb;
    uint8_t hdr_capable;
    uint8_t gpu_3d_capable;
    uint8_t reserved[3];
} boot_caps_t;

typedef struct {
    volatile uint8_t *address;
    uint64_t width;
    uint64_t height;
    uint64_t pitch;
    uint16_t bpp;
    uint8_t red_mask_size;
    uint8_t red_mask_shift;
    uint8_t green_mask_size;
    uint8_t green_mask_shift;
    uint8_t blue_mask_size;
    uint8_t blue_mask_shift;
} boot_framebuffer_t;

void boot_caps_detect(boot_caps_t *caps);
int boot_framebuffer_primary(boot_framebuffer_t *framebuffer);
void boot_framebuffer_draw_splash(void);
