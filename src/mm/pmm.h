#pragma once

#include <stdint.h>

int pmm_init(void);
uintptr_t pmm_alloc_page(void);
int pmm_free_page(uintptr_t physical_address);
uint64_t pmm_free_pages(void);
void *pmm_phys_to_virt(uintptr_t physical_address);
