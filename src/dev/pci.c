#include "dev/pci.h"

static inline void out32(uint16_t port, uint32_t value)
{
    __asm__ volatile("outl %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint32_t in32(uint16_t port)
{
    uint32_t value;
    __asm__ volatile("inl %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static uint32_t config_read32(uint8_t bus, uint8_t device,
                              uint8_t function, uint8_t offset)
{
    uint32_t address = 0x80000000u |
                       ((uint32_t)bus << 16) |
                       ((uint32_t)device << 11) |
                       ((uint32_t)function << 8) |
                       ((uint32_t)offset & 0xfcu);
    out32(0xcf8u, address);
    return in32(0xcfcu);
}

static void record_device(pci_device_t *output, size_t capacity,
                          size_t *found, uint8_t bus, uint8_t device,
                          uint8_t function, uint32_t identity,
                          uint32_t class_register, uint32_t header_register)
{
    pci_device_t *entry;

    if (*found < capacity && output != 0) {
        entry = &output[*found];
        entry->vendor_id = (uint16_t)identity;
        entry->device_id = (uint16_t)(identity >> 16);
        entry->bus = bus;
        entry->device = device;
        entry->function = function;
        entry->revision = (uint8_t)class_register;
        entry->prog_if = (uint8_t)(class_register >> 8);
        entry->subclass = (uint8_t)(class_register >> 16);
        entry->class_code = (uint8_t)(class_register >> 24);
        entry->header_type = (uint8_t)(header_register >> 16);
    }
    ++*found;
}

size_t pci_scan(pci_device_t *devices, size_t capacity)
{
    size_t found = 0;

    for (uint32_t bus = 0; bus < 256u; ++bus) {
        for (uint32_t device = 0; device < 32u; ++device) {
            uint32_t identity = config_read32((uint8_t)bus,
                                               (uint8_t)device, 0, 0);
            uint32_t header_register;
            uint32_t function_count;

            if ((uint16_t)identity == 0xffffu)
                continue;
            header_register = config_read32((uint8_t)bus,
                                             (uint8_t)device, 0, 0x0cu);
            function_count = ((header_register >> 16) & 0x80u) != 0
                                 ? 8u : 1u;
            for (uint32_t function = 0; function < function_count; ++function) {
                if (function != 0) {
                    identity = config_read32((uint8_t)bus,
                                             (uint8_t)device,
                                             (uint8_t)function, 0);
                    if ((uint16_t)identity == 0xffffu)
                        continue;
                    header_register = config_read32((uint8_t)bus,
                                                     (uint8_t)device,
                                                     (uint8_t)function, 0x0cu);
                }
                record_device(devices, capacity, &found,
                              (uint8_t)bus, (uint8_t)device,
                              (uint8_t)function, identity,
                              config_read32((uint8_t)bus, (uint8_t)device,
                                            (uint8_t)function, 0x08u),
                              header_register);
            }
        }
    }
    return found;
}
