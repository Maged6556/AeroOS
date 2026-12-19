#include "mm/vmm.h"
#include "mm/pmm.h"

#define PAGE_SIZE 4096ull
#define PAGE_MASK (~(PAGE_SIZE - 1ull))
#define PTE_ADDRESS_MASK 0x000ffffffffff000ull
#define VMM_TEST_BASE 0xffff900000000000ull

static uintptr_t root_physical;
static int initialized;

static void zero_page(uint64_t *page)
{
    for (uint64_t i = 0; i < PAGE_SIZE / sizeof(uint64_t); ++i)
        page[i] = 0;
}

static uintptr_t read_cr3(void)
{
    uintptr_t value;
    __asm__ volatile("mov %%cr3, %0" : "=r"(value));
    return value & (uintptr_t)PTE_ADDRESS_MASK;
}

static void write_cr3(uintptr_t value)
{
    __asm__ volatile("mov %0, %%cr3" : : "r"(value) : "memory");
}

int vmm_init(void)
{
    uintptr_t source_physical = read_cr3();
    uint64_t *source = (uint64_t *)pmm_phys_to_virt(source_physical);
    uintptr_t new_root_physical;
    uint64_t *new_root;

    initialized = 0;
    if (source == 0)
        return 0;
    new_root_physical = pmm_alloc_page();
    new_root = (uint64_t *)pmm_phys_to_virt(new_root_physical);
    if (new_root_physical == 0 || new_root == 0) {
        if (new_root_physical != 0)
            (void)pmm_free_page(new_root_physical);
        return 0;
    }
    for (uint64_t i = 0; i < PAGE_SIZE / sizeof(uint64_t); ++i)
        new_root[i] = source[i];

    /* Slot 288 is reserved for AeroOS-owned mappings. */
    if (new_root[288] != 0) {
        (void)pmm_free_page(new_root_physical);
        return 0;
    }
    root_physical = new_root_physical;
    write_cr3(root_physical);
    initialized = 1;
    return 1;
}

static uint64_t *walk(uintptr_t virtual_address, int create)
{
    uint64_t *table;
    const unsigned shifts[] = {39u, 30u, 21u};

    if (!initialized || (virtual_address >> 48) != 0xffffu ||
        ((virtual_address >> 39) & 0x1ffu) != 288u ||
        (virtual_address & (PAGE_SIZE - 1u)) != 0)
        return 0;
    table = (uint64_t *)pmm_phys_to_virt(root_physical);
    if (table == 0)
        return 0;
    for (uint64_t level = 0; level < 3; ++level) {
        unsigned index = (unsigned)((virtual_address >> shifts[level]) & 0x1ffu);
        uint64_t entry = table[index];
        if ((entry & VMM_PAGE_PRESENT) == 0) {
            uintptr_t child_physical;
            uint64_t *child;
            if (!create)
                return 0;
            child_physical = pmm_alloc_page();
            child = (uint64_t *)pmm_phys_to_virt(child_physical);
            if (child_physical == 0 || child == 0) {
                if (child_physical != 0)
                    (void)pmm_free_page(child_physical);
                return 0;
            }
            zero_page(child);
            table[index] = (uint64_t)child_physical |
                           VMM_PAGE_PRESENT | VMM_PAGE_WRITABLE;
            entry = table[index];
        } else if ((entry & (1ull << 7)) != 0) {
            return 0; /* Large pages are not split by this initial VMM. */
        }
        table = (uint64_t *)pmm_phys_to_virt((uintptr_t)(entry & PTE_ADDRESS_MASK));
        if (table == 0)
            return 0;
    }
    return &table[(virtual_address >> 12) & 0x1ffu];
}

int vmm_map_page(uintptr_t virtual_address, uintptr_t physical_address,
                 uint64_t flags)
{
    uint64_t *pte;
    if ((physical_address & (PAGE_SIZE - 1u)) != 0 ||
        (flags & ~VMM_PAGE_WRITABLE) != 0)
        return 0;
    pte = walk(virtual_address, 1);
    if (pte == 0 || (*pte & VMM_PAGE_PRESENT) != 0)
        return 0;
    *pte = ((uint64_t)physical_address & PTE_ADDRESS_MASK) |
           VMM_PAGE_PRESENT | flags;
    __asm__ volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return 1;
}

int vmm_unmap_page(uintptr_t virtual_address)
{
    uint64_t *pte = walk(virtual_address, 0);
    if (pte == 0 || (*pte & VMM_PAGE_PRESENT) == 0)
        return 0;
    *pte = 0;
    __asm__ volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return 1;
}

uintptr_t vmm_test_address(void)
{
    return (uintptr_t)VMM_TEST_BASE;
}
