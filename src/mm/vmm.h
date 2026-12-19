#pragma once

#include <stdint.h>

/* Install an owned top-level page table while preserving the boot mappings. */
int vmm_init(void);
int vmm_map_page(uintptr_t virtual_address, uintptr_t physical_address,
                 uint64_t flags);
int vmm_unmap_page(uintptr_t virtual_address);
uintptr_t vmm_test_address(void);

#define VMM_PAGE_PRESENT 0x001ull
#define VMM_PAGE_WRITABLE 0x002ull
#define VMM_PAGE_USER 0x004ull
