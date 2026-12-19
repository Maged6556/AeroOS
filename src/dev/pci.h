#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t prog_if;
    uint8_t revision;
    uint8_t header_type;
} pci_device_t;

/* Returns the total number found; writes at most capacity entries. */
size_t pci_scan(pci_device_t *devices, size_t capacity);
